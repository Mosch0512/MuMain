#include "Render/Renderer/GpuDeviceFeatures.h"

#include "Core/Utilities/Log/MuLogger.h"

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_properties.h>

#include <cstring>
#include <string>
#include <utility>
#include <vector>

// Vulkan's headers come with the Vulkan SDK (and a system's Vulkan development
// package); without them the feature report is left out.
#if __has_include(<vulkan/vulkan.h>)
#include <vulkan/vulkan.h>
#define MU_GPU_DEVICE_HAS_VULKAN_HEADERS 1
#endif
#include <SDL3/SDL_vulkan.h>

namespace Render
{
namespace
{
GpuDeviceFeatures s_current;

// From the full set down: what GPUs lack most often first. Mali has no
// shaderClipDistance; some GPUs have no depth clamping or anisotropy either.
constexpr GpuDeviceFeatures kFeatureSets[] = {
    GpuDeviceFeatures{},
    GpuDeviceFeatures{
        .depthClamp = false, .anisotropy = true, .clipDistance = false, .indirectDrawFirstInstance = false},
    GpuDeviceFeatures{
        .depthClamp = false, .anisotropy = false, .clipDistance = false, .indirectDrawFirstInstance = false},
};

SDL_GPUDevice* CreateWithFeatures(SDL_PropertiesID props, const GpuDeviceFeatures& features)
{
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN, features.depthClamp);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_ANISOTROPY_BOOLEAN, features.anisotropy);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_CLIP_DISTANCE_BOOLEAN, features.clipDistance);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_INDIRECT_DRAW_FIRST_INSTANCE_BOOLEAN,
                           features.indirectDrawFirstInstance);
    return SDL_CreateGPUDeviceWithProperties(props);
}
} // namespace

std::span<const GpuDeviceFeatures> GpuDeviceFeatureSets()
{
    return kFeatureSets;
}

SDL_GPUDevice* CreateGpuDevice(SDL_PropertiesID props)
{
    std::string fullSetError;
    for (const GpuDeviceFeatures& features : kFeatureSets)
    {
        if (SDL_GPUDevice* device = CreateWithFeatures(props, features))
        {
            s_current = features;
            if (!fullSetError.empty())
            {
                mu::log::Get("render")->warn("SDL_gpu -- device created with depth clamping {}, anisotropy {}, "
                                             "clip distance {}; with every feature it failed: {}",
                                             features.depthClamp ? "on" : "off", features.anisotropy ? "on" : "off",
                                             features.clipDistance ? "on" : "off", fullSetError);
            }
            return device;
        }
        if (fullSetError.empty())
        {
            fullSetError = SDL_GetError();
        }
    }
    return nullptr;
}

const GpuDeviceFeatures& CurrentGpuDeviceFeatures()
{
    return s_current;
}

bool GpuDeviceClipsDepth()
{
    return !s_current.depthClamp;
}

const char* NoClipVertexShader(const char* name)
{
    // The vertex shaders that write SV_ClipDistance, each with its copy without it.
    static constexpr std::pair<const char*, const char*> kNoClipCopies[] = {
        {"basic_textured", "basic_textured_noclip"},
        {"skinned_textured", "skinned_textured_noclip"},
        {"skinned_weighted", "skinned_weighted_noclip"},
        {"skinned_shadow", "skinned_shadow_noclip"},
        {"skinned_weighted_shadow", "skinned_weighted_shadow_noclip"},
        {"world_lit", "world_lit_noclip"},
    };
    for (const auto& [shader, noClip] : kNoClipCopies)
    {
        if (std::strcmp(name, shader) == 0)
        {
            return noClip;
        }
    }
    return nullptr;
}

const char* VertexShaderAsset(const char* name)
{
    const char* noClip = s_current.clipDistance ? nullptr : NoClipVertexShader(name);
    return noClip != nullptr ? noClip : name;
}

