# 7Ktel validation plan

## Phase 0 — repository and design

- Keep the repository independent from the kernel and the previous telephony prototype.
- Document module boundaries, protected Alpine areas and test criteria.
- Review all reused source for license, provenance and device-specific assumptions.

## Phase 1 — read-only target inventory

On the actual SM-A205W running the target Alpine root filesystem:

- Record kernel release, architecture and relevant driver configuration.
- Enumerate /dev/umts*, /sys/class/misc and related sysfs device links.
- Record permissions, major/minor numbers and owning drivers.
- Inspect kernel logs for modem-driver initialization and errors.
- Identify the transport and protocol from source and runtime evidence.

Do not send modem commands or change network/audio state during this phase. Redact SIM and subscriber identifiers from collected logs.

## Phase 2 — protocol backend

- Implement framing and parsing only after protocol evidence is available.
- Add fixtures for valid, malformed, truncated and out-of-order messages.
- Test transaction matching, timeout, cancellation and reconnect behavior.
- Keep all hardware tests opt-in.

## Phase 3 — SIM and registration

- Validate SIM presence and readiness.
- Validate PIN/PUK state reporting without logging credentials.
- Validate operator and registration events.
- Distinguish unsupported commands from transport failures and modem rejections.

## Phase 4 — SMS and USSD

- Test GSM 03.38 default and extension alphabets.
- Test UCS2/UTF-16BE conversion and UTF-8 boundaries.
- Test concatenated messages and multipart reassembly.
- Validate PDU length, SMSC handling and malformed input.
- Test USSD only when the modem protocol confirms support.

## Phase 5 — voice and audio

- Validate call control state transitions and unsolicited events.
- Confirm modem acceptance before reporting dial/answer/hang-up success.
- Verify the actual PCM endpoints and routing.
- Prove bidirectional audio with controlled test calls.
- Verify exact mixer restoration and preservation of existing audio services.

## Phase 6 — packet data

- Identify the actual modem data interface and address configuration mechanism.
- Test session activation/deactivation without changing global DNS or default routes.
- Verify cleanup after timeout, disconnect and daemon restart.
- Test optional routing integration only after explicit approval.

## Phase 7 — packaging and lifecycle

- Build against Alpine Linux 3.24.4 aarch64.
- Install only 7Ktel-owned files.
- Test OpenRC start, stop, restart and failure handling.
- Confirm uninstall leaves unrelated Alpine configuration untouched.

## Reporting

Every test report must state device, kernel, Alpine version, test command, expected result, observed result and whether it was a simulation or real hardware test. A CI build must never be presented as proof of hardware functionality.
