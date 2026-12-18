// MiscService.cpp — V1 AIDL service for vendor.oplus.hardware.misc
// (IOplusMisc), adapted for the Samsung Galaxy A52s 5G (a52sxq).
//
// The donor daemon is a generic (deviceId, nodeFlag) -> file proxy over
// Ace-6-only hardware nodes (shoulder pressure keys, cooling fan,
// pogo-pin keyboard, FPGA, color control, magnetic cover, tristate key,
// devinfo, ex_gpio, haptics checks, AW22xxx LED controller, plus
// oplusreserve1 calibration partitions). None exists on the A52s kernel
// (verified live), so MiscNodeBackend maps only the flags with a real
// A52s equivalent (RGB notification LED brightness/trigger) and otherwise
// reproduces donor missing-backend behavior exactly:
//   initialize()          -> OK (0)
//   isMiscNodeSupport()   -> 1 for mapped+present nodes, else -1
//   miscReadNodeFile()    -> file content trimmed/capped, "" on miss
//   miscWriteNodeFile()   -> 0 on success, -1 on miss/failure/empty info
//   saveCalibrationData() -> false (no A52s calibration backing store)
//
// Framework caller ColorMiscNodeManagerService (system_server) guards
// every call; serving this backend replaces 26 find-AVC denials +
// repeated "Failed to get oplus misc service" errors with clean calls.
// See MiscNodeBackend.h and docs/RE.md.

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

#include "MiscNodeBackend.h"

namespace vendor::oplus::hardware::misc {
namespace {

using ::aidl::vendor::oplus::hardware::misc::BnOplusMisc;

class MiscService : public BnOplusMisc {
  public:
    ::ndk::ScopedAStatus initialize(int32_t* _aidl_return) override {
        *_aidl_return = 0;  // OplusMiscStatus::OK (donor ctor probes at startup)
        return ::ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus isMiscNodeSupport(int32_t in_deviceId,
                                           int32_t in_nodeFlag,
                                           int32_t* _aidl_return) override {
        *_aidl_return = mBackend.isMiscNodeSupport(in_deviceId, in_nodeFlag);
        return ::ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus miscReadNodeFile(int32_t in_deviceId,
                                          int32_t in_nodeFlag,
                                          std::string* _aidl_return) override {
        *_aidl_return = mBackend.miscReadNodeFile(in_deviceId, in_nodeFlag);
        return ::ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus miscWriteNodeFile(int32_t in_deviceId,
                                           int32_t in_nodeFlag,
                                           const std::string& in_info,
                                           int32_t* _aidl_return) override {
        *_aidl_return = mBackend.miscWriteNodeFile(in_deviceId, in_nodeFlag, in_info);
        return ::ndk::ScopedAStatus::ok();
    }

    ::ndk::ScopedAStatus saveCalibrationData(
        int32_t in_type, const std::vector<uint8_t>& in_calibrationData,
        int32_t in_length, bool* _aidl_return) override {
        *_aidl_return = mBackend.saveCalibrationData(in_type, in_calibrationData, in_length);
        return ::ndk::ScopedAStatus::ok();
    }

  private:
    MiscNodeBackend mBackend;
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
