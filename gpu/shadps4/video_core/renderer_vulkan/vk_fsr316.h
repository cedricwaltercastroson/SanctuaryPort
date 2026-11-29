// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <memory>
#include "ffx_vk_portable.h"
namespace Vulkan {
// Optional official SDK 2.4 Vulkan upscaler. No AMD API symbols escape this translation unit.
class Fsr316 {
public:
    Fsr316();
    ~Fsr316();
    bool Create(const FfxVkPortableDeviceInfo&, const FfxVkPortableUpscaleCreateInfo&);
    bool Record(const FfxVkPortableUpscaleDispatchInfo&);
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
} // namespace Vulkan
