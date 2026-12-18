// MiscNodeBackend.h — (deviceId, nodeFlag) -> file mapping for IOplusMisc
// on Samsung Galaxy A52s 5G (a52sxq).
//
// The donor daemon (OnePlus Ace 6) carries a 105-entry static table of
// Ace-6-only hardware nodes (shoulder pressure keys, cooling fan, pogo-pin
// keyboard, FPGA, color control, magnetic cover, tristate key, devinfo,
// ex_gpio, oplusreserve1 calibration partitions, AW22xxx LED controller).
// None of that hardware exists on the A52s kernel (verified live: every
// donor node family is ENOENT).
//
// This backend keeps the donor table shape and semantics, restricted to
// the flags with a real A52s equivalent: the RGB notification LED
// (leds-qti-tri-led) brightness/trigger nodes. Everything else reproduces
// donor missing-backend behavior exactly (support -1, read "", write -1),
// with no fabricated values. See docs/RE.md in the HAL repo and
// patches/Decompilation/oplus-misc/oplus-misc_V1/RE_SUMMARY.md.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace vendor::oplus::hardware::misc {

struct MiscNodeEntry {
    int32_t flag;
    const char* path;      // nullptr for synthesized entries (see support flag)
    int32_t maxLen;        // donor read cap (256 for LED nodes)
    bool synthFromMaxBrightness;  // read support from sibling max_brightness
};

class MiscNodeBackend {
  public:
    // Donor semantics: 1 when the node's file exists, -1 otherwise
    // (including unknown flags). deviceId is accepted and ignored: the
    // A52s has a single instance of each mapped node, so the donor's
    // extra-device alternate path collapses onto the same file.
    int32_t isMiscNodeSupport(int32_t deviceId, int32_t nodeFlag) const;

    // Donor semantics: file content (trimmed, capped at maxLen) on hit;
    // "" on miss or any read failure.
    std::string miscReadNodeFile(int32_t deviceId, int32_t nodeFlag) const;

    // Donor semantics: 0 on successful write, -1 on miss/failure/empty info.
    int32_t miscWriteNodeFile(int32_t deviceId, int32_t nodeFlag,
                              const std::string& info) const;

    // No calibration partitions exist on A52s; donor validation failures
    // and unmapped types both report false.
    bool saveCalibrationData(int32_t type, const std::vector<uint8_t>& data,
                             int32_t length) const;

    static const MiscNodeEntry* findEntry(int32_t nodeFlag);

  private:
    static const MiscNodeEntry kTable[];
    static constexpr size_t kTableSize = 7;
};

}  // namespace vendor::oplus::hardware::misc
