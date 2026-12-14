#ifndef MUTALISK_VULKAN_DEVICE_H_
#define MUTALISK_VULKAN_DEVICE_H_

#include <vulkan/vulkan.h>
#include <string>

struct SDL_Window;

namespace mutalisk
{
namespace vulkan
{
  // throws std::runtime_error naming the call when it did not succeed
void check(VkResult result, char const *call);

  // The Vulkan 1.3 instance, window surface, logical device and its one graphics and present queue.
class Device
{
  public:
    explicit Device(SDL_Window &window);
    ~Device();

    VkInstance instance() const
    {
        return mInstance;
    }
    VkSurfaceKHR surface() const
    {
        return mSurface;
    }
    VkPhysicalDevice physicalDevice() const
    {
        return mPhysicalDevice;
    }
    VkDevice device() const
    {
        return mDevice;
    }
    VkQueue queue() const
    {
        return mQueue;
    }
    uint32_t queueFamily() const
    {
        return mQueueFamily;
    }
    std::string const &name() const
    {
        return mName;
    }

    uint32_t memoryType(uint32_t allowedTypes, VkMemoryPropertyFlags properties) const;
    // from VK_KHR_push_descriptor, which every draw uses to hand over its resources
    PFN_vkCmdPushDescriptorSetKHR pushDescriptorSet() const
    {
        return mPushDescriptorSet;
    }

    // whether the GPU reports its memory use (VK_EXT_memory_budget), and the bytes of its device local heaps in use
    bool reportsVideoMemory() const
    {
        return mHasMemoryBudget;
    }
    uint64_t videoMemoryInUse() const;

  private:
    Device(Device const &);
    Device &operator=(Device const &);

    void createInstance();
    void pickPhysicalDevice();
    void createDevice();

    VkInstance mInstance;
    VkDebugUtilsMessengerEXT mMessenger;
    VkSurfaceKHR mSurface;
    VkPhysicalDevice mPhysicalDevice;
    VkDevice mDevice;
    VkQueue mQueue;
    uint32_t mQueueFamily;
    std::string mName;
    PFN_vkCmdPushDescriptorSetKHR mPushDescriptorSet;
    bool mHasMemoryBudget;
};

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_DEVICE_H_
