#!/bin/sh
set -eu
BIN="$1"
"$BIN" --check
"$BIN" --version | grep -q '^7ktel-modemd 0.2.0 (API v1)$'
TMP="${TMPDIR:-/tmp}/7ktel-modemd-test-$.sock"
SECOND="${TMPDIR:-/tmp}/7ktel-modemd-second-$.sock"
LOCK="${TMPDIR:-/tmp}/7ktel-modemd-test-$.lock"
LOG="${TMPDIR:-/tmp}/7ktel-modemd-test-$.log"
APNDIR="${TMPDIR:-/tmp}/7ktel-apn-test-$"
APNFILE="$APNDIR/profile"
mkdir -m 700 "$APNDIR"

# Instance-lock input validation: every unsafe lock must fail before socket creation.
BADSOCK="${TMPDIR:-/tmp}/7ktel-modemd-badlock-$.sock"
BADLOCK="${TMPDIR:-/tmp}/7ktel-modemd-badlock-$.lock"
TARGETLOCK="${TMPDIR:-/tmp}/7ktel-modemd-target-$.lock"
BADDIR="${TMPDIR:-/tmp}/7ktel-modemd-lockdir-$"
expect_lock_rejection() {
  lock_path="$1"
  socket_path="$2"
  if "$BIN" --serve --socket "$socket_path" --lock "$lock_path" \
      --apn-profile "$APNFILE" --client-gid "$(id -g)" >/dev/null 2>&1; then
    echo "unsafe instance lock unexpectedly accepted: $lock_path" >&2
    exit 1
  fi
  [ ! -S "$socket_path" ]
}
expect_lock_rejection "relative-7ktel.lock" "$BADSOCK"
: > "$TARGETLOCK"
ln -s "$TARGETLOCK" "$BADLOCK"
expect_lock_rejection "$BADLOCK" "$BADSOCK"
rm -f "$BADLOCK" "$TARGETLOCK"
: > "$BADLOCK"
chmod 0666 "$BADLOCK"
expect_lock_rejection "$BADLOCK" "$BADSOCK"
rm -f "$BADLOCK"
mkdir "$BADDIR"
expect_lock_rejection "$BADDIR" "$BADSOCK"
rmdir "$BADDIR"
rm -f "$BADSOCK" "$BADLOCK" "$TARGETLOCK"
CLIENT_GID="$(id -g)"
"$BIN" --serve --socket "$TMP" --lock "$LOCK" --apn-profile "$APNFILE" --client-gid "$CLIENT_GID" > /dev/null 2>"$LOG" &
PID=$!
cleanup() {
  kill "$PID" 2>/dev/null || true
  wait "$PID" 2>/dev/null || true
  rm -f "$TMP" "$SECOND" "$LOCK" "$LOG" "$APNFILE"
  rmdir "$APNDIR" 2>/dev/null || true
}
trap cleanup EXIT INT TERM
i=0
while [ ! -S "$TMP" ]; do
  i=$((i + 1))
  [ "$i" -lt 50 ] || { cat "$LOG"; exit 1; }
  sleep 0.1
done
if "$BIN" --serve --socket "$SECOND" --lock "$LOCK" --apn-profile "$APNFILE" --client-gid "$CLIENT_GID" > /dev/null 2>&1; then
  echo "second daemon unexpectedly acquired the instance lock" >&2
  exit 1
fi
[ ! -S "$SECOND" ]
python3 - "$TMP" "$APNFILE" <<'PY'
import os, socket, sys
path, apnfile = sys.argv[1:3]
def request(payload):
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.settimeout(2)
    s.connect(path)
    s.sendall(payload)
    data = s.recv(1024).decode()
    s.close()
    return data
# A silent client must not hold the single-threaded daemon indefinitely.
idle = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
idle.settimeout(4)
idle.connect(path)
timeout_data = idle.recv(1024).decode()
idle.close()
assert '"error":"request_timeout"' in timeout_data, timeout_data
data = request(b"7KTEL/1 apn-status\n")
assert '"profile_state":"absent"' in data, data
assert '"configured":false' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 data-preflight\n")
assert '"preflight":"blocked"' in data, data
assert '"apn_configured":false' in data, data
assert '"backend_available":false' in data, data
assert '"activation_performed":false' in data, data
assert '"address_configured":' in data, data
assert '"ipv4_configured":' in data, data
assert '"ipv6_configured":' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 data-control-status\n")
assert '"state":"unavailable"' in data, data
assert '"backend_available":false' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 data-enable\n")
assert '"error":"data_backend_unavailable"' in data, data
data = request(b"7KTEL/1 data-disable\n")
assert '"error":"data_backend_unavailable"' in data, data
secret = b"test-only-password"
payload = (b"7KTEL/1 apn-save\n"
           b"Test operator\n"
           b"internet.example\n"
           b"pap\n"
           b"test-user\n" + secret + b"\n.\n")
