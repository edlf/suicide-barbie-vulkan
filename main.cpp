// Suicide Barbie, the Vulkan and SDL3 player. Run it from the BarbieData folder.
//
// Keys: Space pause, Left/Right seek one second (with Alt a hundredth), Up/Down speed, R restart,
// F11 or Alt+Enter full screen, Esc quit.

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "Blinky.h"
#include "Intro.h"
#include "TestDemo.h"
#include <Modules/player/MusicPlayer.h>
#include <Modules/player/vkScenePlayer.h>
#include <Modules/player/vkScreenEffects.h>
#include <Modules/vulkan/Barriers.h>
#include <Modules/vulkan/Device.h>
#include <Modules/vulkan/FrameArena.h>
#include <Modules/vulkan/FrameLoop.h>
#include <Modules/vulkan/Present.h>
#include <Modules/vulkan/RenderTarget.h>
#include <Modules/vulkan/Swapchain.h>

#include <cmath>
#include <memory>
#include <stdexcept>
#include <stdio.h>

namespace
{
  int const ScreenWidth = 480;
  int const ScreenHeight = 272;
  int const WindowScale = 3;
  // uniforms, skinned vertices and particles of one frame
  VkDeviceSize const FrameArenaBytes = 64 * 1024 * 1024;
  // the antialiasing of the scenes, lowered to what the GPU supports
  VkSampleCountFlagBits const SceneSamples = VK_SAMPLE_COUNT_4_BIT;

  // While the music plays at normal speed it is the clock of the demo, so both stay in step.
  class DemoClock
  {
  public:
    explicit DemoClock(mutalisk::MusicPlayer& music)
    : mMusic(music), mTime(0.0), mSpeed(1.0), mPaused(false), mTimeAfterLastFrame(-1.0) {}

    double time() const { return mTime; }
    double speed() const { return mSpeed; }
    bool paused() const { return mPaused; }

    void togglePause() { mPaused = !mPaused; }
    void seek(double seconds) { mTime = (mTime + seconds > 0.0) ? mTime + seconds : 0.0; }
    void changeSpeed(double step) { mSpeed = SDL_clamp(mSpeed + step, 0.0, 4.0); }
    void restart() { mTime = 0.0; mSpeed = 1.0; }

    void advance(double elapsedSeconds)
    {
      bool const userSeeked = mTime != mTimeAfterLastFrame;
      bool const normalSpeed = std::fabs(mSpeed - 1.0) < SpeedStep / 2;
      if(mPaused || !normalSpeed)
        mMusic.stop();
      else if(userSeeked || !mMusic.isPlaying())
        mMusic.play(mTime);

      if(mMusic.isPlaying())
        mTime = mMusic.position();
      else if(!mPaused)
        mTime += elapsedSeconds * mSpeed;
      mTimeAfterLastFrame = mTime;
    }

    static double const SpeedStep;

  private:
    mutalisk::MusicPlayer& mMusic;
    double mTime;
    double mSpeed;
    bool mPaused;
    double mTimeAfterLastFrame;
  };

  double const DemoClock::SpeedStep = 0.02;

  struct SdlSession
  {
    SdlSession()
    {
      if(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
        throw std::runtime_error(std::string("cannot start SDL: ") + SDL_GetError());
    }
    ~SdlSession() { SDL_Quit(); }
  };

  struct WindowDeleter
  {
    void operator()(SDL_Window* window) const { SDL_DestroyWindow(window); }
  };

  std::unique_ptr<SDL_Window, WindowDeleter> createWindow()
  {
    SDL_Window* const window = SDL_CreateWindow("Suicide Barbie", ScreenWidth * WindowScale, ScreenHeight * WindowScale,
      SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_FULLSCREEN);
    if(!window)
      throw std::runtime_error(std::string("cannot open the window: ") + SDL_GetError());
    return std::unique_ptr<SDL_Window, WindowDeleter>(window);
  }

  VkExtent2D pixelSize(SDL_Window& window)
  {
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(&window, &width, &height);
    VkExtent2D extent = { static_cast<uint32_t>(width), static_cast<uint32_t>(height) };
    return extent;
  }

