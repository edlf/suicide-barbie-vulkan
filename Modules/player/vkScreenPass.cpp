#include "vkScreenPass.h"

#include <Modules/vulkan/RenderTarget.h>
#include <string.h>

namespace mutalisk
{

namespace
{
VkSampler createClampingSampler(VkDevice device)
{
    VkSamplerCreateInfo info = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    info.magFilter = info.minFilter = VK_FILTER_LINEAR;
    info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    info.addressModeU = info.addressModeV = info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    VkSampler sampler = VK_NULL_HANDLE;
    vulkan::check(vkCreateSampler(device, &info, 0, &sampler), "vkCreateSampler");
    return sampler;
}

vulkan::VertexLayout withoutVertices()
{
    vulkan::VertexLayout layout;
    layout.bindingCount = 0;
    return layout;
}

void setPlainViewport(VkCommandBuffer commands, VkExtent2D extent)
{
    VkViewport viewport = {};
    viewport.width = static_cast<float>(extent.width);
    viewport.height = static_cast<float>(extent.height);
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(commands, 0, 1, &viewport);
    VkRect2D scissor = {};
    scissor.extent = extent;
    vkCmdSetScissor(commands, 0, 1, &scissor);
}
} // namespace

ScreenUniforms::ScreenUniforms(float left, float top, float width, float height, VkExtent2D target)
{
    memset(this, 0, sizeof(*this));
    rectangle.x = left;
    rectangle.y = top;
    rectangle.z = width;
    rectangle.w = height;
    targetSize.x = static_cast<float>(target.width);
    targetSize.y = static_cast<float>(target.height);
    color = grey(1.0f);
}

Vec4 colorOf(uint32_t argbColor)
{
    Vec4 const color = {
        ((argbColor >> 16) & 0xff) / 255.0f, ((argbColor >> 8) & 0xff) / 255.0f, (argbColor & 0xff) / 255.0f, ((argbColor >> 24) & 0xff) / 255.0f};
    return color;
}

Vec4 grey(float level)
{
    Vec4 const color = {level, level, level, level};
    return color;
}

ScreenGraphics::ScreenGraphics(vulkan::Device const &device, vulkan::FrameArena &arena, vulkan::TargetFormat const &scene)
    : mDevice(device.device()), mArena(arena), mSampler(createClampingSampler(device.device()))
{
    std::string const shaders = vulkan::shaderFolder();
    mColor.reset(new vulkan::Program(device, shaders + "screen.vert.spv", shaders + "color.frag.spv", 0, scene));
    vulkan::TargetFormat const plainColor = {vulkan::RenderTarget::ColorFormat, VK_FORMAT_UNDEFINED, VK_SAMPLE_COUNT_1_BIT};
    char const *const fragments[] = {"textured.frag.spv", "threshold.frag.spv", "blur.frag.spv"};
    for (int shader = 0; shader < 3; ++shader)
    {
        mTextured[shader].reset(new vulkan::Program(device, shaders + "screen.vert.spv", shaders + fragments[shader], 1, plainColor));
    }
}

ScreenGraphics::~ScreenGraphics()
{
    vkDestroySampler(mDevice, mSampler, 0);
}

void ScreenGraphics::drawColor(VkCommandBuffer commands, vulkan::DrawState const &state, ScreenUniforms const &uniforms)
{
    draw(commands, *mColor, state, uniforms, VK_NULL_HANDLE);
}

void ScreenGraphics::drawTexture(VkCommandBuffer commands, Shader shader, vulkan::DrawState const &state, ScreenUniforms const &uniforms, VkImageView texture)
{
    draw(commands, *mTextured[shader], state, uniforms, texture);
}

void ScreenGraphics::draw(VkCommandBuffer commands, vulkan::Program &program, vulkan::DrawState const &state, ScreenUniforms const &uniforms,
                          VkImageView texture)
{
    VkExtent2D const target = {static_cast<uint32_t>(uniforms.targetSize.x), static_cast<uint32_t>(uniforms.targetSize.y)};
    setPlainViewport(commands, target);
    vulkan::ArenaSlice const slice = mArena.copy(&uniforms, sizeof(uniforms), mArena.uniformAlignment());
    program.bind(commands, state, withoutVertices());
    program.pushResources(commands, slice.buffer, slice.offset, sizeof(uniforms), &texture, &mSampler);
    vkCmdDraw(commands, 4, 1, 0, 0);
}

void ScreenGraphics::beginRendering(VkCommandBuffer commands, VkImageView target, VkExtent2D extent, VkAttachmentLoadOp load)
{
    VkRenderingAttachmentInfo color = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    color.imageView = target;
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = load;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

    VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea.extent = extent;
    rendering.layerCount = 1;
    rendering.colorAttachmentCount = 1;
    rendering.pColorAttachments = &color;
    vkCmdBeginRendering(commands, &rendering);
}

vulkan::DrawState ScreenGraphics::overwriting()
{
    vulkan::DrawState state;
    state.cull = vulkan::DrawState::CullNone;
    state.depthTest = false;
    state.depthWrite = false;
    state.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    return state;
}

vulkan::DrawState ScreenGraphics::blending(VkBlendFactor source, VkBlendFactor destination)
{
    vulkan::DrawState state = overwriting();
    state.blend = true;
    state.sourceBlend = source;
    state.destinationBlend = destination;
    return state;
}

} // namespace mutalisk
