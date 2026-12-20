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

Private macOS run 50559493489 built this branch successfully with the public
Kizashi3 device build scripts, stock `uefi.img` (SHA-256 `944e260e...8611`),
and the shennong-signed Adreno ZAP blob whose audited ELF headers and loadable
segment match the build script. Output hashes from that run:

- `SILICIUM_UEFI.fd`: 3,145,728 bytes, SHA-256
  `9e41e11fc46a3103119b83e753f37f0d638c88f33f447132273ec64ee3398a89`.
- `BootShim.bin`: 352 bytes, SHA-256
  `140fdb818a92377dbe13b05ed4ba2809332a43b44e75035cd9030f14c964608a`.

This has **not been booted**. The source is still based on Xiaomi 14 (houji)
UEFI board support: framebuffer size, memory-map constants, touch, power and
other board assumptions are not validated for shennong. It must not be run on
the phone as-is or described as a shennong UEFI port.

## Timeout-wait diagnostic branch

Branch `port/shennong-probe-wait` repeats the same payload identity except
`HOUJI_PAYLOAD_CRC32=0xc3fc7988`. That CRC corresponds to a payload copy whose
`EFI/UniXNU/unixnu.toml` changes only
`timeout = 3` -> `timeout=-1 ` (same byte length, TOML still valid). The menu
should wait for input instead of auto-booting the default entry after 3 s,
allowing a controlled observation of the XNU selection. Payload SHA-256 is
`e6d53a10b38883d60e0313cafd8fce93ec1662df60439b9797ad2656367a7484`.
This variant has not yet been compiled or booted.

## Shennong display geometry branch

Branch `port/shennong-probe-display` starts from the timeout-wait identity
binding and changes the inherited houji display assumptions to the resolution
reported by the attached shennong Android system (1440x3200):

- SimpleFb PCD `PcdFrameBufferWidth/Height`: 1440/3200.
- `PaintDxe` and `PaintDxe2` full-screen fill bounds: 1440x3200.
- PEI execution-marker rectangle moved to the corresponding lower-right
  position; framebuffer index uses row stride 1440.
- `HoujiInitrdDxe` framebuffer pixel-count constant (currently unused) updated.
- SMBIOS model strings changed to Xiaomi 14 Pro / 23116PN5BC / shennong.

This is an evidence-based first display adaptation, not a complete shennong
board port. The framebuffer base address and allocation size, panel/DSI
programming, button/input mapping, memory map, PMIC/GPU power and XNU handoff
remain inherited from houji and require verification.

The branch compiled on the private macOS runner as run 50561696654. Its
`SILICIUM_UEFI.fd` is 3,145,728 bytes with SHA-256
`7de196856cc1359a85650c2a679cdf6a113d48a563a4e9d2dbad1ceaa7114504`.
The corresponding timeout-wait probe boot image was assembled as run
50562101460, 119,476,224 bytes, SHA-256
`c4cdee9f5fc8f686c0452a54f27d7cd7a8d544620ab30a9c24b35e997c28e8d1`.
It has not yet been booted.

## Error-hold diagnostic branch

Branch `port/shennong-probe-hold` starts from the display branch and changes
only the post-failure diagnostic path in `UniXNULib/Main.c`: when a boot entry
returns/fails, the existing failure-text hold is extended from 6 seconds to
120 seconds, and the fallback countdown is disabled so the menu does not
automatically retry. The successful-boot path and DarwinBoot are unchanged.
The idea is to give the user time to read/photograph the English UEFI error
that appeared instead of menu entries. If the failure is a reset/panic that
never returns to this code path, the longer hold will not capture it.
This branch has not yet been built or booted.

## Add stock GlinkDxe diagnostic

Branch `port/shennong-probe-glink` keeps the ULogDxe exclusion and adds the
stock OS4.0.2.0 `GlinkDxe` module (`7942A7EB-B7D5-4E2E-B908-831E4DE55B58`) to
`DXE.inc`. The previous crash was narrowed to Smp2pDxe: its
`gBS->LocateProtocol` for GUID `52858ad7-8b16-4137-9c64-dfe04d942e80` failed,
leaving the cached protocol pointer NULL; the next indirect access
`ldr x9,[x9,#0x18]` at RVA 0x3BDC raised a synchronous data abort at FAR
0x18 (ESR 0x96000006). The GUID is present in stock IPCCDxe, Smp2pDxe and
GlinkDxe but GlinkDxe was omitted from the previous import. This branch
imports GlinkDxe as the missing provider. Build input remains the official
shennong OS4.0.2.0 UEFI; payload and its zero write switches are unchanged.

## Restore ULogDxe with DAL dependency

The protocol probe showed SMEM protocol `f4e5c7d0…` present, while both DAL
protocol `ae37b942…` and SMP2P protocol `52858ad7…` were absent at the
Smp2pDxe fault. Stock ULogDxe and NpaDxe have DEPEX `TRUE` even though their
code calls LocateProtocol for DAL; the known houji fix is to add the DAL
dependency to their DEPEX. This branch restores ULogDxe in DXE.inc (after
HALIOMMU) and patches the importer to make ULogDxe and NpaDxe's DXE_DEPEX
`PUSH ae37b942-457f-4c91-a196-d9669fd347a3 END`. This lets them wait for
DALSys, then IPCCDxe and GlinkDxe can publish the SMP2P protocol before
Smp2pDxe runs. Awaiting build and device verification.

## Add SMP2P DEPEX to Smp2pDxe

