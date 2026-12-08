#pragma once

// Creates the SDL_gpu device from the properties GpuDevice.h fills, and what the device it made lacks.
// SDL turns a GPU down unless it has every optional feature SDL enables by default; some GPUs lack one
// (Mali has no shaderClipDistance), so later attempts leave out the ones the renderer can do without.
// Kept apart from GpuDevice.cpp, which builds with SDL alone (gpu_shader_formats_tests): this one logs and asks Vulkan.

#include <SDL3/SDL_properties.h>

#include <span>
#include <string>

struct SDL_GPUDevice;

namespace Render
{
struct GpuDeviceFeatures
{
    // Off: pipelines must clip depth (rasterizer_state.enable_depth_clip).
    bool depthClamp = true;
    // Off: samplers must not enable anisotropy.
    bool anisotropy = true;
    // Off: the *_noclip vertex shaders, and depthClamp is off too, since their
    // near clip comes from the hardware's depth clipping.
    bool clipDistance = true;
    // Off: no indirect draw may start past instance 0 (the renderer draws none).
    bool indirectDrawFirstInstance = true;
};

// The feature sets CreateGpuDevice tries, in order: the full set first, then smaller ones. A set without
// clip distances has no depth clamping either.
[[nodiscard]] std::span<const GpuDeviceFeatures> GpuDeviceFeatureSets();

// Creates the device from `props` (Render::FillGpuDeviceProperties), trying
// the full feature set, then smaller ones; each attempt overwrites the feature
// properties in `props`. nullptr when no GPU qualifies even with the smallest
// set; SDL_GetError() then says why.
SDL_GPUDevice* CreateGpuDevice(SDL_PropertiesID props);

// The features of the device CreateGpuDevice returned last.
const GpuDeviceFeatures& CurrentGpuDeviceFeatures();

// What every pipeline's rasterizer_state.enable_depth_clip is: true on a device without depth
// clamping (GpuDeviceFeatures::depthClamp), false (the clamp SDL_gpu's pipelines use by default) otherwise.
[[nodiscard]] bool GpuDeviceClipsDepth();

// The *_noclip copy of vertex shader `name` (src/shaders/<name>_noclip.vert.hlsl), which leaves out
// SV_ClipDistance, or nullptr for a shader that writes none.
[[nodiscard]] const char* NoClipVertexShader(const char* name);

// The vertex shader asset to load for `name` on the device CreateGpuDevice returned
// last: its NoClipVertexShader() when the device has no clip distances and the shader
// has one, else `name` itself.
const char* VertexShaderAsset(const char* name);

// Each Vulkan GPU here with the Vulkan 1.0 features SDL_gpu asks for that it lacks, joined by "; ",
// e.g. "Mali-G715 (Vulkan 1.3): missing depthClamp, shaderClipDistance". Empty when Vulkan can't be
// queried (no loader, or a build without Vulkan's headers).
std::string DescribeMissingVulkanFeatures();
} // namespace Render
