#ifndef MUTALISK_PLAYER__VK_SCREEN_EFFECTS_H_
#define MUTALISK_PLAYER__VK_SCREEN_EFFECTS_H_

#include "DemoPlayer.h"
#include "vkScreenPass.h"
#include <Modules/vulkan/RenderTarget.h>

namespace mutalisk
{

// Full screen effects of the PSP release: coloured flash, fade to black and bloom.
class ScreenEffects
{
  public:
    ScreenEffects(vulkan::Device const &device, ScreenGraphics &graphics);

  // while the frame is being drawn into a target of this size
    void flash(VkCommandBuffer commands, VkExtent2D target, uint32_t argbColor, float intensity, bool replace);
    void fade(VkCommandBuffer commands, VkExtent2D target, float intensity);

  // after the frame was drawn: the target is a colour target before and after
    void bloom(VkCommandBuffer commands, vulkan::RenderTarget &target, BaseDemoPlayer::PostProcessSettings const &settings);

  private:
    ScreenEffects(ScreenEffects const &);
    ScreenEffects &operator=(ScreenEffects const &);

    void blendColor(VkCommandBuffer commands, VkExtent2D target, Vec4 const &color, float sourceLevel, VkBlendFactor destination);
    void extractBrightAreas(VkCommandBuffer commands, vulkan::RenderTarget const &scene, unsigned threshold);
    void blur(VkCommandBuffer commands, float strength, unsigned quality);
    void blurPass(VkCommandBuffer commands, vulkan::RenderTarget const &source, vulkan::RenderTarget &target, float stepU, float stepV, unsigned quality);
    void composite(VkCommandBuffer commands, vulkan::RenderTarget &scene, unsigned sourceWeight, unsigned targetWeight);

    ScreenGraphics &mGraphics;
    vulkan::RenderTarget mBright;
    vulkan::RenderTarget mScratch;
};

} // namespace mutalisk

#endif // MUTALISK_PLAYER__VK_SCREEN_EFFECTS_H_
