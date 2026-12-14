#ifndef MUTALISK_PLAYER__VK_BILLBOARD_CLOUD_H_
#define MUTALISK_PLAYER__VK_BILLBOARD_CLOUD_H_

#include <Base/Math/Lin.hpp>
#include <Modules/vulkan/Buffer.h>
#include <Modules/vulkan/Program.h>
#include <memory>
#include <stdint.h>
#include <vector>

namespace mutalisk
{

namespace vulkan
{
class FrameLoop;
}

struct TexCoord
{
    float u, v;
};

struct Billboard
{
    Vec3 center;
    Vec3 normal;
    uint32_t color;          // ARGB: blue in the lowest byte
    TexCoord uvTopLeft;
    TexCoord uvBottomRight;
    float halfSize;          // zero hides the billboard

    Billboard();
};

// Camera facing quads which replace the triangles of a mesh, the PSP drew these as GU sprites.
// The vertices change whenever the camera turns, they are handed to the GPU with every draw.
class BillboardCloud
{
  public:
    BillboardCloud(vulkan::Device const &device, vulkan::FrameLoop &frames, std::vector<Billboard> const &billboards);

    std::vector<Billboard> &billboards()
    {
        return mBillboards;
    }
  // right and up are the screen axes in the object space of the mesh
    void orientTowards(Vec3 const &right, Vec3 const &up);

    std::vector<uint8_t> const &vertices() const
    {
        return mVertices;
    }
    VkBuffer indices() const
    {
        return mIndices->handle();
    }
    uint32_t indexCount() const
    {
        return static_cast<uint32_t>(mBillboards.size() * 6);
    }
  // the layout of the scene meshes with vertex colours
    vulkan::VertexLayout const &layout() const
    {
        return mLayout;
    }

  private:
    std::vector<Billboard> mBillboards;
    std::vector<uint8_t> mVertices;
    std::unique_ptr<vulkan::Buffer> mIndices;
    vulkan::VertexLayout mLayout;
};

} // namespace mutalisk

#endif // MUTALISK_PLAYER__VK_BILLBOARD_CLOUD_H_
