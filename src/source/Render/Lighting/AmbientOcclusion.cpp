#include "stdafx.h"

#include "Render/Lighting/AmbientOcclusion.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Render/Renderer/FrameDescription.h"
#include "Render/Renderer/SdlGpuAmbientOcclusion.h"

#include <SDL3/SDL_gpu.h>

#include <cstring>

namespace Render::Lighting::AmbientOcclusion
{

namespace
{
LookLatch s_look;
bool s_available = false;
// The targets could not be made at this scene size: nothing is asked or drawn until the size or the plan changes.
bool s_unallocatable = false;
Render::PostProcessing::FrameSize s_unallocatableSize;

class Extension final : public mu::FrameExtension
{
public:
    [[nodiscard]] mu::FrameNeeds Needs(const mu::FrameDescription& frame) const override
    {
        return s_unallocatable ? mu::FrameNeeds{} : NeedsFor(DrawsFor(frame, s_look.Current(), s_available));
    }

    void CreateResources(const mu::FrameResourceContext& context) override
    {
        using mu::ShaderStage;
        const mu::SdlGpuAmbientOcclusionShaders shaders{
            context.shaders.Load("post_fullscreen", ShaderStage::Vertex, 0u, 0u),
            context.shaders.Load("post_ao", ShaderStage::Fragment, 1u, 1u),
            context.shaders.Load("post_ao_blur", ShaderStage::Fragment, 2u, 1u),
            context.shaders.Load("post_ao_upsample", ShaderStage::Fragment, 2u, 1u)};
        s_available = m_occlusion.CreatePipelines(context.device, shaders);
        s_unallocatable = false;
        for (SDL_GPUShader* shader : {shaders.fullscreenVertex, shaders.occlusion, shaders.blur, shaders.upsample})
        {
            if (shader)
            {
                SDL_ReleaseGPUShader(context.device, shader);
            }
        }
    }

    void ReleaseResources() override
    {
        m_occlusion.Release();
        s_available = false;
    }

    void RenderAfterScene(mu::FramePassContext& context) override
    {
        const Look look = s_look.Current();
        s_look.Swap();
        const Render::PostProcessing::FrameSize size{context.sceneWidth, context.sceneHeight};
        const bool draws = DrawsFor(context.frame, look, s_available);
        s_unallocatable = StaysUnallocatable(s_unallocatable, s_unallocatableSize, size, draws);
        if (!draws || s_unallocatable || !context.sceneDepth)
        {
            m_occlusion.ReleaseTargets();
            return;
        }
        if (!m_occlusion.EnsureTargets({size.width, size.height}))
        {
            s_unallocatable = true;
            s_unallocatableSize = size;
            mu::log::Get("render")->warn("SDL_gpu -- ambient occlusion off until the settings or the window change");
            return;
        }
        float projection[16];
        std::memcpy(projection, context.camera.projection.data(), sizeof(projection));
        context.compositeLayers.FillOcclusion(m_occlusion.Render(context.commandBuffer, context.sceneDepth,
                                                                 {size.width, size.height}, projection, look.radius),
                                              look.strength);
    }

    void FrameWithoutScene() override
    {
        s_look.Swap();
        m_occlusion.ReleaseTargets();
    }

private:
    mu::SdlGpuAmbientOcclusion m_occlusion;
};

Extension s_extension;
// Main links MuClient as a whole archive, so this file is kept and registers itself at startup.
const bool s_registered = (mu::RegisterFrameExtension(&s_extension), true);
} // namespace

void SetLook(const Look& look)
{
    s_look.Submit(look);
}

} // namespace Render::Lighting::AmbientOcclusion
