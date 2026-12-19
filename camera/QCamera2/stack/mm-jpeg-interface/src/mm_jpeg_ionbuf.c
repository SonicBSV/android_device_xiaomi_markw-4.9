/* Copyright (c) 2013-2014, 2016, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 *       copyright notice, this list of conditions and the following
 *       disclaimer in the documentation and/or other materials provided
 *       with the distribution.
 *     * Neither the name of The Linux Foundation nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

// System dependencies
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <linux/msm_ion.h>
#define MMAN_H <SYSTEM_HEADER_PREFIX/mman.h>
#include MMAN_H

// JPEG dependencies
#include "mm_jpeg_ionbuf.h"

/** buffer_allocate:
 *
 *  Arguments:
 *     @p_buffer: ION buffer
 *
 *  Return:
 *     buffer address
 *
 *  Description:
 *      allocates ION buffer
 *
 **/
void *buffer_allocate(buffer_t *p_buffer, int cached)
{
  void *l_buffer = NULL;

  int lrc = 0;

   /* Keep failure cleanup safe even when open(2) fails before the helper. */
   p_buffer->ion_info_fd.fd = -1;
   p_buffer->ion_info_fd.handle = 0;
   p_buffer->p_pmem_fd = -1;
   p_buffer->addr = NULL;

   p_buffer->alloc.len = p_buffer->size;
   p_buffer->alloc.align = 4096;
   p_buffer->alloc.flags = (cached) ? ION_FLAG_CACHED : 0;
   p_buffer->alloc.heap_id_mask = 0x1 << ION_SYSTEM_HEAP_ID;

   p_buffer->ion_fd = open("/dev/ion", O_RDONLY);
   if(p_buffer->ion_fd < 0) {
    LOGE("Ion open failed");
    goto ION_ALLOC_FAILED;
  }

  /* Make it page size aligned */
  p_buffer->alloc.len = (p_buffer->alloc.len + 4095U) & (~4095U);
  lrc = markw_ion_alloc(p_buffer->ion_fd, &p_buffer->alloc,
    &p_buffer->ion_info_fd);
  if (lrc < 0) {
    LOGE("ION allocation failed len %zu",
      p_buffer->alloc.len);
    goto ION_ALLOC_FAILED;
  }

  p_buffer->ion_info_fd.handle = p_buffer->alloc.handle;
  lrc = markw_ion_share(p_buffer->ion_fd, &p_buffer->ion_info_fd);
  if (lrc < 0) {
    LOGE("ION map failed %s", strerror(errno));
    goto ION_MAP_FAILED;
  }

  p_buffer->p_pmem_fd = p_buffer->ion_info_fd.fd;

  l_buffer = mmap(NULL, p_buffer->alloc.len, PROT_READ  | PROT_WRITE,
    MAP_SHARED,p_buffer->p_pmem_fd, 0);

  if (l_buffer == MAP_FAILED) {
    LOGE("ION_MMAP_FAILED: %s (%d)",
      strerror(errno), errno);
    goto ION_MAP_FAILED;
  }

  return l_buffer;

ION_MAP_FAILED:
  /* The ABI2 allocation fd is owned here; ABI2 free is only a handle
   * no-op, so close both the data fd and /dev/ion on every failure path. */
  if (p_buffer->ion_info_fd.fd >= 0) {
    close(p_buffer->ion_info_fd.fd);
    p_buffer->ion_info_fd.fd = -1;
    p_buffer->p_pmem_fd = -1;
  }
  markw_ion_free(p_buffer->ion_fd, p_buffer->ion_info_fd.handle);
  close(p_buffer->ion_fd);
  p_buffer->ion_fd = -1;
  return NULL;
ION_ALLOC_FAILED:
  if (p_buffer->ion_info_fd.fd >= 0) {
    close(p_buffer->ion_info_fd.fd);
    p_buffer->ion_info_fd.fd = -1;
  }
  p_buffer->p_pmem_fd = -1;
  if (p_buffer->ion_fd >= 0) {
    close(p_buffer->ion_fd);
    p_buffer->ion_fd = -1;
  }
  return NULL;

}

/** buffer_deallocate:
 *
 *  Arguments:
 *     @p_buffer: ION buffer
 *
 *  Return:
 *     buffer address
 *
 *  Description:
 *      deallocates ION buffer
 *
 **/
int buffer_deallocate(buffer_t *p_buffer)
{
  int lrc = 0;
  size_t lsize = (p_buffer->size + 4095U) & (~4095U);

  if (p_buffer->addr) {
    lrc = munmap(p_buffer->addr, lsize);
    p_buffer->addr = NULL;
  }

  if (p_buffer->ion_info_fd.fd >= 0) {
    close(p_buffer->ion_info_fd.fd);
    p_buffer->ion_info_fd.fd = -1;
  }
  p_buffer->p_pmem_fd = -1;
  if (p_buffer->ion_fd >= 0) {
    markw_ion_free(p_buffer->ion_fd, p_buffer->ion_info_fd.handle);
    close(p_buffer->ion_fd);
    p_buffer->ion_fd = -1;
  }
  p_buffer->ion_info_fd.handle = 0;
  p_buffer->alloc.handle = 0;
  return lrc;
}

/** buffer_invalidate:
 *
 *  Arguments:
 *     @p_buffer: ION buffer
 *
 *  Return:
 *     error val
 *
 *  Description:
 *      Invalidates the cached buffer
 *
 **/
int buffer_invalidate(buffer_t *p_buffer)
{
  int lrc = markw_ion_cache_maintenance(p_buffer->ion_fd,
      p_buffer->ion_info_fd.fd, p_buffer->ion_info_fd.handle,
      p_buffer->addr, (unsigned int)p_buffer->size,
      MARKW_ION_CACHE_INVALIDATE);
  if (lrc < 0)
    LOGW("Cache Invalidate failed: %s\n", strerror(errno));

  return lrc;
}

/** buffer_clean:
 *
 *  Arguments:
 *     @p_buffer: ION buffer
 *
 *  Return:
 *     error val
 *
 *  Description:
 *      Clean the cached buffer
 *
 **/
int buffer_clean(buffer_t *p_buffer)
{
  int lrc = markw_ion_cache_maintenance(p_buffer->ion_fd,
      p_buffer->ion_info_fd.fd, p_buffer->ion_info_fd.handle,
      p_buffer->addr, (unsigned int)p_buffer->size,
      MARKW_ION_CACHE_CLEAN);
  if (lrc < 0)
    LOGW("Cache clean failed: %s\n", strerror(errno));

  return lrc;
}
