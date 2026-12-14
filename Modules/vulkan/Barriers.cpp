#include "Barriers.h"

namespace mutalisk
{
namespace vulkan
{

void transition(VkCommandBuffer commands, VkImage image, VkImageAspectFlags aspects, ImageUse const &from, ImageUse const &to, uint32_t mipLevels)
{
    VkImageMemoryBarrier2 barrier = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    barrier.srcStageMask = (from.stages == VK_PIPELINE_STAGE_2_NONE) ? VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT : from.stages;
    barrier.srcAccessMask = from.access;
    barrier.dstStageMask = (to.stages == VK_PIPELINE_STAGE_2_NONE) ? VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT : to.stages;
    barrier.dstAccessMask = to.access;
    barrier.oldLayout = from.layout;
    barrier.newLayout = to.layout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = aspects;
    barrier.subresourceRange.levelCount = mipLevels;
    barrier.subresourceRange.layerCount = 1;

    VkDependencyInfo dependency = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.imageMemoryBarrierCount = 1;
    dependency.pImageMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(commands, &dependency);
}

} // namespace vulkan
} // namespace mutalisk
