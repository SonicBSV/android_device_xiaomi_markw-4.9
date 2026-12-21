#ifndef __MARKW_MSM_ION_COMPAT_H__
#define __MARKW_MSM_ION_COMPAT_H__

/*
 * QCOM's camera and video HALs were written for the pre-4.12 ION ABI.
 * Keep that API on 4.9.  On ABI-v2 kernels, use libion for allocation and
 * dma-buf for cache maintenance instead of passing ABI-v1 structures to the
 * native ABI-v2 ioctls.
 *
 * This directory must precede the generated kernel headers.  libion's
 * kernel-headers directory is kept as a fallback for <linux/ion.h>: when
 * the generated kernel <linux/msm_ion.h> already pulled in the kernel's
 * own ion.h (the legacy ABI on 4.9 kernels), the libion copy is skipped
 * below to avoid redefinitions.
 */
#include <stddef.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>

#include_next <linux/msm_ion.h>

#if defined(TARGET_ION_ABI_VERSION) && TARGET_ION_ABI_VERSION >= 2
#define MARKW_ION_ABI2 1
#include <ion/ion.h>
#include <linux/dma-buf.h>
#else
#define MARKW_ION_ABI2 0
/* On pre-4.12 kernels the generated <linux/msm_ion.h> pulled in above
 * already includes the kernel's own <linux/ion.h> (guard
 * _UAPI_LINUX_ION_H) -- the same legacy ABI libion's copy describes.
 * Including the libion copy too redefines ion_heap_type and the ion_*
 * structs, so only use it as a fallback when the kernel header did
 * not come in through <linux/msm_ion.h>. */
#ifndef _UAPI_LINUX_ION_H
#include <linux/ion.h>
#endif
#endif

/* Names used by older QCOM sources; both kernels have the same values. */
#ifndef ION_IOMMU_HEAP_ID
#define ION_IOMMU_HEAP_ID ION_SYSTEM_HEAP_ID
#endif
#ifndef ION_SECURE
#define ION_SECURE ION_FLAG_SECURE
#endif

/* Internal cache operations; these are not kernel ioctl numbers. */
enum markw_ion_cache_operation {
    MARKW_ION_CACHE_CLEAN,
    MARKW_ION_CACHE_INVALIDATE,
    MARKW_ION_CACHE_CLEAN_INVALIDATE,
};

/*
 * Allocate a buffer.  On ABI2, ion_alloc_fd returns the final mappable fd
 * directly.  On legacy kernels, this is only ALLOC; MAP/SHARE remains a
 * separate step so existing error handling can release the handle.
 */
static inline int markw_ion_alloc(int ion_fd,
        struct ion_allocation_data *alloc, struct ion_fd_data *fd_data)
{
    int ret;

    if (!alloc || !fd_data) {
        errno = EINVAL;
        return -1;
    }

    memset(fd_data, 0, sizeof(*fd_data));
    fd_data->fd = -1;
    alloc->handle = 0;

#if MARKW_ION_ABI2
    ret = ion_alloc_fd(ion_fd, alloc->len, alloc->align,
            alloc->heap_id_mask, alloc->flags, &fd_data->fd);
    if (ret < 0) {
        /* libion returns -errno and does not consistently set errno.
         * Preserve any fd returned alongside an error for caller cleanup. */
        errno = -ret;
        return ret;
    }
    if (fd_data->fd < 0) {
        fd_data->fd = -1;
        errno = EBADF;
        return -1;
    }

    /* QCOM sources use the handle as an fd on ABI2 as well. */
    fd_data->handle = fd_data->fd;
    alloc->handle = fd_data->fd;
    return ret;
#else
    ret = ioctl(ion_fd, ION_IOC_ALLOC, alloc);
    if (ret == 0) {
        fd_data->handle = alloc->handle;
    } else {
        alloc->handle = 0;
    }
    return ret;
#endif
}

/* ABI2 allocation already returned the fd; legacy MAP obtains it. */
static inline int markw_ion_map(int ion_fd, struct ion_fd_data *fd_data)
{
    if (!fd_data) {
        errno = EINVAL;
        return -1;
    }
#if MARKW_ION_ABI2
    (void)ion_fd;
    if (fd_data->fd < 0) {
        errno = EBADF;
        return -1;
    }
    fd_data->handle = fd_data->fd;
    return 0;
#else
    return ioctl(ion_fd, ION_IOC_MAP, fd_data);
#endif
}

/* SHARE has the same fd result as MAP for the legacy QCOM call sites. */
static inline int markw_ion_share(int ion_fd, struct ion_fd_data *fd_data)
{
#if MARKW_ION_ABI2
    return markw_ion_map(ion_fd, fd_data);
#else
    if (!fd_data) {
        errno = EINVAL;
        return -1;
    }
    return ioctl(ion_fd, ION_IOC_SHARE, fd_data);
#endif
}

