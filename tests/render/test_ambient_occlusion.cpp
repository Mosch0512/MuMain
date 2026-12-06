#include <doctest.h>

#include "Render/Lighting/AmbientOcclusion.h"
#include "Render/Renderer/FrameDescription.h"
#include "Render/Renderer/MuRenderer.h"

namespace
{
using Render::Lighting::AmbientOcclusion::DrawsFor;
using Render::Lighting::AmbientOcclusion::Look;
using Render::Lighting::AmbientOcclusion::LookLatch;
using Render::Lighting::AmbientOcclusion::NeedsFor;
using Render::Lighting::AmbientOcclusion::StaysUnallocatable;
using Render::PostProcessing::FrameSize;

mu::FrameDescription Composited()
{
    mu::FrameDescription frame;
    frame.postProcessed = true;
    frame.compositeLook = true;
    frame.sceneDepthAvailable = true;
    return frame;
}

constexpr Look kOn{.strength = 0.5f};
constexpr FrameSize kSize{1280u, 720u};
} // namespace

TEST_CASE("ambient occlusion is drawn only with the look composited and its pipelines [render][ambient_occlusion]")
{
    CHECK_FALSE(DrawsFor(mu::FrameDescription{}, kOn, true));

    const mu::FrameDescription frame = Composited();
    CHECK(DrawsFor(frame, kOn, true));
    CHECK_FALSE(DrawsFor(frame, kOn, false));
    CHECK_FALSE(DrawsFor(frame, Look{}, true));

    // A frame whose final passes alone take it composites no look.
    mu::FrameDescription finalPassesOnly = frame;
    finalPassesOnly.compositeLook = false;
    CHECK_FALSE(DrawsFor(finalPassesOnly, kOn, true));

    // The bloom views have no ambient occlusion; the occlusion view shows it.
    mu::FrameDescription bloomView = frame;
    bloomView.view = mu::PostProcessingView::Bloom;
    CHECK_FALSE(DrawsFor(bloomView, kOn, true));
    mu::FrameDescription occlusionView = frame;
    occlusionView.view = mu::PostProcessingView::Occlusion;
    CHECK(DrawsFor(occlusionView, kOn, true));
}

TEST_CASE("ambient occlusion needs the scene depth and the bloom source it fades on [render][ambient_occlusion]")
{
    CHECK(NeedsFor(true) == mu::FrameNeeds{.sceneDepth = true, .bloomSource = true});
    CHECK(NeedsFor(false) == mu::FrameNeeds{});
}

TEST_CASE("ambient occlusion that cannot be drawn leaves no bloom source behind [render][ambient_occlusion]")
{
    mu::FrameCapabilities capabilities;
    capabilities.window = kSize;
    capabilities.postProcessing = true;
    capabilities.bloom = true;
    capabilities.sceneDepth = false;
    mu::FrameRequest request;
    request.postProcessing = true;

    const mu::FrameDescription frame = mu::ResolveFrame(request, capabilities);
    CHECK_FALSE(frame.sceneDepthAvailable);
    const mu::FrameNeeds needs = NeedsFor(DrawsFor(frame, kOn, true));
    CHECK(needs == mu::FrameNeeds{});
    request.extensionSceneDepth = needs.sceneDepth;
    request.extensionBloomSource = needs.bloomSource;
    CHECK_FALSE(mu::ResolveFrame(request, capabilities).bloomSource);

    // With a drawable depth it asks for both.
    capabilities.sceneDepth = true;
    CHECK(NeedsFor(DrawsFor(mu::ResolveFrame(request, capabilities), kOn, true)) ==
          mu::FrameNeeds{.sceneDepth = true, .bloomSource = true});
}

TEST_CASE("a submitted look takes over only at the swap between frames [render][ambient_occlusion]")
{
    LookLatch latch;
    latch.Submit(kOn);
    CHECK(latch.Current() == Look{});
    latch.Swap();
    CHECK(latch.Current() == kOn);
    latch.Submit(Look{});
    CHECK(latch.Current() == kOn);
    latch.Swap();
    CHECK(latch.Current() == Look{});
}

TEST_CASE("a failed allocation is tried again once the size or the plan changes [render][ambient_occlusion]")
{
    CHECK_FALSE(StaysUnallocatable(false, kSize, kSize, true));
    CHECK(StaysUnallocatable(true, kSize, kSize, true));
    CHECK_FALSE(StaysUnallocatable(true, kSize, FrameSize{1920u, 1080u}, true));
    CHECK_FALSE(StaysUnallocatable(true, kSize, kSize, false));
}
