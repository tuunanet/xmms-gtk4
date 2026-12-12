# Playlist metadata thread and HTTP streaming

Two important paths sit *beside* the main decode → output pipeline:

1. **Playlist get-info thread** — fills titles/durations without blocking the UI  
2. **HTTP/Icecast-style streaming** — inside Input plugins (mpg123, vorbis), not in the core

Together they explain why playlist rows populate asynchronously and why a
network URL still looks like a normal `play_file` to the rest of XMMS.

Primary sources:

| Area | Files |
| --- | --- |
| Playlist model | [`xmms/playlist.c`](../../xmms/playlist.c), `playlist_playback.c`, `playlist_load.c`, `playlist_sort.c`, `playlist_info.c`, `playlist_api.c` |
| Model to view updates | [`xmms/playlist_notify.c`](../../xmms/playlist_notify.c) |
| Song info probe API | [`xmms/input.c`](../../xmms/input.c) (`input_get_song_info`) |
| Config knobs | `cfg.get_info_on_load`, `cfg.get_info_on_demand` in [`xmms/main.h`](../../xmms/main.h) |
| MP3 HTTP | [`Input/mpg123/http.c`](../../Input/mpg123/http.c), `mpg123.c` |
| Vorbis HTTP | [`Input/vorbis/http.c`](../../Input/vorbis/http.c), `vorbis.c` |

For the PCM write path after decode starts, see
[processing-pipeline.md](processing-pipeline.md).

---

## 1. Playlist entries vs playback

A playlist entry is lightweight until something asks for metadata:

```text
PlaylistEntry {
    filename,   /* always */
    title,      /* NULL until probed or set from EXTINF / set_info */
    length,     /* -1 until known (ms) */
    selected,   /* UI selection state, owned by the entry */
}
```

Queue membership is not an entry field: it is the separate `queued_list`, so an
entry can be queued without changing its playlist data.

| Who sets title/length | When |
| --- | --- |
| M3U `#EXTINF` / PLS import | Load time (`playlist_load`) |
| **Get-info thread** | Background probe via `input_get_song_info` |
| Current Input during play | `set_info` → `playlist_set_info` (bitrate/freq too for UI) |
| User “Read info” actions | Explicit `playlist_read_info*` |

Playback only needs **`filename`**. Missing titles do not block `playlist_play`.

```mermaid
flowchart LR
    ADD[Add files / load M3U] --> ENT[PlaylistEntry<br/>filename set]
    ENT --> PLAY["playlist_play → input_play"]
    ENT --> INFO[get-info thread]
    INFO -->|input_get_song_info| IP[Input plugins]
    IP --> ENT
    PLAY --> DEC[decode thread]
    DEC -->|set_info| ENT
```

### Model modules and the notify seam

`playlist.c` owns the three lists (`playlist`, `shuffle_list`, `queued_list`),
the current-entry pointer, mutations, and length helpers. The rest of the
model is split by responsibility:

| Module | Contents |
| --- | --- |
| `playlist_playback.c` | Play, next/previous, position, EOF, queue commands |
| `playlist_load.c` | M3U/PLS save and load, directory scan and insertion |
| `playlist_sort.c` | Sort comparators, selected sorts, shuffle, selection mutators |
| `playlist_info.c` | Metadata probes, get-info thread, dead-file removal, total time |
| `playlist_api.c` | List, position, filename, title and info-text accessors plus the row/queue snapshots the view consumes; title/time getters may probe missing metadata, dropping and reacquiring `PL_LOCK` |

The model does not call the playlist, main, or equalizer window APIs directly.
Two non-event exceptions remain: `playlist_playback.c` calls the skin loader
(`scan_skins`, `load_skin`) for the random-skin option, and `playlist_info.c`
opens the plugin info dialog with `input_file_info_box`. Everything else goes
through `playlist_notify.c`, which turns mutations into a small set of events:
list refresh, position refresh, song-info clear/text, playback start, and
playback started (with the EQ auto-preset). On the main thread an event
dispatches immediately in call order; a queued event drains in a fixed order
(`CLEAR → LIST → POSITION → INFO`). `POSITION` replays the pre-split sequence:
scroll the current row into view, update the main-window title, then refresh
the list. The two playback events are synchronous only, never queued, and
assert that they run on the main thread. The model's window updates go only
through this module, which keeps both background threads off the toolkit.

