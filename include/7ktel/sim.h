#ifndef SEVENKTEL_SIM_H
#define SEVENKTEL_SIM_H
#include <stdint.h>
#define KTEL_SIM_ICCID_MAX 20u
#define KTEL_SIM_IMSI_MAX 15u
enum ktel_sim_status { KTEL_SIM_UNKNOWN=0, KTEL_SIM_ABSENT, KTEL_SIM_NOT_READY, KTEL_SIM_PIN_REQUIRED, KTEL_SIM_PUK_REQUIRED, KTEL_SIM_READY, KTEL_SIM_ERROR, KTEL_SIM_STATUS_COUNT };
enum ktel_sim_authentication { KTEL_SIM_AUTH_UNKNOWN=0, KTEL_SIM_AUTH_NOT_AUTHENTICATED, KTEL_SIM_AUTH_AUTHENTICATED, KTEL_SIM_AUTH_REJECTED, KTEL_SIM_AUTH_COUNT };
struct ktel_event_bus;
struct ktel_sim_state { enum ktel_sim_status status; uint64_t sequence; };
struct ktel_sim_identity { char iccid[KTEL_SIM_ICCID_MAX+1u]; char imsi[KTEL_SIM_IMSI_MAX+1u]; enum ktel_sim_authentication authentication; uint64_t sequence; };
void ktel_sim_state_init(struct ktel_sim_state *state);
int ktel_sim_state_set(struct ktel_sim_state *state, enum ktel_sim_status status);
int ktel_sim_state_set_evented(struct ktel_sim_state *state, enum ktel_sim_status status, struct ktel_event_bus *events);
const char *ktel_sim_status_name(enum ktel_sim_status status);
void ktel_sim_identity_init(struct ktel_sim_identity *identity);
void ktel_sim_identity_clear(struct ktel_sim_identity *identity);
int ktel_sim_identity_clear_evented(struct ktel_sim_identity *identity, struct ktel_event_bus *events);
int ktel_sim_identity_set_iccid(struct ktel_sim_identity *identity, const char *iccid);
int ktel_sim_identity_set_iccid_evented(struct ktel_sim_identity *identity, const char *iccid, struct ktel_event_bus *events);
int ktel_sim_identity_set_imsi(struct ktel_sim_identity *identity, const char *imsi);
int ktel_sim_identity_set_imsi_evented(struct ktel_sim_identity *identity, const char *imsi, struct ktel_event_bus *events);
int ktel_sim_identity_set_authentication(struct ktel_sim_identity *identity, enum ktel_sim_authentication authentication);
int ktel_sim_identity_set_authentication_evented(struct ktel_sim_identity *identity, enum ktel_sim_authentication authentication, struct ktel_event_bus *events);
int ktel_sim_identity_has_iccid(const struct ktel_sim_identity *identity);
int ktel_sim_identity_has_imsi(const struct ktel_sim_identity *identity);
const char *ktel_sim_authentication_name(enum ktel_sim_authentication authentication);
#endif