  class DemoApp
  {
  public:
    DemoApp()
    : mWindow(createWindow()), mDevice(*mWindow), mSwapchain(mDevice, pixelSize(*mWindow)), mFrames(mDevice, mSwapchain),
      mArena(mDevice, FrameArenaBytes), mTarget(mDevice, screenArea().extent, mutalisk::vulkan::RenderTarget::WithDepth,
        mutalisk::vulkan::RenderTarget::pickSampleCount(mDevice.physicalDevice(), SceneSamples)),
      mSceneGraphics(mDevice, mFrames, mTarget.format()), mScreenGraphics(mDevice, mArena, mTarget.format()),
      mScreenEffects(mDevice, mScreenGraphics), mIntro(mDevice, mFrames, mScreenGraphics, "intro/"), mClock(mMusic), mRunning(true)
    {
      SDL_Log("Vulkan device: %s, %dx antialiasing", mDevice.name().c_str(), static_cast<int>(mTarget.format().samples));
      loadMusic();
      mDemo.platformSetup(mDevice, mFrames, mArena, mSceneGraphics);
      mDemo.start();
    }

    ~DemoApp()
    {
      vkDeviceWaitIdle(mDevice.device());
    }

    void run()
    {
      Uint64 previous = SDL_GetTicksNS();
      while(mRunning)
      {
        handleEvents();
        Uint64 const now = SDL_GetTicksNS();
        double const elapsed = static_cast<double>(now - previous) / 1e9;
        previous = now;
        if(mIntro.isFinished())
          advanceDemo(elapsed);
        else
          mIntro.advance(static_cast<float>(elapsed < MaxIntroStep ? elapsed : MaxIntroStep));
        renderFrame();
      }
    }

  private:
    // the first frame after loading reports the whole loading time
    static double const MaxIntroStep;

    void advanceDemo(double elapsed)
    {
      mClock.advance(elapsed);
      showTimeInTitle();
      mDemo.updateFrame(static_cast<float>(mClock.time()));
    }

    void loadMusic()
    {
      try {
        mMusic.load("music/suicidebarbie.wav");
      } catch(std::exception const& error) {
        SDL_Log("%s", error.what());   // the demo still runs, silently
      }
    }

    // a minimized window has nothing to draw, so it sleeps until something happens instead of spinning
    void handleEvents()
    {
      SDL_Event event;
      if(isMinimized() && SDL_WaitEvent(&event))
        handleEvent(event);
      while(SDL_PollEvent(&event))
        handleEvent(event);
    }

    bool isMinimized() const
    {
      return (SDL_GetWindowFlags(mWindow.get()) & SDL_WINDOW_MINIMIZED) != 0;
    }

    void handleEvent(SDL_Event const& event)
    {
      if(event.type == SDL_EVENT_QUIT)
        mRunning = false;
      else if(event.type == SDL_EVENT_KEY_DOWN)
        handleKey(event.key);
    }

    void handleKey(SDL_KeyboardEvent const& key)
    {
      if(!mIntro.isFinished())
      {
        mIntro.skip();
        return;
      }
      bool const alt = (key.mod & SDL_KMOD_ALT) != 0;
      double const seekStep = alt ? 0.01 : 1.0;
      switch(key.key)
      {
      case SDLK_ESCAPE: mRunning = false; break;
      case SDLK_SPACE:  mClock.togglePause(); break;
      case SDLK_LEFT:   mClock.seek(-seekStep); break;
      case SDLK_RIGHT:  mClock.seek(seekStep); break;
      case SDLK_UP:     mClock.changeSpeed(DemoClock::SpeedStep); break;
      case SDLK_DOWN:   mClock.changeSpeed(-DemoClock::SpeedStep); break;
      case SDLK_R:      mClock.restart(); break;
      case SDLK_F11:    toggleFullscreen(); break;
      case SDLK_RETURN: if(alt) toggleFullscreen(); break;
      default: break;
      }
    }

    void toggleFullscreen()
    {
      bool const fullscreen = (SDL_GetWindowFlags(mWindow.get()) & SDL_WINDOW_FULLSCREEN) != 0;
      SDL_SetWindowFullscreen(mWindow.get(), !fullscreen);
    }

    void showTimeInTitle()
    {
      char title[96];
      snprintf(title, sizeof(title), "Suicide Barbie - %.2f s at %.2fx%s", mClock.time(), mClock.speed(), mClock.paused() ? ", paused" : "");
      SDL_SetWindowTitle(mWindow.get(), title);
    }

    VkRect2D screenArea() const
    {
      return mutalisk::vulkan::letterbox(pixelSize(*mWindow), ScreenWidth, ScreenHeight);
    }

    void fitTargetToWindow(VkRect2D const& area)
    {
      if(area.extent.width == mTarget.extent().width && area.extent.height == mTarget.extent().height)
        return;
      vkDeviceWaitIdle(mDevice.device());
      mTarget.resize(area.extent);
    }

