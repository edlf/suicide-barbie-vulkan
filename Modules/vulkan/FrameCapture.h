#ifndef MUTALISK_VULKAN_FRAME_CAPTURE_H_
#define MUTALISK_VULKAN_FRAME_CAPTURE_H_

#include "Buffer.h"
#include "FrameLoop.h"
#include "RenderTarget.h"

#include <memory>

namespace mutalisk
{
namespace vulkan
{
  // Copies the drawn frames of a render target into memory the CPU reads, one copy for each frame in flight. A frame's
  // pixels are ready once the GPU has finished the frame, which FrameLoop::begin waits for when its slot comes round again.
class FrameCapture
{
  public:
    FrameCapture(Device const &device, VkExtent2D extent);

    // the target has the capture's extent, and its colour image is a transfer source, as presentToWindow leaves it
    void copy(VkCommandBuffer commands, RenderTarget const &target, size_t frameSlot) const;

    // the RGBA pixels of the frame last copied in the slot, top row first
    void const *pixels(size_t frameSlot) const;
    VkDeviceSize frameBytes() const
    {
        return VkDeviceSize(mExtent.width) * mExtent.height * BytesPerPixel;
    }

  private:
    FrameCapture(FrameCapture const &);
    FrameCapture &operator=(FrameCapture const &);

    static uint32_t const BytesPerPixel = 4;

    VkExtent2D mExtent;
    std::unique_ptr<Buffer> mFrames[FrameLoop::FramesInFlight];
};

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_FRAME_CAPTURE_H_
