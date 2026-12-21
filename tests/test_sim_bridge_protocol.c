#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "7ktel/sim_bridge_protocol.h"

static void expect(const char *frame, enum ktel_sim_status expected)
{
    enum ktel_sim_status actual = KTEL_SIM_UNKNOWN;
    assert(ktel_sim_bridge_parse(frame, strlen(frame), &actual) == 0);
    assert(actual == expected);
}

static void reject(const char *frame)
{
    enum ktel_sim_status actual = KTEL_SIM_READY;
    assert(ktel_sim_bridge_parse(frame, strlen(frame), &actual) != 0);
    assert(actual == KTEL_SIM_READY);
}

int main(void)
{
    enum ktel_sim_status status = KTEL_SIM_UNKNOWN;

    expect("7KTEL-SIM/1 absent\n", KTEL_SIM_ABSENT);
    expect("7KTEL-SIM/1 not_ready\n", KTEL_SIM_NOT_READY);
    expect("7KTEL-SIM/1 pin_required\n", KTEL_SIM_PIN_REQUIRED);
    expect("7KTEL-SIM/1 puk_required\n", KTEL_SIM_PUK_REQUIRED);
    expect("7KTEL-SIM/1 ready\n", KTEL_SIM_READY);
    expect("7KTEL-SIM/1 error\n", KTEL_SIM_ERROR);

    reject("");
    reject("7KTEL-SIM/1 unknown\n");
    reject("7ktel-sim/1 ready\n");
    reject("7KTEL-SIM/1 ready");
    reject("7KTEL-SIM/1 ready\n\n");
    reject("7KTEL-SIM/1 ready extra\n");
    assert(ktel_sim_bridge_parse(NULL, 0, &status) != 0);
    assert(ktel_sim_bridge_parse("7KTEL-SIM/1 ready\n", 18, NULL) != 0);

    puts("SIM bridge protocol tests: PASS");
    return 0;
}
