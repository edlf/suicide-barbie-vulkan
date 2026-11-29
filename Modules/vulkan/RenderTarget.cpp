#include "RenderTarget.h"
#include "Swapchain.h"

#include <stdexcept>

namespace mutalisk { namespace vulkan
{

VkFormat RenderTarget::pickDepthFormat(VkPhysicalDevice physicalDevice)
{
  VkFormat const candidates[] = { VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT };
  for(VkFormat format : candidates)
  {
    VkFormatProperties properties;
    vkGetPhysicalDeviceFormatProperties(physicalDevice, format, &properties);
    if(properties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
      return format;
  }
  throw std::runtime_error("the GPU has no depth format with a stencil buffer");
}

RenderTarget::RenderTarget(Device const& device, VkExtent2D extent, Depth depth)
: mDevice(device), mExtent(extent), mHasDepth(depth == WithDepth), mDepthFormat(pickDepthFormat(device.physicalDevice())),
  mColorImage(VK_NULL_HANDLE), mColorMemory(VK_NULL_HANDLE), mColorView(VK_NULL_HANDLE),
  mDepthImage(VK_NULL_HANDLE), mDepthMemory(VK_NULL_HANDLE), mDepthView(VK_NULL_HANDLE)
{
  create();
}

RenderTarget::~RenderTarget()
{
  destroy();
}

void RenderTarget::resize(VkExtent2D extent)
{
  destroy();
  mExtent = extent;
  create();
}

void RenderTarget::create()
{
  mColorImage = createImage(ColorFormat, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
    VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, mColorMemory);
  mColorView = createImageView(mDevice.device(), mColorImage, ColorFormat, VK_IMAGE_ASPECT_COLOR_BIT);
  if(!mHasDepth)
    return;
  mDepthImage = createImage(mDepthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, mDepthMemory);
  mDepthView = createImageView(mDevice.device(), mDepthImage, mDepthFormat, VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT);
}

void RenderTarget::destroy()
{
  VkDevice const device = mDevice.device();
  vkDestroyImageView(device, mDepthView, 0);
  vkDestroyImage(device, mDepthImage, 0);
  vkFreeMemory(device, mDepthMemory, 0);
  vkDestroyImageView(device, mColorView, 0);
  vkDestroyImage(device, mColorImage, 0);
  vkFreeMemory(device, mColorMemory, 0);
  mDepthView = mColorView = VK_NULL_HANDLE;
  mDepthImage = mColorImage = VK_NULL_HANDLE;
  mDepthMemory = mColorMemory = VK_NULL_HANDLE;
}

VkImage RenderTarget::createImage(VkFormat format, VkImageUsageFlags usage, VkDeviceMemory& memory) const
{
  VkImageCreateInfo info = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
  info.imageType = VK_IMAGE_TYPE_2D;
  info.format = format;
  info.extent.width = mExtent.width;
  info.extent.height = mExtent.height;
  info.extent.depth = 1;
  info.mipLevels = 1;
  info.arrayLayers = 1;
  info.samples = VK_SAMPLE_COUNT_1_BIT;
  info.tiling = VK_IMAGE_TILING_OPTIMAL;
  info.usage = usage;
  VkImage image = VK_NULL_HANDLE;
  check(vkCreateImage(mDevice.device(), &info, 0, &image), "vkCreateImage (render target)");

  VkMemoryRequirements requirements;
  vkGetImageMemoryRequirements(mDevice.device(), image, &requirements);
  VkMemoryAllocateInfo allocation = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
  allocation.allocationSize = requirements.size;
  allocation.memoryTypeIndex = mDevice.memoryType(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  check(vkAllocateMemory(mDevice.device(), &allocation, 0, &memory), "vkAllocateMemory (render target)");
  check(vkBindImageMemory(mDevice.device(), image, memory, 0), "vkBindImageMemory (render target)");
  return image;
}

} // namespace vulkan
} // namespace mutalisk
