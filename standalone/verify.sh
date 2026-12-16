#!/usr/bin/env bash
# Verify the built misc service artifact (ELF, deps, VINTF identity).
# NOTE: no pipefail + no strings|grep pipelines (SIGPIPE false-fails).
set -u
BIN="${1:?usage: verify.sh <service-binary>}"
TC=""
for c in "${NDK:-}" /home/spize/dev/Android/Sdk/ndk/27.0.12077973; do
    [ -n "$c" ] && [ -x "$c/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-readelf" ] && { TC="$c/toolchains/llvm/prebuilt/linux-x86_64/bin"; break; }
done
[ -n "$TC" ] || { echo "no NDK toolchain"; exit 1; }
fail=0
pass() { echo "PASS  $1"; }
bad() { echo "FAIL  $1"; fail=1; }

hdr="$("$TC/llvm-readelf" -h "$BIN" 2>/dev/null)"
case "$hdr" in *"ELF64"*"AArch64"*) pass "ELF64 AArch64";; *) bad "ELF64 AArch64";; esac
if grep -aqF '/system/bin/linker64' "$BIN"; then pass "Android linker64"; else bad "Android linker64"; fi
dyn="$("$TC/llvm-readelf" -d "$BIN" 2>/dev/null)"
case "$dyn" in *"libbinder_ndk.so"*) pass "libbinder_ndk dependency";; *) bad "libbinder_ndk dependency";; esac
nmout="$("$TC/llvm-nm" -D "$BIN" 2>/dev/null)"
case "$nmout" in *"AIBinder_markVintfStability"*) pass "VINTF stability import";; *) bad "VINTF stability import";; esac
if grep -aqF 'vendor.oplus.hardware.misc.IOplusMisc' "$BIN"; then pass "descriptor string"; else bad "descriptor string"; fi
if grep -aqF 'vendor.oplus.hardware.misc.IOplusMisc/default' "$BIN"; then pass "instance present"; else bad "instance present"; fi
if grep -aqE '/proc/(oplus_binder|oplus_scheduler|oplus_frame_boost|cs_press|colorctrl)' "$BIN"; then bad "no donor oplus proc paths"; else pass "no donor oplus proc paths"; fi

[ "$fail" = 0 ] && echo "ALL CHECKS PASSED" || exit 1
