#!/bin/sh
set -eu
BIN="$1"
"$BIN" --check
"$BIN" --version | grep -q '^7ktel-modemd 0.2.0 (API v1)$'
TMP="${TMPDIR:-/tmp}/7ktel-modemd-test-$$.sock"
LOG="${TMPDIR:-/tmp}/7ktel-modemd-test-$.log"
APNDIR="${TMPDIR:-/tmp}/7ktel-apn-test-$"
APNFILE="$APNDIR/profile"
mkdir -m 700 "$APNDIR"
"$BIN" --serve --socket "$TMP" --apn-profile "$APNFILE" > /dev/null 2>"$LOG" &
PID=$!
cleanup() {
  kill "$PID" 2>/dev/null || true
  wait "$PID" 2>/dev/null || true
  rm -f "$TMP" "$LOG" "$APNFILE"
  rmdir "$APNDIR" 2>/dev/null || true
}
trap cleanup EXIT INT TERM
i=0
while [ ! -S "$TMP" ]; do
  i=$((i + 1))
  [ "$i" -lt 50 ] || { cat "$LOG"; exit 1; }
  sleep 0.1
done
python3 - "$TMP" <<'PY'
import socket, sys
path = sys.argv[1]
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
data = request(b"x" * 129 + b"\n")
assert '"error":"request_too_large"' in data, data
PY
[ "$(stat -c '%a' "$TMP")" = 660 ]
echo "7ktel-modemd API v1 tests: PASS"
