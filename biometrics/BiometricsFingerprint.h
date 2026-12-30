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

#ifndef ANDROID_HARDWARE_BIOMETRICS_FINGERPRINT_V2_1_BIOMETRICSFINGERPRINT_H
#define ANDROID_HARDWARE_BIOMETRICS_FINGERPRINT_V2_1_BIOMETRICSFINGERPRINT_H

#include <log/log.h>
#include <android/log.h>
#include <hardware/hardware.h>
#include <hardware/fingerprint.h>
#include <hidl/MQDescriptor.h>
#include <hidl/Status.h>
#include <android/hardware/biometrics/fingerprint/2.1/IBiometricsFingerprint.h>

namespace android {
namespace hardware {
namespace biometrics {
namespace fingerprint {
namespace V2_1 {
namespace implementation {

using ::android::hardware::biometrics::fingerprint::V2_1::IBiometricsFingerprint;
using ::android::hardware::biometrics::fingerprint::V2_1::IBiometricsFingerprintClientCallback;
using ::android::hardware::biometrics::fingerprint::V2_1::RequestStatus;
using ::android::hardware::Return;
using ::android::hardware::Void;
using ::android::hardware::hidl_vec;
using ::android::hardware::hidl_string;
using ::android::sp;

struct BiometricsFingerprint : public IBiometricsFingerprint {
public:
    BiometricsFingerprint();
    ~BiometricsFingerprint();

    // Returns the singleton instance of BiometricsFingerprint
    // Thread-safe: creates instance only once using double-checked locking pattern
    static IBiometricsFingerprint* getInstance();

    // HIDL Interface Implementation
    // setNotify: Registers callback interface to receive fingerprint events
    // Returns: Device-specific token for identifying the fingerprint device
    Return<uint64_t> setNotify(const sp<IBiometricsFingerprintClientCallback>& clientCallback) override;
    
    // preEnroll: Prepares the fingerprint hardware for enrollment mode
    // Returns: Device-specific token for tracking enrollment session
    Return<uint64_t> preEnroll() override;
    
    // enroll: Registers a new fingerprint template
    // @hat: Hardware Auth Token identifying the current user authentication context
    // @gid: Group ID (user account identifier)
    // @timeoutSec: Maximum time in seconds to complete enrollment
    Return<RequestStatus> enroll(const hidl_array<uint8_t, 69>& hat, uint32_t gid, uint32_t timeoutSec) override;
    
    // postEnroll: Completes enrollment mode and returns to normal operation
    // Returns: Status of the operation
    Return<RequestStatus> postEnroll() override;
    
    // getAuthenticatorId: Returns unique identifier tied to current fingerprint enrollment
    // Returns: Authenticator ID (0 if no fingerprints enrolled)
    Return<uint64_t> getAuthenticatorId() override;
    
    // cancel: Aborts the current fingerprint operation
    // Returns: Status of the cancellation
    Return<RequestStatus> cancel() override;
    
    // enumerate: Lists all enrolled fingerprint templates
    // Returns: Status of the enumeration operation
    Return<RequestStatus> enumerate() override;
    
    // remove: Deletes a specific fingerprint template
    // @gid: Group ID of the template to remove
    // @fid: Fingerprint ID (template identifier) to remove
    Return<RequestStatus> remove(uint32_t gid, uint32_t fid) override;
    
    // setActiveGroup: Sets the active user group for fingerprint operations
    // @gid: Group ID to activate
    // @storePath: Path to the keystore directory containing fingerprint templates
    // Returns: Status of the operation
    Return<RequestStatus> setActiveGroup(uint32_t gid, const hidl_string& storePath) override;
    
    // authenticate: Initiates fingerprint authentication for a specific operation
    // @operationId: Operation token from PRE_AUTH or AUTH challenge
    // @gid: Group ID to authenticate against
    // Returns: Status of the authentication request
    Return<RequestStatus> authenticate(uint64_t operationId, uint32_t gid) override;

private:
    // Opens the vendor fingerprint HAL module and initializes the device
    // Returns: Pointer to fingerprint_device_t on success, nullptr on failure
    static fingerprint_device_t* openHal();
    
    // Static callback invoked by legacy HAL when fingerprint events occur
    // @msg: Pointer to fingerprint message from the HAL driver
    static void notify(const fingerprint_msg_t *msg);
    
    // Maps traditional HAL error codes to HIDL RequestStatus enum values
    static Return<RequestStatus> ErrorFilter(int32_t error);
    
    // Maps vendor-specific error codes to HIDL FingerprintError enum values
    // @vendorCode: Output parameter for vendor-specific error code
    static FingerprintError VendorErrorFilter(int32_t error, int32_t* vendorCode);
    
    // Maps vendor-specific acquired status codes to HIDL FingerprintAcquiredInfo enum values
    // @vendorCode: Output parameter for vendor-specific status code
    static FingerprintAcquiredInfo VendorAcquiredFilter(int32_t error, int32_t* vendorCode);
    
    // Singleton instance pointer (thread-safe access via getInstance)
    static BiometricsFingerprint* sInstance;

    // Mutex protecting concurrent access to mClientCallback
    std::mutex mClientCallbackMutex;
    
    // Callback interface for communicating with framework layer
    sp<IBiometricsFingerprintClientCallback> mClientCallback;
    
    // Pointer to the vendor fingerprint HAL device
    fingerprint_device_t *mDevice;
};

}  // namespace implementation
}  // namespace V2_1
}  // namespace fingerprint
}  // namespace biometrics
}  // namespace hardware
}  // namespace android

#endif  // ANDROID_HARDWARE_BIOMETRICS_FINGERPRINT_V2_1_BIOMETRICSFINGERPRINT_H
