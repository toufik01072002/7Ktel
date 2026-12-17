#include "7ktel/apn.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    struct ktel_apn_profile p = {
        .name = "Operator profile",
        .apn = "internet.example",
        .auth = KTEL_APN_AUTH_PAP,
        .username = "subscriber",
        .password = "private-value"
    };

    assert(ktel_apn_profile_validate(&p) == 0);
    assert(strcmp(ktel_apn_auth_name(p.auth), "pap") == 0);

    strcpy(p.apn, "bad..apn");
    assert(ktel_apn_profile_validate(&p) == -EINVAL);
    strcpy(p.apn, "internet.example");

    p.auth = KTEL_APN_AUTH_NONE;
    assert(ktel_apn_profile_validate(&p) == -EINVAL);
    p.username[0] = '\0';
    p.password[0] = '\0';
    assert(ktel_apn_profile_validate(&p) == 0);

    strcpy(p.name, "bad\nname");
    assert(ktel_apn_profile_validate(&p) == -EINVAL);

    strcpy(p.name, "Operator profile");
    strcpy(p.username, "subscriber");
    strcpy(p.password, "private-value");
    ktel_apn_profile_clear_secrets(&p);
    assert(p.username[0] == '\0');
    assert(p.password[0] == '\0');
    assert(ktel_apn_profile_validate(&p) == 0);

    puts("APN profile tests: OK");
    return 0;
}
