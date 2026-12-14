#include "FrameLoop.h"
#include "Barriers.h"

namespace mutalisk
{
namespace vulkan
{

namespace
{
VkSemaphore createSemaphore(VkDevice device)
{
    VkSemaphoreCreateInfo info = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkSemaphore semaphore = VK_NULL_HANDLE;
    check(vkCreateSemaphore(device, &info, 0, &semaphore), "vkCreateSemaphore");
    return semaphore;
}

bool outOfDate(VkResult result)
{
    return result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR;
}
} // namespace

FrameLoop::FrameLoop(Device const &device, Swapchain &swapchain) : mDevice(device), mSwapchain(swapchain), mPool(VK_NULL_HANDLE), mFrame(0), mImage(0)
{
    VkCommandPoolCreateInfo poolInfo = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = device.queueFamily();
    check(vkCreateCommandPool(device.device(), &poolInfo, 0, &mPool), "vkCreateCommandPool");

    for (int q = 0; q < FramesInFlight; ++q)
    {
        VkCommandBufferAllocateInfo allocation = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        allocation.commandPool = mPool;
        allocation.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocation.commandBufferCount = 1;
        check(vkAllocateCommandBuffers(device.device(), &allocation, &mFrames[q].commands), "vkAllocateCommandBuffers");
        mFrames[q].imageAcquired = createSemaphore(device.device());

        VkFenceCreateInfo fenceInfo = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        check(vkCreateFence(device.device(), &fenceInfo, 0, &mFrames[q].finished), "vkCreateFence");
    }
    createImageSemaphores();
}

FrameLoop::~FrameLoop()
{
    VkDevice const device = mDevice.device();
    vkDeviceWaitIdle(device);
    destroyImageSemaphores();
    for (int q = 0; q < FramesInFlight; ++q)
    {
        vkDestroySemaphore(device, mFrames[q].imageAcquired, 0);
        vkDestroyFence(device, mFrames[q].finished, 0);
    }
    vkDestroyCommandPool(device, mPool, 0);
}

void FrameLoop::createImageSemaphores()
{
    for (size_t q = 0; q < mSwapchain.imageCount(); ++q)
    {
        mRenderFinished.push_back(createSemaphore(mDevice.device()));
    }
}

void FrameLoop::destroyImageSemaphores()
{
    for (size_t q = 0; q < mRenderFinished.size(); ++q)
    {
        vkDestroySemaphore(mDevice.device(), mRenderFinished[q], 0);
    }
    mRenderFinished.clear();
}

bool FrameLoop::begin(VkExtent2D windowSize)
{
    Frame &frame = mFrames[mFrame];
    check(vkWaitForFences(mDevice.device(), 1, &frame.finished, VK_TRUE, UINT64_MAX), "vkWaitForFences");

    VkResult const acquired = vkAcquireNextImageKHR(mDevice.device(), mSwapchain.handle(), UINT64_MAX, frame.imageAcquired, VK_NULL_HANDLE, &mImage);
    if (acquired == VK_ERROR_OUT_OF_DATE_KHR)
    {
        mSwapchain.recreate(windowSize);
        destroyImageSemaphores();
        createImageSemaphores();
        return false;
    }
    if (acquired != VK_SUBOPTIMAL_KHR)
    {
        check(acquired, "vkAcquireNextImageKHR");
    }
    check(vkResetFences(mDevice.device(), 1, &frame.finished), "vkResetFences");

    check(vkResetCommandBuffer(frame.commands, 0), "vkResetCommandBuffer");
    VkCommandBufferBeginInfo beginInfo = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(frame.commands, &beginInfo), "vkBeginCommandBuffer");
  // every pipeline takes them as dynamic state, which needs a value before the first draw
    float const noBlendConstants[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    vkCmdSetBlendConstants(frame.commands, noBlendConstants);
    return true;
}

void FrameLoop::end(VkExtent2D windowSize, ImageUse const &windowImageUse)
{
    Frame &frame = mFrames[mFrame];
    transition(frame.commands, mSwapchain.image(mImage), VK_IMAGE_ASPECT_COLOR_BIT, windowImageUse, use::Present);
    check(vkEndCommandBuffer(frame.commands), "vkEndCommandBuffer");

  // the first write to the window image, a copy or the overlay's drawing, waits for the image to be acquired
    VkPipelineStageFlags const waitStage = VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &frame.imageAcquired;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &frame.commands;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &mRenderFinished[mImage];
    check(vkQueueSubmit(mDevice.queue(), 1, &submit, frame.finished), "vkQueueSubmit");

    VkSwapchainKHR const swapchain = mSwapchain.handle();
    VkPresentInfoKHR present = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &mRenderFinished[mImage];
    present.swapchainCount = 1;
    present.pSwapchains = &swapchain;
    present.pImageIndices = &mImage;
    VkResult const presented = vkQueuePresentKHR(mDevice.queue(), &present);
    bool const resized = mSwapchain.extent().width != windowSize.width || mSwapchain.extent().height != windowSize.height;
    if (outOfDate(presented) || resized)
    {
        mSwapchain.recreate(windowSize);
        destroyImageSemaphores();
        createImageSemaphores();
    }
    else
    {
        check(presented, "vkQueuePresentKHR");
    }
    mFrame = (mFrame + 1) % FramesInFlight;
}

VkCommandBuffer FrameLoop::beginOneTimeCommands()
{
    VkCommandBufferAllocateInfo allocation = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    allocation.commandPool = mPool;
    allocation.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocation.commandBufferCount = 1;
    VkCommandBuffer commands = VK_NULL_HANDLE;
    check(vkAllocateCommandBuffers(mDevice.device(), &allocation, &commands), "vkAllocateCommandBuffers");

    VkCommandBufferBeginInfo beginInfo = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(commands, &beginInfo), "vkBeginCommandBuffer");
    return commands;
}

void FrameLoop::submitOneTimeCommands(VkCommandBuffer commands)
{
    check(vkEndCommandBuffer(commands), "vkEndCommandBuffer");
    VkSubmitInfo submit = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &commands;
    check(vkQueueSubmit(mDevice.queue(), 1, &submit, VK_NULL_HANDLE), "vkQueueSubmit");
    check(vkQueueWaitIdle(mDevice.queue()), "vkQueueWaitIdle");
    vkFreeCommandBuffers(mDevice.device(), mPool, 1, &commands);
}

} // namespace vulkan
} // namespace mutalisk
