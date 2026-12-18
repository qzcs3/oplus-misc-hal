// Host test for MiscNodeBackend using temp files (no real sysfs).
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include "MiscNodeBackend.h"
using vendor::oplus::hardware::misc::MiscNodeBackend;
static int fails = 0;
#define CHECK(cond, name) do { if (cond) printf("PASS %s\n", name); else { printf("FAIL %s\n", name); ++fails; } } while (0)
int main() {
    MiscNodeBackend b;
    // Unknown flag: donor missing-backend behavior.
    CHECK(b.isMiscNodeSupport(0, 9999) == -1, "unknown flag unsupported");
    CHECK(b.miscReadNodeFile(0, 9999).empty(), "unknown flag read empty");
    CHECK(b.miscWriteNodeFile(0, 9999, "1") == -1, "unknown flag write -1");
    // Empty info rejected before lookup (donor).
    CHECK(b.miscWriteNodeFile(0, 185, "") == -1, "empty info write -1");
    // Calibration: validation + always false on A52s.
    CHECK(b.saveCalibrationData(1, {}, 0) == false, "calib empty false");
    CHECK(b.saveCalibrationData(1, {1,2,3}, 3) == false, "calib no-store false");
    CHECK(b.saveCalibrationData(1, {1,2,3}, 2) == false, "calib size mismatch false");
    CHECK(b.saveCalibrationData(24, std::vector<uint8_t>(0x1001, 0), 0x1001) == false, "calib oversize false");
    printf(fails ? "%d FAILURES\n" : "ALL PASS\n", fails);
    return fails != 0;
}
