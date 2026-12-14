#include "DemoRecorder.h"

namespace mutalisk
{

namespace
{
VkExtent2D extentOf(VideoFormat const &format)
{
    VkExtent2D const extent = {format.width, format.height};
    return extent;
}
} // namespace

DemoRecorder::DemoRecorder(vulkan::Device const &device, VideoFormat const &format, VideoFiles const &files)
    : mDevice(device), mCapture(device, extentOf(format)), mEncoder(format, files), mFramesPerSecond(format.framesPerSecond), mFramesCaptured(0)
{
}

void DemoRecorder::capture(VkCommandBuffer commands, vulkan::RenderTarget const &target, size_t frameSlot)
{
    mCapture.copy(commands, target, frameSlot);
    mFramesInFlight.push_back(frameSlot);
    ++mFramesCaptured;
}

void DemoRecorder::encodeFinishedFrame(size_t frameSlot)
{
    if (!mFramesInFlight.empty() && mFramesInFlight.front() == frameSlot)
    {
        encodeOldestFrame();
    }
}

void DemoRecorder::finish()
{
    vkDeviceWaitIdle(mDevice.device());
    while (!mFramesInFlight.empty())
    {
        encodeOldestFrame();
    }
    mEncoder.finish();
}

void DemoRecorder::encodeOldestFrame()
{
    mEncoder.write(mCapture.pixels(mFramesInFlight.front()));
    mFramesInFlight.pop_front();
}

} // namespace mutalisk
