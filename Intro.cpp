#include "Intro.h"

#include <Modules/vulkan/Present.h>
#include <fstream>
#include <stdexcept>

using namespace mutalisk;

namespace
{
int const ScreenWidth = 480;
int const ScreenHeight = 272;
float const StepsPerSecond = 60.0f;
float const Duration = 11.0f;
float const PspLogoStart = 8.0f;

float saturate(float value)
{
    return (value < 0.0f) ? 0.0f : (value > 1.0f) ? 1.0f : value;
}

VkExtent2D screenExtent()
{
    VkExtent2D const extent = {static_cast<uint32_t>(ScreenWidth), static_cast<uint32_t>(ScreenHeight)};
    return extent;
}

  // the file stores four grey levels, two bits per pixel, in the order written by CompressIntroAnim
std::vector<uint32_t> unpackFrame(std::vector<unsigned> const &packed, unsigned pixelCount)
{
    std::vector<uint32_t> pixels(pixelCount);
    for (unsigned pixel = 0; pixel < pixelCount; ++pixel)
    {
      // sixteen pixels per word: four bytes for each of the bit pairs, from the highest pair down
        unsigned const word = packed[pixel / 16];
        unsigned const shift = 8 * (pixel % 4) + 6 - 2 * ((pixel % 16) / 4);
        uint32_t const level = ((word >> shift) & 3) * 0x55;
        pixels[pixel] = 0xff000000 | (level << 16) | (level << 8) | level;
    }
    return pixels;
}
} // namespace

Intro::Intro(vulkan::Device const &device, vulkan::FrameLoop &frames, ScreenGraphics &graphics, std::string const &dataFolder)
    : mGraphics(graphics), mElapsed(0.0f), mSteps(0), mLoopFrame(0), mBlinkFrame(0)
{
    char const *const fileNames[ImageCount] = {"o2.tga", "v.tga", "b.tga", "o.tga", "tA.tga", "tB.tga", "pspA.tga", "pspB.tga"};
    for (int image = 0; image < ImageCount; ++image)
    {
        mImages[image].reset(vulkan::Texture::load(device, frames, dataFolder + fileNames[image], vulkan::Texture::WithoutMipmaps));
    }
    mWideFrames = loadFrames(device, frames, dataFolder + "loop128.bin");
    mNarrowFrames = loadFrames(device, frames, dataFolder + "loop16.bin");

    for (int buffer = 0; buffer < 2; ++buffer)
    {
        mBuffers[buffer].reset(new vulkan::RenderTarget(device, screenExtent(), vulkan::RenderTarget::WithoutDepth));
    }
    clearBuffers(frames);
}

std::vector<Intro::TexturePtr> Intro::loadFrames(vulkan::Device const &device, vulkan::FrameLoop &frames, std::string const &path) const
{
    std::ifstream file(path.c_str(), std::ios::binary);
    unsigned header[3] = {0, 0, 0};
    if (file.read(reinterpret_cast<char *>(header), sizeof(header)).fail())
    {
        throw std::runtime_error("cannot load intro animation: " + path);
    }
    unsigned const frameCount = header[0];
    unsigned const width = header[1];
    unsigned const height = header[2];

    std::vector<unsigned> packed(width * height / 16);
    std::vector<TexturePtr> textures;
    for (unsigned frame = 0; frame < frameCount; ++frame)
    {
        if (file.read(reinterpret_cast<char *>(packed.data()), packed.size() * sizeof(unsigned)).fail())
        {
            throw std::runtime_error("intro animation is truncated: " + path);
        }
        std::vector<uint32_t> const pixels = unpackFrame(packed, width * height);
        textures.push_back(TexturePtr(new vulkan::Texture(device, frames, width, height, pixels.data(), vulkan::Texture::WithoutMipmaps)));
    }
    return textures;
}

