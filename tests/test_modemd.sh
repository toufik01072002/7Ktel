#!/bin/sh
set -eu
BIN="$1"
"$BIN" --check
"$BIN" --version | grep -q '^7ktel-modemd 0.1.0$'
TMP="${TMPDIR:-/tmp}/7ktel-modemd-test-$$.sock"
LOG="${TMPDIR:-/tmp}/7ktel-modemd-test-$$.log"
"$BIN" --serve --socket "$TMP" > /dev/null 2>"$LOG" &
PID=$!
cleanup() {
  kill "$PID" 2>/dev/null || true
  wait "$PID" 2>/dev/null || true
  rm -f "$TMP" "$LOG"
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
s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
s.connect(sys.argv[1])
s.sendall(b"status\n")
data = s.recv(1024).decode()
assert '"service":"7ktel-modemd"' in data, data
assert '"mode":"simulation"' in data, data
assert '"hardware_access":false' in data, data
s.close()
s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
s.connect(sys.argv[1])
s.sendall(b"enable-modem\n")
data = s.recv(1024).decode()
assert '"error":"unsupported_request"' in data, data
assert '"hardware_access":false' in data, data
s.close()
PY
[ "$(stat -c '%a' "$TMP")" = 660 ]
echo "7ktel-modemd tests: PASS"
