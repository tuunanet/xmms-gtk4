# UI interaction architecture

This document is a **medium-to-high-level map** of how the XMMS Classic user
interface talks to the rest of the program. It is aimed at someone opening the
tree for the first time and wanting to know:

- which windows exist and what code owns them
- how a button click becomes playback
- what sits *between* the UI and the audio plugins
- how remote tools and plugins reach the same controls the mouse does

For the PCM path itself, see [processing-pipeline.md](processing-pipeline.md).
For plugin loading, see [plugin-system.md](plugin-system.md).

Primary sources:

| Area | Files |
| --- | --- |
| Main window & global config | [`xmms/mainwin_window.c`](../../xmms/mainwin_window.c), `mainwin_view.c`, `mainwin_controls.c`, `mainwin_volume.c`, `mainwin_menu.c`, [`xmms/mainwin_config.c`](../../xmms/mainwin_config.c), [`xmms/main.c`](../../xmms/main.c), [`xmms/main.h`](../../xmms/main.h) |
| Custom skinned widgets | [`xmms/widget.h`](../../xmms/widget.h), `pbutton.c`, `hslider.c`, … |
| Playlist window | [`xmms/playlistwin.c`](../../xmms/playlistwin.c) and `playlistwin_content.c`, `playlistwin_input.c`, `playlistwin_dialogs.c`, `playlistwin_menu.c`, `playlistwin_delete.c` |
| Playlist model | [`xmms/playlist.c`](../../xmms/playlist.c) and `playlist_playback.c`, `playlist_load.c`, `playlist_sort.c`, `playlist_info.c`, `playlist_api.c` |
| Model to view updates | [`xmms/playlist_notify.c`](../../xmms/playlist_notify.c) |
| Equalizer window | [`xmms/equalizer.c`](../../xmms/equalizer.c) and `equalizer_window.c`, `equalizer_keys.c`, `eq_state.c`, `eq_presets*.c`, `eq_configure.c` |
| Preferences | [`xmms/prefswin.c`](../../xmms/prefswin.c), `prefplugin*.c`, `prefs_options.c` |
| Skins | [`xmms/skin.c`](../../xmms/skin.c) |
| Window docking | [`xmms/dock.c`](../../xmms/dock.c) |
| Remote control | [`xmms/controlsocket.c`](../../xmms/controlsocket.c), [`libxmms/xmmsctrl.h`](../../libxmms/xmmsctrl.h) |
| Idle / refresh loop | `idle_func()` in [`xmms/mainwin_idle.c`](../../xmms/mainwin_idle.c) |

---

## 1. Big picture: UI is a client of the core

XMMS does **not** put decode/output logic inside GTK callbacks. The UI is a
skinned front-end that:

1. reads/writes a global **`Config cfg`** and a few window widgets
2. calls into a small set of **core APIs** (playlist, input, output, effect,
   visualization, skin, equalizer helpers)
3. is itself driven on a timer by **`idle_func`**, which polls playback state
   and refreshes displays

Plugins never draw the main WinAmp-like chrome. They may open their own GTK
dialogs (`about` / `configure`) and, for Vis/General plugins, attach via the
control socket session id.

```mermaid
flowchart TB
    subgraph External["Outside the process"]
        USER["User: mouse / keys"]
        REMOTE["wmxmms / scripts<br/>libxmms xmms_remote_*"]
        WM[X11 / window manager]
    end

    subgraph UI["UI layer (mostly xmms/*.c)"]
        GTK[GTK4 event loop]
        SKIN[Skin bitmaps + masks]
        WIDS[Custom Widget list<br/>buttons, sliders, text, vis]
        WINS[Top-level windows<br/>main / playlist / EQ / prefs / skin]
        DOCK["dock.c — snap & move together"]
        IDLE["idle_func ~10 ms"]
    end

    subgraph Core["Core services"]
        CFG["Config cfg<br/>~/.xmms/config"]
        PL[playlist.c model]
        IN[input.c glue]
        OUT[output.c glue]
        FX[effect.c glue]
        VIS[visualization.c glue]
        SOCK[controlsocket.c]
    end

    subgraph Plugins["Plugin .so modules"]
        IP[Input]
        OP[Output]
        EP[Effect]
        VP[Vis]
        GP[General]
    end

    USER --> GTK
    WM --> GTK
    REMOTE --> SOCK
    GTK --> WIDS
    GTK --> WINS
    WIDS --> SKIN
    WINS --> DOCK
    WIDS -->|callbacks| PL
    WIDS -->|callbacks| IN
    WIDS -->|callbacks| OUT
    WINS --> CFG
    IDLE --> IN
    IDLE --> VIS
    IDLE --> WIDS
    IDLE --> SOCK
    PL --> IN
    IN --> IP
    IN --> OP
    OUT --> OP
    FX --> EP
    VIS --> VP
    SOCK --> PL
    SOCK --> IN
    SOCK --> WINS
    GP -.->|often via session id| SOCK
    VP -.->|session id| SOCK
```

