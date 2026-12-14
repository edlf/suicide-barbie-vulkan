#include "Overlay.h"

#include <Modules/vulkan/Barriers.h>

#include <SDL3/SDL_log.h>
#include <algorithm>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_vulkan.h>
#include <stdexcept>

namespace
{
  // the descriptor pool ImGui makes for itself: the font atlas and a few textures; the backend wants more than its minimum
uint32_t const OverlayTextureCount = IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE + 8;

  // ImGui reports the results of its own Vulkan calls here, also from places that must not throw
void logFailure(VkResult result)
{
    if (result != VK_SUCCESS)
    {
        SDL_Log("Dear ImGui: a Vulkan call returned %d", static_cast<int>(result));
    }
}
} // namespace

namespace debug
{

Overlay::Overlay(SDL_Window &window, mutalisk::vulkan::Device const &device, mutalisk::vulkan::Swapchain const &swapchain, Playback &playback)
    : mDevice(device), mPlayback(playback), mWindowFormat(swapchain.colorFormat()), mVisible(false)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = 0;   // nothing to remember between runs
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForVulkan(&window);

    ImGui_ImplVulkan_InitInfo info = {};
    info.ApiVersion = VK_API_VERSION_1_3;
    info.Instance = device.instance();
    info.PhysicalDevice = device.physicalDevice();
    info.Device = device.device();
    info.QueueFamily = device.queueFamily();
    info.Queue = device.queue();
    info.DescriptorPoolSize = OverlayTextureCount;
    info.MinImageCount = 2;
    info.ImageCount = static_cast<uint32_t>(std::max<size_t>(swapchain.imageCount(), 2));
    info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    info.UseDynamicRendering = true;
    info.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    info.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
    info.PipelineRenderingCreateInfo.pColorAttachmentFormats = &mWindowFormat;
    info.CheckVkResultFn = logFailure;
    if (!ImGui_ImplVulkan_Init(&info))
    {
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        throw std::runtime_error("cannot start the Vulkan backend of Dear ImGui");
    }
}

Overlay::~Overlay()
{
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void Overlay::handleEvent(SDL_Event const &event)
{
    ImGui_ImplSDL3_ProcessEvent(&event);
}

bool Overlay::wantsKeyboard() const
{
    return mVisible && ImGui::GetIO().WantCaptureKeyboard;
}

void Overlay::draw(VkCommandBuffer commands, VkImage windowImage, VkImageView windowView, VkExtent2D windowExtent)
{
    using namespace mutalisk::vulkan;
    buildFrame();
    transition(commands, windowImage, VK_IMAGE_ASPECT_COLOR_BIT, use::TransferDestination, use::ColorTarget);
    render(commands, windowView, windowExtent);
}

void Overlay::buildFrame()
{
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    mMeter.draw(mDevice);
    mPlaybackWindow.draw(mPlayback);
    ImGui::Render();
}

void Overlay::render(VkCommandBuffer commands, VkImageView windowView, VkExtent2D windowExtent)
{
    VkRenderingAttachmentInfo color = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    color.imageView = windowView;
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

    VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea.extent = windowExtent;
    rendering.layerCount = 1;
    rendering.colorAttachmentCount = 1;
    rendering.pColorAttachments = &color;
    vkCmdBeginRendering(commands, &rendering);
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commands);
    vkCmdEndRendering(commands);
}

} // namespace debug
