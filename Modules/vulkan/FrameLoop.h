#ifndef MUTALISK_VULKAN_FRAME_LOOP_H_
#define MUTALISK_VULKAN_FRAME_LOOP_H_

#include "Barriers.h"
#include "Swapchain.h"

namespace mutalisk
{
namespace vulkan
{
  // Records and presents one frame at a time, with two frames in flight.
class FrameLoop
{
  public:
    FrameLoop(Device const &device, Swapchain &swapchain);
    ~FrameLoop();

    // Waits for the frame's resources, acquires a window image and starts recording. Returns false, without starting
    // a frame, when the window images had to be recreated first.
    bool begin(VkExtent2D windowSize);
    VkCommandBuffer commands() const
    {
        return mFrames[mFrame].commands;
    }
    VkImage windowImage() const
    {
        return mSwapchain.image(mImage);
    }
    VkImageView windowView() const
    {
        return mSwapchain.view(mImage);
    }
    VkExtent2D windowExtent() const
    {
        return mSwapchain.extent();
    }
    // finishes recording, submits and presents; windowImageUse is what the frame last did with the window image
    void end(VkExtent2D windowSize, ImageUse const &windowImageUse);

    // for uploads: commands recorded between these two run to completion in submitOneTimeCommands
    VkCommandBuffer beginOneTimeCommands();
    void submitOneTimeCommands(VkCommandBuffer commands);

    // which of the frames in flight is being recorded, for resources kept once per frame
    size_t frameSlot() const
    {
        return mFrame;
    }
    enum
    {
        FramesInFlight = 2
    };

  private:
    FrameLoop(FrameLoop const &);
    FrameLoop &operator=(FrameLoop const &);

    void createImageSemaphores();
    void destroyImageSemaphores();

    struct Frame
    {
        VkCommandBuffer commands;
        VkSemaphore imageAcquired;
        VkFence finished;
    };

    Device const &mDevice;
    Swapchain &mSwapchain;
    VkCommandPool mPool;
    Frame mFrames[FramesInFlight];
    // a window image may only be presented again after the semaphore of its last present was consumed
    std::vector<VkSemaphore> mRenderFinished;
    size_t mFrame;
    uint32_t mImage;
};

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_FRAME_LOOP_H_