**Reading tip:** when you see a UI file call `playlist_play()` or
`input_set_volume()`, you are crossing from “looks” into “behavior.” When you
see `idle_func` call `input_get_time()` or `input_update_vis()`, the core is
pushing state *back* into the UI.

---

## 2. The windows you actually see

XMMS is a multi-window player. Three skinned windows form the classic face;
several plain GTK dialogs handle configuration.

```mermaid
flowchart LR
    subgraph Skinned["Skinned / WinAmp-compatible"]
        MW[mainwin<br/>mainwin_window.c + view/control modules]
        PW[playlistwin<br/>playlistwin.c + view modules]
        EQ[equalizerwin<br/>equalizer.c + window/preset modules]
    end

    subgraph Dialogs["Mostly stock GTK dialogs"]
        PREF[prefswin.c + prefs modules]
        SKINW[skinwin.c]
        ABOUT[about.c]
        FILE[file / URL / jump dialogs]
        PCFG[plugin about/configure]
    end

    MW ---|EQ / PL toggle buttons| EQ
    MW --- PW
    MW --> PREF
    MW --> SKINW
    MW --> ABOUT
    MW --> FILE
    PREF --> PCFG
```

| Window | Global widget | Main responsibilities |
| --- | --- | --- |
| **Main player** | `mainwin` | Transport, volume/balance, seek, title, bitrate, built-in vis, menus |
| **Playlist editor** | `playlistwin` | List view, add/remove/sort, queue, its own mini transport |
| **Equalizer** | `equalizerwin` | On/off, preamp, 10 bands, presets; volume/balance mirrors |
| **Preferences** | (prefswin) | Plugin pages, output selection, title format, misc options |
| **Skin browser** | (skinwin) | Pick `.wsz` / skin directories |

The playlist window is split by responsibility: `playlistwin.c` keeps the
exported list API and the `SkinnedWindow` lifecycle, while `playlistwin_content.c`
draws the frame/status area, `playlistwin_input.c` handles pointer and key
events, `playlistwin_dialogs.c` owns the add/save/load dialogs,
`playlistwin_menu.c` builds the actions and popovers, and
`playlistwin_delete.c` runs the physical-delete flow. The model updates the
view through `playlist_notify.c`; the view calls model APIs directly and paints
from row snapshots, so `PL_LOCK` never leaves the model. Selection lives only in
`PlaylistEntry.selected`, with the window keeping just its keyboard anchor
(`pl_prev_*`).

Window positions, visibility, shade mode, and the skin scale live in
**`Config cfg`** ([`main.h`](../../xmms/main.h)) and are saved on exit
(`doublesize` persists as "scaled vs 1x"). `window_scale` records the
integer scale that produced the saved window coordinates, so a relaunch at a
different scale converts them before the dock group is resnapped. Before the
windows are
created, `main.c` computes a startup skin scale (`startup_skin_scale()`):
an explicit `skin_scale` coefficient in the config wins; otherwise the
strongest automatic signal decides — the display resolution relative to
the QHD baseline (`util_skin_scale_for_display()`, 2560x1440 = 1x,
3840x2160 = 2x, 7680x4320 = 3x) versus `Xft.dpi` from the X
`RESOURCE_MANAGER` property (`util_get_xft_dpi()`), for HiDPI desktops
whose compositors leave XWayland unscaled. `cfg.doublesize` holds the
extra scale factor (0 = 1x, 1 = 2x, 2 = 3x); every skinned window draws
its widgets at 1x into a cairo surface that the window's draw callback
scales with `cairo_scale()`, and input handlers divide event coordinates
back by `util_to_logical_scale()`, the logical size of one skin pixel,
so a click lands on the widget under it. The decision is
authoritative in both directions when a signal exists (scale 2 or 3
doubles/triples the windows before creation; scale 1 clears a stale
scaled state saved by an earlier session). Only `skin_autoscale=FALSE`
with no `skin_scale` override honors the persisted bit unchanged.
`skin_autoscale` (default TRUE) opts out of the automatic signals
persistently, while an explicit `skin_scale` value is honored
regardless. The Ctrl+D / DoubleSize toggle switches between 1x and the
session's chosen scale for the running session.

