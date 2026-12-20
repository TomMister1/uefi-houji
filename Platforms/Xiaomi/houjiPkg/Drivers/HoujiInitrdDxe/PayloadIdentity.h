/*
 * Shennong read-only diagnostic probe payload (HOUJIPAY), built from
 * UniXNU-houji-ios27 storage/7f433e5 + read-only write switches.
 * This is a build-time identity binding, not a production iOS target.
 * The surrounding UEFI board support is still Kizashi3/uefi-houji (houji);
 * it must not be treated as hardware-validated on shennong.
 */
#define HOUJI_PAYLOAD_BYTES 0x07000000U
#define HOUJI_PAYLOAD_CRC32 0xc3fc7988U

#define GIULIA_WIFI_PCIE 1
#define GIULIA_WIFI_XNU_LINK 1
