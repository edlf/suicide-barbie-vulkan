#include "Device.h"

#include <SDL3/SDL_vulkan.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_log.h>
#include <stdexcept>
#include <string.h>
#include <vector>

namespace mutalisk
{
namespace vulkan
{

void check(VkResult result, char const *call)
{
    if (result != VK_SUCCESS)
    {
        throw std::runtime_error(std::string(call) + " failed with VkResult " + std::to_string(static_cast<int>(result)));
    }
}

namespace
{
char const *const ValidationLayer = "VK_LAYER_KHRONOS_validation";

bool hasLayer(char const *name)
{
    uint32_t count = 0;
    vkEnumerateInstanceLayerProperties(&count, 0);
    std::vector<VkLayerProperties> layers(count);
    vkEnumerateInstanceLayerProperties(&count, layers.data());
    for (size_t q = 0; q < layers.size(); ++q)
    {
        if (strcmp(layers[q].layerName, name) == 0)
        {
            return true;
        }
    }
    return false;
}

VKAPI_ATTR VkBool32 VKAPI_CALL reportValidation(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                                VkDebugUtilsMessengerCallbackDataEXT const *data, void *)
{
    SDL_LogPriority const priority = (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) ? SDL_LOG_PRIORITY_ERROR : SDL_LOG_PRIORITY_WARN;
    SDL_LogMessage(SDL_LOG_CATEGORY_GPU, priority, "%s", data->pMessage);
    return VK_FALSE;
}

VkDebugUtilsMessengerCreateInfoEXT messengerInfo()
{
    VkDebugUtilsMessengerCreateInfoEXT info = {VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    info.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    info.pfnUserCallback = reportValidation;
    return info;
}

bool presentsTo(VkPhysicalDevice device, uint32_t family, VkSurfaceKHR surface)
{
    VkBool32 supported = VK_FALSE;
    vkGetPhysicalDeviceSurfaceSupportKHR(device, family, surface, &supported);
    return supported == VK_TRUE;
}

bool hasDeviceExtension(VkPhysicalDevice device, char const *name)
{
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(device, 0, &count, 0);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(device, 0, &count, extensions.data());
    for (size_t q = 0; q < extensions.size(); ++q)
    {
        if (strcmp(extensions[q].extensionName, name) == 0)
        {
            return true;
        }
    }
    return false;
}

  // a family that draws and presents, or -1
int graphicsFamily(VkPhysicalDevice device, VkSurfaceKHR surface)
{
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, 0);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());
    for (uint32_t family = 0; family < count; ++family)
    {
        if ((families[family].queueFlags & VK_QUEUE_GRAPHICS_BIT) && presentsTo(device, family, surface))
        {
            return static_cast<int>(family);
        }
    }
    return -1;
}
} // namespace

Device::Device(SDL_Window &window)
    : mInstance(VK_NULL_HANDLE), mMessenger(VK_NULL_HANDLE), mSurface(VK_NULL_HANDLE), mPhysicalDevice(VK_NULL_HANDLE), mDevice(VK_NULL_HANDLE),
      mQueue(VK_NULL_HANDLE), mQueueFamily(0), mPushDescriptorSet(0), mHasMemoryBudget(false)
{
    createInstance();
    if (!SDL_Vulkan_CreateSurface(&window, mInstance, 0, &mSurface))
    {
        throw std::runtime_error(std::string("cannot create a Vulkan surface for the window: ") + SDL_GetError());
    }
    pickPhysicalDevice();
    createDevice();
}

Device::~Device()
{
    if (mDevice)
    {
        vkDestroyDevice(mDevice, 0);
    }
    if (mSurface)
    {
        SDL_Vulkan_DestroySurface(mInstance, mSurface, 0);
    }
    if (mMessenger)
    {
        PFN_vkDestroyDebugUtilsMessengerEXT const destroy =
            reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(mInstance, "vkDestroyDebugUtilsMessengerEXT"));
        destroy(mInstance, mMessenger, 0);
    }
    if (mInstance)
    {
        vkDestroyInstance(mInstance, 0);
    }
}

