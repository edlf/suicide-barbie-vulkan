#ifndef MUTALISK_VULKAN_SWAPCHAIN_H_
#define MUTALISK_VULKAN_SWAPCHAIN_H_

#include "Device.h"
#include <vector>

namespace mutalisk
{
namespace vulkan
{
  // The window's images. The frames are drawn elsewhere and copied into them.
class Swapchain
{
  public:
    Swapchain(Device const &device, VkExtent2D windowSize);
    ~Swapchain();

    // after a resize, or when presenting reported the images out of date
    void recreate(VkExtent2D windowSize);

    VkSwapchainKHR handle() const
    {
        return mSwapchain;
    }
    VkExtent2D extent() const
    {
        return mExtent;
    }
    VkFormat colorFormat() const
    {
        return mColorFormat;
    }
    size_t imageCount() const
    {
        return mImages.size();
    }
    VkImage image(size_t index) const
    {
        return mImages[index];
    }
    VkImageView view(size_t index) const
    {
        return mViews[index];
    }

  private:
    Swapchain(Swapchain const &);
    Swapchain &operator=(Swapchain const &);

    void create(VkExtent2D windowSize, VkSwapchainKHR previous);
    void destroyImages();

    Device const &mDevice;
    VkSwapchainKHR mSwapchain;
    VkExtent2D mExtent;
    VkFormat mColorFormat;
    std::vector<VkImage> mImages;
    std::vector<VkImageView> mViews;
};

VkImageView createImageView(VkDevice device, VkImage image, VkFormat format, VkImageAspectFlags aspects);

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_SWAPCHAIN_H_
