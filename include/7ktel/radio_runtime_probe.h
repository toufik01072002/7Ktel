#ifndef KTEL_RADIO_RUNTIME_PROBE_H
#define KTEL_RADIO_RUNTIME_PROBE_H

struct ktel_radio_runtime_probe {
    unsigned int binder_nodes;
    unsigned int modem_ipc_nodes;
};

/*
 * Read-only prerequisite inventory. Uses lstat only: it never opens, reads,
 * writes, or issues ioctls to Binder or Samsung modem device nodes.
 * Counts only character devices; node presence is not proof of a working
 * Android runtime or permission to access the modem.
 */
int ktel_radio_runtime_probe_at(
    const char *root, struct ktel_radio_runtime_probe *result);

#endif
