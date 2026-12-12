# Output/core owns the pipeline

`Output/core` is the shared playback pipeline for the built-in output plugins.
Before this decision it owned the ring, timing and prebuffer state, but only
half the work: ALSA ran its own pthread with a copy of the loop, and Disk
Writer kept private effect, conversion and written-byte code. The two adapters
were not using the same contract, and the core's `process`/`play`/ring-span
operations described adapter policy rather than a device.

We moved the loop and the effect stage into the core. `OutputCoreOps` is now
device-only: `write_chunk`, `device_buffer_used`, `wait_writable`, `reopen`,
`after_drain`, `pause_begin`, `unpause`, `flush_begin` and `close_device`. The
core owns the ring positions, prebuffer, pause and flush state machines,
written/output accounting and the worker thread. `write_chunk(ctx, buf, len)`
returns the bytes the device accepted; the core advances the read index and
adds to `output_bytes`, so adapters no longer touch ring spans or counters.
Zero or a negative return means the device took nothing: the core clears
`going`, so a failed write stops the pipeline instead of retrying forever.
The adapter owns the device write and any device-side lock.

The effect and convert stage moved producer-side behind
`OutputCoreEffectOps`: `get_format` and `process`. The adapter implements them
on top of the xmms effect API, so `Output/core` no longer includes `plugin.h`
and `OutputCoreFormat` carries only an adapter-private `platform_tag`, rate,
channels, bytes per second, sample kind and endianness. The core compares the
format returned by `get_format` with the current effect format; on a change it
calls the device `reopen` before `process`, and a failed reopen stops the core
instead of writing mismatched samples. Tests inject a no-op effect adapter.

`output_core_pump_once()` is the single step shared by the worker loop and
unit tests. In order it clears prebuffer, applies a pending pause or unpause,
applies a pending flush, writes one chunk when the ring is ready and the device
accepts `wait_writable`, then refreshes the device-buffer estimate. The loop
sleeps only when a step made no progress, so tests can drive the same code
without a thread.

## Contracts

- `output_core_start()` returns success. For non-realtime adapters it starts
  the worker thread; realtime adapters write inline and never get a thread.
  Tests pass `start_thread = FALSE` and call `output_core_pump_once()`.
- `output_core_stop()` clears `going`, joins the worker, then calls
  `close_device`. It does not play the ring out.
- Sinks that must not lose buffered data call `output_core_drain()` before
  stop. It returns `TRUE` when the ring empties and `FALSE` when a failed
  write leaves audio undrained; Disk Writer drains so the final chunks reach
  the file and warns when the drain fails.
- A deferred `output_core_flush()` waits for the worker to apply it. Applying
  a flush drops the device buffer and resets the ring; it does not play the
  old audio out. Non-deferred flush applies immediately.

## Considered options

- **Keep a loop in each adapter** — rejected. ALSA and Disk Writer would keep
  drifting, and the core would remain a library of counters rather than a
  playback module.
- **Keep the effect stage consumer-side** — rejected. It forces the effect
  plugin, conversion buffers and device lock into the worker, and it keeps the
  `process`/`write` split that let adapters re-implement the same choreography.
- **Make the core include `plugin.h` and call the effect plugin directly** —
  rejected. The core would depend on the plugin ABI and could no longer be
  unit tested without the xmms executable. The injected ops keep the seam.
- **Lock the whole ring** — rejected as unnecessary. The existing
  single-producer/single-consumer index scheme stays; adapters serialise the
  device with their own lock.

## Consequences

- ALSA no longer has a loop, `alsa_do_write`, `output_core_ring_span`, or a
  poll-state helper. Its worker calls are serialised by one device mutex; the
  producer-side effect stage may reopen the device under that mutex.
- Disk Writer uses the shared ring, worker, written/output time and conversion
  helper. It converts to the WAV target format through `output_core_convert`
  and drains before finalising the header.
- The ring indices remain plain integers read by the worker and written by
  the producer. `Output/core` does not add a ring lock; the invariant is one
  producer and one consumer, as before.
