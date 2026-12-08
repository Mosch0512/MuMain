// world_lit.vert.hlsl without SV_ClipDistance, for GPUs without Vulkan's shaderClipDistance
// (Mali). Their pipelines clip depth in hardware instead (GpuDeviceFeatures.h).
#define MU_NO_CLIP_DISTANCE 1
#include "world_lit.vert.hlsl"
