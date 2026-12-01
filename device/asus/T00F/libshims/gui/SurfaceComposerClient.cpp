/*
 * Copyright (C) 2026 The LineageOS Project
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

#include <mutex>

#include <gui/SurfaceComposerClient.h>
#include <gui/SurfaceControl.h>

namespace android {

namespace {
std::mutex gLegacyTransactionLock;
SurfaceComposerClient::Transaction* gLegacyTransaction = nullptr;
int gLegacyTransactionDepth = 0;
} // namespace

/*
 * Android 8 added parent, window type and owner UID arguments to this method.
 * Export the Android 7 ABI used by the stock Clovertrail camera HAL and
 * forward it to the current implementation with the new arguments unset.
 */
sp<SurfaceControl> createSurfaceLegacy(
        SurfaceComposerClient* client, const String8& name, uint32_t width,
        uint32_t height, PixelFormat format, uint32_t flags)
        __asm__("_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8Ejjij");

sp<SurfaceControl> createSurfaceLegacy(
        SurfaceComposerClient* client, const String8& name, uint32_t width,
        uint32_t height, PixelFormat format, uint32_t flags) {
    return client->createSurface(name, width, height, format, flags, nullptr,
                                 LayerMetadata(), nullptr);
}

sp<IBinder> getBuiltInDisplayLegacy(int32_t id)
        __asm__("_ZN7android21SurfaceComposerClient17getBuiltInDisplayEi");

sp<IBinder> getBuiltInDisplayLegacy(int32_t id) {
    (void)id;
    return SurfaceComposerClient::getInternalDisplayToken();
}

void openGlobalTransactionLegacy()
        __asm__("_ZN7android21SurfaceComposerClient21openGlobalTransactionEv");

void openGlobalTransactionLegacy() {
    std::lock_guard<std::mutex> lock(gLegacyTransactionLock);
    if (gLegacyTransaction == nullptr) {
        gLegacyTransaction = new SurfaceComposerClient::Transaction();
    }
    ++gLegacyTransactionDepth;
}

void closeGlobalTransactionLegacy(bool synchronous)
        __asm__("_ZN7android21SurfaceComposerClient22closeGlobalTransactionEb");

void closeGlobalTransactionLegacy(bool synchronous) {
    SurfaceComposerClient::Transaction* tx = nullptr;
    {
        std::lock_guard<std::mutex> lock(gLegacyTransactionLock);
        if (gLegacyTransactionDepth > 0 && --gLegacyTransactionDepth == 0) {
            tx = gLegacyTransaction;
            gLegacyTransaction = nullptr;
        }
    }
    if (tx != nullptr) {
        tx->apply(synchronous);
        delete tx;
    }
}

status_t setLayerLegacy(SurfaceControl* control, int32_t z)
        __asm__("_ZN7android14SurfaceControl8setLayerEi");

status_t setLayerLegacy(SurfaceControl* control, int32_t z) {
    if (control == nullptr) {
        return BAD_VALUE;
    }
    sp<SurfaceControl> sc(control);
    std::lock_guard<std::mutex> lock(gLegacyTransactionLock);
    if (gLegacyTransaction != nullptr) {
        gLegacyTransaction->setLayer(sc, z);
        return OK;
    }
    return SurfaceComposerClient::Transaction().setLayer(sc, z).apply();
}

} // namespace android
