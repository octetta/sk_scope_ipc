#define SK_SCOPE_IPC_IMPLEMENTATION
#include "sk_scope_ipc.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
  assert(strcmp(SK_SCOPE_IPC_VERSION, "0.1.0") == 0);
  assert(sizeof(skred_scope_header_t) == 280);

  assert(scope_ipc_init(256, 48000) == 0);
  assert(scope_ipc_start("sk-scope-ipc-test", SKRED_SCOPE_ALL_CHANNELS, 0.5) == 0);
  assert(scope_ipc_active() == 1);
  assert(scope_ipc_track_metadata_set(1, "bass", -3.5f) == 0);

  SK_SCOPE_BUS_TYPE *bus = scope_ipc_begin_block(64);
  assert(bus != NULL);
  assert(bus->channels == SKRED_SCOPE_CHANNELS);
  for (int i = 0; i < 64; i++) {
    for (int ch = 0; ch < bus->channels; ch++) {
      bus->frames[i * bus->channels + ch] = (float)(i + ch * 100);
    }
  }
  scope_ipc_publish(bus->frames, 64);
  scope_ipc_publish_event("ping");

  skred_scope_reader_t reader;
  assert(scope_ipc_reader_open(&reader, "sk-scope-ipc-test") == 0);
  assert(reader.header->track_count == SKRED_SCOPE_TRACK_COUNT);
  assert(strcmp(reader.header->track_name[1], "bass") == 0);
  assert(fabsf(reader.header->track_volume_db[1] - (-3.5f)) < 1e-5f);

  float out[64 * SKRED_SCOPE_CHANNELS];
  uint64_t first_frame = 0;
  int got = scope_ipc_reader_latest(&reader, out, 64, &first_frame);
  assert(got == 64);
  assert(first_frame == 0);
  assert(fabsf(out[0] - 0.0f) < 1e-6f);
  assert(fabsf(out[63 * SKRED_SCOPE_CHANNELS + 1] - 163.0f) < 1e-6f);

  uint64_t last_seq = 0;
  skred_scope_event_t ev[4];
  int ev_got = scope_ipc_reader_latest_events(&reader, &last_seq, ev, 4);
  assert(ev_got == 1);
  assert(last_seq == 1);
  assert(strcmp(ev[0].text, "ping") == 0);

  scope_ipc_reader_close(&reader);
  scope_ipc_stop();
  scope_ipc_uninit();

  printf("PASS sk_scope_ipc v%s: shm ring + seqlock + events verified\n",
         SK_SCOPE_IPC_VERSION);
  return 0;
}
