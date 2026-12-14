#include "FrameArena.h"

#include <stdexcept>
#include <string.h>

namespace mutalisk
{
namespace vulkan
{

FrameArena::FrameArena(Device const &device, VkDeviceSize bytesPerFrame) : mSlot(0), mUsed(0), mUniformAlignment(256)
{
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(device.physicalDevice(), &properties);
    mUniformAlignment = properties.limits.minUniformBufferOffsetAlignment;

    VkBufferUsageFlags const usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    for (int q = 0; q < FrameLoop::FramesInFlight; ++q)
    {
        mBuffers[q].reset(new Buffer(device, bytesPerFrame, usage, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT));
    }
}

void FrameArena::beginFrame(size_t frameSlot)
{
    mSlot = frameSlot;
    mUsed = 0;
}

ArenaSlice FrameArena::allocate(VkDeviceSize size, VkDeviceSize alignment)
{
    Buffer const &buffer = *mBuffers[mSlot];
    VkDeviceSize const offset = (mUsed + alignment - 1) / alignment * alignment;
    if (offset + size > buffer.size())
    {
        throw std::runtime_error("a frame needs more than the " + std::to_string(buffer.size()) + " bytes of its arena");
    }
    mUsed = offset + size;

    ArenaSlice slice;
    slice.buffer = buffer.handle();
    slice.offset = offset;
    slice.data = static_cast<char *>(buffer.mapped()) + offset;
    return slice;
}

ArenaSlice FrameArena::copy(void const *data, VkDeviceSize size, VkDeviceSize alignment)
{
    ArenaSlice const slice = allocate(size, alignment);
    memcpy(slice.data, data, static_cast<size_t>(size));
    return slice;
}

} // namespace vulkan
} // namespace mutalisk
