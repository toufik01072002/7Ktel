#include "7ktel/radio_runtime_probe.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static int is_character_device(const char *root, const char *relative)
{
    char path[512];
    struct stat st;
    size_t length;

    if (root == NULL || relative == NULL)
        return 0;
    length = strlen(root);
    if (length == 0 || length + strlen(relative) + 2 > sizeof(path))
        return 0;
    if (snprintf(path, sizeof(path), "%s%s%s", root,
                 root[length - 1] == '/' ? "" : "/", relative) < 0)
        return 0;
    if (lstat(path, &st) != 0)
        return 0;
    return S_ISCHR(st.st_mode);
}

int ktel_radio_runtime_probe_at(
    const char *root, struct ktel_radio_runtime_probe *result)
{
    static const char *const binder_nodes[] = {
        "dev/binder", "dev/hwbinder", "dev/vndbinder"
    };
    static const char *const ipc_nodes[] = {
        "dev/umts_ipc0", "dev/umts_ipc1"
    };
    unsigned int i;

    if (root == NULL || result == NULL || root[0] != '/')
        return -EINVAL;

    result->binder_nodes = 0;
    result->modem_ipc_nodes = 0;
    for (i = 0; i < sizeof(binder_nodes) / sizeof(binder_nodes[0]); ++i)
        result->binder_nodes +=
            (unsigned int)is_character_device(root, binder_nodes[i]);
    for (i = 0; i < sizeof(ipc_nodes) / sizeof(ipc_nodes[0]); ++i)
        result->modem_ipc_nodes +=
            (unsigned int)is_character_device(root, ipc_nodes[i]);
    return 0;
}
