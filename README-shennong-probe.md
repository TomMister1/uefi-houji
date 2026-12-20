# Shennong read-only diagnostic probe adaptation (unbuilt)

This branch is derived from Kizashi3/uefi-houji `2f660c54`. It is a
source-only experiment for accepting the shennong read-only diagnostic payload
built from `TomMister1/UniXNU-shennong-ios27` branch
`probe/shennong-readonly` at `b85fd4c`.

## Changes

- `Platforms/Xiaomi/houjiPkg/Drivers/HoujiInitrdDxe/PayloadIdentity.h`
  now pins `HOUJI_PAYLOAD_BYTES=0x07000000` (117,440,512 bytes) and
  `HOUJI_PAYLOAD_CRC32=0x879cc6ca`.
- `LooksLikePayloadFAT` in `HoujiInitrdDxe.c` now accepts only the exact
  `HOUJIPAY   ` FAT label instead of `HOUJIXNU   `.

The pinned identity matches the local probe artifact with SHA-256
`e44e0b65144bfc453f589c0e225f4de52414762776921e005412d3226adb6d00`.
No payload code or write windows are changed by this UEFI branch.

## Limits

This has not been built or booted. The source is still based on Xiaomi 14
(houji) UEFI board support: framebuffer size, memory-map constants, touch,
power, and other board assumptions are not validated for shennong. It must
not be run on the phone as-is or described as a shennong UEFI port.

Next gates:

1. Build this fork with the public Kizashi3 build pipeline in a disposable
   runner and confirm the output digest and boot-image packaging.
2. Audit shennong-specific memory-map, framebuffer and power paths before any
   temporary boot.
3. Keep the probe payload's four write switches at zero and use only a
   temporary `fastboot boot`, after user confirmation and with a physical
   reboot recovery plan.
