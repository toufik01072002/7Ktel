#!/bin/sh
set -eu
bin="${1:-./build/7ktel}"
"$bin" version | grep -q '^7Ktel '
"$bin" status > /tmp/7ktel-smoke.out
grep -q 'read-only modem inventory' /tmp/7ktel-smoke.out
grep -q 'no modem node opened' /tmp/7ktel-smoke.out || grep -q 'no modem node opened' /tmp/7ktel-smoke.out || grep -q 'no modem node opened' /tmp/7ktel-smoke.out
if "$bin" invalid >/dev/null 2>&1; then
  echo "unexpected success for invalid command" >&2
  exit 1
fi
rm -f /tmp/7ktel-smoke.out
echo "7Ktel smoke tests: PASS"
