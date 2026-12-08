#include <doctest.h>

#include "Render/Renderer/GpuDeviceFeatures.h"

#include <string>
#include <string_view>

TEST_CASE("The device's feature sets go from the full set down [render][gpu_device]")
{
    const auto sets = Render::GpuDeviceFeatureSets();
    REQUIRE(sets.size() >= 2);
    const Render::GpuDeviceFeatures& full = sets.front();
    CHECK(full.depthClamp);
    CHECK(full.anisotropy);
    CHECK(full.clipDistance);
    CHECK(full.indirectDrawFirstInstance);

    for (std::size_t i = 1; i < sets.size(); ++i)
    {
        const Render::GpuDeviceFeatures& previous = sets[i - 1];
        const Render::GpuDeviceFeatures& set = sets[i];
        // Each set asks for no feature the one before it left out.
        CHECK((previous.depthClamp || !set.depthClamp));
        CHECK((previous.anisotropy || !set.anisotropy));
        CHECK((previous.clipDistance || !set.clipDistance));
        CHECK((previous.indirectDrawFirstInstance || !set.indirectDrawFirstInstance));
    }
    // Without clip distances the near plane comes from depth clipping, so depth clamping is off too.
    for (const Render::GpuDeviceFeatures& set : sets)
        CHECK((set.clipDistance || !set.depthClamp));
}

TEST_CASE("A vertex shader that writes clip distances has a *_noclip copy [render][gpu_device]")
{
    for (const std::string_view name :
         {"basic_textured", "skinned_textured", "skinned_weighted", "skinned_shadow", "skinned_weighted_shadow",
          "world_lit"})
    {
        const char* copy = Render::NoClipVertexShader(std::string(name).c_str());
        REQUIRE(copy != nullptr);
        CHECK(std::string_view(copy) == std::string(name) + "_noclip");
    }
    CHECK(Render::NoClipVertexShader("basic_colored") == nullptr);
    CHECK(Render::NoClipVertexShader("post_fullscreen") == nullptr);
    CHECK(Render::NoClipVertexShader("") == nullptr);
}

TEST_CASE("The full feature set loads each shader under its own name [render][gpu_device]")
{
    // Before any device is created the current features are the full set.
    CHECK(std::string_view(Render::VertexShaderAsset("world_lit")) == "world_lit");
    CHECK(std::string_view(Render::VertexShaderAsset("basic_colored")) == "basic_colored");
    CHECK_FALSE(Render::GpuDeviceClipsDepth());
}
