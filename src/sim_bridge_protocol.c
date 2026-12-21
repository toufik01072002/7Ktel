#include <string.h>
#include "7ktel/sim_bridge_protocol.h"

struct sim_frame {
    const char *text;
    enum ktel_sim_status status;
};

int ktel_sim_bridge_parse(const char *frame, size_t length,
                          enum ktel_sim_status *status)
{
    static const struct sim_frame frames[] = {
        { "7KTEL-SIM/1 absent\n", KTEL_SIM_ABSENT },
        { "7KTEL-SIM/1 not_ready\n", KTEL_SIM_NOT_READY },
        { "7KTEL-SIM/1 pin_required\n", KTEL_SIM_PIN_REQUIRED },
        { "7KTEL-SIM/1 puk_required\n", KTEL_SIM_PUK_REQUIRED },
        { "7KTEL-SIM/1 ready\n", KTEL_SIM_READY },
        { "7KTEL-SIM/1 error\n", KTEL_SIM_ERROR }
    };
    size_t i;

    if (!frame || !status)
        return -1;
    for (i = 0; i < sizeof(frames) / sizeof(frames[0]); ++i) {
        size_t expected = strlen(frames[i].text);
        if (length == expected && memcmp(frame, frames[i].text, expected) == 0) {
            *status = frames[i].status;
            return 0;
        }
    }
    return -1;
}
