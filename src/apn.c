#include "7ktel/apn.h"

#include <errno.h>
#include <string.h>

static int terminated(const char *value, size_t capacity)
{
    return value && memchr(value, '\0', capacity) != NULL;
}

static int printable(const char *value, size_t capacity, int allow_empty)
{
    size_t i;
    if (!terminated(value, capacity))
        return 0;
    if (!allow_empty && value[0] == '\0')
        return 0;
    for (i = 0; value[i]; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (c < 0x20u || c > 0x7eu)
            return 0;
    }
    return 1;
}

static int valid_name(const char *value)
{
    size_t i;
    if (!printable(value, KTEL_APN_NAME_MAX + 1u, 0))
        return 0;
    for (i = 0; value[i]; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == ' ' || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}

static int valid_apn(const char *value)
{
    size_t i;
    int label_length = 0;
    if (!terminated(value, KTEL_APN_VALUE_MAX + 1u) || value[0] == '\0')
        return 0;
    for (i = 0; value[i]; ++i) {
        unsigned char c = (unsigned char)value[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-') {
            if (c == '-' && label_length == 0)
                return 0;
            if (++label_length > 63u)
                return 0;
        } else if (c == '.') {
            if (label_length == 0 || value[i - 1u] == '-')
                return 0;
            label_length = 0;
        } else {
            return 0;
        }
    }
    return label_length != 0 && value[strlen(value) - 1u] != '-';
}

int ktel_apn_profile_validate(const struct ktel_apn_profile *profile)
{
    if (!profile)
        return -EINVAL;
    if (!valid_name(profile->name) || !valid_apn(profile->apn))
        return -EINVAL;
    if (profile->auth < KTEL_APN_AUTH_NONE ||
        profile->auth > KTEL_APN_AUTH_PAP_CHAP)
        return -EINVAL;
    if (!printable(profile->username, sizeof(profile->username), 1) ||
        !printable(profile->password, sizeof(profile->password), 1))
        return -EINVAL;
    if (profile->auth == KTEL_APN_AUTH_NONE &&
        (profile->username[0] != '\0' || profile->password[0] != '\0'))
        return -EINVAL;
    return 0;
}

const char *ktel_apn_auth_name(enum ktel_apn_auth auth)
{
    switch (auth) {
    case KTEL_APN_AUTH_NONE: return "none";
    case KTEL_APN_AUTH_PAP: return "pap";
    case KTEL_APN_AUTH_CHAP: return "chap";
    case KTEL_APN_AUTH_PAP_CHAP: return "pap-chap";
    default: return "invalid";
    }
}

void ktel_apn_profile_clear_secrets(struct ktel_apn_profile *profile)
{
    volatile unsigned char *p;
    size_t i;
    if (!profile)
        return;
    p = (volatile unsigned char *)profile->username;
    for (i = 0; i < sizeof(profile->username); ++i)
        p[i] = 0;
    p = (volatile unsigned char *)profile->password;
    for (i = 0; i < sizeof(profile->password); ++i)
        p[i] = 0;
}
