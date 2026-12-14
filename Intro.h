#ifndef INTRO_H_
#define INTRO_H_

#include <Modules/player/vkScreenPass.h>
#include <Modules/vulkan/Barriers.h>
#include <Modules/vulkan/FrameLoop.h>
#include <Modules/vulkan/RenderTarget.h>
#include <Modules/vulkan/Texture.h>

#include <memory>
#include <string>
#include <vector>

// The animated intro of the PSP release: looping logo, blinking dots, group name and the PSP logo.
// It is drawn at the PSP resolution and stretched to the window.
class Intro
{
  public:
  // throws std::runtime_error when the data cannot be loaded
    Intro(mutalisk::vulkan::Device const &device, mutalisk::vulkan::FrameLoop &frames, mutalisk::ScreenGraphics &graphics, std::string const &dataFolder);

    void advance(float seconds);
    void skip();
    bool isFinished() const;

  // draws the steps that are due and copies the result into the window image; outside any rendering
    void present(VkCommandBuffer commands, VkImage windowImage, VkRect2D area);

  private:
    typedef std::unique_ptr<mutalisk::vulkan::Texture> TexturePtr;
    enum Image
    {
        CenterDot,
        WhiteDot,
        BlueDot,
        RedDot,
        TextLeft,
        TextRight,
        LogoLeft,
        LogoRight,
        ImageCount
    };

    std::vector<TexturePtr> loadFrames(mutalisk::vulkan::Device const &device, mutalisk::vulkan::FrameLoop &frames, std::string const &path) const;
    void clearBuffers(mutalisk::vulkan::FrameLoop &frames);
    void useBuffer(VkCommandBuffer commands, int buffer, mutalisk::vulkan::ImageUse const &use);

    void drawStep(VkCommandBuffer commands);
    void drawLogoLoop(VkCommandBuffer commands, float time, float fadeOut);
    void drawDots(VkCommandBuffer commands, float time, float fadeOut);
    void drawGroupName(VkCommandBuffer commands, float time, float fadeOut);
    void drawPspLogo(VkCommandBuffer commands, float time);
  // weights in the range 0..255: a target weight of zero selects alpha blending
    void drawBlended(VkCommandBuffer commands, mutalisk::vulkan::Texture const &texture, int x, int y, int sourceWeight, int targetWeight);
    void clearArea(VkCommandBuffer commands, int left, int top, int width, int height);

    mutalisk::ScreenGraphics &mGraphics;
    TexturePtr mImages[ImageCount];
    std::vector<TexturePtr> mWideFrames;
    std::vector<TexturePtr> mNarrowFrames;
  // drawn to alternately and never cleared, which leaves the trails of the PSP double buffering
    std::unique_ptr<mutalisk::vulkan::RenderTarget> mBuffers[2];
    mutalisk::vulkan::ImageUse mBufferUse[2];
    float mElapsed;
    int mSteps;
    int mLoopFrame;
    int mBlinkFrame;
};

#endif // INTRO_H_
