#include "Buffer.h"
#include "FrameLoop.h"

#include <memory>
#include <string.h>

namespace mutalisk
{
namespace vulkan
{

Buffer::Buffer(Device const &device, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags memoryProperties)
    : mDevice(device.device()), mBuffer(VK_NULL_HANDLE), mMemory(VK_NULL_HANDLE), mSize(size), mMapped(0)
{
    VkBufferCreateInfo info = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size = size;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    check(vkCreateBuffer(mDevice, &info, 0, &mBuffer), "vkCreateBuffer");

    VkMemoryRequirements requirements;
    vkGetBufferMemoryRequirements(mDevice, mBuffer, &requirements);
    VkMemoryAllocateInfo allocation = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = device.memoryType(requirements.memoryTypeBits, memoryProperties);
    check(vkAllocateMemory(mDevice, &allocation, 0, &mMemory), "vkAllocateMemory (buffer)");
    check(vkBindBufferMemory(mDevice, mBuffer, mMemory, 0), "vkBindBufferMemory");

    if (memoryProperties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
    {
        check(vkMapMemory(mDevice, mMemory, 0, VK_WHOLE_SIZE, 0, &mMapped), "vkMapMemory");
    }
}

Buffer::~Buffer()
{
    vkDestroyBuffer(mDevice, mBuffer, 0);
    vkFreeMemory(mDevice, mMemory, 0);
}

Buffer *Buffer::createFilled(Device const &device, FrameLoop &frames, void const *data, VkDeviceSize size, VkBufferUsageFlags usage)
{
    Buffer staging(device, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    memcpy(staging.mapped(), data, static_cast<size_t>(size));

    std::unique_ptr<Buffer> buffer(new Buffer(device, size, usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
    VkCommandBuffer const commands = frames.beginOneTimeCommands();
    VkBufferCopy const region = {0, 0, size};
    vkCmdCopyBuffer(commands, staging.handle(), buffer->handle(), 1, &region);
    frames.submitOneTimeCommands(commands);
    return buffer.release();
}

} // namespace vulkan
} // namespace mutalisk
