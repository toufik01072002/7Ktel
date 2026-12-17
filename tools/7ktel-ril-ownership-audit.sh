#!/bin/sh
# Read-only audit of processes holding the Samsung RIL IPC endpoints.
# This script never opens, reads from, or writes to modem device nodes.
set -eu

PROC_ROOT=${PROC_ROOT:-/proc}
DEV_ROOT=${DEV_ROOT:-/dev}
found=0

for node in umts_ipc0 umts_ipc1; do
    device="$DEV_ROOT/$node"
    if [ -e "$device" ]; then
        printf 'DEVICE %s present\n' "$device"
    else
        printf 'DEVICE %s missing\n' "$device"
    fi

    for proc in "$PROC_ROOT"/[0-9]*; do
        [ -d "$proc/fd" ] || continue
        pid=${proc##*/}
        comm=unknown
        [ ! -r "$proc/comm" ] || IFS= read -r comm < "$proc/comm" || :
        for fd in "$proc"/fd/*; do
            [ -L "$fd" ] || continue
            target=$(readlink "$fd" 2>/dev/null) || continue
            if [ "$target" = "$device" ]; then
                exe=unknown
                exe=$(readlink "$proc/exe" 2>/dev/null || printf 'unknown')
                printf 'OWNER node=%s pid=%s comm=%s exe=%s fd=%s\n' "$node" "$pid" "$comm" "$exe" "${fd##*/}"
                found=1
            fi
        done
    done
done

if [ "$found" -eq 0 ]; then
    printf 'OWNERS none\n'
fi
printf 'MODE read-only; modem endpoints were not opened\n'
exit 0
