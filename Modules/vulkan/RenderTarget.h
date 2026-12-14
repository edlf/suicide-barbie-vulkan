#ifndef MUTALISK_VULKAN_RENDER_TARGET_H_
#define MUTALISK_VULKAN_RENDER_TARGET_H_

#include "Device.h"

namespace mutalisk
{
namespace vulkan
{
  // what the pipelines drawing into a target are made for; VK_FORMAT_UNDEFINED is no depth buffer
struct TargetFormat
{
    VkFormat color;
    VkFormat depthStencil;
    VkSampleCountFlagBits samples;
};

  // A colour image the frame is drawn into and later sampled or copied from, with its own depth and stencil buffer.
  // A multisampled target is drawn into its multisampled images and resolved into the colour image at the end of the drawing.
class RenderTarget
{
  public:
    static VkFormat const ColorFormat = VK_FORMAT_R8G8B8A8_UNORM;
    enum Depth
    {
        WithoutDepth,
        WithDepth
    };

    RenderTarget(Device const &device, VkExtent2D extent, Depth depth, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT);
    ~RenderTarget();

    // the GPU must have finished with the images
    void resize(VkExtent2D extent);

    VkExtent2D extent() const
    {
        return mExtent;
    }
    TargetFormat format() const;
    bool multisampled() const
    {
        return mSamples != VK_SAMPLE_COUNT_1_BIT;
    }

    // the single sampled colour image: the result of the drawing
    VkImage colorImage() const
    {
        return mColorImage;
    }
    VkImageView colorView() const
    {
        return mColorView;
    }
    // what the drawing goes to: the multisampled colour image, or the colour image itself
    VkImage drawingImage() const
    {
        return multisampled() ? mMultisampledImage : mColorImage;
    }
    VkImageView drawingView() const
    {
        return multisampled() ? mMultisampledView : mColorView;
    }
    VkImage depthImage() const
    {
        return mDepthImage;
    }
    VkImageView depthView() const
    {
        return mDepthView;
    }
    VkFormat depthFormat() const
    {
        return mDepthFormat;
    }

    // the depth format the scenes are drawn with: with a stencil, which the mirror of the phone scene needs
    static VkFormat pickDepthFormat(VkPhysicalDevice physicalDevice);
    // the wanted sample count, or the highest one below it the GPU draws colour, depth and stencil with
    static VkSampleCountFlagBits pickSampleCount(VkPhysicalDevice physicalDevice, VkSampleCountFlagBits wanted);

  private:
    RenderTarget(RenderTarget const &);
    RenderTarget &operator=(RenderTarget const &);

    void create();
    void destroy();
    VkImage createImage(VkFormat format, VkImageUsageFlags usage, VkSampleCountFlagBits samples, VkDeviceMemory &memory) const;

    Device const &mDevice;
    VkExtent2D mExtent;
    bool mHasDepth;
    VkFormat mDepthFormat;
    VkSampleCountFlagBits mSamples;
    VkImage mColorImage;
    VkDeviceMemory mColorMemory;
    VkImageView mColorView;
    VkImage mMultisampledImage;
    VkDeviceMemory mMultisampledMemory;
    VkImageView mMultisampledView;
    VkImage mDepthImage;
    VkDeviceMemory mDepthMemory;
    VkImageView mDepthView;
};

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_RENDER_TARGET_H_
