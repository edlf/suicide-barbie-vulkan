#include "vkScenePlayer.h"
#include "vkBillboardCloud.h"
#include "vkTextureStreamer.h"

#include <Modules/effects/all.h>
#include <Modules/effects/BaseEffect.h>
#include <Modules/effects/Library.h>
#include <Modules/vulkan/RenderTarget.h>

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace mutalisk
{
using namespace effects;

namespace
{
  // where the elements of a vertex are, in the order of the vertex format bits the meshes were written with
struct VertexOffsets
{
    uint32_t position;
    uint32_t weights;
    uint32_t boneIndices;
    uint32_t normal;
    uint32_t color;
    uint32_t texCoord;
    uint32_t stride;
};
uint32_t const Absent = ~0U;

VertexOffsets vertexOffsets(mutalisk::data::mesh const &mesh)
{
    typedef mutalisk::data::gpu_mesh Mesh;
    VertexOffsets o = {0, Absent, Absent, Absent, Absent, Absent, 0};
    uint32_t offset = 3 * sizeof(float);
    if (mesh.has(Mesh::vfPositionWeights5))
    {
        o.weights = offset;
        o.boneIndices = offset + 4 * sizeof(float);
        offset += 5 * sizeof(float);
    }
    if (mesh.has(Mesh::vfNormal))
    {
        o.normal = offset;
        offset += 3 * sizeof(float);
    }
    if (mesh.has(Mesh::vfColor))
    {
        o.color = offset;
        offset += sizeof(uint32_t);
    }
    if (mesh.has(Mesh::vfOneTexCoord))
    {
        o.texCoord = offset;
        offset += 2 * sizeof(float);
    }
    o.stride = offset;
    ASSERT(o.stride == mesh.vertexStride);
    return o;
}

VkSampler createSampler(VkDevice device, bool repeatU, bool repeatV, bool fullSizeOnly)
{
    VkSamplerCreateInfo info = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    info.magFilter = info.minFilter = VK_FILTER_LINEAR;
    info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    info.addressModeU = repeatU ? VK_SAMPLER_ADDRESS_MODE_REPEAT : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeV = repeatV ? VK_SAMPLER_ADDRESS_MODE_REPEAT : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.maxLod = fullSizeOnly ? 0.0f : VK_LOD_CLAMP_NONE;
    VkSampler sampler = VK_NULL_HANDLE;
    vulkan::check(vkCreateSampler(device, &info, 0, &sampler), "vkCreateSampler");
    return sampler;
}

  // the mutalisk transforms are 3x4 with the x and z axes swapped against the scene matrices
void toNative(Mat44 &worldMatrix, CTransform::t_matrix const &src)
{
    Mat44 const m = {{{src.Rot.Row[2].x, src.Rot.Row[1].x, src.Rot.Row[0].x, 0.0f},
                      {src.Rot.Row[2].y, src.Rot.Row[1].y, src.Rot.Row[0].y, 0.0f},
                      {src.Rot.Row[2].z, src.Rot.Row[1].z, src.Rot.Row[0].z, 0.0f},
                      {src.Move.z, src.Move.y, src.Move.x, 1.0f}}};
    worldMatrix = m;
}
void toNative(CTransform::t_matrix &worldMatrix, float const *worldMatrixData)
{
    worldMatrix = CTransform::t_matrix(worldMatrixData[8],
                                       worldMatrixData[4],
                                       worldMatrixData[0],
                                       worldMatrixData[9],
                                       worldMatrixData[5],
                                       worldMatrixData[1],
                                       worldMatrixData[10],
                                       worldMatrixData[6],
                                       worldMatrixData[2],
                                       worldMatrixData[14],
                                       worldMatrixData[13],
                                       worldMatrixData[12]);
}
void toNative(Mat44 &worldMatrix, float const *worldMatrixData)
{
    Mat44 const m = {{{worldMatrixData[8], worldMatrixData[4], worldMatrixData[0], 0},
                      {worldMatrixData[9], worldMatrixData[5], worldMatrixData[1], 0},
                      {worldMatrixData[10], worldMatrixData[6], worldMatrixData[2], 0},
                      {worldMatrixData[14], worldMatrixData[13], worldMatrixData[12], 1}}};
    worldMatrix = m;
}

Vec4 toNative(mutalisk::data::Vec4 const &src)
{
    Vec4 v = {src[0], src[1], src[2], src[3]};
    return v;
}

void toBlend(BaseEffect::Input::Surface &dst, mutalisk::data::shader_fixed::FrameBufferOp op)
{
    typedef mutalisk::data::shader_fixed Op;
    switch (op)
    {
    case Op::fboReplace:
        dst.srcBlend = VK_BLEND_FACTOR_ONE;
        dst.dstBlend = VK_BLEND_FACTOR_ZERO;
        break;
    case Op::fboAdd:
        dst.srcBlend = VK_BLEND_FACTOR_ONE;
        dst.dstBlend = VK_BLEND_FACTOR_ONE;
        break;
    // subtracting is not supported, multiplying is the closest match
    case Op::fboSub:
        dst.srcBlend = VK_BLEND_FACTOR_DST_COLOR;
        dst.dstBlend = VK_BLEND_FACTOR_ZERO;
        break;
    case Op::fboLerp:
        dst.srcBlend = VK_BLEND_FACTOR_SRC_ALPHA;
        dst.dstBlend = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        break;
    case Op::fboMul:
        dst.srcBlend = VK_BLEND_FACTOR_DST_COLOR;
        dst.dstBlend = VK_BLEND_FACTOR_ZERO;
        break;
    case Op::fboMadd:
        dst.srcBlend = VK_BLEND_FACTOR_SRC_ALPHA;
        dst.dstBlend = VK_BLEND_FACTOR_ONE;
        break;
    case Op::fboReject:
        dst.srcBlend = VK_BLEND_FACTOR_ZERO;
        dst.dstBlend = VK_BLEND_FACTOR_ONE;
        break;
    }
}

vulkan::Texture const *textureAt(VulkanRenderableScene const &scene, unsigned index)
{
    return (index != ~0U && index < scene.mNativeResources.textures.size()) ? scene.mNativeResources.textures[index].get() : 0;
}

void toNative(BaseEffect::Input::Surface &dst, VulkanRenderableScene const &scene, mutalisk::data::shader_fixed const &src)
{
    dst.ambient = src.ambient;
    dst.diffuse = src.diffuse;
    dst.specular = src.specular;
    dst.emissive = src.emissive;
    dst.diffuseTexture = textureAt(scene, src.diffuseTexture);
    dst.envmapTexture = textureAt(scene, src.envmapTexture);
    dst.uOffset = src.uOffset;
    dst.vOffset = src.vOffset;
    dst.uScale = src.uScale;
    dst.vScale = src.vScale;
    dst.transparency = src.transparency;
    dst.repeatU = src.xTexWrapOp == mutalisk::data::shader_fixed::twoRepeat;
    dst.repeatV = src.yTexWrapOp == mutalisk::data::shader_fixed::twoRepeat;
    toBlend(dst, src.frameBufferOp);
    dst.aux0 = toNative(src.aux0);
}

float const DegreesToRadians = 3.14159265358979f / 180.0f;

  // The near plane is the scene's, as on the PSP, for the same depth precision; what is nearer is still drawn, with
  // depth clamping (see Program.cpp). The far plane stays far away: the PSP shows the backgrounds beyond the scenes' zfar.
float const FarPlane = 40000.0f;

void setProjection(RenderContext &rc, float fovy, float aspect)
{
    rc.projMatrix = Mat44_perspectiveFov(fovy * DegreesToRadians, aspect, rc.znear, FarPlane);
}

void setCameraMatrix(RenderContext &rc, Mat44 const &camera)
{
    Mat44 const view = Mat44_mul(Mat44_scaling(1.0f, 1.0f, -1.0f), camera);
    // Warning: the PSP mirror matrix is not a true reflection and only looks right with the
    // transposing inverse which the PSP applies to every camera.
    rc.viewMatrix = rc.cameraReflection ? Mat44_invertOrthogonal(view) : Mat44_invert(view);
    rc.viewProjMatrix = Mat44_mul(rc.viewMatrix, rc.projMatrix);
}

void setWorldMatrix(MatrixT *dst, RenderContext const &rc, Mat44 const &world)
{
    dst[BaseEffect::WorldMatrix] = world;
    dst[BaseEffect::ViewMatrix] = rc.viewMatrix;
    dst[BaseEffect::ProjMatrix] = rc.projMatrix;
    dst[BaseEffect::ViewProjMatrix] = rc.viewProjMatrix;
    dst[BaseEffect::WorldViewProjMatrix] = Mat44_mul(world, rc.viewProjMatrix);
    dst[BaseEffect::InvWorldMatrix] = Mat44_invert(world);
}

struct DrawRange
{
    uint32_t first;
    uint32_t count;
};

  // A mesh without subsets is one subset; a subset the mesh does not have draws nothing.
DrawRange subsetRange(RenderableMesh const &mesh, unsigned subset)
{
    DrawRange range = {0, 0};
    if (mesh.mBillboards.get())
    {
        if (subset == 0)
        {
            range.count = mesh.mBillboards->indexCount();
        }
        return range;
    }
    mutalisk::data::mesh const &blueprint = mesh.mBlueprint;
    if (blueprint.subsets.empty())
    {
        if (subset == 0)
        {
            range.count = blueprint.indexCount;
        }
    }
    else if (subset < blueprint.subsets.size())
    {
        range.first = blueprint.subsets[subset].offset;
        range.count = blueprint.subsets[subset].count;
    }
    return range;
}

void bindVertices(RenderContext &rc, RenderableMesh const &mesh, vulkan::VertexLayout const &layout)
{
    VkBuffer buffers[2] = {VK_NULL_HANDLE, rc.graphics->whiteColor()};
    VkDeviceSize offsets[2] = {0, 0};
    std::vector<uint8_t> const *changing =
        mesh.mBillboards.get() ? &mesh.mBillboards->vertices() : (mesh.mSkinnedVertices.empty() ? 0 : &mesh.mSkinnedVertices);
    if (changing)
    {
        vulkan::ArenaSlice const slice = rc.arena->copy(changing->data(), changing->size(), 16);
        buffers[0] = slice.buffer;
        offsets[0] = slice.offset;
    }
    else
    {
        buffers[0] = mesh.mVertices->handle();
    }
    vkCmdBindVertexBuffers(rc.commands, 0, layout.bindingCount, buffers, offsets);

    if (mesh.mBillboards.get())
    {
        vkCmdBindIndexBuffer(rc.commands, mesh.mBillboards->indices(), 0, VK_INDEX_TYPE_UINT32);
    }
    else
    {
        vkCmdBindIndexBuffer(rc.commands, mesh.mIndices->handle(), 0, mesh.mIndexType);
    }
}

  // draws with what the effect's pass left in gContext.draw
void render(RenderContext &rc, RenderableMesh const &mesh, unsigned subset = 0)
{
    DrawRange const range = subsetRange(mesh, subset);
    if (range.count == 0)
    {
        return;
    }

    vulkan::VertexLayout const &layout = mesh.mBillboards.get() ? mesh.mBillboards->layout() : mesh.mLayout;
    DrawSetup &draw = gContext.draw;
    draw.uniforms.vertexColorEnabled = layout.bindingCount == 1;

    SceneGraphics &graphics = *rc.graphics;
    vulkan::ArenaSlice const uniforms = rc.arena->copy(&draw.uniforms, sizeof(draw.uniforms), rc.arena->uniformAlignment());
    VkImageView const texture = draw.texture ? draw.texture->view() : graphics.whiteTexture().view();
    VkSampler const sampler = graphics.sampler(draw.repeatU, draw.repeatV, draw.fullSizeOnly);

    graphics.program().bind(rc.commands, draw.state, layout);
    graphics.program().pushResources(rc.commands, uniforms.buffer, uniforms.offset, sizeof(draw.uniforms), &texture, &sampler);
    bindVertices(rc, mesh, layout);
    vkCmdDrawIndexed(rc.commands, range.count, 1, range.first, 0, 0);
}
} // namespace

////////////////////////////////////////////////
SceneGraphics::SceneGraphics(vulkan::Device const &device, vulkan::FrameLoop &frames, vulkan::TargetFormat const &target) : mDevice(device.device())
{
    std::string const shaders = vulkan::shaderFolder();
    mProgram.reset(new vulkan::Program(device, shaders + "uber.vert.spv", shaders + "uber.frag.spv", 1, target));
    for (int q = 0; q < 8; ++q)
    {
        mSamplers[q] = createSampler(mDevice, (q & 1) != 0, (q & 2) != 0, (q & 4) != 0);
    }

    uint32_t const white = 0xffffffff;
    mWhiteTexture.reset(new vulkan::Texture(device, frames, 1, 1, &white, vulkan::Texture::WithoutMipmaps));
    mWhiteColor.reset(vulkan::Buffer::createFilled(device, frames, &white, sizeof(white), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT));
}

SceneGraphics::~SceneGraphics()
{
    for (int q = 0; q < 8; ++q)
    {
        vkDestroySampler(mDevice, mSamplers[q], 0);
    }
}

RenderContext::RenderContext()
    : device(0), frames(0), arena(0), graphics(0), textures(0), commands(VK_NULL_HANDLE), viewMatrix(Mat44_identity()), projMatrix(Mat44_identity()),
      viewProjMatrix(Mat44_identity()), znear(1.0f), zfar(50.0f), cameraReflection(0)
{
    targetSize.width = targetSize.height = 0;
}

RenderableMesh::~RenderableMesh()
{
}

RenderableScene::SharedResources::Mesh::Mesh()
{
}
RenderableScene::SharedResources::Mesh::~Mesh()
{
}
RenderableScene::SharedResources::Texture::Texture()
{
}
RenderableScene::SharedResources::Texture::~Texture()
{
}

vulkan::VertexLayout sceneVertexLayout(mutalisk::data::mesh const &mesh)
{
    VertexOffsets const o = vertexOffsets(mesh);
    vulkan::VertexLayout layout;
    layout.strides[0] = o.stride;
    vulkan::VertexAttribute const position = {0, 0, VK_FORMAT_R32G32B32_SFLOAT, o.position};
    vulkan::VertexAttribute const normal = {1, 0, VK_FORMAT_R32G32B32_SFLOAT, o.normal};
    vulkan::VertexAttribute const texCoord = {3, 0, VK_FORMAT_R32G32_SFLOAT, o.texCoord};
    layout.attributes.push_back(position);
    layout.attributes.push_back(normal);
    layout.attributes.push_back(texCoord);
    if (o.color != Absent)
    {
        vulkan::VertexAttribute const color = {2, 0, VK_FORMAT_B8G8R8A8_UNORM, o.color};
        layout.attributes.push_back(color);
    }
    else
    {
        vulkan::VertexAttribute const white = {2, 1, VK_FORMAT_B8G8R8A8_UNORM, 0};
        layout.attributes.push_back(white);
        layout.bindingCount = 2;
    }
    return layout;
}

std::auto_ptr<VulkanRenderableScene> prepare(RenderContext &rc, mutalisk::data::scene const &data)
{
    std::auto_ptr<VulkanRenderableScene> scene(new VulkanRenderableScene(data));

    scene->mResources.meshes.resize(data.meshIds.size());
    for (size_t q = 0; q < data.meshIds.size(); ++q)
    {
        scene->mResources.meshes[q].blueprint = loadResource<mutalisk::data::mesh>(data.meshIds[q]);
        scene->mResources.meshes[q].renderable = prepare(rc, *scene->mResources.meshes[q].blueprint);
    }
  // the textures are made later, by the TextureStreamer
    scene->mNativeResources.textures.resize(data.textureIds.size());
    for (size_t q = 0; q < data.textureIds.size(); ++q)
    {
        scene->mTexturePaths.push_back(getResourcePath() + data.textureIds[q]);
    }
    scene->mTexturesLoaded = scene->mTexturePaths.empty();

    scene->mResources.animCharSet = loadResource<mutant::anim_character_set>(data.animCharId);
    scene->setClip(data.defaultClipIndex);
    return scene;
}

std::auto_ptr<RenderableMesh> prepare(RenderContext &rc, mutalisk::data::mesh const &data)
{
    std::auto_ptr<RenderableMesh> mesh(new RenderableMesh(data));
    mesh->mVertices.reset(vulkan::Buffer::createFilled(*rc.device, *rc.frames, data.vertexData, data.vertexDataSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT));
    mesh->mIndices.reset(
        vulkan::Buffer::createFilled(*rc.device, *rc.frames, data.indexData, VkDeviceSize(data.indexCount) * data.indexSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT));
    mesh->mIndexType = (data.indexSize == 4) ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16;
    mesh->mLayout = sceneVertexLayout(data);
    if (data.skinInfo)
    {
        mesh->mSkinnedVertices.assign(data.vertexData, data.vertexData + data.vertexDataSize);
    }
    return mesh;
}

void update(VulkanRenderableScene &scene, float time)
{
    scene.update(time);
}

void process(VulkanRenderableScene &scene)
{
    scene.process();
}

void screenAxes(VulkanRenderableScene const &scene, size_t actor, Vec3 &right, Vec3 &up)
{
    unsigned const cameraIndex = scene.mBlueprint.defaultCameraIndex;
    Mat44 camera;
    toNative(camera, scene.mState.matrices[scene.mState.camera2XformIndex[cameraIndex]]);
    Mat44 world;
    toNative(world, scene.mState.matrices[scene.mState.actor2XformIndex[actor]]);
    Mat44 const worldToObject = Mat44_invert(world);

    Vec3 const cameraRight = {camera.m[0][0], camera.m[0][1], camera.m[0][2]};
    Vec3 const cameraUp = {camera.m[1][0], camera.m[1][1], camera.m[1][2]};
    right = Mat44_transformNormal(cameraRight, worldToObject);
    up = Mat44_transformNormal(cameraUp, worldToObject);
    Vec3_normalize(&right, &right);
    Vec3_normalize(&up, &up);
}

void clearTarget(RenderContext &rc, bool color, bool depth)
{
    VkClearAttachment attachments[2] = {};
    uint32_t count = 0;
    if (color)
    {
        attachments[count].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        attachments[count].colorAttachment = 0;
        ++count;
    }
    if (depth)
    {
        attachments[count].aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        attachments[count].clearValue.depthStencil.depth = 1.0f;
        ++count;
    }
    VkClearRect rect = {};
    rect.rect.extent = rc.targetSize;
    rect.layerCount = 1;
    vkCmdClearAttachments(rc.commands, count, attachments, 1, &rect);
}

void setFlippedViewport(VkCommandBuffer commands, VkExtent2D extent)
{
    VkViewport viewport = {};
    viewport.y = static_cast<float>(extent.height);
    viewport.width = static_cast<float>(extent.width);
    viewport.height = -static_cast<float>(extent.height);
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(commands, 0, 1, &viewport);
    VkRect2D scissor = {};
    scissor.extent = extent;
    vkCmdSetScissor(commands, 0, 1, &scissor);
}

typedef VulkanRenderableScene RenderableSceneT;
typedef RenderContext RenderContextT;
#include "Renderer.h"

void render(RenderContext &rc, VulkanRenderableScene const &scene, int maxActors)
{
    (void)maxActors;
    rc.textures->makeReady(const_cast<VulkanRenderableScene &>(scene));
    bool const animated = scene.mBlueprint.defaultClipIndex != ~0U;
    Vec3 cameraPos;
    Vec3_setXYZ(&cameraPos, 0.0f, 0.0f, 0.0f);

    if (!animated)
    {
        VulkanRenderableScene &still = const_cast<VulkanRenderableScene &>(scene);
        for (size_t q = 0; q < scene.mBlueprint.actors.size(); ++q)
        {
            toNative(still.mState.matrices[scene.mState.actor2XformIndex[q]], scene.mBlueprint.actors[q].worldMatrix.data);
        }
        for (size_t q = 0; q < scene.mBlueprint.cameras.size(); ++q)
        {
            toNative(still.mState.matrices[scene.mState.camera2XformIndex[q]], scene.mBlueprint.cameras[q].worldMatrix.data);
        }
    }

    if (scene.mBlueprint.defaultCameraIndex != ~0U)
    {
        unsigned const cameraIndex = scene.mBlueprint.defaultCameraIndex;
        Mat44 nativeMatrix;
        if (animated)
        {
            CTransform::t_matrix camera = scene.mState.matrices[scene.mState.camera2XformIndex[cameraIndex]];
            if (rc.cameraReflection)
            {
                CTransform::t_matrix unreflected = camera;
                Mat34_mul(&camera, rc.cameraReflection, &unreflected);
            }
            toNative(nativeMatrix, camera);
        }
        else
        {
            toNative(nativeMatrix, scene.mBlueprint.cameras[cameraIndex].worldMatrix.data);
        }

        setProjection(rc, scene.mBlueprint.cameras[cameraIndex].fov, scene.mBlueprint.cameras[cameraIndex].aspect);
        setCameraMatrix(rc, nativeMatrix);
        cameraPos = Mat44_translationOf(nativeMatrix);
    }

    gContext.cull = rc.cameraReflection ? vulkan::DrawState::CullCounterClockwise : vulkan::DrawState::CullClockwise;
    gContext.stencil = rc.cameraReflection ? vulkan::DrawState::StencilTestMarked : vulkan::DrawState::StencilOff;
    setFlippedViewport(rc.commands, rc.targetSize);

    static std::vector<InstanceInput> instanceInputs;
    static std::vector<BaseEffect::Input::Surface> surfaceInputs;
    static std::vector<RenderBlock> bgRenderBlocks, opaqueRenderBlocks, transparentRenderBlocks, fgRenderBlocks;
    instanceInputs.resize(0);
    surfaceInputs.resize(0);
    bgRenderBlocks.resize(0);
    fgRenderBlocks.resize(0);
    opaqueRenderBlocks.resize(0);
    transparentRenderBlocks.resize(0);

    static std::vector<mutalisk::data::scene::Actor const *> visibleActors;
    visibleActors.resize(0);

    findVisibleActors(rc, 0)(scene.mBlueprint.actors, visibleActors);
    blastInstanceInputs(scene, rc)(visibleActors, instanceInputs);
    blastSurfaceInputs(scene, 0)(visibleActors, surfaceInputs);
    blastRenderBlocks(scene, cameraPos)(visibleActors, bgRenderBlocks, opaqueRenderBlocks, transparentRenderBlocks, fgRenderBlocks);
    sortRenderBlocks()(transparentRenderBlocks);
    if (instanceInputs.empty() || surfaceInputs.empty())
    {
        return;
    }

    BaseEffect::Input::BufferControl background;
    background.colorWriteEnable = true;
    background.alphaTestEnable = false;
    background.zWriteEnable = false;
    background.zReadEnable = true;
    background.zEqual = false;

    BaseEffect::Input::BufferControl opaque[2];
    opaque[0].colorWriteEnable = true;
    opaque[0].alphaTestEnable = false;
    opaque[0].zWriteEnable = true;
    opaque[0].zReadEnable = true;
    opaque[0].zEqual = false;
  // zpass
    opaque[1] = opaque[0];
    opaque[1].alphaTestEnable = true;
    opaque[1].colorWriteEnable = false;

    BaseEffect::Input::BufferControl transparent[2];
    transparent[0].colorWriteEnable = true;
    transparent[0].alphaTestEnable = false;
    transparent[0].zWriteEnable = false;
    transparent[0].zReadEnable = true;
    transparent[0].zEqual = false;
  // zpass
    transparent[1] = transparent[0];
    transparent[1].zEqual = true;

    BaseEffect::Input::BufferControl foreground;
    foreground.colorWriteEnable = true;
    foreground.alphaTestEnable = false;
    foreground.zWriteEnable = false;
    foreground.zReadEnable = false;
    foreground.zEqual = false;

    drawRenderBlocks draw(rc, scene, &instanceInputs[0], instanceInputs.size(), &surfaceInputs[0], surfaceInputs.size());
    draw(opaqueRenderBlocks, opaque[0], opaque[1]);
    draw(bgRenderBlocks, background, background);
    draw(transparentRenderBlocks, transparent[0], transparent[1]);
    draw(fgRenderBlocks, foreground, foreground);
}

////////////////////////////////////////////////
void CSkinnedAlgos::processSkinMesh(RenderableMesh &mesh, BoneMapT const &boneMap, CTransform::t_matrix const *matrices)
{
    ASSERT(mesh.mBlueprint.skinInfo);
    ASSERT(!boneMap.empty());

    VertexOffsets const o = vertexOffsets(mesh.mBlueprint);
    ASSERT(o.weights != Absent && o.boneIndices != Absent && o.normal != Absent);

    uint8_t *const dstRaw = mesh.mSkinnedVertices.data();
    uint8_t const *const srcRaw = mesh.mBlueprint.vertexData;
    memcpy(dstRaw, srcRaw, mesh.mBlueprint.vertexDataSize);

    unsigned const stride = mesh.mBlueprint.vertexStride;
    processSkinMesh(reinterpret_cast<Vec3 const *>(srcRaw + o.position),
                    reinterpret_cast<Vec3 const *>(srcRaw + o.normal),
                    reinterpret_cast<float const *>(srcRaw + o.weights),
                    reinterpret_cast<uint8_t const *>(srcRaw + o.boneIndices),
                    reinterpret_cast<Vec3 *>(dstRaw + o.position),
                    reinterpret_cast<Vec3 *>(dstRaw + o.normal),
                    stride,
                    stride,
                    stride,
                    stride,
                    mesh.mBlueprint.vertexCount,
                    *mesh.mBlueprint.skinInfo,
                    boneMap,
                    matrices);
}

} // namespace mutalisk