The view → model direction stays a direct call: the window issues commands and
reads rows through `playlist_snapshot_rows()` / `playlist_snapshot_queue()`,
which copy the lists under `PL_LOCK` and hand back rows that need no lock. The
lock itself, `PL_LOCK`, stays private to the model (`playlist_internal.h`), so
only the model decides when to take it. Selection has one owner,
`PlaylistEntry.selected`; the window only keeps its anchor/range fields
(`pl_prev_*`) for keyboard and shift-click behaviour.

---

## 2. Get-info thread

Started from main startup as `playlist_start_get_info_thread()` and torn down
with `playlist_stop_get_info_thread()`.

```mermaid
flowchart TB
    T[playlist_get_info_func loop]
    T --> M{mode}
    M -->|get_info_on_load<br/>and scan active| L[Walk full playlist<br/>first entry still missing title/length]
    M -->|get_info_on_demand<br/>and playlist visible unshaded| V[Walk only visible rows<br/>from the viewport snapshot]
    M -->|else| S["sleep ~0.5–1 s"]
    L --> E[playlist_get_info_entry]
    V --> E
    E --> U[Optionally refresh playlistwin + mainwin title]
    U --> T
```

### `playlist_get_info_entry` locking rule

Critical detail when reading or modifying playlist code:

1. Caller holds **`PL_LOCK`**
2. Function **copies `filename`**, then **`PL_UNLOCK`s**
3. Calls **`input_get_song_info`** (may block on disk/network tags)
4. **`PL_LOCK`s** again, checks the entry pointer is still in the list
5. Writes `title` / `length` or aborts if the row was deleted

So info probing never holds the playlist mutex across slow I/O. Callers must
tolerate “entry disappeared” and restart iteration (the thread already does).

### Viewport snapshot and main-thread delivery

The info thread must not read the playlist widget state: that would race the
draw path and risk a lock-order inversion between the widget-list lock and the
lock the draw path takes while it snapshots. Instead the window publishes
`pl_first` and `pl_num_visible` through `playlist_notify_set_viewport()`
whenever it redraws, and the info thread reads them with
`playlist_notify_get_viewport()` before taking `PL_LOCK`. A stale snapshot only
probes a slightly shifted window; it cannot crash.

The same thread never calls `playlistwin_update_list()` or
`mainwin_set_info_text()` directly. It posts a list or info event, which
queues one idle callback on the main thread.

### Save and dead-file scans

`playlist_save` appends formatted rows to a `GString` while it holds
`PL_LOCK`, releases the lock, then writes the buffer. `playlist_remove_dead_files`
snapshots filenames under the lock, probes them (`input_scan_dir`, `access`)
without it, and re-locks to delete only entries still present by pointer
identity. Neither path holds the playlist mutex across file or directory I/O.

### Config behavior

| Setting | Effect |
| --- | --- |
| **`get_info_on_load`** | After loads/adds, scan the whole list until every entry has info or fails |
| **`get_info_on_demand`** | Only probe rows currently visible in the playlist window |
| Neither path busy | Thread sleeps; UI stays responsive |

`playlist_request_info_scan()` sets `playlist_get_info_scan_active` so a fresh
load can trigger a full pass when on-load mode is enabled. Its public alias is
`playlist_start_get_info_scan()`.

### What `input_get_song_info` does

Mirrors playback plugin selection **without** starting audio:

- Walk enabled Input plugins  
- First `is_our_file(filename)` wins  
- Call `get_song_info` if present  
- Else synthesize a title from the basename + title format (`libxmms`
  titlestring) and `length = -1`

HTTP URLs may be slow or weak on length; the thread simply moves on.

---

## 3. HTTP streaming lives in Input plugins

The core playlist and output layers treat a stream like a file whose name
starts with `http://` (and similar). **No core HTTP stack** sits under
`xmms/`. Each Input that supports streaming embeds its own client.