The three skinned windows are registered with **`dock.c`** so they can snap
together and move as a group — that is UI chrome only; it does not affect
audio.

---

## 3. Skinned UI stack (how a click is handled)

The main/playlist/EQ windows are **not** built from rows of `GtkButton`s.
Each is a `GtkWindow` hosting a **`GtkDrawingArea`** that paints a
**cairo image surface** composed from skin bitmaps. Interactive
regions are entries in a **`GList` of custom `Widget`s**.

```mermaid
flowchart TB
    subgraph Event["GTK / GDK"]
        EV[button press / release / motion]
        EX[GtkDrawingArea draw]
    end

    subgraph Dispatch["Per-window handlers"]
        HP[handle_press_cb / release / motion<br/>widget.c]
        DW[draw_widget_list]
    end

    subgraph Widgets["Widget subclasses"]
        PB["PButton — play, stop, …"]
        TB["TButton — shuffle, EQ visible, …"]
        HS["HSlider — volume, balance, seek"]
        TX["TextBox — title, time"]
        VS["Vis / SVis — analyzer, scope"]
        OTHER["numbers, menurow, playstatus, …"]
    end

    subgraph Skin["skin.c"]
        BMP["skin bitmaps SKIN_CBUTTONS, …"]
        MASK[shape masks]
    end

    EV --> HP --> Widgets
    EX --> DW --> Widgets
    Widgets --> BMP
    DW --> BMP
    mainwin --> MASK
```

### Mental model

| Layer | What it is | Where to look |
| --- | --- | --- |
| GTK shell | `GtkWindow`, gesture/controller events, menus (`GMenu` + `GSimpleActionGroup`) | `mainwin_*.c`, `playlistwin.c`, `equalizer.c`, `eq_presets_ui.c` |
| Widget list | Hit-testing + draw callbacks | `widget.c` / `widget.h` |
| Controls | Buttons, sliders, text, built-in vis | `pbutton.c`, `hslider.c`, `textbox.c`, `vis.c`, … |
| Skin | Bitmaps, colors, window shapes | `skin.c`, `bmp.c`, `defskin/` |
| Callbacks | `void (*)(void)` or small helpers | end of each control’s create site in `mainwin_controls.c`, `mainwin_view.c`, or `mainwin_menu.c` |

Example (conceptual): the Play button is created roughly as “a `PButton` on
`mainwin_wlist` at skin coords …, callback `mainwin_play_pushed`.” The skin
supplies the up/down glyphs; the callback supplies the behavior.

**Doublesize / windowshade** change coordinates and which controls are
visible, but they still go through the same widget lists and callbacks.

---

## 4. Core APIs the UI actually calls

Think of these modules as the **façade** between chrome and plugins:

```mermaid
flowchart LR
    UI[UI callbacks / menus / idle_func]

    UI --> PL["playlist_*"]
    UI --> IN["input_*"]
    UI --> OUT["output_* / set_current_output_plugin"]
    UI --> FX["enable_effect_plugin / …"]
    UI --> VIS["enable_vis_plugin / vis_*"]
    UI --> EQAPI["input_set_eq via equalizerwin_*"]
    UI --> SK[load_skin / reload_skin]
    UI --> CFG[cfg fields + save_config]

    PL --> IN
    IN --> IP[Input plugins]
    IN --> OP[Output plugins]
    OUT --> OP
    FX --> EP[Effect plugins]
    VIS --> VP[Vis plugins]
    EQAPI --> IP
```