#if defined(MU_GPU_DEVICE_HAS_VULKAN_HEADERS)
namespace
{
template <typename Function>
Function GetVulkanFunction(PFN_vkGetInstanceProcAddr getProc, VkInstance instance, const char* name)
{
    return reinterpret_cast<Function>(getProc(instance, name));
}

VkInstance CreateProbeInstance(PFN_vkGetInstanceProcAddr getProc)
{
    const auto createInstance = GetVulkanFunction<PFN_vkCreateInstance>(getProc, VK_NULL_HANDLE, "vkCreateInstance");
    if (createInstance == nullptr)
    {
        return VK_NULL_HANDLE;
    }

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.apiVersion = VK_API_VERSION_1_0;
    VkInstanceCreateInfo instanceInfo{};
    instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceInfo.pApplicationInfo = &appInfo;
    VkInstance instance = VK_NULL_HANDLE;
    if (createInstance(&instanceInfo, nullptr, &instance) != VK_SUCCESS)
    {
        return VK_NULL_HANDLE;
    }
    return instance;
}

// The Vulkan 1.0 features SDL_gpu checks (SDL_gpu_vulkan.c, IsDeviceSuitable) that a GPU lacks.
std::string ListMissingFeatures(const VkPhysicalDeviceFeatures& features)
{
    const std::pair<const char*, VkBool32> checked[] = {
        {"independentBlend", features.independentBlend},
        {"imageCubeArray", features.imageCubeArray},
        {"depthClamp", features.depthClamp},
        {"shaderClipDistance", features.shaderClipDistance},
        {"drawIndirectFirstInstance", features.drawIndirectFirstInstance},
        {"sampleRateShading", features.sampleRateShading},
        {"samplerAnisotropy", features.samplerAnisotropy},
    };
    std::string missing;
    for (const auto& [name, supported] : checked)
    {
        if (!supported)
        {
            missing += missing.empty() ? name : std::string(", ") + name;
        }
    }
    return missing;
}

std::string DescribeDevice(const VkPhysicalDeviceProperties& properties, const VkPhysicalDeviceFeatures& features)
{
    const std::string missing = ListMissingFeatures(features);
    return std::string(properties.deviceName) + " (Vulkan " +
           std::to_string(VK_API_VERSION_MAJOR(properties.apiVersion)) + "." +
           std::to_string(VK_API_VERSION_MINOR(properties.apiVersion)) +
           "): " + (missing.empty() ? "no feature missing" : "missing " + missing);
}

std::string DescribeDevices(PFN_vkGetInstanceProcAddr getProc, VkInstance instance)
{
    const auto enumerateDevices =
        GetVulkanFunction<PFN_vkEnumeratePhysicalDevices>(getProc, instance, "vkEnumeratePhysicalDevices");
    const auto getFeatures =
        GetVulkanFunction<PFN_vkGetPhysicalDeviceFeatures>(getProc, instance, "vkGetPhysicalDeviceFeatures");
    const auto getProperties =
        GetVulkanFunction<PFN_vkGetPhysicalDeviceProperties>(getProc, instance, "vkGetPhysicalDeviceProperties");
    std::uint32_t count = 0;
    if (enumerateDevices == nullptr || getFeatures == nullptr || getProperties == nullptr ||
        enumerateDevices(instance, &count, nullptr) != VK_SUCCESS)
    {
        return {};
    }

    std::vector<VkPhysicalDevice> devices(count);
    enumerateDevices(instance, &count, devices.data());
    std::string report;
    for (VkPhysicalDevice physicalDevice : devices)
    {
        VkPhysicalDeviceFeatures features{};
        getFeatures(physicalDevice, &features);
        VkPhysicalDeviceProperties properties{};
        getProperties(physicalDevice, &properties);
        report += report.empty() ? "" : "; ";
        report += DescribeDevice(properties, features);
    }
    return report;
}
} // namespace
#endif

std::string DescribeMissingVulkanFeatures()
{
#if defined(MU_GPU_DEVICE_HAS_VULKAN_HEADERS)
    if (!SDL_Vulkan_LoadLibrary(nullptr))
    {
        return {};
    }
    const auto getProc = reinterpret_cast<PFN_vkGetInstanceProcAddr>(SDL_Vulkan_GetVkGetInstanceProcAddr());
    const VkInstance instance = getProc != nullptr ? CreateProbeInstance(getProc) : VK_NULL_HANDLE;
    std::string report;
    if (instance != VK_NULL_HANDLE)
    {
        report = DescribeDevices(getProc, instance);
        const auto destroyInstance = GetVulkanFunction<PFN_vkDestroyInstance>(getProc, instance, "vkDestroyInstance");
        if (destroyInstance != nullptr)
        {
            destroyInstance(instance, nullptr);
        }
    }
    SDL_Vulkan_UnloadLibrary();
    return report;
#else
    return {};
#endif
}
} // namespace Render
