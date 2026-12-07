#include "Render/Lighting/AmbientOcclusion.h"

#include "Render/Renderer/FrameDescription.h"
#include "Render/Renderer/MuRenderer.h"

namespace Render::Lighting::AmbientOcclusion
{

bool DrawsFor(const mu::FrameDescription& frame, const Look& look, bool available)
{
    // The bloom views take no occlusion; the occlusion view shows it.
    const bool shown = frame.view == mu::PostProcessingView::Scene || frame.view == mu::PostProcessingView::Occlusion;
    return available && frame.postProcessed && frame.compositeLook && frame.sceneDepthAvailable && shown &&
           look.strength > 0.0f;
}

mu::FrameNeeds NeedsFor(bool draws)
{
    return {.sceneDepth = draws, .bloomSource = draws};
}

bool StaysUnallocatable(bool unallocatable, Render::PostProcessing::FrameSize failedSize,
                        Render::PostProcessing::FrameSize size, bool draws)
{
    return unallocatable && draws && size == failedSize;
}

} // namespace Render::Lighting::AmbientOcclusion