void Device::createInstance()
{
    Uint32 windowExtensionCount = 0;
    char const *const *windowExtensions = SDL_Vulkan_GetInstanceExtensions(&windowExtensionCount);
    if (!windowExtensions)
    {
        throw std::runtime_error(std::string("SDL found no Vulkan support: ") + SDL_GetError());
    }
    std::vector<char const *> extensions(windowExtensions, windowExtensions + windowExtensionCount);

#if !defined(NDEBUG)
    bool const validate = hasLayer(ValidationLayer);
#else
    bool const validate = false;
#endif
    if (validate)
    {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    VkApplicationInfo application = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
    application.pApplicationName = "Suicide Barbie";
    application.pEngineName = "mutalisk";
    application.apiVersion = VK_API_VERSION_1_3;

    VkDebugUtilsMessengerCreateInfoEXT const messenger = messengerInfo();
    VkInstanceCreateInfo info = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    info.pApplicationInfo = &application;
    info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    info.ppEnabledExtensionNames = extensions.data();
    if (validate)
    {
        info.enabledLayerCount = 1;
        info.ppEnabledLayerNames = &ValidationLayer;
        info.pNext = &messenger;
    }
    check(vkCreateInstance(&info, 0, &mInstance), "vkCreateInstance");

    if (validate)
    {
        PFN_vkCreateDebugUtilsMessengerEXT const create =
            reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(mInstance, "vkCreateDebugUtilsMessengerEXT"));
        check(create(mInstance, &messenger, 0, &mMessenger), "vkCreateDebugUtilsMessengerEXT");
    }
}

// a discrete GPU when there is one, any other Vulkan 1.3 device that can present to the window otherwise
void Device::pickPhysicalDevice()
{
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(mInstance, &count, 0);
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(mInstance, &count, devices.data());

    int bestScore = -1;
    for (size_t q = 0; q < devices.size(); ++q)
    {
        VkPhysicalDeviceProperties properties;
        vkGetPhysicalDeviceProperties(devices[q], &properties);
        int const family = graphicsFamily(devices[q], mSurface);
        VkPhysicalDeviceFeatures features;
        vkGetPhysicalDeviceFeatures(devices[q], &features);
        if (properties.apiVersion < VK_API_VERSION_1_3 || family < 0 || !features.depthClamp ||
            !hasDeviceExtension(devices[q], VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME))
        {
            continue;
        }

        int const score = (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) ? 2 : 1;
        if (score > bestScore)
        {
            bestScore = score;
            mPhysicalDevice = devices[q];
            mQueueFamily = static_cast<uint32_t>(family);
            mName = properties.deviceName;
        }
    }
    if (!mPhysicalDevice)
    {
        throw std::runtime_error("no Vulkan 1.3 device with push descriptors and depth clamping can draw to the window");
    }
}

void Device::createDevice()
{
    float const priority = 1.0f;
    VkDeviceQueueCreateInfo queueInfo = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queueInfo.queueFamilyIndex = mQueueFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;

    VkPhysicalDeviceVulkan13Features features13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    features13.dynamicRendering = VK_TRUE;
    features13.synchronization2 = VK_TRUE;

  // VK_EXT_memory_budget, when there is one, only tells the debug overlay how much video memory is in use
    std::vector<char const *> extensions;
    extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    extensions.push_back(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME);
    mHasMemoryBudget = hasDeviceExtension(mPhysicalDevice, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
    if (mHasMemoryBudget)
    {
        extensions.push_back(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
    }
  // the PSP draws what is nearer than the near plane instead of clipping it, the scenes rely on that
    VkPhysicalDeviceFeatures features = {};
    features.depthClamp = VK_TRUE;

    VkDeviceCreateInfo info = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    info.pNext = &features13;
    info.pEnabledFeatures = &features;
    info.queueCreateInfoCount = 1;
    info.pQueueCreateInfos = &queueInfo;
    info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    info.ppEnabledExtensionNames = extensions.data();
    check(vkCreateDevice(mPhysicalDevice, &info, 0, &mDevice), "vkCreateDevice");
    vkGetDeviceQueue(mDevice, mQueueFamily, 0, &mQueue);
    mPushDescriptorSet = reinterpret_cast<PFN_vkCmdPushDescriptorSetKHR>(vkGetDeviceProcAddr(mDevice, "vkCmdPushDescriptorSetKHR"));
}

uint32_t Device::memoryType(uint32_t allowedTypes, VkMemoryPropertyFlags properties) const
{
    VkPhysicalDeviceMemoryProperties memory;
    vkGetPhysicalDeviceMemoryProperties(mPhysicalDevice, &memory);
    for (uint32_t type = 0; type < memory.memoryTypeCount; ++type)
    {
        if ((allowedTypes & (1u << type)) && (memory.memoryTypes[type].propertyFlags & properties) == properties)
        {
            return type;
        }
    }
    throw std::runtime_error("no Vulkan memory type has the required properties");
}

uint64_t Device::videoMemoryInUse() const
{
    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT};
    VkPhysicalDeviceMemoryProperties2 properties = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2};
    properties.pNext = &budget;
    vkGetPhysicalDeviceMemoryProperties2(mPhysicalDevice, &properties);
    uint64_t used = 0;
    for (uint32_t heap = 0; heap < properties.memoryProperties.memoryHeapCount; ++heap)
    {
        if (properties.memoryProperties.memoryHeaps[heap].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
        {
            used += budget.heapUsage[heap];
        }
    }
    return used;
}

} // namespace vulkan
} // namespace mutalisk
