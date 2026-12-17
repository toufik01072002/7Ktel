# SM-A205W vendor RIL ELF ABI audit

## Purpose

`tools/7ktel-ril-vendor-abi-audit.sh` inspects an already-extracted
`AndroidBlobs/vendor_samsung_a20` tree using `readelf`. It reports ELF
class, machine architecture and each dynamic `DT_NEEDED` dependency for:

- `proprietary/vendor/bin/hw/rild`
- 32-bit and 64-bit `libsec-ril.so`
- 32-bit and 64-bit `libvndsecril-client.so`

## Usage

Pass the root directory containing the repository's `proprietary/` folder:

```sh
sh tools/7ktel-ril-vendor-abi-audit.sh /path/to/vendor_samsung_a20
```

If readelf is not on PATH, set `READELF=/absolute/path/to/readelf`.

## Interpretation

The tool reports observed ELF metadata; it does not assume that a 32-bit
library can be loaded by a 64-bit process, or that Android's Bionic-linked
libraries can run on Alpine/musl. `DT_NEEDED` is only the direct dependency
list, not a complete runtime-compatibility proof. Android properties,
linker namespaces, SELinux policy, vendor services and kernel interfaces
remain outside this static audit.

The inspected vendor branch is Android 9-era A205W firmware. Results must
not be treated as proof of compatibility with the currently installed
Android 11 firmware.

## Safety

The script only asks readelf to inspect files. It never executes, dlopens,
copies, patches or installs vendor binaries and never accesses modem devices.
Its test uses empty fixture files and a controlled fake readelf executable;
no proprietary blob is needed in CI.
