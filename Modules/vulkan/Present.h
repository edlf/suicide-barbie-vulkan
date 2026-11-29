#ifndef MUTALISK_VULKAN_PRESENT_H_
#define MUTALISK_VULKAN_PRESENT_H_

#include "RenderTarget.h"

namespace mutalisk { namespace vulkan
{
  // the largest area of the window with the aspect of the screen, centered
  VkRect2D letterbox(VkExtent2D window, uint32_t screenWidth, uint32_t screenHeight);

  // Copies the drawn target into the window image, black around it. The target must be a colour target before,
  // the window image is a transfer destination after.
  void presentToWindow(VkCommandBuffer commands, RenderTarget const& target, VkImage windowImage, VkRect2D area);

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_PRESENT_H_
