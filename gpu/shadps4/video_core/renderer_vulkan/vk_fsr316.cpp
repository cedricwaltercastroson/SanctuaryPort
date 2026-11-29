// SPDX-License-Identifier: GPL-2.0-or-later
#include "video_core/renderer_vulkan/vk_fsr316.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <filesystem>
#include <vector>
#include "../../../third_party/amd-fsr-sdk-2.4.0/api/include/vk/ffx_api_vk.h"
#include "../../../third_party/amd-fsr-sdk-2.4.0/upscalers/include/ffx_upscale.h"
#endif
namespace Vulkan {
struct Fsr316::Impl {
#if defined(_WIN32)
    HMODULE module = nullptr;
    ffxContext context = nullptr;
    PfnFfxCreateContext create = nullptr;
    PfnFfxDestroyContext destroy = nullptr;
    PfnFfxQuery query = nullptr;
    PfnFfxDispatch dispatch = nullptr;
    ~Impl() {
        if (context && destroy) destroy(&context, nullptr);
        if (module) FreeLibrary(module);
    }
#endif
};
Fsr316::Fsr316() : impl(std::make_unique<Impl>()) {}
Fsr316::~Fsr316() = default;
bool Fsr316::Create(const FfxVkPortableDeviceInfo& device, const FfxVkPortableUpscaleCreateInfo& info) {
#if defined(_WIN32)
    const char* enabled = std::getenv("NEPHALEM_FSR316");
    if (enabled && std::strcmp(enabled, "0") == 0) return false;
    // The signed backend queries physical rather than enabled features. Start with the
    // NVIDIA test target and only where the relevant logical-device features are enabled.
    // Resolve through the same loader that created the device (no static Vulkan calls).
    // Device metadata is checked by the caller before entering this adapter.
    if (!device.shaderFloat16Enabled || !device.subgroupSizeControlEnabled ||
        !device.shaderStorageImageWriteWithoutFormatEnabled || !device.synchronization2Enabled)
        return false;
    std::vector<wchar_t> exe(32768);
    DWORD count = GetModuleFileNameW(nullptr, exe.data(), static_cast<DWORD>(exe.size()));
    if (!count || count >= exe.size()) return false;
    const auto dll = std::filesystem::path(exe.data()).parent_path() / L"amd_fidelityfx_upscaler_vk.dll";
    impl->module = LoadLibraryExW(dll.c_str(), nullptr,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if (!impl->module) return false;
    impl->create = reinterpret_cast<PfnFfxCreateContext>(GetProcAddress(impl->module, "ffxCreateContext"));
    impl->destroy = reinterpret_cast<PfnFfxDestroyContext>(GetProcAddress(impl->module, "ffxDestroyContext"));
    impl->query = reinterpret_cast<PfnFfxQuery>(GetProcAddress(impl->module, "ffxQuery"));
    impl->dispatch = reinterpret_cast<PfnFfxDispatch>(GetProcAddress(impl->module, "ffxDispatch"));
    if (!impl->create || !impl->destroy || !impl->query || !impl->dispatch) return false;
    VkDeviceContext vk_device{device.device, device.physicalDevice, device.getDeviceProcAddr};
    ffxQueryDescGetVersions versions{};
    versions.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
    versions.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    versions.device = &vk_device;
    uint64_t n = 0;
    versions.outputCount = &n;
    if (impl->query(nullptr, &versions.header) != FFX_API_RETURN_OK || !n || n > 128) return false;
    std::vector<uint64_t> ids(static_cast<size_t>(n));
    std::vector<const char*> names(static_cast<size_t>(n));
    versions.versionIds = ids.data();
    versions.versionNames = names.data();
    if (impl->query(nullptr, &versions.header) != FFX_API_RETURN_OK || n > ids.size()) return false;
    uint64_t id = 0;
    for (size_t i = 0; i < n; ++i) {
        if (names[i] && std::strcmp(names[i], "3.1.6") == 0) { id = ids[i]; break; }
    }
    if (!id) return false; // Never select FSR 4 or another version implicitly.
    ffxOverrideVersion override_version{};
    override_version.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
    override_version.versionId = id;
    ffxCreateContextDescUpscaleVersion api_version{};
    api_version.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE_VERSION;
    api_version.version = FFX_UPSCALER_VERSION;
    api_version.header.pNext = &override_version.header;
    ffxCreateBackendVKDesc backend{};
    backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
    backend.header.pNext = &api_version.header;
    backend.deviceContext = vk_device;
    ffxCreateContextDescUpscale desc{};
    desc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    desc.header.pNext = &backend.header;
    // The portable flags 0..7 have exactly the SDK meanings; reject unknown flags.
    if (info.flags & ~0xffu) return false;
    desc.flags = info.flags;
    desc.maxRenderSize = {info.maxRenderSize.width, info.maxRenderSize.height};
    desc.maxUpscaleSize = {info.maxOutputSize.width, info.maxOutputSize.height};
    ffxContext created = nullptr;
    if (impl->create(&created, &desc.header, nullptr) != FFX_API_RETURN_OK || !created) return false;
    impl->context = created;
    ffxQueryGetProviderVersion actual{};
    actual.header.type = FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION;
    if (impl->query(&impl->context, &actual.header) != FFX_API_RETURN_OK ||
        actual.versionId != id || !actual.versionName || std::strcmp(actual.versionName, "3.1.6") != 0)
        return false;
    return true;
#else
    (void)device; (void)info;
    return false;
#endif
}
#if defined(_WIN32)
namespace {
bool Resource(const FfxVkPortableImage& src, FfxApiResource& dst) {
    if (!src.image) return true;
    if (src.arrayLayers != 1 || src.mipCount != 1 || !src.extent.width || !src.extent.height) return false;
    VkImageCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = src.format;
    ci.extent = {src.extent.width, src.extent.height, 1};
    ci.mipLevels = src.mipCount;
    ci.arrayLayers = src.arrayLayers;
    ci.usage = src.usage;
    uint32_t state = 0;
    // Both states map to GENERAL in SDK 2.4. Its unregister step restores the initial state.
    if (src.state == FFX_VK_PORTABLE_RESOURCE_STATE_GENERIC_READ) state = FFX_API_RESOURCE_STATE_GENERIC_READ;
    else if (src.state == FFX_VK_PORTABLE_RESOURCE_STATE_UNORDERED_ACCESS) state = FFX_API_RESOURCE_STATE_UNORDERED_ACCESS;
    else return false;
    auto description = ffxApiGetImageResourceDescriptionVK(src.image, ci, 0);
    if (description.format == FFX_API_SURFACE_FORMAT_UNKNOWN) return false;
    dst = ffxApiGetResourceVK(reinterpret_cast<void*>(src.image), description, state);
    return true;
}
} // namespace
#endif
bool Fsr316::Record(const FfxVkPortableUpscaleDispatchInfo& info) {
#if defined(_WIN32)
    if (!impl->context) return false;
    ffxDispatchDescUpscale d{};
    d.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
    d.commandList = reinterpret_cast<void*>(info.commandBuffer);
    if (!Resource(info.color, d.color) || !Resource(info.depth, d.depth) ||
        !Resource(info.motionVectors, d.motionVectors) || !Resource(info.output, d.output) ||
        !Resource(info.exposure, d.exposure) || !Resource(info.reactiveMask, d.reactive) ||
        !Resource(info.transparencyAndCompositionMask, d.transparencyAndComposition)) return false;
    d.jitterOffset = {info.jitterOffset.x, info.jitterOffset.y};
    d.motionVectorScale = {info.motionVectorScale.x, info.motionVectorScale.y};
    d.renderSize = {info.renderSize.width, info.renderSize.height};
    d.upscaleSize = {info.outputSize.width, info.outputSize.height};
    d.enableSharpening = info.enableSharpening != VK_FALSE;
    d.sharpness = info.sharpness;
    d.frameTimeDelta = info.frameTimeMilliseconds;
    d.preExposure = info.preExposure;
    d.reset = info.reset != VK_FALSE;
    d.cameraNear = info.cameraNear;
    d.cameraFar = info.cameraFar;
    d.cameraFovAngleVertical = info.cameraVerticalFovRadians;
    d.viewSpaceToMetersFactor = info.viewSpaceToMeters;
    return impl->dispatch(&impl->context, &d.header) == FFX_API_RETURN_OK;
#else
    (void)info;
    return false;
#endif
}
} // namespace Vulkan
