#ifndef SEVENKTEL_SESSION_H
#define SEVENKTEL_SESSION_H
#include <stddef.h>
#include <stdint.h>
#include "7ktel/link.h"
#include "7ktel/sipc5_rx.h"
#include "7ktel/tx_pump.h"
#include "7ktel/sipc5.h"
struct ktel_session;
/* Borrows the link and receiver; performs no device I/O. */
struct ktel_session_stats {
    uint64_t feed_calls;
    uint64_t feed_bytes;
    uint64_t rejected_feeds;
    uint64_t send_calls;
    uint64_t send_bytes;
    uint64_t rejected_sends;
};
struct ktel_session *ktel_session_create(struct ktel_link *link, struct ktel_sipc5_rx *rx);
void ktel_session_destroy(struct ktel_session *session);
int ktel_session_start(struct ktel_session *session);
int ktel_session_stop(struct ktel_session *session);
int ktel_session_feed(struct ktel_session *session, const uint8_t *data, size_t len);
/* Sends an already-encoded frame only while the link is UP. */
int ktel_session_send(struct ktel_session *session, struct ktel_tx_pump *tx,
                      const uint8_t *frame, size_t len);
/* Encodes and sends one logical SIPC5 message while the link is UP. */
int ktel_session_send_message(struct ktel_session *session,
                              struct ktel_tx_pump *tx, uint8_t channel,
                              uint8_t multi_id, const uint8_t *payload,
                              size_t payload_len, unsigned int options);
int ktel_session_get_stats(const struct ktel_session *session, struct ktel_session_stats *out);
#endif
