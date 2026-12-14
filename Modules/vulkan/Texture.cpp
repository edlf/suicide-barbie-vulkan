#include "Texture.h"
#include "Barriers.h"
#include "Buffer.h"
#include "FrameLoop.h"

#include <stb_image.h>
#include <stdexcept>
#include <string.h>

namespace mutalisk
{
namespace vulkan
{

namespace
{
uint32_t mipLevelsFor(uint32_t width, uint32_t height)
{
    uint32_t levels = 1;
    for (uint32_t size = (width > height) ? width : height; size > 1; size /= 2)
    {
        ++levels;
    }
    return levels;
}

struct StbImage
{
    stbi_uc *pixels;
    explicit StbImage(stbi_uc *pixels_) : pixels(pixels_)
    {
    }
    ~StbImage()
    {
        stbi_image_free(pixels);
    }
};
} // namespace

Texture::Texture(Device const &device, FrameLoop &frames, uint32_t width, uint32_t height, void const *rgbaPixels, Mipmaps mipmaps)
    : mDevice(device.device()), mWidth(width), mHeight(height), mMipLevels((mipmaps == WithMipmaps) ? mipLevelsFor(width, height) : 1), mImage(VK_NULL_HANDLE),
      mMemory(VK_NULL_HANDLE), mView(VK_NULL_HANDLE)
{
    createImage(device);
    upload(device, frames, rgbaPixels);

    VkImageViewCreateInfo info = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    info.image = mImage;
    info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    info.format = VK_FORMAT_R8G8B8A8_UNORM;
    info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    info.subresourceRange.levelCount = mMipLevels;
    info.subresourceRange.layerCount = 1;
    check(vkCreateImageView(mDevice, &info, 0, &mView), "vkCreateImageView (texture)");
}

Texture::~Texture()
{
    vkDestroyImageView(mDevice, mView, 0);
    vkDestroyImage(mDevice, mImage, 0);
    vkFreeMemory(mDevice, mMemory, 0);
}

Image readImage(std::string const &path)
{
    int width = 0;
    int height = 0;
    int channels = 0;
    StbImage const decoded(stbi_load(path.c_str(), &width, &height, &channels, 4));
    if (!decoded.pixels)
    {
        throw std::runtime_error("cannot read the image " + path + ": " + stbi_failure_reason());
    }
    Image image;
    image.width = static_cast<uint32_t>(width);
    image.height = static_cast<uint32_t>(height);
    image.pixels.assign(decoded.pixels, decoded.pixels + size_t(width) * height * 4);
    return image;
}

Texture *Texture::load(Device const &device, FrameLoop &frames, std::string const &path, Mipmaps mipmaps)
{
    Image const image = readImage(path);
    return new Texture(device, frames, image.width, image.height, &image.pixels[0], mipmaps);
}

void Texture::createImage(Device const &device)
{
    VkImageCreateInfo info = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = VK_FORMAT_R8G8B8A8_UNORM;
    info.extent.width = mWidth;
    info.extent.height = mHeight;
    info.extent.depth = 1;
    info.mipLevels = mMipLevels;
    info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    check(vkCreateImage(mDevice, &info, 0, &mImage), "vkCreateImage (texture)");

    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(mDevice, mImage, &requirements);
    VkMemoryAllocateInfo allocation = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = device.memoryType(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    check(vkAllocateMemory(mDevice, &allocation, 0, &mMemory), "vkAllocateMemory (texture)");
    check(vkBindImageMemory(mDevice, mImage, mMemory, 0), "vkBindImageMemory (texture)");
}

void Texture::upload(Device const &device, FrameLoop &frames, void const *rgbaPixels)
{
    VkDeviceSize const size = VkDeviceSize(mWidth) * mHeight * 4;
    Buffer staging(device, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    memcpy(staging.mapped(), rgbaPixels, static_cast<size_t>(size));

    VkCommandBuffer const commands = frames.beginOneTimeCommands();
    transition(commands, mImage, VK_IMAGE_ASPECT_COLOR_BIT, use::Nothing, use::TransferDestination, mMipLevels);
    VkBufferImageCopy region = {};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent.width = mWidth;
    region.imageExtent.height = mHeight;
    region.imageExtent.depth = 1;
    vkCmdCopyBufferToImage(commands, staging.handle(), mImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    recordMipmaps(commands);
    frames.submitOneTimeCommands(commands);
}

// Each level is a linear downscale of the one above, then every level is left ready for sampling.
void Texture::recordMipmaps(VkCommandBuffer commands) const
{
    ImageUse const transferSource = {VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT};
    int32_t width = static_cast<int32_t>(mWidth);
    int32_t height = static_cast<int32_t>(mHeight);
    for (uint32_t level = 1; level < mMipLevels; ++level)
    {
        VkImageMemoryBarrier2 barrier = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = mImage;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = level - 1;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.layerCount = 1;
        VkDependencyInfo dependency = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dependency.imageMemoryBarrierCount = 1;
        dependency.pImageMemoryBarriers = &barrier;
        vkCmdPipelineBarrier2(commands, &dependency);

        VkImageBlit blit = {};
        blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        blit.srcSubresource.mipLevel = level - 1;
        blit.srcSubresource.layerCount = 1;
        blit.srcOffsets[1].x = width;
        blit.srcOffsets[1].y = height;
        blit.srcOffsets[1].z = 1;
        width = (width > 1) ? width / 2 : 1;
        height = (height > 1) ? height / 2 : 1;
        blit.dstSubresource = blit.srcSubresource;
        blit.dstSubresource.mipLevel = level;
        blit.dstOffsets[1].x = width;
        blit.dstOffsets[1].y = height;
        blit.dstOffsets[1].z = 1;
        vkCmdBlitImage(commands, mImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, mImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
    }

  // all levels but the last are transfer sources now
    VkImageMemoryBarrier2 barriers[2] = {{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2}, {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2}};
    uint32_t barrierCount = 0;
    if (mMipLevels > 1)
    {
        VkImageMemoryBarrier2 &upper = barriers[barrierCount++];
        upper.srcStageMask = transferSource.stages;
        upper.srcAccessMask = transferSource.access;
        upper.oldLayout = transferSource.layout;
        upper.subresourceRange.levelCount = mMipLevels - 1;
    }
    VkImageMemoryBarrier2 &last = barriers[barrierCount++];
    last.srcStageMask = use::TransferDestination.stages;
    last.srcAccessMask = use::TransferDestination.access;
    last.oldLayout = use::TransferDestination.layout;
    last.subresourceRange.baseMipLevel = mMipLevels - 1;
    last.subresourceRange.levelCount = 1;
    for (uint32_t q = 0; q < barrierCount; ++q)
    {
        barriers[q].dstStageMask = use::ShaderRead.stages;
        barriers[q].dstAccessMask = use::ShaderRead.access;
        barriers[q].newLayout = use::ShaderRead.layout;
        barriers[q].srcQueueFamilyIndex = barriers[q].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barriers[q].image = mImage;
        barriers[q].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barriers[q].subresourceRange.layerCount = 1;
    }
    VkDependencyInfo dependency = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.imageMemoryBarrierCount = barrierCount;
    dependency.pImageMemoryBarriers = barriers;
    vkCmdPipelineBarrier2(commands, &dependency);
}

} // namespace vulkan
} // namespace mutalisk
