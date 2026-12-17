#ifndef SEVENKTEL_DATA_BACKEND_H
#define SEVENKTEL_DATA_BACKEND_H

#include <stdbool.h>

/*
 * The backend is deliberately unavailable until a verified PDP protocol and
 * exclusive modem ownership handover have been established.
 * Implementations must return 0 only after modem-confirmed completion.
 */
int ktel_data_backend_available(void);
int ktel_data_backend_set_enabled(bool enabled);
int ktel_data_backend_get_enabled(bool *enabled);

#endif
