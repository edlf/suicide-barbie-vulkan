#include "Present.h"
#include "Barriers.h"

namespace mutalisk
{
namespace vulkan
{

VkRect2D letterbox(VkExtent2D window, uint32_t screenWidth, uint32_t screenHeight)
{
    VkRect2D area;
    area.extent = window;
    if (uint64_t(window.width) * screenHeight > uint64_t(window.height) * screenWidth)
    {
        area.extent.width = static_cast<uint32_t>(uint64_t(window.height) * screenWidth / screenHeight);
    }
    else
    {
        area.extent.height = static_cast<uint32_t>(uint64_t(window.width) * screenHeight / screenWidth);
    }
    area.extent.width = (area.extent.width > 0) ? area.extent.width : 1;
    area.extent.height = (area.extent.height > 0) ? area.extent.height : 1;
    area.offset.x = static_cast<int32_t>((window.width - area.extent.width) / 2);
    area.offset.y = static_cast<int32_t>((window.height - area.extent.height) / 2);
    return area;
}

void presentToWindow(VkCommandBuffer commands, RenderTarget const &target, VkImage windowImage, VkRect2D area)
{
    ImageUse const transferSource = {VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT};
    transition(commands, target.colorImage(), VK_IMAGE_ASPECT_COLOR_BIT, use::ColorTarget, transferSource);
    transition(commands, windowImage, VK_IMAGE_ASPECT_COLOR_BIT, use::Nothing, use::TransferDestination);

    VkClearColorValue const black = {};
    VkImageSubresourceRange whole = {};
    whole.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    whole.levelCount = 1;
    whole.layerCount = 1;
    vkCmdClearColorImage(commands, windowImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &whole);

    VkImageMemoryBarrier2 cleared = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    cleared.srcStageMask = cleared.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
    cleared.srcAccessMask = cleared.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    cleared.oldLayout = cleared.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    cleared.srcQueueFamilyIndex = cleared.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    cleared.image = windowImage;
    cleared.subresourceRange = whole;
    VkDependencyInfo dependency = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.imageMemoryBarrierCount = 1;
    dependency.pImageMemoryBarriers = &cleared;
    vkCmdPipelineBarrier2(commands, &dependency);

    VkImageBlit blit = {};
    blit.srcSubresource.aspectMask = blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    blit.srcSubresource.layerCount = blit.dstSubresource.layerCount = 1;
    blit.srcOffsets[1].x = static_cast<int32_t>(target.extent().width);
    blit.srcOffsets[1].y = static_cast<int32_t>(target.extent().height);
    blit.srcOffsets[1].z = 1;
    blit.dstOffsets[0].x = area.offset.x;
    blit.dstOffsets[0].y = area.offset.y;
    blit.dstOffsets[1].x = area.offset.x + static_cast<int32_t>(area.extent.width);
    blit.dstOffsets[1].y = area.offset.y + static_cast<int32_t>(area.extent.height);
    blit.dstOffsets[1].z = 1;
    vkCmdBlitImage(
        commands, target.colorImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, windowImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
}

} // namespace vulkan
} // namespace mutalisk
