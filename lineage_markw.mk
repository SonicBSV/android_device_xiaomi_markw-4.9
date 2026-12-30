#
# Copyright (C) 2017 The LineageOS Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/non_ab_device.mk)

# Inherit from markw device
$(call inherit-product, device/xiaomi/markw/device.mk)

# Inherit some common LineageOS stuff.
# AlphaDroid alpha-13 keeps the lineage_ product prefix (same as
# alphadroid-devices surya/fog/mojito on alpha-13), so the lunch
# target stays lineage_markw-userdebug.
$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

# Device identifier. This must come after all inclusions
PRODUCT_DEVICE := markw
PRODUCT_NAME := lineage_markw
PRODUCT_BRAND := Xiaomi
PRODUCT_MODEL := Redmi 4 Prime
PRODUCT_MANUFACTURER := Xiaomi
TARGET_VENDOR := Xiaomi
BOARD_VENDOR := Xiaomi

PRODUCT_GMS_CLIENTID_BASE := android-xiaomi

# AlphaDroid (alpha-13)
#
# AlphaDroid alpha-13 == LineageOS 20.0 + vendor/lineage + vendor/addons from
# AlphaDroid. Products keep the lineage_ prefix (surya/fog/mojito on alpha-13
# do the same), so the lunch target stays lineage_markw-userdebug.
ALPHA_BUILD_TYPE := UNOFFICIAL
ALPHA_MAINTAINER := SonicBSV
TARGET_FACE_UNLOCK_SUPPORTED := true
#TARGET_INCLUDE_GOOGLE_TELEPHONY := false

WITH_GAPPS := true

# Compact GApps profile for markw's fixed 3 GiB system partition.  AlphaDroid's
# full profile no longer fits after current Lineage security updates; profile 2
# keeps the core Google stack while omitting optional large applications.
GAPPS_BUILD_TYPE := 2

# Adreno 506 + 1080p: blur is too expensive here, same call as mi439 (SD439).
TARGET_ENABLE_BLUR := false

#PRODUCT_BUILD_PROP_OVERRIDES += \
#    PRIVATE_BUILD_DESC="markw-user 6.0.1 MMB29M V10.2.2.0.MBEMIXM release-keys"

# Set BUILD_FINGERPRINT variable to be picked up by both system and vendor build.prop
#BUILD_FINGERPRINT := Xiaomi/markw/markw:6.0.1/MMB29M/V10.2.2.0.MBEMIXM:user/release-keys