After the DAL dependency change, the exception protocol probe still showed
SMEM protocol present, DAL absent, SMP2P absent, and the same Smp2pDxe data
abort at `ldr x9,[x9,#0x18]`. The dispatcher reaches the unconditionally
scheduled Smp2pDxe in its first pass before late-bound DALSys can run.
The build now also rewrites Smp2pDxe's `TRUE` DEPEX to
`PUSH 52858ad7-8b16-4137-9c64-dfe04d942e80 END`, the SMP2P protocol it
locates. This should let the first pass complete and allow DALSys ->
ULogDxe -> IPCCDxe -> GlinkDxe (and Smp2pDxe) to run on later dispatcher
passes. The UEFI source branch and payload are unchanged by this depex-only
change. Awaiting build and device verification.

## Avoid mismatched Qcom DDRInfo protocol in SMBIOS

After the DEPEX changes, Smp2pDxe no longer runs first and execution reaches
SmbiosTableDxe. Its Qcom SmBiosTableLib `GetDdrDetails` path dereferenced
`mDdrInfoProtocol+8` as GetDDRDetails, but the value was not a function
pointer, causing a PC alignment fault to an unallocated address. The public
QcomPkg protocol header predates the shennong OS4.0.2.0 stock DDRInfoDxe
interface layout. Since DDR/clock SMBIOS enrichment is optional for bring-up,
houji.dsc now binds `SmBiosTableLib` to the existing
`SiliciumNullPkg/Library/SmBiosTableLibNull`, so basic SMBIOS generation can
continue without calling the incompatible Qcom protocol. Awaiting build and
device verification.

## Omit IortDtDxe for the first-entry probe

After SmbiosTableDxe was omitted, the next entry fault was IortDtDxe (base
0xA4D41000, size 0xB000) called from DxeCore. It patches the XBL UFS IORT
node in the DT and is not needed to load a menu from the RAM FAT. It is
excluded from houji.fdf for the diagnostic build. Restore a shennong-matched
IORT solution before expecting UFS/DMA to work in a production port.

## Strip remaining optional UEFI table/UI modules

After IortDtDxe was excluded, the next fault was inside SmbiosDxe (the generic
MdeModulePkg SMBIOS provider), again immediately after DxeCore called its
entry point. To stop chasing this chain one driver per build, the probe FDF
now omits SmbiosDxe and the optional tail modules BGRT, SetupBrowserDxe,
BootManagerMenuApp and MsBootPolicy. BdsDxe, UniXNU, UniXNUDxe, DarwinBoot,
and the display/input/RAM FAT framework stay included. This is diagnostic
only; a production device port needs these services restored/version matched.

## Exclude PILProxyDxe from the first-entry probe

The SMBIOS null-library workaround let the dependency chain finish: the
protocol probe reported DAL, SMEM and SMP2P all present (status 0). The next
stop was a fault whose PC belongs to stock PILProxyDxe
(base 0xA4D15000, size 0x9000) and whose LR is inside DxeCore, meaning the
proxy crashed in its entry call from DxeCore. PILProxy loads subsystem
firmware and is not needed to display the UniXNU menu from the RAM payload.
This branch removes PILProxyDxe from DXE.inc; drivers that depend on it will
remain waiting. Awaiting build and device verification.

## Exclude SmbiosTableDxe for the first-entry probe

With PILProxyDxe removed and SmBiosTableLib bound to the Null implementation,
the next exception was inside SmbiosTableDxe itself (base 0xA4D2F000, size
0xA000) with LR in DxeCore. The complete register state was not captured.
Because the SMBIOS table builder is optional for displaying the UniXNU menu
and SmbiosDxe still provides the generic SMBIOS protocol, this branch
comments out SmbiosTableDxe from houji.fdf for the diagnostic firmware.
SMBIOS hardware tables must be restored (with a matching Qcom libraries
version) before treating the UEFI as a usable device port. Awaiting build and
device verification.

## Payload-with-EFI loader branch

Branch `port/shennong-probe-efi` binds `HOUJI_PAYLOAD_CRC32=0x7a18d20d`.
That CRC is for the read-only probe payload after adding the UEFI-built
`EFI/BOOT/BOOTAA64.EFI` (114,688 bytes) and
`EFI/UniXNU/Payloads/DarwinBoot.efi` (93,184 bytes), plus
`[[driver]] path = "Payloads/DarwinBoot.efi"` and `fallback_timeout = 0`
to `unixnu.toml`. The added files are the ones built from this UEFI tree;
payload write switches remain zero. New payload SHA-256 is
`7a9801b9b0259aa56a7b6fe6224e166060311209c24891677ae00a63bc5276db`.
This branch is intended to fix the boot-manager `Not Found` assertion seen
when BOOTAA64/DarwinBoot were missing from the Hannya payload. It has not yet
been compiled or booted.

## ULogDxe exclusion diagnostic

Branch `port/shennong-probe-noulog` removes only the stock ULogDxe driver from
`Platforms/Xiaomi/houjiPkg/Include/DXE.inc`. On shennong the screen shows
`Loading driver ... ULogDxe.efi` followed by
`ASSERT_EFI_ERROR (Status = Not Found)` and
`ASSERT DALModEnv.c +115: !EFI_ERROR (status)`, with the error GUID being
ULogDxe's `E43128A8-8692-42B6-8AFA-676158578D18`. This is a diagnostic attempt
to see whether the logging driver is non-essential and its failed probe was
the blocker. It changes no payload or storage code and has not yet been built
or booted.

Next gates:

1. Package this built firmware with a validated shennong DTB and the read-only
   probe payload into an Android v0 boot image and verify its header/hashes.
2. Audit shennong-specific memory-map, framebuffer and power paths before any
   temporary boot.
3. Keep the probe payload's four write switches at zero and use only a
   temporary `fastboot boot`, after user confirmation and with a physical
   reboot recovery plan.
