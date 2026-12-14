#ifndef MUTALISK_VULKAN_DRAW_STATE_H_
#define MUTALISK_VULKAN_DRAW_STATE_H_

#include <vulkan/vulkan.h>
#include <vector>

namespace mutalisk
{
namespace vulkan
{
  // the fixed function state a draw needs, in the terms the effects describe it in
struct DrawState
{
    enum Cull
    {
        CullNone,
        CullClockwise,
        CullCounterClockwise
    };
    enum Stencil
    {
        StencilOff,
        StencilMark,
        StencilTestMarked
    };

    bool blend;
    VkBlendFactor sourceBlend;
    VkBlendFactor destinationBlend;
    Cull cull;
    bool colorWrite;
    bool depthTest;
    bool depthWrite;
    bool depthEqual;
    Stencil stencil;
    VkPrimitiveTopology topology;

    DrawState();
    bool operator<(DrawState const &other) const;
};

struct VertexAttribute
{
    uint32_t location;
    uint32_t binding;
    VkFormat format;
    uint32_t offset;
};

  // up to two vertex buffers, a binding with stride 0 repeats its first vertex
struct VertexLayout
{
    uint32_t strides[2];
    uint32_t bindingCount;
    std::vector<VertexAttribute> attributes;

    VertexLayout();
    bool operator<(VertexLayout const &other) const;
};

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_DRAW_STATE_H_