/* Import a dma-buf fd, or retain the legacy handle-import operation. */
static inline int markw_ion_import(int ion_fd, struct ion_fd_data *fd_data)
{
    if (!fd_data) {
        errno = EINVAL;
        return -1;
    }

    /* IMPORT returns a new handle; never leave a stale cookie on failure. */
    fd_data->handle = 0;
    if (fd_data->fd < 0) {
        errno = EINVAL;
        return -1;
    }
#if MARKW_ION_ABI2
    (void)ion_fd;
    fd_data->handle = fd_data->fd;
    return 0;
#else
    return ioctl(ion_fd, ION_IOC_IMPORT, fd_data);
#endif
}

/*
 * Release an ION handle.  ABI2 handles are fd identities and are released by
 * closing the data fd owned by the caller; there is no separate FREE ioctl.
 */
static inline int markw_ion_free(int ion_fd, ion_user_handle_t handle)
{
#if MARKW_ION_ABI2
    (void)ion_fd;
    (void)handle;
    return 0;
#else
    struct ion_handle_data handle_data;

    handle_data.handle = handle;
    return ioctl(ion_fd, ION_IOC_FREE, &handle_data);
#endif
}

#if MARKW_ION_ABI2
static inline int markw_ion_dma_buf_sync(int data_fd,
        struct dma_buf_sync *sync)
{
    int ret;

    /* The DMA-BUF API requires interrupted/again operations to be restarted. */
    do {
        ret = ioctl(data_fd, DMA_BUF_IOCTL_SYNC, sync);
    } while (ret < 0 && (errno == EAGAIN || errno == EINTR));
    return ret;
}
#endif

/* Maintain the cache for a buffer.  ABI2 DMA-BUF sync covers the whole buffer. */
static inline int markw_ion_cache_maintenance(int ion_fd, int data_fd,
        ion_user_handle_t handle, void *vaddr, unsigned int length,
        unsigned int operation)
{
#if MARKW_ION_ABI2
    struct dma_buf_sync sync[2];
    unsigned int sync_count;

    (void)ion_fd;
    (void)handle;
    (void)vaddr;
    (void)length;

    /*
     * The markw 4.19 ARM64 DMA ops clean on END (for device) and
     * invalidate on START (for CPU).  In particular, START|RW followed
     * by END|RW would invalidate dirty CPU lines before cleaning them.
     * Use the same direction model as the active gralloc ABI2 path.
     * DMA-BUF sync operates on the whole data fd; vaddr/length are only
     * used by the legacy CUSTOM implementation below.
     */
    switch (operation) {
    case MARKW_ION_CACHE_CLEAN:
        sync[0].flags = DMA_BUF_SYNC_END | DMA_BUF_SYNC_RW;
        sync_count = 1;
        break;
    case MARKW_ION_CACHE_INVALIDATE:
        sync[0].flags = DMA_BUF_SYNC_START | DMA_BUF_SYNC_RW;
        sync_count = 1;
        break;
    case MARKW_ION_CACHE_CLEAN_INVALIDATE:
        /* Clean first, then invalidate; never the reverse order. */
        sync[0].flags = DMA_BUF_SYNC_END | DMA_BUF_SYNC_RW;
        sync[1].flags = DMA_BUF_SYNC_START | DMA_BUF_SYNC_RW;
        sync_count = 2;
        break;
    default:
        errno = EINVAL;
        return -1;
    }

    for (unsigned int i = 0; i < sync_count; i++) {
        if (markw_ion_dma_buf_sync(data_fd, &sync[i]) < 0)
            return -1;
    }
    return 0;
#else
    struct ion_flush_data flush_data;
    struct ion_custom_data custom_data;

    memset(&flush_data, 0, sizeof(flush_data));
    memset(&custom_data, 0, sizeof(custom_data));

    /* Accept both the internal operation and the old QCOM command value. */
    switch (operation) {
    case MARKW_ION_CACHE_CLEAN:
    case ION_IOC_CLEAN_CACHES:
        custom_data.cmd = ION_IOC_CLEAN_CACHES;
        break;
    case MARKW_ION_CACHE_INVALIDATE:
    case ION_IOC_INV_CACHES:
        custom_data.cmd = ION_IOC_INV_CACHES;
        break;
    case MARKW_ION_CACHE_CLEAN_INVALIDATE:
    case ION_IOC_CLEAN_INV_CACHES:
        custom_data.cmd = ION_IOC_CLEAN_INV_CACHES;
        break;
    default:
        errno = EINVAL;
        return -1;
    }

    flush_data.handle = handle;
    flush_data.fd = data_fd;
    flush_data.vaddr = vaddr;
    flush_data.length = length;
    custom_data.arg = (unsigned long)(uintptr_t)&flush_data;
    return ioctl(ion_fd, ION_IOC_CUSTOM, &custom_data);
#endif
}

#endif /* __MARKW_MSM_ION_COMPAT_H__ */
