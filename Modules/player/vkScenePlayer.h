#ifndef MUTALISK_PLAYER__VK_SCENE_PLAYER_H_
#define MUTALISK_PLAYER__VK_SCENE_PLAYER_H_

#include "cfg.h"
#include <memory>
#include <vector>

#include <Base/Math/Mat44.hpp>
#include <Modules/mutalisk/mutalisk.h>
#include <Modules/vulkan/Buffer.h>
#include <Modules/vulkan/FrameArena.h>
#include <Modules/vulkan/FrameLoop.h>
#include <Modules/vulkan/Program.h>
#include <Modules/vulkan/Texture.h>

#include "vkBillboardCloud.h"
#include "Animators.h"
#include "AnimatorAlgos.h"
#include "ScenePlayer.h"

namespace mutalisk
{

class TextureStreamer;
struct TextureJob;

// What every scene draws with: the scene shader, its samplers and stand-ins for missing textures and vertex colours.
class SceneGraphics
{
  public:
    SceneGraphics(vulkan::Device const &device, vulkan::FrameLoop &frames, vulkan::TargetFormat const &target);
    ~SceneGraphics();

    vulkan::Program &program()
    {
        return *mProgram;
    }
    VkSampler sampler(bool repeatU, bool repeatV, bool fullSizeOnly) const
    {
        return mSamplers[(repeatU ? 1 : 0) + (repeatV ? 2 : 0) + (fullSizeOnly ? 4 : 0)];
    }
    vulkan::Texture const &whiteTexture() const
    {
        return *mWhiteTexture;
    }
  // one white ARGB colour, read with stride 0 by meshes without vertex colours
    VkBuffer whiteColor() const
    {
        return mWhiteColor->handle();
    }

  private:
    SceneGraphics(SceneGraphics const &);
    SceneGraphics &operator=(SceneGraphics const &);

    VkDevice mDevice;
    std::unique_ptr<vulkan::Program> mProgram;
    VkSampler mSamplers[8];
    std::unique_ptr<vulkan::Texture> mWhiteTexture;
    std::unique_ptr<vulkan::Buffer> mWhiteColor;
};

struct RenderContext
{
    vulkan::Device const *device;
    vulkan::FrameLoop *frames;
    vulkan::FrameArena *arena;
    SceneGraphics *graphics;
    TextureStreamer *textures;
  // the commands of the frame being recorded, inside its rendering
    VkCommandBuffer commands;
    VkExtent2D targetSize;

    Mat44 viewMatrix;
    Mat44 projMatrix;
    Mat44 viewProjMatrix;

    float znear;
    float zfar;

  // when set, the scene is rendered as seen in this mirror, reversed and only where the mirror marked the stencil
    Mat34 *cameraReflection;

    RenderContext();
};

struct RenderableMesh
{
    RenderableMesh(mutalisk::data::mesh const &blueprint) : mBlueprint(blueprint), mIndexType(VK_INDEX_TYPE_UINT16)
    {
    }
    ~RenderableMesh();

    mutalisk::data::mesh const &mBlueprint;
    std::unique_ptr<vulkan::Buffer> mVertices;
    std::unique_ptr<vulkan::Buffer> mIndices;
    VkIndexType mIndexType;
    vulkan::VertexLayout mLayout;
  // the vertices of a skinned mesh as the bones moved them this frame, empty for rigid meshes
    std::vector<uint8_t> mSkinnedVertices;
  // when present these are drawn instead of the mesh
    std::auto_ptr<BillboardCloud> mBillboards;

  private:
    RenderableMesh(RenderableMesh const &c);
    RenderableMesh &operator=(RenderableMesh const &c);
};

struct RenderableTexture
{
};

struct VulkanRenderableScene : public RenderableScene
{
    VulkanRenderableScene(mutalisk::data::scene const &blueprint) : RenderableScene(blueprint), mTexturesLoaded(false)
    {
    }

    struct NativeSharedResources
    {
    // empty until the TextureStreamer makes them
        std::vector<std::unique_ptr<vulkan::Texture>> textures;
    };

    NativeSharedResources mNativeResources;
  // the files of the textures, and their reading while it goes on (TextureStreamer)
    std::vector<std::string> mTexturePaths;
    std::shared_ptr<TextureJob> mTextureJob;
    bool mTexturesLoaded;
};

std::auto_ptr<VulkanRenderableScene> prepare(RenderContext &rc, mutalisk::data::scene const &data);
std::auto_ptr<RenderableMesh> prepare(RenderContext &rc, mutalisk::data::mesh const &data);
void update(VulkanRenderableScene &scene, float deltaTime);
void process(VulkanRenderableScene &scene);
// screen axes of the scene camera, expressed in the object space of an actor
void screenAxes(VulkanRenderableScene const &scene, size_t actor, Vec3 &right, Vec3 &up);
void render(RenderContext &rc, VulkanRenderableScene const &scene, int maxActors = -1);

// clears the colour of the target being drawn to black, the depth to the far plane; the stencil is left as it is
void clearTarget(RenderContext &rc, bool color, bool depth);
// the viewport of the target with y up, so the clockwise winding and coordinates of the scenes hold
void setFlippedViewport(VkCommandBuffer commands, VkExtent2D extent);

// the vertex layout the scene shader reads a mesh with
vulkan::VertexLayout sceneVertexLayout(mutalisk::data::mesh const &mesh);

} // namespace mutalisk

#endif // MUTALISK_PLAYER__VK_SCENE_PLAYER_H_
