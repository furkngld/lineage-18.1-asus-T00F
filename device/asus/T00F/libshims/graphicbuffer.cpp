/*
 * Copyright (C) 2016 The CyanogenMod Project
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

#include <stdint.h>
#include <string>
#include <binder/IInterface.h>
#define ANDROID_ATOMIC_INLINE
extern "C" {
#include <cutils/atomic.h>
}

/*
 * Legacy CloverTrail hwcomposer references __moddi3, which R's libc no longer
 * re-exports dynamically on LP32 x86, and libhwcwidi / libmultidisplay link the
 * removed non-static android::IInterface::asBinder(). hwcomposer.clovertrail.so
 * links libgbf directly, so providing both here keeps all three loadable without
 * rewriting TARGET_LD_SHIM_LIBS.
 */
extern "C" __attribute__((visibility("default"))) int64_t __moddi3(int64_t a, int64_t b) {
  if (b == 0) {
    return 0;
  }
  uint64_t ua = (a < 0) ? (0ULL - static_cast<uint64_t>(a)) : static_cast<uint64_t>(a);
  uint64_t ub = (b < 0) ? (0ULL - static_cast<uint64_t>(b)) : static_cast<uint64_t>(b);
  uint64_t rem = 0;
  for (int i = 63; i >= 0; --i) {
    rem = (rem << 1) | ((ua >> i) & 1ULL);
    if (rem >= ub) {
      rem -= ub;
    }
  }
  return (a < 0) ? -static_cast<int64_t>(rem) : static_cast<int64_t>(rem);
}

namespace android {

sp<IBinder> legacy_IInterface_asBinder(IInterface* iface)
    __asm__("_ZN7android10IInterface8asBinderEv");

sp<IBinder> legacy_IInterface_asBinder(IInterface* iface) {
  return IInterface::asBinder(static_cast<const IInterface*>(iface));
}

}  // namespace android

extern "C" void _ZN7android13GraphicBufferC1EjjijNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE(
    uint32_t inWidth, uint32_t inHeight, int inFormat, uint32_t inUsage,
    std::string requestorName);

extern "C" void _ZN7android13GraphicBufferC1Ejjij(
    uint32_t inWidth, uint32_t inHeight, int inFormat, uint32_t inUsage) {
  std::string requestorName = "<Unknown>";
  _ZN7android13GraphicBufferC1EjjijNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE(
      inWidth, inHeight, inFormat, inUsage, requestorName);
}