data = request(payload)
assert '"saved":true' in data, data
assert secret.decode() not in data, data
assert os.stat(apnfile).st_mode & 0o777 == 0o600
data = request(b"7KTEL/1 apn-status\n")
assert '"profile_state":"ready"' in data, data
assert '"apn":"internet.example"' in data, data
assert '"auth":"pap"' in data, data
assert "test-user" not in data and secret.decode() not in data, data
data = request(b"7KTEL/1 data-preflight\n")
assert '"preflight":"blocked"' in data, data
assert '"apn_configured":true' in data, data
assert '"apn_profile_state":"ready"' in data, data
assert '"backend_available":false' in data, data
assert '"activation_performed":false' in data, data
assert '"address_configured":' in data, data
assert '"ipv4_configured":' in data, data
assert '"ipv6_configured":' in data, data
assert secret.decode() not in data and "test-user" not in data, data
data = request(b"7KTEL/1 data-status\n")
assert '"registration":"unknown"' in data, data
assert '"technology":"unknown"' in data, data
assert '"session":"unknown"' in data, data
assert '"interface_state":"unknown"' in data, data
assert '"radio_source":"offline"' in data, data
assert '"interface_source":"unavailable"' in data or '"interface_source":"sysfs"' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 status\n")
assert '"api_version":"1"' in data, data
assert '"service":"7ktel-modemd"' in data, data
assert '"mode":"simulation"' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 route-stats\n")
assert '"router":"ready"' in data, data
assert '"fmt":{"messages":0,"bytes":0}' in data, data
assert '"data":{"messages":0,"bytes":0}' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 sim-status\n")
assert '"sim":"unknown"' in data, data
assert '"source":"offline"' in data, data
assert '"sequence":0' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 sim-identity\n")
assert '"iccid_available":false' in data, data
assert '"imsi_available":false' in data, data
assert '"authentication":"unknown"' in data, data
assert '"source":"offline"' in data, data
assert '"identifiers_exposed":false' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 sim-set-ready\n")
assert '"updated":true' in data, data
assert '"sim":"ready"' in data, data
assert '"source":"local_control"' in data, data
data = request(b"7KTEL/1 sim-status\n")
assert '"sim":"ready"' in data, data
assert '"source":"local_control"' in data, data
assert '"sequence":1' in data, data
data = request(b"7KTEL/1 events-next\n")
assert '"event":"sim_status"' in data, data
data = request(b"7KTEL/1 sim-set-absent\n")
assert '"sim":"absent"' in data, data
data = request(b"7KTEL/1 sim-set-invalid\n")
assert '"error":"invalid_sim_status"' in data, data
data = request(b"7KTEL/1 sim-status\n")
assert '"sim":"absent"' in data, data
data = request(b"7KTEL/1 events-next\n")
assert '"event":"sim_status"' in data, data
assert '"sim_status":"absent"' in data, data
data = request(b"7KTEL/1 event-stats\n")
assert '"queued":0' in data, data
assert '"dropped":0' in data, data
assert '"capacity":32' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 events-next\n")
assert '"empty":true' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 dispatch-stats\n")
assert '"dispatcher":"ready"' in data, data
assert '"fmt":{"registered":false,"delivered":0}' in data, data
assert '"data":{"registered":false,"delivered":0}' in data, data
assert '"hardware_access":false' in data, data
data = request(b"7KTEL/1 enable-modem\n")
assert '"error":"unsupported_request"' in data, data
data = request(b"7KTEL/2 status\n")
assert '"error":"unsupported_request"' in data, data
data = request(b"x" * 513 + b"\n")
assert '"error":"request_too_large"' in data, data
PY
[ "$(stat -c '%a' "$TMP")" = 660 ]
[ "$(stat -c %g "$TMP")" = "$CLIENT_GID" ]
echo "7ktel-modemd API v1 tests: PASS"
