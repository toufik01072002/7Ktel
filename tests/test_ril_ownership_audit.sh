#!/bin/sh
set -eu
SCRIPT="${1:-tools/7ktel-ril-ownership-audit.sh}"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/proc/101/fd" "$tmp/proc/202/fd" "$tmp/dev"
: > "$tmp/dev/umts_ipc0"
: > "$tmp/dev/umts_ipc1"
printf 'rild\n' > "$tmp/proc/101/comm"
printf '7ktel-modemd\n' > "$tmp/proc/202/comm"
ln -s "$tmp/dev/umts_ipc0" "$tmp/proc/101/fd/7"
ln -s "$tmp/dev/umts_ipc1" "$tmp/proc/202/fd/9"
out=$(PROC_ROOT="$tmp/proc" DEV_ROOT="$tmp/dev" sh "$SCRIPT")
printf '%s\n' "$out" | grep -F 'OWNER node=umts_ipc0 pid=101 comm=rild' >/dev/null
printf '%s\n' "$out" | grep -F 'OWNER node=umts_ipc1 pid=202 comm=7ktel-modemd' >/dev/null
printf '%s\n' "$out" | grep -F 'MODE read-only; modem endpoints were not opened' >/dev/null
printf '%s\n' 'RIL ownership audit tests: PASS'
