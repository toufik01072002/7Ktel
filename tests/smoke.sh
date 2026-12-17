#!/bin/sh
set -eu
bin="${1:-./build/7ktel}"
"$bin" version | grep -q '^7Ktel 0.4.0$'
"$bin" status > /tmp/7ktel-smoke.out
grep -q 'read-only modem inventory' /tmp/7ktel-smoke.out
grep -q 'Safety: no modem node opened' /tmp/7ktel-smoke.out
if "$bin" ownership > /tmp/7ktel-ownership.out; then
  echo "ownership unexpectedly SAFE without validated modem nodes" >&2
  exit 1
fi
grep -q 'read-only RIL ownership audit' /tmp/7ktel-ownership.out
grep -q 'IPC device-node metadata (lstat only)' /tmp/7ktel-ownership.out
grep -q 'Safety: modem nodes were not opened' /tmp/7ktel-ownership.out
grep -q '^VERDICT: BLOCKEDif "$bin" invalid >/dev/null 2>&1; then
  echo "unexpected success for invalid command" >&2
  exit 1
fi
rm -f /tmp/7ktel-smoke.out /tmp/7ktel-ownership.out
echo "7Ktel smoke tests: PASS"
 /tmp/7ktel-ownership.out
if "$bin" invalid >/dev/null 2>&1; then
  echo "unexpected success for invalid command" >&2
  exit 1
fi
rm -f /tmp/7ktel-smoke.out /tmp/7ktel-ownership.out
echo "7Ktel smoke tests: PASS"
