// MiscService.cpp — V1 AIDL service for vendor.oplus.hardware.misc
// (IOplusMisc), adapted for the Samsung Galaxy A52s 5G (a52sxq).
//
// The donor daemon is a generic (deviceId, nodeFlag) -> file proxy over
// Ace-6-only hardware nodes that do not exist on the A52s kernel:
// shoulder pressure keys (/proc/cs_press/*), cooling fan
// (/sys/class/leds/fan/*), pogo-pin keyboard (/proc/pogopin/*), FPGA
// (/proc/fpga/*), color control (/proc/colorctrl/*), magnetic cover,
// tristate key, devinfo, ex_gpio, haptics check nodes, AW22xxx LED, plus
// oplusreserve1 partition calibration writes.
//
// A52s has none of that hardware, so this service reproduces the donor's
// missing-backend behavior exactly, with no fabricated values:
//   initialize()          -> OK (0)
//   isMiscNodeSupport()   -> -1 (every node unsupported; framework treats
//                            result > 0 as supported, so this is the
//                            correct "nothing here" answer)
//   miscReadNodeFile()    -> "" (empty; framework returns it verbatim,
//                            callers handle empty as absent)
//   miscWriteNodeFile()   -> -1 (framework logs "failed" once per write
//                            attempt and continues; matches donor-on-
//                            missing-node behavior)
//   saveCalibrationData() -> false (nothing to calibrate on A52s)
//
// The only live framework caller is ColorMiscNodeManagerService
// (system_server), which already null/exception-guards every call, plus
// OplusShoulderPressureManagerService (shoulder keys do not exist on
// A52s). Serving this stub replaces 26 find-AVC denials + repeated
// "Failed to get oplus misc service" errors with clean calls.

#define LOG_TAG "MiscService"

#include <aidl/vendor/oplus/hardware/misc/BnOplusMisc.h>

#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <android/binder_stability.h>
#include <log/log.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace vendor::oplus::hardware::misc {
namespace {

using ::aidl::vendor::oplus::hardware::misc::BnOplusMisc;

class MiscService : public BnOplusMisc {
  public:
    ::ndk::ScopedAStatus initialize(int32_t* _aidl_return) override {
        *_aidl_return = 0;  // OplusMiscStatus::OK
        return ::ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus isMiscNodeSupport(int32_t /*in_deviceId*/,
                                           int32_t /*in_nodeFlag*/,
                                           int32_t* _aidl_return) override {
        *_aidl_return = -1;
        return ::ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus miscReadNodeFile(int32_t /*in_deviceId*/,
                                          int32_t /*in_nodeFlag*/,
                                          std::string* _aidl_return) override {
        _aidl_return->clear();
        return ::ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus miscWriteNodeFile(int32_t /*in_deviceId*/,
                                           int32_t /*in_nodeFlag*/,
                                           const std::string& /*in_info*/,
                                           int32_t* _aidl_return) override {
        *_aidl_return = -1;
        return ::ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus saveCalibrationData(
        int32_t /*in_type*/, const std::vector<uint8_t>& /*in_calibrationData*/,
        int32_t /*in_length*/, bool* _aidl_return) override {
        *_aidl_return = false;
        return ::ndk::ScopedAStatus::ok();
    }
};

constexpr const char* kInstance = "vendor.oplus.hardware.misc.IOplusMisc/default";

}  // namespace
}  // namespace vendor::oplus::hardware::misc

int main() {
    using namespace vendor::oplus::hardware::misc;

    std::shared_ptr<MiscService> service = ::ndk::SharedRefBase::make<MiscService>();
    AIBinder_markVintfStability(service->asBinder().get());

    const binder_status_t status = AServiceManager_addService(service->asBinder().get(), kInstance);
    if (status != STATUS_OK) {
        ALOGE("Failed to register %s (status %d)", kInstance, status);
        return 1;
    }
    ALOGI("Registered %s", kInstance);

    ABinderProcess_startThreadPool();
    ABinderProcess_joinThreadPool();
    return 0;
}
