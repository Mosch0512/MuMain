// skinned_weighted_shadow.vert.hlsl without SV_ClipDistance, for GPUs without Vulkan's shaderClipDistance
// (Mali). Their pipelines clip depth in hardware instead (GpuDeviceFeatures.h).
#define MU_NO_CLIP_DISTANCE 1
#include "skinned_weighted_shadow.vert.hlsl"
