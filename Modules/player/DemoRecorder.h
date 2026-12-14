#ifndef MUTALISK_DEMO_RECORDER_H_
#define MUTALISK_DEMO_RECORDER_H_

#include "VideoEncoder.h"
#include <Modules/vulkan/FrameCapture.h>

#include <deque>

namespace mutalisk
{

  // Steps the demo by whole frames of the video, however long each takes to draw, and encodes the drawn frames.
class DemoRecorder
{
  public:
    DemoRecorder(vulkan::Device const &device, VideoFormat const &format, VideoFiles const &files);

    // the demo time of the frame to draw next
    double time() const
    {
        return double(mFramesCaptured) / mFramesPerSecond;
    }

    // after the frame is drawn into the target and presentToWindow has copied it
    void capture(VkCommandBuffer commands, vulkan::RenderTarget const &target, size_t frameSlot);
    // after FrameLoop::begin, which waited for the GPU to finish the frame the slot held before
    void encodeFinishedFrame(size_t frameSlot);
    // waits for the GPU and encodes the frames still in flight, then waits for the video file to be written
    void finish();

  private:
    DemoRecorder(DemoRecorder const &);
    DemoRecorder &operator=(DemoRecorder const &);

    void encodeOldestFrame();

    vulkan::Device const &mDevice;
    vulkan::FrameCapture mCapture;
    VideoEncoder mEncoder;
    unsigned mFramesPerSecond;
    unsigned mFramesCaptured;
    // the slots of the captured frames not encoded yet, oldest first
    std::deque<size_t> mFramesInFlight;
};

} // namespace mutalisk

#endif // MUTALISK_DEMO_RECORDER_H_