    void renderFrame()
    {
      VkExtent2D const windowSize = pixelSize(*mWindow);
      if(windowSize.width == 0 || windowSize.height == 0 || !mFrames.begin(windowSize))
        return;
      mArena.beginFrame(mFrames.frameSlot());
      VkRect2D const area = mutalisk::vulkan::letterbox(mFrames.windowExtent(), ScreenWidth, ScreenHeight);
      fitTargetToWindow(area);

      VkCommandBuffer const commands = mFrames.commands();
      if(mIntro.isFinished())
        renderDemo(commands, area);
      else
        mIntro.present(commands, mFrames.windowImage(), area);
      mFrames.end(windowSize);
    }

    void renderDemo(VkCommandBuffer commands, VkRect2D const& area)
    {
      beginDrawing(commands);
      mDemo.beginFrame(commands, mTarget.extent());
      mDemo.renderFrame();
      flashOrFade(commands);
      vkCmdEndRendering(commands);

      mScreenEffects.bloom(commands, mTarget, mDemo.ppSettings());
      mutalisk::vulkan::presentToWindow(commands, mTarget, mFrames.windowImage(), area);
    }

    // the beat synchronised flashes, and the fade at the end
    void flashOrFade(VkCommandBuffer commands)
    {
      uint32_t color = 0;
      float const intensity = blinkyIntensity(static_cast<float>(mClock.time()), color);
      uint32_t const white = 0xffffffff;
      if(intensity > 0.0f)
        mScreenEffects.flash(commands, mTarget.extent(), color, intensity, intensity == 1.0f && color != white);
      else if(intensity < 0.0f)
        mScreenEffects.fade(commands, mTarget.extent(), -intensity);
    }

    // into the render target, cleared to black with the depth at the far plane and no stencil marks;
    // a multisampled target is resolved into its colour image when the drawing ends
    void beginDrawing(VkCommandBuffer commands)
    {
      using namespace mutalisk::vulkan;
      transition(commands, mTarget.colorImage(), VK_IMAGE_ASPECT_COLOR_BIT, use::Nothing, use::ColorTarget);
      if(mTarget.multisampled())
        transition(commands, mTarget.drawingImage(), VK_IMAGE_ASPECT_COLOR_BIT, use::Nothing, use::ColorTarget);
      transition(commands, mTarget.depthImage(), VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT, use::Nothing, use::DepthTarget);

      VkRenderingAttachmentInfo color = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
      color.imageView = mTarget.drawingView();
      color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
      color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
      color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
      if(mTarget.multisampled())
      {
        color.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        color.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
        color.resolveImageView = mTarget.colorView();
        color.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
      }

      VkRenderingAttachmentInfo depth = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
      depth.imageView = mTarget.depthView();
      depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
      depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
      depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
      depth.clearValue.depthStencil.depth = 1.0f;

      VkRenderingInfo rendering = { VK_STRUCTURE_TYPE_RENDERING_INFO };
      rendering.renderArea.extent = mTarget.extent();
      rendering.layerCount = 1;
      rendering.colorAttachmentCount = 1;
      rendering.pColorAttachments = &color;
      rendering.pDepthAttachment = &depth;
      rendering.pStencilAttachment = &depth;
      vkCmdBeginRendering(commands, &rendering);
      mutalisk::setFlippedViewport(commands, mTarget.extent());
    }

    SdlSession mSdl;
    std::unique_ptr<SDL_Window, WindowDeleter> mWindow;
    mutalisk::vulkan::Device mDevice;
    mutalisk::vulkan::Swapchain mSwapchain;
    mutalisk::vulkan::FrameLoop mFrames;
    mutalisk::vulkan::FrameArena mArena;
    mutalisk::vulkan::RenderTarget mTarget;
    mutalisk::SceneGraphics mSceneGraphics;
    mutalisk::ScreenGraphics mScreenGraphics;
    mutalisk::ScreenEffects mScreenEffects;
    Intro mIntro;
    mutalisk::MusicPlayer mMusic;
    DemoClock mClock;
    TestDemo mDemo;
    bool mRunning;
  };

  double const DemoApp::MaxIntroStep = 0.1;
}

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
// lists the heap blocks still allocated when the demo exits in the debugger's output
static void reportLeaksAtExit()
{
  _CrtSetDbgFlag(_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG) | _CRTDBG_LEAK_CHECK_DF);
}
#else
static void reportLeaksAtExit() {}
#endif

int main(int, char*[])
{
  reportLeaksAtExit();
  try
  {
    DemoApp app;
    app.run();
  }
  catch(std::exception const& error)
  {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Suicide Barbie", error.what(), 0);
    return 1;
  }
  return 0;
}
