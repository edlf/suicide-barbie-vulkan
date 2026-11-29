#ifndef MUTALISK_VULKAN_RENDER_TARGET_H_
#define MUTALISK_VULKAN_RENDER_TARGET_H_

#include "Device.h"

namespace mutalisk { namespace vulkan
{
  // A colour image the frame is drawn into and later sampled or copied from, with its own depth and stencil buffer.
  class RenderTarget
  {
  public:
    static VkFormat const ColorFormat = VK_FORMAT_R8G8B8A8_UNORM;
    enum Depth { WithoutDepth, WithDepth };

    RenderTarget(Device const& device, VkExtent2D extent, Depth depth);
    ~RenderTarget();

    // the GPU must have finished with the images
    void resize(VkExtent2D extent);

    VkExtent2D extent() const { return mExtent; }
    VkImage colorImage() const { return mColorImage; }
    VkImageView colorView() const { return mColorView; }
    VkImage depthImage() const { return mDepthImage; }
    VkImageView depthView() const { return mDepthView; }
    VkFormat depthFormat() const { return mDepthFormat; }

    // the depth format the scenes are drawn with: with a stencil, which the mirror of the phone scene needs
    static VkFormat pickDepthFormat(VkPhysicalDevice physicalDevice);

  private:
    RenderTarget(RenderTarget const&);
    RenderTarget& operator=(RenderTarget const&);

    void create();
    void destroy();
    VkImage createImage(VkFormat format, VkImageUsageFlags usage, VkDeviceMemory& memory) const;

    Device const& mDevice;
    VkExtent2D mExtent;
    bool mHasDepth;
    VkFormat mDepthFormat;
    VkImage mColorImage;
    VkDeviceMemory mColorMemory;
    VkImageView mColorView;
    VkImage mDepthImage;
    VkDeviceMemory mDepthMemory;
    VkImageView mDepthView;
  };

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_RENDER_TARGET_H_
