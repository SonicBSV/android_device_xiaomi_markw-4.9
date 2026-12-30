/*
 * Copyright (C) 2017 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "android.hardware.biometrics.fingerprint@2.1-service"

#include <android/log.h>
#include <android-base/file.h>
#include <android-base/properties.h>
#include <binder/ProcessState.h>
#include <hidl/HidlSupport.h>
#include <hidl/HidlTransportSupport.h>
#include <android/hardware/biometrics/fingerprint/2.1/IBiometricsFingerprint.h>
#include <android/hardware/biometrics/fingerprint/2.1/types.h>
#include "BiometricsFingerprint.h"
#include <errno.h>
#include <unistd.h>

bool is_goodix = false;

static constexpr char kGoodixFpDev[] = "/dev/goodix_fp";

using android::hardware::biometrics::fingerprint::V2_1::IBiometricsFingerprint;
using android::hardware::biometrics::fingerprint::V2_1::implementation::BiometricsFingerprint;
using android::hardware::configureRpcThreadpool;
using android::hardware::joinRpcThreadpool;
using android::sp;

int main() {
    // Check which fingerprint vendor is configured
    std::string fpVendor = android::base::GetProperty("persist.sys.fp.vendor", "");
    if (fpVendor == "goodix") {
        is_goodix = true;
        ALOGI("Goodix fingerprint sensor detected - enabling Goodix-specific workarounds.");
    } else if (!fpVendor.empty()) {
        ALOGW("Unknown fingerprint vendor: %s - using default FPC handling", fpVendor.c_str());
    }

    // Check if FPC1020 hardware is present before attempting to reset it
    // This prevents log spam when using alternative fingerprint sensors (e.g., Goodix)
    if (access("/sys/devices/platform/soc/soc:fpc1020/compatible_all", F_OK) == 0) {
        if (!android::base::WriteStringToFile("disable", "/sys/devices/platform/soc/soc:fpc1020/compatible_all", true)) {
            ALOGE("Failed to reset FPC1020 driver - sensor may not be present or permissions denied");
        } else {
            ALOGI("FPC1020 driver reset successful");
        }
    } else {
        ALOGV("FPC1020 sysfs node not found - skipping driver reset (Goodix sensor or no fingerprint hardware)");
    }

    android::sp<IBiometricsFingerprint> bio = BiometricsFingerprint::getInstance();
    if (bio == nullptr) {
        ALOGE("Failed to obtain BiometricsFingerprint instance - HAL may not be properly initialized");
        return 1;
    }

    if (is_goodix) {
        // Verify Goodix device node exists before proceeding
        if (access(kGoodixFpDev, F_OK) != 0) {
            ALOGE("Goodix fingerprint device %s not found (%s) - cannot proceed", 
                  kGoodixFpDev, strerror(errno));
            ALOGI("Ensure Goodix driver is loaded and device node is created by kernel");
            return 1;
        }
        ALOGI("Goodix fingerprint device verified at %s", kGoodixFpDev);
        
        // Initialize vndbinder for Goodix - the conventional HAL may start vndbinder services
        android::ProcessState::initWithDriver("/dev/vndbinder");
        android::ProcessState::self()->startThreadPool();
    }

    // Configure HIDL transport thread pool with single thread (fingerprint operations are synchronous)
    configureRpcThreadpool(1, true /*callerWillJoin*/);

    // Register the service with the HIDL service manager
    if (::android::OK != bio->registerAsService()) {
        ALOGE("Failed to register fingerprint service - already running or permission denied");
        return 1;
    }
    
    ALOGI("Fingerprint @2.1 service registered successfully for markw device");
    joinRpcThreadpool();

    return 0; // Should never reach here
}
