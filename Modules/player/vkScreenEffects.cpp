#include "vkScreenEffects.h"

#include <Modules/vulkan/Barriers.h>

namespace mutalisk
{

namespace
{
  // same resolution as the PSP bloom buffers, the blur offsets depend on it
uint32_t const BloomSize = 128;
unsigned const MaxBlurQuality = 4;

VkExtent2D bloomExtent()
{
    VkExtent2D const extent = {BloomSize, BloomSize};
    return extent;
}

ScreenUniforms wholeTarget(VkExtent2D target)
{
    return ScreenUniforms(0.0f, 0.0f, static_cast<float>(target.width), static_cast<float>(target.height), target);
}

void setBlendConstant(VkCommandBuffer commands, float level)
{
    float const constants[4] = {level, level, level, level};
    vkCmdSetBlendConstants(commands, constants);
}

void makeSampled(VkCommandBuffer commands, vulkan::RenderTarget const &target)
{
    vulkan::transition(commands, target.colorImage(), VK_IMAGE_ASPECT_COLOR_BIT, vulkan::use::ColorTarget, vulkan::use::ShaderRead);
}

void makeDrawable(VkCommandBuffer commands, vulkan::RenderTarget const &target, vulkan::ImageUse const &from)
{
    vulkan::transition(commands, target.colorImage(), VK_IMAGE_ASPECT_COLOR_BIT, from, vulkan::use::ColorTarget);
}
} // namespace

ScreenEffects::ScreenEffects(vulkan::Device const &device, ScreenGraphics &graphics)
    : mGraphics(graphics), mBright(device, bloomExtent(), vulkan::RenderTarget::WithoutDepth),
      mScratch(device, bloomExtent(), vulkan::RenderTarget::WithoutDepth)
{
}

void ScreenEffects::flash(VkCommandBuffer commands, VkExtent2D target, uint32_t argbColor, float intensity, bool replace)
{
    float const level = static_cast<unsigned>(intensity * 255.0f) / 255.0f;
    blendColor(commands, target, colorOf(argbColor), level, replace ? VK_BLEND_FACTOR_ZERO : VK_BLEND_FACTOR_ONE);
}

void ScreenEffects::fade(VkCommandBuffer commands, VkExtent2D target, float intensity)
{
  // scales the frame by the source alpha
    Vec4 black = grey(0.0f);
    black.w = (255 - static_cast<unsigned>(intensity * 255.0f)) / 255.0f;
    blendColor(commands, target, black, 0.0f, VK_BLEND_FACTOR_SRC_ALPHA);
}

void ScreenEffects::blendColor(VkCommandBuffer commands, VkExtent2D target, Vec4 const &color, float sourceLevel, VkBlendFactor destination)
{
    ScreenUniforms uniforms = wholeTarget(target);
    uniforms.color = color;
    setBlendConstant(commands, sourceLevel);
    mGraphics.drawColor(commands, ScreenGraphics::blending(VK_BLEND_FACTOR_CONSTANT_COLOR, destination), uniforms);
}

void ScreenEffects::bloom(VkCommandBuffer commands, vulkan::RenderTarget &target, BaseDemoPlayer::PostProcessSettings const &settings)
{
    if (settings.strength <= 0.0f || settings.srcModifier == 0)
    {
        return;
    }

    makeSampled(commands, target);
    extractBrightAreas(commands, target, settings.threshold);
    blur(commands, settings.strength, settings.quality);
    makeDrawable(commands, target, vulkan::use::ShaderRead);
    composite(commands, target, settings.srcModifier, settings.dstModifier);
}

void ScreenEffects::extractBrightAreas(VkCommandBuffer commands, vulkan::RenderTarget const &scene, unsigned threshold)
{
    ScreenUniforms uniforms = wholeTarget(bloomExtent());
    uniforms.threshold = grey(threshold / 255.0f);
    makeDrawable(commands, mBright, vulkan::use::Nothing);
    ScreenGraphics::beginRendering(commands, mBright.colorView(), bloomExtent(), VK_ATTACHMENT_LOAD_OP_DONT_CARE);
    mGraphics.drawTexture(commands, ScreenGraphics::Threshold, ScreenGraphics::overwriting(), uniforms, scene.colorView());
    vkCmdEndRendering(commands);
    makeSampled(commands, mBright);
}

void ScreenEffects::blur(VkCommandBuffer commands, float strength, unsigned quality)
{
    quality = (quality < 2u) ? 2u : (quality > MaxBlurQuality) ? MaxBlurQuality : quality;
    float const spread = strength * static_cast<float>(2 + MaxBlurQuality - quality);
    float const step = 0.5f * spread / static_cast<float>(BloomSize);

    int const iterations = 2;
    for (int iteration = 0; iteration < iterations; ++iteration)
    {
        blurPass(commands, mBright, mScratch, step, 0.0f, quality);
        blurPass(commands, mScratch, mBright, 0.0f, step, quality);
    }
}

// samples pairs of texels on both sides at odd distances, the source is sampled before and after
void ScreenEffects::blurPass(VkCommandBuffer commands, vulkan::RenderTarget const &source, vulkan::RenderTarget &target, float stepU, float stepV,
                             unsigned quality)
{
    ScreenUniforms uniforms = wholeTarget(bloomExtent());
    for (unsigned pair = 0; pair < MaxBlurQuality; ++pair)
    {
        float const distance = static_cast<float>(2 * pair + 1);
        float const weight = (pair < quality) ? 1.0f / (2 * quality) : 0.0f;
        Vec4 const forwards = {stepU * distance, stepV * distance, weight, 0.0f};
        Vec4 const backwards = {-stepU * distance, -stepV * distance, weight, 0.0f};
        uniforms.samples[2 * pair] = forwards;
        uniforms.samples[2 * pair + 1] = backwards;
    }

    makeDrawable(commands, target, (&target == &mBright) ? vulkan::use::ShaderRead : vulkan::use::Nothing);
    ScreenGraphics::beginRendering(commands, target.colorView(), bloomExtent(), VK_ATTACHMENT_LOAD_OP_DONT_CARE);
    mGraphics.drawTexture(commands, ScreenGraphics::Blur, ScreenGraphics::overwriting(), uniforms, source.colorView());
    vkCmdEndRendering(commands);
    makeSampled(commands, target);
}

// adds the blurred bright areas to the frame, which is scaled by the target weight
void ScreenEffects::composite(VkCommandBuffer commands, vulkan::RenderTarget &scene, unsigned sourceWeight, unsigned targetWeight)
{
    ScreenUniforms uniforms = wholeTarget(scene.extent());
    uniforms.color = grey(sourceWeight / 255.0f);
    uniforms.color.w = 1.0f;
    setBlendConstant(commands, targetWeight / 255.0f);
    ScreenGraphics::beginRendering(commands, scene.colorView(), scene.extent(), VK_ATTACHMENT_LOAD_OP_LOAD);
    mGraphics.drawTexture(
        commands, ScreenGraphics::Textured, ScreenGraphics::blending(VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_CONSTANT_COLOR), uniforms, mBright.colorView());
    vkCmdEndRendering(commands);
}

} // namespace mutalisk
