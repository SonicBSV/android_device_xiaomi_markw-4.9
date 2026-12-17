#include <ui/GraphicBuffer.h>

#ifdef __arm__
using CtorReturn = void*;
#else
using CtorReturn = void;
#endif

extern "C" CtorReturn _ZN7android13GraphicBufferC1EjjijjjP13native_handleb(
        void* thisptr,
        uint32_t inWidth,
        uint32_t inHeight,
        int inFormat,
        uint32_t inLayerCount,
        uint32_t inUsage,
        uint32_t inStride,
        native_handle_t* inHandle,
        bool keepOwnership);

extern "C" CtorReturn _ZN7android13GraphicBufferC1EjjijjP13native_handleb(
        void* thisptr,
        uint32_t inWidth,
        uint32_t inHeight,
        int inFormat,
        uint32_t inUsage,
        uint32_t inStride,
        native_handle_t* inHandle,
        bool keepOwnership) {
    return _ZN7android13GraphicBufferC1EjjijjjP13native_handleb(
            thisptr, inWidth, inHeight, inFormat, static_cast<uint32_t>(1),
            inUsage, inStride, inHandle, keepOwnership);
}