void Intro::clearBuffers(vulkan::FrameLoop &frames)
{
    VkCommandBuffer const commands = frames.beginOneTimeCommands();
    VkClearColorValue const black = {};
    VkImageSubresourceRange whole = {};
    whole.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    whole.levelCount = 1;
    whole.layerCount = 1;
    for (int buffer = 0; buffer < 2; ++buffer)
    {
        vulkan::transition(commands, mBuffers[buffer]->colorImage(), VK_IMAGE_ASPECT_COLOR_BIT, vulkan::use::Nothing, vulkan::use::TransferDestination);
        vkCmdClearColorImage(commands, mBuffers[buffer]->colorImage(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &whole);
        vulkan::transition(commands, mBuffers[buffer]->colorImage(), VK_IMAGE_ASPECT_COLOR_BIT, vulkan::use::TransferDestination, vulkan::use::ColorTarget);
        mBufferUse[buffer] = vulkan::use::ColorTarget;
    }
    frames.submitOneTimeCommands(commands);
}

void Intro::advance(float seconds)
{
    mElapsed += seconds;
}

void Intro::skip()
{
    mElapsed = Duration;
}

bool Intro::isFinished() const
{
    return mElapsed >= Duration;
}

void Intro::useBuffer(VkCommandBuffer commands, int buffer, vulkan::ImageUse const &use)
{
    vulkan::transition(commands, mBuffers[buffer]->colorImage(), VK_IMAGE_ASPECT_COLOR_BIT, mBufferUse[buffer], use);
    mBufferUse[buffer] = use;
}

void Intro::present(VkCommandBuffer commands, VkImage windowImage, VkRect2D area)
{
  // the PSP animation runs at a fixed 60 steps per second
    int const dueSteps = static_cast<int>((mElapsed < Duration ? mElapsed : Duration) * StepsPerSecond);
    while (mSteps < dueSteps)
    {
        ++mSteps;
        int const buffer = mSteps % 2;
        useBuffer(commands, buffer, vulkan::use::ColorTarget);
        ScreenGraphics::beginRendering(commands, mBuffers[buffer]->colorView(), screenExtent(), VK_ATTACHMENT_LOAD_OP_LOAD);
        drawStep(commands);
        vkCmdEndRendering(commands);
    }

    int const shown = mSteps % 2;
    useBuffer(commands, shown, vulkan::use::ColorTarget);
    vulkan::presentToWindow(commands, *mBuffers[shown], windowImage, area);
    vulkan::ImageUse const transferSource = {VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT};
    mBufferUse[shown] = transferSource;
}

void Intro::drawStep(VkCommandBuffer commands)
{
    float const time = mSteps / StepsPerSecond;
    if (time > PspLogoStart)
    {
        drawPspLogo(commands, time);
        return;
    }

    float const fadeOutStart = 6.5f;
    float const fadeOut = (time > fadeOutStart) ? saturate(1.0f - (time - fadeOutStart)) : 1.0f;
    drawLogoLoop(commands, time, fadeOut);
    drawDots(commands, time + 3.0f, fadeOut);
    drawGroupName(commands, time, fadeOut);
}

void Intro::drawLogoLoop(VkCommandBuffer commands, float time, float fadeOut)
{
    float const strength = saturate(time) * fadeOut;
    mLoopFrame = (mLoopFrame + 1) % static_cast<int>(mWideFrames.size());
    drawBlended(commands, *mWideFrames[mLoopFrame], 168, 48, static_cast<int>(200 * strength), static_cast<int>(160 * strength));
    drawBlended(commands, *mNarrowFrames[mLoopFrame], 168 + 128, 48, static_cast<int>(200 * strength), static_cast<int>(160 * strength));

    float const dotStrength = saturate(time * 2.0f) * fadeOut;
    drawBlended(commands, *mImages[CenterDot], 168 + 49, 88, static_cast<int>(255 * dotStrength), 0);
}

void Intro::drawDots(VkCommandBuffer commands, float time, float fadeOut)
{
    struct Dot
    {
        int column;
        int row;
        Image image;
    };
    Dot const dots[] = {
        {1, 0, WhiteDot},
        {0, 1, WhiteDot},
        {1, 1, RedDot},
        {2, 1, WhiteDot},
        {1, 2, WhiteDot},
        {3, 0, WhiteDot},
        {3, 1, WhiteDot},
        {4, 1, WhiteDot},
        {3, 2, WhiteDot},
        {5, 1, WhiteDot},
        {4, 2, WhiteDot},
        {6, 0, WhiteDot},
        {6, 1, WhiteDot},
        {5, 2, WhiteDot},
        {6, 2, WhiteDot},
        {7, 2, WhiteDot},
        {8, 2, BlueDot},
    };
    int const dotCount = static_cast<int>(sizeof(dots) / sizeof(dots[0]));
    int const dotSpacing = 15;
    float const appearStart = 5.1f;
    float const appearEnd = 5.88f;
    float const blinkDuration = 0.26f;

    clearArea(commands, 100, 172, 280, 70);

    float const progress = (time - appearStart) / (appearEnd - appearStart);
    int const visible = static_cast<int>(dotCount * saturate(progress));
    int const steady = static_cast<int>(dotCount * saturate(progress - blinkDuration));
    int const blinkPhase = (++mBlinkFrame >> 1) & 1;

    for (int dot = 0; dot < visible; ++dot)
    {
        bool const lit = dot < steady || (blinkPhase ^ (dot & 1));
        drawBlended(commands,
                    *mImages[dots[dot].image],
                    166 + dots[dot].column * dotSpacing,
                    175 + dots[dot].row * dotSpacing,
                    lit ? static_cast<int>(255 * fadeOut) : 0,
                    0);
    }
}

void Intro::drawGroupName(VkCommandBuffer commands, float time, float fadeOut)
{
    float const appearStart = 3.5f;
    if (time <= appearStart)
    {
        return;
    }

    int const alpha = static_cast<int>(255 * saturate(time - appearStart) * fadeOut);
    drawBlended(commands, *mImages[TextLeft], 160, 225, alpha, 0);
    drawBlended(commands, *mImages[TextRight], 160 + 128, 225, alpha, 0);
}

void Intro::drawPspLogo(VkCommandBuffer commands, float time)
{
    float const fadeOutStart = 9.5f;
    float const mirrored = (time > fadeOutStart) ? time - (time - fadeOutStart) * 2.0f : time;
    int const alpha = static_cast<int>(255 * saturate(mirrored - PspLogoStart));

    clearArea(commands, 0, 0, ScreenWidth, ScreenHeight);
    drawBlended(commands, *mImages[LogoLeft], 90, 72, alpha, 0);
    drawBlended(commands, *mImages[LogoRight], 90 + 256, 72, alpha, 0);
}

void Intro::drawBlended(VkCommandBuffer commands, vulkan::Texture const &texture, int x, int y, int sourceWeight, int targetWeight)
{
    ScreenUniforms uniforms(
        static_cast<float>(x), static_cast<float>(y), static_cast<float>(texture.width()), static_cast<float>(texture.height()), screenExtent());
    uniforms.color = grey(sourceWeight / 255.0f);
    vulkan::DrawState state = ScreenGraphics::blending(VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA);
    if (targetWeight != 0)
    {
    // the source weight goes into the colour, there is only one constant blend factor
        state = ScreenGraphics::blending(VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_CONSTANT_COLOR);
        float const level = targetWeight / 255.0f;
        float const constants[4] = {level, level, level, level};
        vkCmdSetBlendConstants(commands, constants);
    }
    mGraphics.drawTexture(commands, ScreenGraphics::Textured, state, uniforms, texture.view());
}

void Intro::clearArea(VkCommandBuffer commands, int left, int top, int width, int height)
{
    VkClearAttachment black = {};
    black.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    VkClearRect area = {};
    area.rect.offset.x = left;
    area.rect.offset.y = top;
    area.rect.extent.width = static_cast<uint32_t>(width);
    area.rect.extent.height = static_cast<uint32_t>(height);
    area.layerCount = 1;
    vkCmdClearAttachments(commands, 1, &black, 1, &area);
}