| UI wants to… | Typical call | Lands in |
| --- | --- | --- |
| Start current track | `playlist_play()` | playlist → `input_play` → Input plugin |
| Stop | `mainwin_stop_pushed()` → `input_stop()` | Input plugin `stop` + output close |
| Pause | `input_pause()` | Input → often Output `pause` |
| Next / previous | `playlist_next()` / `prev()` | playlist position + play |
| Seek | slider → `input_seek(ms)` | Input `seek` + output `flush` |
| Volume / balance | `input_set_volume(l, r)` | Input override **or** Output volume |
| Change EQ band | `equalizerwin_set_band()` / `set_preamp()` → `input_set_eq` | Input `set_eq` if implemented |
| Change output plugin | prefs → `set_current_output_plugin` | next `open_audio` uses new vtable |
| Enable effect/vis | prefs checkboxes | `enable_*_plugin` |
| Show song title | `mainwin_set_info_text` / playlist info | filled by Input via `set_info` |

The UI almost never calls `OutputPlugin` or `InputPlugin` function pointers
directly; it goes through the glue files. That keeps window code free of
`dlopen` details.

---

## 5. Example flows (start here when tracing code)

### 5.1 User presses Play

```mermaid
sequenceDiagram
    participant U as User
    participant PB as Play PButton
    participant MW as mainwin_play_pushed
    participant PL as playlist_play
    participant IN as input_play
    participant IP as Input plugin
    participant OP as Output plugin

    U->>PB: click
    PB->>MW: callback
    MW->>PL: playlist_play()
    PL->>PL: stop previous / pick filename
    PL->>IN: input_play(filename)
    IN->>IP: is_our_file? play_file
    Note over IP: starts decode thread
    IP->>OP: open_audio / write_audio loop
    PL->>IP: input_set_eq(...)
```

Same entry points are used by:

- playlist window transport buttons
- double-click in the playlist list
- control socket `CMD_PLAY`
- some General plugins via `xmms_remote_play()`

### 5.2 User drags the volume slider

```mermaid
sequenceDiagram
    participant U as User
    participant HS as mainwin_volume HSlider
    participant MW as mainwin_adjust_volume_*
    participant IN as input_set_volume
    participant IP as Input plugin
    participant OP as Output plugin
    participant EQ as equalizerwin sliders

    U->>HS: motion
    HS->>MW: motion callback
    MW->>MW: map slider pos → L/R with balance
    MW->>IN: input_set_volume(l, r)
    alt input implements volume
        IN->>IP: get/set_volume
    else default
        IN->>OP: output_set_volume → plugin
    end
    MW->>EQ: mirror volume slider UI
```

Balance works the same way: UI math in `mainwin_volume.c`, device control via
`input_set_volume`.

### 5.3 User moves an EQ slider

```mermaid
sequenceDiagram
    participant U as User
    participant ES as eq_slider
    participant EQ as equalizerwin_set_band / set_preamp
    participant CFG as cfg.equalizer_*
    participant IN as input_set_eq
    participant IP as InputPlugin.set_eq

    U->>ES: drag band / preamp
    ES->>EQ: equalizerwin_set_band() / set_preamp()
    EQ->>CFG: write clamped, snapped value
    EQ->>IN: input_set_eq(on, preamp, bands)
    IN->>IP: set_eq if non-NULL
```

