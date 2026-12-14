#ifndef DEBUG_OVERLAY_H_
#define DEBUG_OVERLAY_H_

#include "FrameMeter.h"
#include "PlaybackWindow.h"

#include <Modules/vulkan/Swapchain.h>

struct SDL_Window;
union SDL_Event;

namespace debug
{
  // Dear ImGui over the finished frame, drawn straight into the window image. Hidden until toggled (F12);
  // it shows the frame meter and the playback window.
class Overlay
{
  public:
    Overlay(SDL_Window &window, mutalisk::vulkan::Device const &device, mutalisk::vulkan::Swapchain const &swapchain, Playback &playback);
    ~Overlay();

    void toggle()
    {
        mVisible = !mVisible;
    }
    bool visible() const
    {
        return mVisible;
    }
    // while shown and typing into one of its fields, the keys are the overlay's
    bool wantsKeyboard() const;

    // every event goes through here, so ImGui knows the mouse and keyboard when it is shown
    void handleEvent(SDL_Event const &event);
    void recordFrame(float seconds)
    {
        mMeter.recordFrame(seconds);
    }

    // the window image must be a transfer destination; it is left a colour target
    void draw(VkCommandBuffer commands, VkImage windowImage, VkImageView windowView, VkExtent2D windowExtent);

  private:
    Overlay(Overlay const &);
    Overlay &operator=(Overlay const &);

    void buildFrame();
    void render(VkCommandBuffer commands, VkImageView windowView, VkExtent2D windowExtent);

    mutalisk::vulkan::Device const &mDevice;
    Playback &mPlayback;
    VkFormat mWindowFormat;
    bool mVisible;
    FrameMeter mMeter;
    PlaybackWindow mPlaybackWindow;
};
} // namespace debug

#endif // DEBUG_OVERLAY_H_
