#ifndef MUTALISK_VULKAN_FRAME_ARENA_H_
#define MUTALISK_VULKAN_FRAME_ARENA_H_

#include "Buffer.h"
#include "FrameLoop.h"
#include <memory>

namespace mutalisk
{
namespace vulkan
{
  // a piece of the arena, valid until the same frame slot is recorded again
struct ArenaSlice
{
    VkBuffer buffer;
    VkDeviceSize offset;
    void *data;
};

  // Memory the CPU writes during a frame and the GPU reads while drawing it: uniforms, skinned vertices, particles.
  // Each frame in flight has its own part, so nothing is overwritten while the GPU still reads it.
class FrameArena
{
  public:
    FrameArena(Device const &device, VkDeviceSize bytesPerFrame);

    // forgets what the slot held two frames ago
    void beginFrame(size_t frameSlot);
    // throws when the frame needs more than bytesPerFrame
    ArenaSlice allocate(VkDeviceSize size, VkDeviceSize alignment);
    ArenaSlice copy(void const *data, VkDeviceSize size, VkDeviceSize alignment);
    VkDeviceSize uniformAlignment() const
    {
        return mUniformAlignment;
    }

  private:
    FrameArena(FrameArena const &);
    FrameArena &operator=(FrameArena const &);

    std::unique_ptr<Buffer> mBuffers[FrameLoop::FramesInFlight];
    size_t mSlot;
    VkDeviceSize mUsed;
    VkDeviceSize mUniformAlignment;
};

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_FRAME_ARENA_H_
