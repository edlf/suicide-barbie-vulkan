#include "DrawState.h"

#include <algorithm>
#include <tuple>

namespace mutalisk
{
namespace vulkan
{

namespace
{
bool lessAttribute(VertexAttribute const &a, VertexAttribute const &b)
{
    return std::tie(a.location, a.binding, a.format, a.offset) < std::tie(b.location, b.binding, b.format, b.offset);
}
} // namespace

DrawState::DrawState()
    : blend(false), sourceBlend(VK_BLEND_FACTOR_ONE), destinationBlend(VK_BLEND_FACTOR_ZERO), cull(CullClockwise), colorWrite(true), depthTest(true),
      depthWrite(true), depthEqual(false), stencil(StencilOff), topology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
{
}

bool DrawState::operator<(DrawState const &o) const
{
    return std::tie(blend, sourceBlend, destinationBlend, cull, colorWrite, depthTest, depthWrite, depthEqual, stencil, topology) <
           std::tie(o.blend, o.sourceBlend, o.destinationBlend, o.cull, o.colorWrite, o.depthTest, o.depthWrite, o.depthEqual, o.stencil, o.topology);
}

VertexLayout::VertexLayout() : bindingCount(1)
{
    strides[0] = strides[1] = 0;
}

bool VertexLayout::operator<(VertexLayout const &o) const
{
    if (std::tie(strides[0], strides[1], bindingCount) != std::tie(o.strides[0], o.strides[1], o.bindingCount))
    {
        return std::tie(strides[0], strides[1], bindingCount) < std::tie(o.strides[0], o.strides[1], o.bindingCount);
    }
    return std::lexicographical_compare(attributes.begin(), attributes.end(), o.attributes.begin(), o.attributes.end(), lessAttribute);
}

} // namespace vulkan
} // namespace mutalisk
