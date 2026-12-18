// MiscNodeBackend.cpp — see MiscNodeBackend.h for the mapping contract.
#include "MiscNodeBackend.h"

#include <fcntl.h>
#include <unistd.h>

#include <cstring>
#include <fstream>
#include <sstream>

namespace vendor::oplus::hardware::misc {

// A52s-mapped subset of the donor 105-entry table.
// Flag numbers are the donor nodeFlag values (verified by table dump).
const MiscNodeEntry MiscNodeBackend::kTable[] = {
    // Red channel (leds-qti-tri-led)
    {180, "/sys/class/leds/red/max_brightness", 256, true},   // support (synth)
    {185, "/sys/class/leds/red/brightness", 256, false},
    {186, "/sys/class/leds/red/trigger", 256, false},
    // Green channel
    {205, "/sys/class/leds/green/brightness", 256, false},
    {206, "/sys/class/leds/green/trigger", 256, false},
    // Blue channel
    {225, "/sys/class/leds/blue/brightness", 256, false},
    {226, "/sys/class/leds/blue/trigger", 256, false},
};

const MiscNodeEntry* MiscNodeBackend::findEntry(int32_t nodeFlag) {
    for (size_t i = 0; i < kTableSize; ++i) {
        if (kTable[i].flag == nodeFlag) return &kTable[i];
    }
    return nullptr;
}

namespace {

bool fileExists(const char* path) {
    return path != nullptr && ::access(path, F_OK) == 0;
}

std::string readFileTrimmed(const char* path, int32_t maxLen) {
    std::ifstream in(path);
    if (!in) return "";
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string content = ss.str();
    // Donor trims trailing whitespace/newlines from sysfs reads.
    while (!content.empty() &&
           (content.back() == '\n' || content.back() == '\r' ||
            content.back() == ' ' || content.back() == '\t')) {
        content.pop_back();
    }
    if (maxLen > 0 && (int32_t)content.size() > maxLen) {
        content.resize((size_t)maxLen);
    }
    return content;
}

int32_t writeFileString(const char* path, const std::string& data) {
    int fd = ::open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    const char* p = data.data();
    size_t left = data.size();
    while (left > 0) {
        ssize_t n = ::write(fd, p, left);
        if (n <= 0) {
            ::close(fd);
            return -1;
        }
        p += n;
        left -= (size_t)n;
    }
    ::close(fd);
    return 0;
}

}  // namespace

int32_t MiscNodeBackend::isMiscNodeSupport(int32_t /*deviceId*/,
                                           int32_t nodeFlag) const {
    const MiscNodeEntry* e = findEntry(nodeFlag);
    if (e == nullptr) return -1;
    // Donor: support = (access(path, F_OK) == 0) ? 1 : -1. For the
    // synthesized support entry the path is max_brightness, which exists
    // iff the channel exists; readiness is what callers check.
    return fileExists(e->path) ? 1 : -1;
}

std::string MiscNodeBackend::miscReadNodeFile(int32_t /*deviceId*/,
                                              int32_t nodeFlag) const {
    const MiscNodeEntry* e = findEntry(nodeFlag);
    if (e == nullptr) return "";
    if (e->synthFromMaxBrightness) {
        // Donor reads the literal "support" node; A52s has no such node.
        // Report "1" iff the channel's brightness node exists (computed
        // from the sibling max_brightness file), "" otherwise.
        return fileExists(e->path) ? std::string("1") : std::string("");
    }
    return readFileTrimmed(e->path, e->maxLen);
}

int32_t MiscNodeBackend::miscWriteNodeFile(int32_t /*deviceId*/,
                                           int32_t nodeFlag,
                                           const std::string& info) const {
    if (info.empty()) return -1;  // donor: empty info -> -1 before lookup
    const MiscNodeEntry* e = findEntry(nodeFlag);
    if (e == nullptr || e->synthFromMaxBrightness) return -1;
    return writeFileString(e->path, info);
}

bool MiscNodeBackend::saveCalibrationData(
    int32_t /*type*/, const std::vector<uint8_t>& data, int32_t length) const {
    // Donor validation: non-empty vector, 0 < length <= 0x1000,
    // length == data.size(). A52s owns no calibration partitions or
    // persist paths for this service, so every call reports false.
    if (data.empty() || length <= 0 || length > 0x1000 ||
        length != (int32_t)data.size()) {
        return false;
    }
    return false;
}

}  // namespace vendor::oplus::hardware::misc
