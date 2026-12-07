# sk_scope_ipc

Single-header C11 lock-free shared-memory audio + event ring IPC (`v0.1.0`).

## What This Is

`sk_scope_ipc` is a zero-dependency single-header C11 library (`sk_scope_ipc.h`) implementing a single-producer, multi-consumer shared-memory ring buffer for real-time multichannel audio frames plus an accompanying event-marker ring buffer.

- **Lock-free seqlock audio reader** (`sequence` odd/even fencing) over POSIX `shm_open`/`mmap` or Win32 `CreateFileMappingA`/`MapViewOfFile`
- **Multi-track layout** (default: 5 stereo tracks = 10 interleaved `float` channels, 280-byte binary-compatible v3 header)
- **Event marker ring** (`1024` timestamped 64-byte text events attached after the audio ring)
- **Per-track metadata** (name and gain in dB stored directly in the shared header)

## Why I'd Use It

- **Stream audio out of a real-time DSP thread** into a separate GUI/oscilloscope/analyzer process without sockets, pipes, or audio-thread blocking.
- **Torn-read protection** via seqlock retry loop on the reader side (`scope_ipc_reader_latest`).
- **Drop-in single header**: define `SK_SCOPE_IPC_IMPLEMENTATION` in one `.c` file; no external dependencies.

## Where octetta Uses It

- **sk3** (`src/scope-ipc.h` / `src/scope-ipc.c`): publishes live 10-channel DSP blocks and musical events (`NOTE`, `SEQ`, etc.) from the audio callback.
- **skope2** (`src/skope.c`): attaches as a read-only client to render real-time multichannel oscilloscopes, meters, and event overlays.

## Quick Example

Producer:

```c
#define SK_SCOPE_IPC_IMPLEMENTATION
#include "sk_scope_ipc.h"

int main(void) {
  scope_ipc_init(256, 48000);
  scope_ipc_start("my-scope", SKRED_SCOPE_ALL_CHANNELS, 1.0);
  scope_ipc_track_metadata_set(0, "master", 0.0f);

  sk_scope_bus_t *bus = scope_ipc_begin_block(128);
  if (bus) {
    /* fill bus->frames (128 * bus->channels floats) */
    scope_ipc_publish(bus->frames, 128);
  }
  scope_ipc_publish_event("beat 1");

  scope_ipc_stop();
  scope_ipc_uninit();
  return 0;
}
```

Consumer:

```c
#include "sk_scope_ipc.h"

void poll_scope(void) {
  skred_scope_reader_t reader;
  if (scope_ipc_reader_open(&reader, "my-scope") == 0) {
    float frames[256 * SKRED_SCOPE_CHANNELS];
    uint64_t first_frame = 0;
    int got = scope_ipc_reader_latest(&reader, frames, 256, &first_frame);
    (void)got;
    scope_ipc_reader_close(&reader);
  }
}
```

## Build & Test

```sh
make test
```

## License

MIT — see [LICENSE](LICENSE).
