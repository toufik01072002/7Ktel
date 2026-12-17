# Receive session

The session coordinates a caller-owned link lifecycle manager and SIPC5
receive pipeline. It is a userspace boundary only.

## Ownership and lifecycle

- The caller creates and destroys the link, router, SIPC5 receiver, and session.
- The session borrows the link and receiver. Destroying it does not stop the
  link or destroy either dependency.
- Starting from DOWN resets the SIPC5 decoder before requesting link startup,
  preventing a partial frame from an earlier session being joined to a new
  receive stream.
- Starting from any other state delegates to the link manager, which rejects
  invalid transitions.
- Stopping delegates to the link manager.
- Receive buffers are accepted only while the link is UP. Other states return
  -ENETDOWN.

## Receive contract

ktel_session_feed accepts bytes supplied by a future transport adapter.
Accepted bytes are passed to ktel_sipc5_rx_feed, which decodes and routes
complete SIPC5 messages. The session does not access device nodes, files,
sockets, shared memory, or kernel interfaces.

The session and dependencies are synchronous and not thread-safe. The caller
must serialize lifecycle and feed operations and ensure no feed is in progress
while stopping or destroying dependencies.

## Statistics

Session counters report accepted feed calls, accepted bytes, and feeds rejected
because the link was not UP. Decoder and routing counters remain available from
the SIPC5 receiver.

This module does not implement a concrete transport adapter and does not claim
that a modem is online or operational.
