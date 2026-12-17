#ifndef SEVENKTEL_APN_STORE_H
#define SEVENKTEL_APN_STORE_H
#include "7ktel/apn.h"
/* Store one profile under an existing private directory (mode 0700). */
int ktel_apn_store_save(const char *path, const struct ktel_apn_profile *profile);
int ktel_apn_store_load(const char *path, struct ktel_apn_profile *profile);
int ktel_apn_store_remove(const char *path);
#endif
