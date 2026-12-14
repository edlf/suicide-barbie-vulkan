#include "Swapchain.h"

#include <algorithm>
#include <stdexcept>

namespace mutalisk
{
namespace vulkan
{

namespace
{
  // the demo was made for 8 bit framebuffers without sRGB conversion
VkSurfaceFormatKHR pickColorFormat(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface)
{
    uint32_t count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &count, 0);
    std::vector<VkSurfaceFormatKHR> formats(count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &count, formats.data());
    VkFormat const wanted[] = {VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM};
    for (VkFormat format : wanted)
    {
        for (size_t q = 0; q < formats.size(); ++q)
        {
            if (formats[q].format == format && formats[q].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            {
                return formats[q];
            }
        }
    }
    if (formats.empty())
    {
        throw std::runtime_error("the window surface offers no image formats");
    }
    return formats[0];
}

VkExtent2D clampExtent(VkSurfaceCapabilitiesKHR const &capabilities, VkExtent2D windowSize)
{
    if (capabilities.currentExtent.width != UINT32_MAX)
    {
        return capabilities.currentExtent;
    }
    VkExtent2D extent;
    extent.width = std::max(capabilities.minImageExtent.width, std::min(capabilities.maxImageExtent.width, windowSize.width));
    extent.height = std::max(capabilities.minImageExtent.height, std::min(capabilities.maxImageExtent.height, windowSize.height));
    return extent;
}
} // namespace

VkImageView createImageView(VkDevice device, VkImage image, VkFormat format, VkImageAspectFlags aspects)
{
    VkImageViewCreateInfo info = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    info.image = image;
    info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    info.format = format;
    info.subresourceRange.aspectMask = aspects;
    info.subresourceRange.levelCount = 1;
    info.subresourceRange.layerCount = 1;
    VkImageView view = VK_NULL_HANDLE;
    check(vkCreateImageView(device, &info, 0, &view), "vkCreateImageView");
    return view;
}

Swapchain::Swapchain(Device const &device, VkExtent2D windowSize) : mDevice(device), mSwapchain(VK_NULL_HANDLE), mColorFormat(VK_FORMAT_UNDEFINED)
{
    mExtent.width = mExtent.height = 0;
    create(windowSize, VK_NULL_HANDLE);
}

Swapchain::~Swapchain()
{
    destroyImages();
    vkDestroySwapchainKHR(mDevice.device(), mSwapchain, 0);
}

void Swapchain::recreate(VkExtent2D windowSize)
{
    vkDeviceWaitIdle(mDevice.device());
    destroyImages();
    VkSwapchainKHR const previous = mSwapchain;
    create(windowSize, previous);
    vkDestroySwapchainKHR(mDevice.device(), previous, 0);
}

void Swapchain::create(VkExtent2D windowSize, VkSwapchainKHR previous)
{
    VkSurfaceCapabilitiesKHR capabilities;
    check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(mDevice.physicalDevice(), mDevice.surface(), &capabilities), "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
    VkSurfaceFormatKHR const format = pickColorFormat(mDevice.physicalDevice(), mDevice.surface());
    mColorFormat = format.format;
    mExtent = clampExtent(capabilities, windowSize);

    uint32_t imageCount = std::max(capabilities.minImageCount, 2u);
    if (capabilities.maxImageCount > 0)
    {
        imageCount = std::min(imageCount, capabilities.maxImageCount);
    }

    VkSwapchainCreateInfoKHR info = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    info.surface = mDevice.surface();
    info.minImageCount = imageCount;
    info.imageFormat = format.format;
    info.imageColorSpace = format.colorSpace;
    info.imageExtent = mExtent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = capabilities.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;
    info.oldSwapchain = previous;
    check(vkCreateSwapchainKHR(mDevice.device(), &info, 0, &mSwapchain), "vkCreateSwapchainKHR");

    uint32_t count = 0;
    vkGetSwapchainImagesKHR(mDevice.device(), mSwapchain, &count, 0);
    mImages.resize(count);
    vkGetSwapchainImagesKHR(mDevice.device(), mSwapchain, &count, mImages.data());
    for (size_t q = 0; q < mImages.size(); ++q)
    {
        mViews.push_back(createImageView(mDevice.device(), mImages[q], mColorFormat, VK_IMAGE_ASPECT_COLOR_BIT));
    }
}

void Swapchain::destroyImages()
{
    VkDevice const device = mDevice.device();
    for (size_t q = 0; q < mViews.size(); ++q)
    {
        vkDestroyImageView(device, mViews[q], 0);
    }
    mViews.clear();
    mImages.clear();
}

} // namespace vulkan
} // namespace mutalisk