| Plugin | HTTP pieces | Notes |
| --- | --- | --- |
| **mpg123** | `Input/mpg123/http.c` | MP3 streams, ICY metadata, optional save-to-disk |
| **vorbis** | `Input/vorbis/http.c` | Ogg over HTTP; seek disabled while streaming |

```mermaid
flowchart TB
    PL[playlist_play filename]
    PL --> IN[input_play]
    IN --> IP[mpg123 or vorbis is_our_file]
    IP --> PF[play_file]

    subgraph Local["Local path"]
        F[fopen / mmap style read]
    end

    subgraph Net["http:// URL"]
        H[plugin http_open]
        RB[prebuffer ring in plugin]
        RD[http_read into decoder]
        META[ICY / icy-metaint title updates]
        H --> RB --> RD
        RD --> META
    end

    PF --> Local
    PF --> Net
    Local --> DEC["decode → add_vis_pcm → write_audio"]
    RD --> DEC
    META -->|set_info_text / set_info| UI[main title]
```

### Shared patterns (mpg123 & vorbis)

1. **`play_file`**: if URL scheme is HTTP → `*_http_open`, else filesystem open  
2. **Prebuffer**: wait until `http_prebuffer` / buffer fill before starting
   steady decode (config under each plugin’s preferences)  
3. **Decode loop**: pull encoded bytes via `*_http_read` instead of `fread`  
4. **Titles**: stream metadata (e.g. ICY) can update the UI through the usual
   `set_info` / `set_info_text` callbacks  
5. **Seek**: often no-op or limited while `is_streaming`  
6. **Stop**: `http_close` + join decode thread + `output->close_audio`

### Back-pressure still applies

Once PCM is produced, the **same** Output contract holds
(`buffer_free` / `write_audio`). Network jitter is absorbed first in the
**plugin HTTP buffer**, then in the **output ring buffer**. Visualization
still timestamps with `written_time()`.

```mermaid
sequenceDiagram
    participant Net as Network
    participant HTTP as Input http buffer
    participant DEC as Decoder
    participant OUT as Output ring
    participant HW as Device

    Net->>HTTP: encoded bytes
    HTTP->>DEC: http_read
    DEC->>OUT: write_audio PCM
    OUT->>HW: effect + convert + write
    Note over HTTP,OUT: Two buffers: network side + audio side
```

### What the core does *not* do

- No global proxy manager beyond what each plugin implements  
- No separate “stream input” plugin type—streaming is a mode of Input  
- Playlist get-info may call `get_song_info` on a URL; that must be cheap or
  fail soft so the info thread does not stall forever (plugin-dependent)

---

## 4. Interaction with UI and remote control

| Action | Metadata path | Streaming path |
| --- | --- | --- |
| Add `http://…` to playlist | Entry stored; info thread may probe | Not connected yet |
| Play that row | `set_info` from decoder/stream | `http_open` in Input |
| Song Change / wmxmms title | Reads playlist title via socket | Sees updates after `set_info` |
| Stop | Info thread unaffected | Input closes HTTP + audio |

Remote clients (`xmms_remote_playlist_add_url_string`, etc.) only enqueue
filenames/URLs; they do not implement HTTP.

---

## 5. Mental model for newcomers

1. **Playlist = ordered filenames (+ lazy metadata).**  
2. **Get-info thread = nice-to-have titles/lengths**, carefully unlocked.  
3. **Streaming = Input plugin detail**, underneath the same play/output API.  
4. When debugging a hung playlist UI, check whether something holds `PL_LOCK`
   across I/O (it should not).  
5. When debugging a stalling stream, inspect the **plugin** HTTP buffer and
   network path first, then Output `buffer_free`.

---

## Related reading

- [Processing pipeline](processing-pipeline.md) — decode/output after play  
- [UI interaction](ui-interaction.md) — playlist window as view on this model  
- [External control](external-control.md) — clients adding URLs remotely  
- [Plugin system](plugin-system.md) — Input vtables (`get_song_info`, `play_file`)  