Important for newcomers: **EQ is not an Effect plugin.** It is a main-window
feature that asks the *current input* to filter, if it can. See
[processing-pipeline.md §6](processing-pipeline.md#6-equalizer-placement).

### 5.4 Preferences: select output / toggle plugins

The preferences window is the main **plugin management UI**:

- lists come from `get_input_list()`, `get_output_list()`, etc.
- the five plugin pages (input and output share the Audio I/O tab) use one
  page core in `prefplugin.c` (list and dropdown containers), driven by the
  adapters in `prefplugin_adapters.c`
- enabling effects/vis/general calls `enable_*_plugin`
- choosing output calls `set_current_output_plugin` and updates
  `cfg.outputplugin`
- About/Configure buttons call `*_about` / `*_configure`, which invoke the
  plugin’s own GTK dialogs
- the Options, Fonts, and Title pages live in `prefs_options.c`

`prefswin.c` builds the window and applies the changes.

No audio flows through prefswin; it only mutates selection state and `cfg`.

---

## 6. The idle loop: UI as a live dashboard

Playback does not “push” GTK redraws from the decoder thread for most chrome.
Instead, **`g_timeout_add(10, idle_func, NULL)`** runs about every 10 ms on
the main thread and:

1. If playing → `vis_playback_start()`, read `input_get_time()`
2. On EOF (`time == -1`) → `playlist_eof_reached()` (next/repeat/stop)
3. On output failure (`time == -2`) → error UI + stop
4. Otherwise update time displays, seekbar, playlist time
5. **`input_update_vis(time)`** → drain vis queue → built-in + Vis plugins
6. **`check_ctrlsocket()`** → apply remote commands queued by the control-socket reader thread
7. Trigger skinned redraws as needed

```mermaid
flowchart TD
    T["GLib timeout ~10ms"] --> I[idle_func]
    I --> P{playing?}
    P -->|no| C["check_ctrlsocket / light UI"]
    P -->|yes| G[input_get_time]
    G --> Eof{time?}
    Eof -->|EOF -1| N[playlist_eof_reached]
    Eof -->|error -2| X["output_failed + stop"]
    Eof -->|ms position| U[update time widgets]
    U --> V[input_update_vis]
    V --> R["vis plugins + skin analyzer/scope"]
    I --> C
    C --> D[draw dirty widgets]
```

This is why UI code must be careful with locks: `idle_func` is the heartbeat
that couples **playlist advancement**, **visualization**, and **IPC** to the
GTK thread.

---

## 7. Remote control and “headless” UI actions

External programs do not scrape the GTK widgets. They speak a small binary
protocol to a **Unix domain control socket** (not D-Bus).

```mermaid
flowchart LR
    subgraph Clients["Clients"]
        CLI[wmxmms / scripts / other clients]
        LIB["libxmms xmms_remote_*"]
        GEN[General plugins]
        VISP[Vis plugins optional]
    end

    subgraph Process["xmms process"]
        RTH[ctrlsocket reader thread<br/>accept + read commands]
        SOCK[check_ctrlsocket in idle_func<br/>apply on GTK thread]
        API["Same core APIs as UI<br/>playlist_play, input_*, cfg, show/hide"]
        CHROME[Window show/hide / toggle bits]
    end

    CLI --> LIB --> RTH
    GEN --> RTH
    VISP --> RTH
    RTH --> SOCK
    SOCK --> API
    SOCK --> CHROME
```

| Mechanism | Role |
| --- | --- |
| `setup_ctrlsocket` | Opens the Unix socket and starts the reader thread |
| Reader thread (`ctrlsocket_func`) | Accepts clients and queues parsed commands |
| `check_ctrlsocket` (from `idle_func`) | Applies queued commands on the GTK/main thread |
| `libxmms/xmmsctrl*.c` | Client API used by tools and plugins; framing lives in `libxmms/ctrlproto.c` |
| `CMD_*` enum in `libxmms/ctrlproto.h` | Play, playlist edit, volume, EQ, window toggles, quit, … |

Design consequence: **anything a remote command can do, the UI can do through
the same core functions** (and vice versa for most transport ops). When
adding a feature, prefer a core API + thin UI and socket call sites over
duplicating logic in the window code.

General and Vis plugins receive `xmms_session` at load time so they can call
back into this socket without linking the whole player.

---

## 8. Where state lives

```mermaid
flowchart TB
    subgraph Durable["Persisted"]
        CF["~/.xmms/config  ←→  Config cfg"]
        SKDIR["~/.xmms/Skins / system skins"]
        PLFILE[playlist files user saves]
    end

    subgraph Runtime["In-memory runtime"]
        PLIST[playlist GList + position + queue]
        CURIP[current InputPlugin]
        CUROP[current OutputPlugin]
        ENFX[enabled effect/vis/general lists]
        VISQ[vis_list PCM queue]
        WSTATE[window widgets + widget lists]
    end

    CF --> WSTATE
    CF --> CUROP
    CF --> ENFX
    SKDIR --> WSTATE
    PLFILE --> PLIST
    PLIST --> CURIP
    CURIP --> VISQ
```

| State | Owner | UI interaction |
| --- | --- | --- |
| `Config cfg` | defined in `main.c`, loaded/saved by `mainwin_config.c` | Almost every toggle writes a field |
| Playlist entries | `playlist.c` (locked) | Playlist window + main transport |
| Current plugins | `*_data` structs in glue files | Prefs + play-time selection |
| Skin | `skin.c` global | Skin browser / reload; all draws read it |
| Vis queue | `input.c` | Written by input thread; read by `idle_func` |

---

## 9. Suggested reading order for newcomers

### Boot sequence (where `main()` wires things)

A simplified startup order when reading `main.c`:

1. Read **`~/.xmms/config`** into `Config cfg`
2. **`setup_ctrlsocket()`** — Unix socket + reader thread
3. **`init_plugins()`** — `dlopen` inputs/outputs/effects/vis/general
4. Create skinned windows (main / playlist / equalizer) and prefs/skin dialogs
5. **`g_timeout_add(10, idle_func, …)`** — UI heartbeat
6. **`g_main_loop_run()`** — event loop

### Reading order from the UI outward

1. **`xmms/main.h`** — `Config` and the main window API surface  
2. **`mainwin_play_pushed` in `mainwin_controls.c` / `idle_func` in `mainwin_idle.c`** — transport + heartbeat
3. **`playlist_play` in `playlist.c`** — how UI play becomes a filename  
4. **`input_play` in `input.c`** — bridge into plugins  
5. **`widget.h` + one control (`pbutton.c`)** — how skinned hit-testing works  
6. **`prefswin.c` + `prefplugin.c` (preferences)** — how users enable pipeline pieces  
7. **`controlsocket.c` command switch** — parallel non-GUI entry points  
8. Then [processing-pipeline.md](processing-pipeline.md) for PCM detail  

### File ↔ concern cheat sheet

| Want to change… | Start in |
| --- | --- |
| Play/pause/stop buttons | `mainwin_controls.c` callbacks → `playlist.c` / `input.c` |
| Title scroll / time display | `mainwin_view.c` + `textbox.c` + `idle_func` in `mainwin_idle.c` |
| Playlist look & selection | `playlistwin.c`, `playlist_list.c` |
| Playlist data structure | `playlist.c` |
| EQ sliders | `equalizer_window.c`, `eq_slider.c` |
| Skin loading | `skin.c`, `skinwin.c` |
| Preferences / plugin enable | `prefswin.c`, `prefplugin*.c` |
| Built-in analyzer/scope | `vis.c`, `svis.c`, `visualization.c` |
| Window snapping | `dock.c` |
| Remote control socket API | `controlsocket.c`, `controlsocket_actions.c`, `libxmms/xmmsctrl*.c`, `libxmms/ctrlproto.c` |
| Actual audio decode/output | `Input/*`, `Output/*` (not UI files) |

---

## 10. Design takeaways

1. **UI is skinned chrome + callbacks**, not the media engine.  
2. **Playlist + input glue** are the real “controller”; windows are views.  
3. **`idle_func` is mandatory reading** — it ties time, EOF, vis, and IPC to GTK.  
4. **Remote control reuses core APIs**, so behavior stays consistent without a
   second implementation.  
5. **Plugins extend behavior and dialogs**, but the classic three windows stay
   in the core binary.  
6. **Config is a big global struct** — simple, historical, and referenced from
   almost every UI module; expect `cfg.` reads in draw and click paths.

---

## Related reading

- [Processing pipeline](processing-pipeline.md) — what happens after Play  
- [Plugin system](plugin-system.md) — how prefs-enabled modules get loaded  
- [External control](external-control.md) — libxmms, wmxmms, General plugins  
- [Playlist and streaming](playlist-and-streaming.md) — get-info thread and HTTP inputs  
- [Skins](skins.md) — BMP/layout requirements for skinned chrome  
- [User manual](../manual.md) — end-user description of the same windows  
