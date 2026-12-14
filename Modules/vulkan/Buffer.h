#ifndef MUTALISK_VULKAN_BUFFER_H_
#define MUTALISK_VULKAN_BUFFER_H_

#include "Device.h"

namespace mutalisk
{
namespace vulkan
{
class FrameLoop;

  // A buffer with its own memory, either mapped for the CPU or only visible to the GPU.
class Buffer
{
  public:
    Buffer(Device const &device, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags memoryProperties);
    ~Buffer();

    // a GPU only buffer holding a copy of the data
    static Buffer *createFilled(Device const &device, FrameLoop &frames, void const *data, VkDeviceSize size, VkBufferUsageFlags usage);

    VkBuffer handle() const
    {
        return mBuffer;
    }
    VkDeviceSize size() const
    {
        return mSize;
    }
    // null when the memory is not visible to the CPU
    void *mapped() const
    {
        return mMapped;
    }

  private:
    Buffer(Buffer const &);
    Buffer &operator=(Buffer const &);

    VkDevice mDevice;
    VkBuffer mBuffer;
    VkDeviceMemory mMemory;
    VkDeviceSize mSize;
    void *mMapped;
};

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_BUFFER_H_
