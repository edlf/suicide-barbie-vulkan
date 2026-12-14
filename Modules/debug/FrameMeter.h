#ifndef DEBUG_FRAME_METER_H_
#define DEBUG_FRAME_METER_H_

#include <Modules/vulkan/Device.h>

namespace debug
{
  // The frame time and memory meter of Argon, top-right: the average FPS and frame time over the last 120 frames,
  // the worst of them, the process's RAM and the GPU's video memory, and a line graph of the frame times
  // (green under 16.7 ms, yellow under 33.3 ms, red above).
class FrameMeter
{
  public:
    FrameMeter();

    void recordFrame(float seconds);
    // into the current ImGui frame
    void draw(mutalisk::vulkan::Device const &device);

  private:
    enum
    {
        History = 120
    };

    float averageMs() const;
    float worstMs() const;
    void drawGraph(float left, float top, float worst) const;
    void sampleMemoryUse(mutalisk::vulkan::Device const &device);

    float mFrameMs[History];
    int mNext;
    double mMemorySampledAt;
    char mMemoryText[64];
};
} // namespace debug

#endif // DEBUG_FRAME_METER_H_
