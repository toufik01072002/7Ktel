#!/bin/sh
# Read-only ELF ABI/dependency audit for an extracted SM-A205W vendor tree.
# Never executes or copies vendor binaries.
set -eu

ROOT=${1:-}
READELF=${READELF:-readelf}
if [ -z "$ROOT" ] || [ ! -d "$ROOT" ]; then
    echo "usage: $0 EXTRACTED_VENDOR_ROOT" >&2
    exit 2
fi
if ! command -v "$READELF" >/dev/null 2>&1; then
    echo "ERROR: readelf not found (set READELF=/path/to/readelf)" >&2
    exit 2
fi

base="$ROOT/proprietary/vendor"
files="
bin/hw/rild
lib/libsec-ril.so
lib64/libsec-ril.so
lib/libvndsecril-client.so
lib64/libvndsecril-client.so
"
count=0
failed=0

for rel in $files; do
    path="$base/$rel"
    if [ ! -f "$path" ]; then
        printf 'MISSING %s\n' "$rel"
        failed=1
        continue
    fi

    header=$("$READELF" -h "$path" 2>/dev/null) || {
        printf 'INVALID_ELF %s\n' "$rel"
        failed=1
        continue
    }
    class=$(printf '%s\n' "$header" | sed -n 's/^[[:space:]]*Class:[[:space:]]*//p' | head -n 1)
    machine=$(printf '%s\n' "$header" | sed -n 's/^[[:space:]]*Machine:[[:space:]]*//p' | head -n 1)
    if [ -z "$class" ] || [ -z "$machine" ]; then
        printf 'UNKNOWN_ABI %s\n' "$rel"
        failed=1
        continue
    fi

    case "$class:$machine" in
        ELF32:*ARM*) abi=arm32 ;;
        ELF64:*AArch64*) abi=arm64 ;;
        *) abi=other ;;
    esac
    printf 'ELF path=%s class=%s machine=%s abi=%s\n' "$rel" "$class" "$machine" "$abi"

    dynamic=$("$READELF" -d "$path" 2>/dev/null) || {
        printf 'DYNAMIC_INFO_UNAVAILABLE %s\n' "$rel"
        failed=1
        continue
    }
    sonames=$(printf '%s\n' "$dynamic" |
        sed -n 's/.*Shared library: \[//p' |
        sed 's/\].*//')
    if [ -n "$sonames" ]; then
        printf '%s\n' "$sonames" | while IFS= read -r soname; do
            [ -n "$soname" ] || continue
            printf 'NEEDED path=%s soname=%s\n' "$rel" "$soname"
        done
    fi
    count=$((count + 1))
done

printf 'SUMMARY inspected=%s failed=%s\n' "$count" "$failed"
printf 'SAFETY read-only; vendor ELF files were not executed or copied\n'
[ "$failed" -eq 0 ]
