# OplusMisc — generic misc node proxy for `vendor.oplus.hardware.misc.IOplusMisc`

ColorOS 17.0.1 (Android 17) misc HAL adapted for the Samsung Galaxy A52s 5G
(`a52sxq`, SM7325).

The framework half is unchanged: `ColorMiscNodeManagerService` in
system_server talks to `vendor.oplus.hardware.misc.IOplusMisc/default`
version 1 (hash `a899a863d8a7e0b5ed35ced2275f2ba68aaad329`, 5 RPCs) through
`IOplusMiscNodeManager` (shoulder-pressure manager included). The donor
daemon is a generic `(deviceId, nodeFlag)` file proxy over Ace-6-only
hardware nodes: shoulder pressure keys (`/proc/cs_press/*`), cooling fan
(`/sys/class/leds/fan/*`), pogo-pin keyboard (`/proc/pogopin/*`), FPGA
(`/proc/fpga/*`), color control (`/proc/colorctrl/*`), magnetic cover,
tristate key, devinfo, ex_gpio, haptics check nodes, AW22xxx LED, and
`oplusreserve1` partition calibration writes. **None of that hardware
exists on the A52s**, so this implementation reproduces the donor's
missing-backend behavior exactly with no fabricated values:

| Method | Returns |
|---|---|
| `initialize()` | `0` (`OplusMiscStatus::OK`) |
| `isMiscNodeSupport(deviceId, nodeFlag)` | `1` for mapped LED flags whose node exists, else `-1` |
| `miscReadNodeFile(deviceId, nodeFlag)` | file content (trimmed/capped) for mapped flags, `""` otherwise |
| `miscWriteNodeFile(deviceId, nodeFlag, info)` | `0` on mapped-node write success, `-1` otherwise |
| `saveCalibrationData(type, data, length)` | `false` (no A52s calibration backing store) |

Mapped flags (real A52s equivalents, PM8350C LPG `leds_qcom_lpg`):
red 180 (support, synthesized from `max_brightness`)/185/186,
green 205/206, blue 225/226 →
`/sys/class/leds/{red,green,blue}/{brightness,trigger,max_brightness}`
(symlinks to `.../pm8350c@2:pwms@e800/leds/{red,green,blue}`, labeled
`sysfs`; the `/sys/class/leds` dir itself is `sysfs_leds`). Verified
live with root available: support=1, readback correct, write round-trip
OK, 0 AVCs.
Full donor RE (105-entry table dump, method disassembly) in
`docs/RE.md`; raw artifacts in
`patches/Decompilation/oplus-misc/oplus-misc_V1/`.

> Status: built, staged, and live on vendor v77; replaces 26
> `IOplusMisc` find AVCs + repeated `"Failed to get oplus misc service"`
> framework errors with clean calls. Details in
> `patches/Documentation/HALS-rdMap.md` (watchlist table).

## Build

Requires Android NDK 27 and SDK build-tools 34 `aidl`:

```sh
./standalone/build.sh
```

Outputs (under `standalone/dist/`):

```
vendor/bin/hw/vendor.oplus.hardware.misc-V1-service
vendor/etc/init/vendor.oplus.hardware.misc-V1-service.rc
vendor/etc/vintf/manifest/manifest_misc_aidl.xml
```

`./standalone/verify.sh` checks the ELF, LL-NDK-only dependencies, the VINTF
stability import, and the descriptor/hash/instance strings.

## SELinux

`standalone/selinux/vendor_misc_sepolicy.cil.fragment` contains the reference
CIL for the A52s `30.0` policy:

- domain `oplus_hal_misc`, executable `oplus_hal_misc_exec`, service type
  `oplus_hal_misc_service`;
- attributes `hal_misc{,_client,_server}` with client `system_server_30_0`;
- no sysfs/proc grants (the daemon touches no nodes).

Staging into `target/vendor/etc/selinux/` is intentionally not automated; do it
only with explicit approval for a vendor image integration.

## Repository layout

```
aidl/vendor/oplus/hardware/misc/   IOplusMisc V1 interface (5 RPCs)
src/MiscService.cpp                V1 service (missing-backend semantics)
src/compat_include/android/        NDK 27 declarations (binder stability etc.)
include/log/log.h                  host/NDK log shim
standalone/build.sh                reproducible NDK 27 + AIDL 34 build
standalone/verify.sh               offline artifact verification
standalone/selinux/                reference CIL fragment
```

---

## Target device & community

Ported for **ColorOS 17.0.1 (Android 17) on the Samsung Galaxy A52s 5G
(`a52sxq`, SM7325)** — clean-room implementation bound to the real A52s
sysfs/hardware nodes; no donor-only nodes and no fabricated values.

**Telegram**
- Main channel: [@CoreXports](https://t.me/CoreXports)
- Discussion group: [@CoreXHubb](https://t.me/CoreXHubb)
