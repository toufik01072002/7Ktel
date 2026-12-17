#!/bin/sh
set -eu
SCRIPT=${1:-tools/7ktel-ril-vendor-abi-audit.sh}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
root="$tmp/vendor"
mkdir -p "$root/proprietary/vendor/bin/hw" "$root/proprietary/vendor/lib" "$root/proprietary/vendor/lib64" "$tmp/bin"
for f in bin/hw/rild lib/libsec-ril.so lib64/libsec-ril.so lib/libvndsecril-client.so lib64/libvndsecril-client.so; do
    mkdir -p "$root/proprietary/vendor/$(dirname "$f")"
    : > "$root/proprietary/vendor/$f"
done
cat > "$tmp/bin/fake-readelf" <<'FAKE'
#!/bin/sh
case "$1" in
-h)
    case "$2" in
        */lib64/*) printf '  Class: ELF64\n  Machine: AArch64\n' ;;
        *) printf '  Class: ELF32\n  Machine: ARM\n' ;;
    esac
    ;;
-d)
    printf ' 0x00000001 (NEEDED) Shared library: [libc.so]\n'
    ;;
*) exit 2 ;;
esac
FAKE
chmod +x "$tmp/bin/fake-readelf"
out=$(READELF="$tmp/bin/fake-readelf" sh "$SCRIPT" "$root")
printf '%s\n' "$out" | grep -F 'path=lib/libsec-ril.so class=ELF32 machine=ARM abi=arm32' >/dev/null
printf '%s\n' "$out" | grep -F 'path=lib64/libsec-ril.so class=ELF64 machine=AArch64 abi=arm64' >/dev/null
printf '%s\n' "$out" | grep -F 'soname=libc.so' >/dev/null
printf '%s\n' "$out" | grep -F 'SUMMARY inspected=5 failed=0' >/dev/null
printf '%s\n' "$out" | grep -F 'SAFETY read-only; vendor ELF files were not executed or copied' >/dev/null
rm "$root/proprietary/vendor/lib64/libsec-ril.so"
if READELF="$tmp/bin/fake-readelf" sh "$SCRIPT" "$root" >"$tmp/missing.out"; then
    echo 'expected missing-file audit to fail' >&2
    exit 1
fi
grep -F 'MISSING lib64/libsec-ril.so' "$tmp/missing.out" >/dev/null
printf '%s\n' 'RIL vendor ABI audit tests: PASS'
