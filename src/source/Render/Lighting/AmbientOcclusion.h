// AmbientOcclusion.h: the scene's screen-space ambient occlusion, a frame extension: a pass after the scene marches
// the scene depth into a texture (mu::SdlGpuAmbientOcclusion) that the composite multiplies into the scene.
#pragma once

#include "Render/PostProcessing/RenderScale.h"
#include "Render/Renderer/FrameExtension.h"

namespace Render::Lighting::AmbientOcclusion
{

// The player's setting and the look's values.
struct Look
{
    float strength = 0.0f; // how much it darkens; 0: none
    float radius = 60.0f;  // how far it looks, in world units

    friend bool operator==(const Look&, const Look&) = default;
};

// The look a frame draws with, and the one submitted for the next, which takes over at Swap (between frames).
class LookLatch
{
public:
    void Submit(const Look& look)
    {
        m_next = look;
    }
    void Swap()
    {
        m_current = m_next;
    }
    [[nodiscard]] const Look& Current() const
    {
        return m_current;
    }

private:
    Look m_current;
    Look m_next;
};

// Whether `frame` draws it: with the look composited, the scene shown, a strength, the scene depth drawable and its
// pipelines `available`.
[[nodiscard]] bool DrawsFor(const mu::FrameDescription& frame, const Look& look, bool available);
// What a frame that `draws` it needs: the scene depth, and the bloom source the composite's occlusion fades on.
[[nodiscard]] mu::FrameNeeds NeedsFor(bool draws);
// Whether its targets still count as failed to allocate at `size` for a frame that `draws` it: a failure at
// `failedSize` stands until the size changes or a frame stops drawing it, so either tries again.
[[nodiscard]] bool StaysUnallocatable(bool unallocatable, Render::PostProcessing::FrameSize failedSize,
                                      Render::PostProcessing::FrameSize size, bool draws);

// Takes over from the next frame on.
void SetLook(const Look& look);

} // namespace Render::Lighting::AmbientOcclusion
