#include "SdlGpuDevice.h"

#include "Core/Utilities/Log/MuLogger.h"

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_properties.h>

#include <cstring>
#include <string>
#include <utility>


namespace Render::GpuDevice
{
namespace
{
Features s_current;

// From the full set down: what GPUs lack most often first. Mali has no
// shaderClipDistance; some GPUs have no depth clamping or anisotropy either.
constexpr Features kFeatureSets[] = {
    Features{},
    Features{.depthClamp = false, .anisotropy = true, .clipDistance = false, .indirectDrawFirstInstance = false},
    Features{.depthClamp = false, .anisotropy = false, .clipDistance = false, .indirectDrawFirstInstance = false},
};

SDL_GPUDevice* CreateWithFeatures(SDL_PropertiesID props, const Features& features)
{
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN, features.depthClamp);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_ANISOTROPY_BOOLEAN, features.anisotropy);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_CLIP_DISTANCE_BOOLEAN, features.clipDistance);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_INDIRECT_DRAW_FIRST_INSTANCE_BOOLEAN,
                           features.indirectDrawFirstInstance);
    return SDL_CreateGPUDeviceWithProperties(props);
}
} // namespace

std::span<const Features> FeatureSets()
{
    return kFeatureSets;
}

SDL_GPUDevice* Create(SDL_PropertiesID props)
{
    std::string fullSetError;
    for (const Features& features : kFeatureSets)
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

const Features& Current()
{
    return s_current;
}

bool ClipsDepth()
{
    return !s_current.depthClamp;
}

const char* NoClipCopy(const char* name)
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
    const char* noClip = s_current.clipDistance ? nullptr : NoClipCopy(name);
    return noClip != nullptr ? noClip : name;
}
} // namespace Render::GpuDevice
