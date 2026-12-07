#include <doctest.h>

#include "Render/Renderer/SdlGpuDevice.h"

#include <string>
#include <string_view>

TEST_CASE("The device's feature sets go from the full set down [render][gpu_device]")
{
    const auto sets = Render::GpuDevice::FeatureSets();
    REQUIRE(sets.size() >= 2);
    const Render::GpuDevice::Features& full = sets.front();
    CHECK(full.depthClamp);
    CHECK(full.anisotropy);
    CHECK(full.clipDistance);
    CHECK(full.indirectDrawFirstInstance);

    for (std::size_t i = 1; i < sets.size(); ++i)
    {
        const Render::GpuDevice::Features& previous = sets[i - 1];
        const Render::GpuDevice::Features& set = sets[i];
        // Each set asks for no feature the one before it left out.
        CHECK((previous.depthClamp || !set.depthClamp));
        CHECK((previous.anisotropy || !set.anisotropy));
        CHECK((previous.clipDistance || !set.clipDistance));
        CHECK((previous.indirectDrawFirstInstance || !set.indirectDrawFirstInstance));
    }
    // Without clip distances the near plane comes from depth clipping, so depth clamping is off too.
    for (const Render::GpuDevice::Features& set : sets)
        CHECK((set.clipDistance || !set.depthClamp));
}

TEST_CASE("A vertex shader that writes clip distances has a *_noclip copy [render][gpu_device]")
{
    for (const std::string_view name :
         {"basic_textured", "skinned_textured", "skinned_weighted", "skinned_shadow", "skinned_weighted_shadow",
          "world_lit"})
    {
        const char* copy = Render::GpuDevice::NoClipCopy(std::string(name).c_str());
        REQUIRE(copy != nullptr);
        CHECK(std::string_view(copy) == std::string(name) + "_noclip");
    }
    CHECK(Render::GpuDevice::NoClipCopy("basic_colored") == nullptr);
    CHECK(Render::GpuDevice::NoClipCopy("post_fullscreen") == nullptr);
    CHECK(Render::GpuDevice::NoClipCopy("") == nullptr);
}

TEST_CASE("The full feature set loads each shader under its own name [render][gpu_device]")
{
    // Before any device is created the current features are the full set.
    CHECK(std::string_view(Render::GpuDevice::VertexShaderAsset("world_lit")) == "world_lit");
    CHECK(std::string_view(Render::GpuDevice::VertexShaderAsset("basic_colored")) == "basic_colored");
    CHECK_FALSE(Render::GpuDevice::ClipsDepth());
}
