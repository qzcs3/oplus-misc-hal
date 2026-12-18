# IOplusMisc reverse engineering + A52s adaptation

Full donor analysis: `patches/Decompilation/oplus-misc/oplus-misc_V1/RE_SUMMARY.md`
(artifacts, symbols, disassembly, Java stubs).

## Summary

- Donor: 105-entry static node table (VA 0x1801c, 0x88/record) mapping
  nodeFlag -> Ace-6 hardware paths; linear scan per call; deviceId != 0
  resolves an alternate record via helper @0xd628.
- Semantics: support = access(path,F_OK)?1:-1; read = trimmed file
  content capped at record maxLen (256 default; 0x120-flag family reads
  raw); write = open/write/fsync, -1 on empty info/miss/failure
  (flag 0x121 = oplusreserve1 raw partition path); calibration =
  validated persist-file writes (types 1 tristate, 24 magnetic cover).
- Ctor probes exgpio/FPGA Stats atoms; irrelevant on A52s.

## A52s adaptation

Verified live on device: every donor node family is ENOENT except the
RGB LED classdevs (leds-qti-tri-led). `MiscNodeBackend` therefore maps:

| Flag | A52s node | Notes |
|---|---|---|
| 180 | `/sys/class/leds/red/max_brightness` (support synth) | read "1" iff present |
| 185 | `/sys/class/leds/red/brightness` | donor semantics |
| 186 | `/sys/class/leds/red/trigger` | donor semantics |
| 205/206 | green brightness/trigger | donor semantics |
| 225/226 | blue brightness/trigger | donor semantics |

Everything else (incl. LED color/br/led_num/l_type/effectdata/detect,
AW22xxx, colorctrl, devinfo, tristate, haptics, shoulder keys, FPGA,
reserves, pogo-pin, magnetic cover, fan, ex_gpio) follows donor
missing-backend behavior. `saveCalibrationData` always false.

SELinux grants only the six mapped LED nodes (read+write)read+write) plus
the existing service domain; see `standalone/selinux/`.
