#include "FrameCapture.h"

#include <stdexcept>

namespace mutalisk
{
namespace vulkan
{

FrameCapture::FrameCapture(Device const &device, VkExtent2D extent) : mExtent(extent)
{
    if (RenderTarget::ColorFormat != VK_FORMAT_R8G8B8A8_UNORM)
    {
        throw std::logic_error("the frame capture reads RGBA pixels, the render targets have another format");
    }
    VkMemoryPropertyFlags const readByCpu = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
    for (size_t slot = 0; slot < FrameLoop::FramesInFlight; ++slot)
    {
        mFrames[slot].reset(new Buffer(device, frameBytes(), VK_BUFFER_USAGE_TRANSFER_DST_BIT, readByCpu));
    }
}

void FrameCapture::copy(VkCommandBuffer commands, RenderTarget const &target, size_t frameSlot) const
{
    if (target.extent().width != mExtent.width || target.extent().height != mExtent.height)
    {
        throw std::logic_error("the render target and the frame capture differ in size");
    }

    VkBufferImageCopy region = {};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent.width = mExtent.width;
    region.imageExtent.height = mExtent.height;
    region.imageExtent.depth = 1;
    vkCmdCopyImageToBuffer(commands, target.colorImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, mFrames[frameSlot]->handle(), 1, &region);

    VkMemoryBarrier2 readableByCpu = {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    readableByCpu.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
    readableByCpu.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    readableByCpu.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
    readableByCpu.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo dependency = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &readableByCpu;
    vkCmdPipelineBarrier2(commands, &dependency);
}

void const *FrameCapture::pixels(size_t frameSlot) const
{
    return mFrames[frameSlot]->mapped();
}

} // namespace vulkan
} // namespace mutalisk
