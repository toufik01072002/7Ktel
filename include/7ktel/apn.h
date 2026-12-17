#ifndef SEVENKTEL_APN_H
#define SEVENKTEL_APN_H

#include <stddef.h>

#define KTEL_APN_NAME_MAX 32u
#define KTEL_APN_VALUE_MAX 100u
#define KTEL_APN_USER_MAX 64u
#define KTEL_APN_PASSWORD_MAX 128u

enum ktel_apn_auth {
    KTEL_APN_AUTH_NONE = 0,
    KTEL_APN_AUTH_PAP,
    KTEL_APN_AUTH_CHAP,
    KTEL_APN_AUTH_PAP_CHAP
};

/* In-memory profile only. Do not serialize credentials into source control. */
struct ktel_apn_profile {
    char name[KTEL_APN_NAME_MAX + 1u];
    char apn[KTEL_APN_VALUE_MAX + 1u];
    enum ktel_apn_auth auth;
    char username[KTEL_APN_USER_MAX + 1u];
    char password[KTEL_APN_PASSWORD_MAX + 1u];
};

int ktel_apn_profile_validate(const struct ktel_apn_profile *profile);
const char *ktel_apn_auth_name(enum ktel_apn_auth auth);
void ktel_apn_profile_clear_secrets(struct ktel_apn_profile *profile);

#endif
