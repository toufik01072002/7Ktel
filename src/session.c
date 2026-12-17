#include "7ktel/session.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
struct ktel_session {
    struct ktel_link *link;
    struct ktel_sipc5_rx *rx;
    struct ktel_session_stats stats;
};
struct ktel_session *ktel_session_create(struct ktel_link *link, struct ktel_sipc5_rx *rx)
{
    struct ktel_session *session;
    if (!link || !rx) return NULL;
    session = calloc(1, sizeof(*session));
    if (!session) return NULL;
    session->link = link;
    session->rx = rx;
    return session;
}
void ktel_session_destroy(struct ktel_session *session) { free(session); }
int ktel_session_start(struct ktel_session *session)
{
    if (!session) return -EINVAL;
    if (ktel_link_get_state(session->link) != KTEL_LINK_DOWN)
        return ktel_link_start(session->link);
    ktel_sipc5_rx_reset(session->rx);
    return ktel_link_start(session->link);
}
int ktel_session_stop(struct ktel_session *session)
{
    if (!session) return -EINVAL;
    return ktel_link_stop(session->link);
}
int ktel_session_feed(struct ktel_session *session, const uint8_t *data, size_t len)
{
    if (!session || (!data && len)) return -EINVAL;
    if (ktel_link_get_state(session->link) != KTEL_LINK_UP) {
        session->stats.rejected_feeds++;
        return -ENETDOWN;
    }
    if (len > UINT64_MAX - session->stats.feed_bytes) return -EOVERFLOW;
    session->stats.feed_calls++;
    session->stats.feed_bytes += len;
    return ktel_sipc5_rx_feed(session->rx, data, len);
}
int ktel_session_send(struct ktel_session *session, struct ktel_tx_pump *tx,
                      const uint8_t *frame, size_t len)
{
    int rc;
    if (!session || !tx || !frame || len == 0) return -EINVAL;
    if (ktel_link_get_state(session->link) != KTEL_LINK_UP) {
        session->stats.rejected_sends++;
        return -ENETDOWN;
    }
    if (len > UINT64_MAX - session->stats.send_bytes) return -EOVERFLOW;
    session->stats.send_calls++;
    rc = ktel_tx_pump_send(tx, frame, len);
    if (rc > 0) session->stats.send_bytes += (uint64_t)rc;
    return rc;
}

int ktel_session_send_message(struct ktel_session *session,
                              struct ktel_tx_pump *tx, uint8_t channel,
                              uint8_t multi_id, const uint8_t *payload,
                              size_t payload_len, unsigned int options)
{
    uint8_t *wire;
    size_t capacity;
    size_t wire_len = 0;
    size_t fragments;
    int rc;

    if (!session || !tx || (!payload && payload_len))
        return -EINVAL;
    if (payload_len > KT_SIPC5_MAX_MESSAGE)
        return -EMSGSIZE;
    if (ktel_link_get_state(session->link) != KTEL_LINK_UP) {
        session->stats.rejected_sends++;
        return -ENETDOWN;
    }

    if (payload_len <= (((options & KTEL_SIPC5_ENCODE_EXTENDED) != 0) ?
                        KT_SIPC5_MAX_FRAME - 6u : UINT16_MAX - 4u)) {
        if (payload_len > SIZE_MAX - 14u)
            return -EOVERFLOW;
        capacity = payload_len + 14u;
    } else {
        fragments = payload_len ?
            (payload_len + (UINT16_MAX - 5u) - 1u) / (UINT16_MAX - 5u) : 1u;
        if (fragments > (SIZE_MAX - payload_len) / 12u)
            return -EOVERFLOW;
        capacity = payload_len + fragments * 12u;
    }
    wire = malloc(capacity ? capacity : 1u);
    if (!wire)
        return -ENOMEM;

    if (payload_len <= (((options & KTEL_SIPC5_ENCODE_EXTENDED) != 0) ?
                        KT_SIPC5_MAX_FRAME - 6u : UINT16_MAX - 4u))
        rc = ktel_sipc5_encode_frame(channel, payload, payload_len, options,
                                     wire, capacity, &wire_len);
    else
        rc = ktel_sipc5_encode_multi_message(channel, multi_id, payload,
                                             payload_len, options & KTEL_SIPC5_ENCODE_PADDING,
                                             wire, capacity, &wire_len);
    if (rc == 0) {
        if (wire_len > UINT64_MAX - session->stats.send_bytes)
            rc = -EOVERFLOW;
        else {
            session->stats.send_calls++;
            rc = ktel_tx_pump_send_stream(tx, wire, wire_len);
            if (rc > 0)
                session->stats.send_bytes += (uint64_t)rc;
        }
    }
    free(wire);
    return rc;
}

int ktel_session_get_stats(const struct ktel_session *session, struct ktel_session_stats *out)
{
    if (!session || !out) return -EINVAL;
    *out = session->stats;
    return 0;
}
