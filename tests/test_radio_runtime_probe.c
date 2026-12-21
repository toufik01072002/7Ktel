#include "7ktel/radio_runtime_probe.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>

int main(void)
{
    struct ktel_radio_runtime_probe result;

    assert(ktel_radio_runtime_probe_at(
        "/__7ktel_nonexistent_runtime_root__", &result) == 0);
    assert(result.binder_nodes == 0);
    assert(result.modem_ipc_nodes == 0);
    assert(ktel_radio_runtime_probe_at("relative", &result) == -EINVAL);
    assert(ktel_radio_runtime_probe_at("/", NULL) == -EINVAL);
    puts("radio runtime probe tests: ok");
    return 0;
}
