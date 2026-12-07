#define SK_SCOPE_IPC_IMPLEMENTATION
#include "sk_scope_ipc.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32

int main(void) {
    printf("sk_scope_ipc fork test skipped on Windows\n");
    return 0;
}

#else

#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    const char *shm_name = "sk-scope-ipc-fork-test";
    if (scope_ipc_init(128, 48000) != 0) return 1;
    if (scope_ipc_start(shm_name, SKRED_SCOPE_ALL_CHANNELS, 0.5) != 0) return 1;
    if (scope_ipc_track_metadata_set(2, "lead", -1.5f) != 0) return 1;

    SK_SCOPE_BUS_TYPE *bus = scope_ipc_begin_block(64);
    if (!bus) return 1;
    for (int i = 0; i < 64; i++) {
        for (int ch = 0; ch < bus->channels; ch++) {
            bus->frames[i * bus->channels + ch] = (float)(i * 10 + ch) * 0.001f;
        }
    }
    scope_ipc_publish(bus->frames, 64);
    scope_ipc_publish_event("FORK_PING");

    pid_t pid = fork();
    if (pid < 0) return 1;
    if (pid == 0) {
        skred_scope_reader_t r;
        if (scope_ipc_reader_open(&r, shm_name) != 0) _exit(2);
        if (strcmp(r.header->track_name[2], "lead") != 0) _exit(3);

        float out[64 * SKRED_SCOPE_CHANNELS];
        uint64_t ff = 0;
        if (scope_ipc_reader_latest(&r, out, 64, &ff) != 64) _exit(4);
        if (fabsf(out[63 * SKRED_SCOPE_CHANNELS + 3] - 0.633f) > 1e-5f) _exit(5);

        uint64_t seq = 0;
        skred_scope_event_t ev[4];
        if (scope_ipc_reader_latest_events(&r, &seq, ev, 4) != 1) _exit(6);
        if (strcmp(ev[0].text, "FORK_PING") != 0) _exit(7);

        scope_ipc_reader_close(&r);
        _exit(0);
    }

    int status = 0;
    if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "FAIL: child exited with status %d\n", WEXITSTATUS(status));
        scope_ipc_stop();
        scope_ipc_uninit();
        return 1;
    }

    scope_ipc_stop();
    scope_ipc_uninit();
    printf("PASS sk_scope_ipc fork: cross-process shm + metadata + events verified\n");
    return 0;
}

#endif
