#include "vkBillboardCloud.h"
#include "vkScenePlayer.h"

#include <string.h>

namespace mutalisk
{

namespace
{
  // the rigid scene vertex with a colour, see gpu_mesh
struct Vertex
{
    Vec3 position;
    Vec3 normal;
    uint32_t color;
    TexCoord uv;
};
size_t const VerticesPerBillboard = 4;

Vec3 combine(Vec3 const &center, Vec3 const &across, float acrossSign, Vec3 const &upwards, float upSign)
{
    Vec3 corner;
    corner.x = center.x + across.x * acrossSign + upwards.x * upSign;
    corner.y = center.y + across.y * acrossSign + upwards.y * upSign;
    corner.z = center.z + across.z * acrossSign + upwards.z * upSign;
    return corner;
}

std::vector<uint32_t> billboardIndices(size_t count)
{
    // counter clockwise on screen, the scene pipelines cull clockwise faces
    uint32_t const corners[] = {0, 2, 3, 0, 3, 1};
    std::vector<uint32_t> indices;
    indices.reserve(count * 6);
    for (size_t billboard = 0; billboard < count; ++billboard)
    {
        for (size_t corner = 0; corner < 6; ++corner)
        {
            indices.push_back(static_cast<uint32_t>(billboard * VerticesPerBillboard) + corners[corner]);
        }
    }
    return indices;
}

vulkan::VertexLayout coloredVertexLayout()
{
    vulkan::VertexLayout layout;
    layout.strides[0] = sizeof(Vertex);
    vulkan::VertexAttribute const attributes[] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)},
        {2, 0, VK_FORMAT_B8G8R8A8_UNORM, offsetof(Vertex, color)},
        {3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, uv)},
    };
    layout.attributes.assign(attributes, attributes + 4);
    return layout;
}
} // namespace

Billboard::Billboard() : color(0xffffffff), halfSize(0.0f)
{
    Vec3_setXYZ(&center, 0.0f, 0.0f, 0.0f);
    Vec3_setXYZ(&normal, 0.0f, 1.0f, 0.0f);
    uvTopLeft.u = uvTopLeft.v = 0.0f;
    uvBottomRight.u = uvBottomRight.v = 1.0f;
}

BillboardCloud::BillboardCloud(vulkan::Device const &device, vulkan::FrameLoop &frames, std::vector<Billboard> const &billboards)
    : mBillboards(billboards), mVertices(billboards.size() * VerticesPerBillboard * sizeof(Vertex)), mLayout(coloredVertexLayout())
{
    std::vector<uint32_t> const indices = billboardIndices(mBillboards.size());
    mIndices.reset(vulkan::Buffer::createFilled(
        device, frames, indices.data(), (std::max)(indices.size(), size_t(1)) * sizeof(uint32_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT));
    Vec3 right, up;
    Vec3_setXYZ(&right, 1.0f, 0.0f, 0.0f);
    Vec3_setXYZ(&up, 0.0f, 1.0f, 0.0f);
    orientTowards(right, up);
}

void BillboardCloud::orientTowards(Vec3 const &right, Vec3 const &up)
{
    Vertex *vertex = reinterpret_cast<Vertex *>(mVertices.data());
    for (size_t q = 0; q < mBillboards.size(); ++q)
    {
        Billboard const &billboard = mBillboards[q];
        Vec3 across, upwards;
        Vec3_scale(&across, const_cast<Vec3 *>(&right), billboard.halfSize);
        Vec3_scale(&upwards, const_cast<Vec3 *>(&up), billboard.halfSize);
        TexCoord const &topLeft = billboard.uvTopLeft;
        TexCoord const &bottomRight = billboard.uvBottomRight;
        TexCoord const topRight = {bottomRight.u, topLeft.v};
        TexCoord const bottomLeft = {topLeft.u, bottomRight.v};

        Vertex const corners[VerticesPerBillboard] = {
            {combine(billboard.center, across, -1.0f, upwards, 1.0f), billboard.normal, billboard.color, topLeft},
            {combine(billboard.center, across, 1.0f, upwards, 1.0f), billboard.normal, billboard.color, topRight},
            {combine(billboard.center, across, -1.0f, upwards, -1.0f), billboard.normal, billboard.color, bottomLeft},
            {combine(billboard.center, across, 1.0f, upwards, -1.0f), billboard.normal, billboard.color, bottomRight},
        };
        memcpy(vertex, corners, sizeof(corners));
        vertex += VerticesPerBillboard;
    }
}

} // namespace mutalisk
