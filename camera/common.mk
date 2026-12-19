common_deps :=
kernel_includes := $(LIBION_HEADER_PATHS)
# Shared QCOM media headers, including the markw ION ABI compatibility wrapper.
kernel_includes += $(call project-path-for,qcom-media)/mm-core/inc

ifeq ($(call is-vendor-board-platform,QCOM),true)
ifeq ($(TARGET_COMPILE_WITH_MSM_KERNEL),true)
    common_deps += $(TARGET_OUT_INTERMEDIATES)/KERNEL_OBJ/usr
    kernel_includes += $(TARGET_OUT_INTERMEDIATES)/KERNEL_OBJ/usr/include
endif
endif
