#include <gui/Surface.h>

namespace android {

#ifdef __arm__
using CtorReturn = void*;
#else
using CtorReturn = void;
#endif

extern "C" CtorReturn _ZN7android7SurfaceC1ERKNS_2spINS_22IGraphicBufferProducerEEEbRKNS1_INS_7IBinderEEE(
        void* thisptr,
        const sp<IGraphicBufferProducer>& bufferProducer,
        bool controlledByApp,
        const sp<IBinder>& surfaceControlHandle);

extern "C" CtorReturn _ZN7android7SurfaceC1ERKNS_2spINS_22IGraphicBufferProducerEEEb(
        void* thisptr,
        const sp<IGraphicBufferProducer>& bufferProducer,
        bool controlledByApp) {
    const sp<IBinder> handle = nullptr;
    return _ZN7android7SurfaceC1ERKNS_2spINS_22IGraphicBufferProducerEEEbRKNS1_INS_7IBinderEEE(
            thisptr, bufferProducer, controlledByApp, handle);
}

}  // namespace android
