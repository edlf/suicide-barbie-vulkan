// Suicide Barbie, the Vulkan and SDL3 player. Run it from the BarbieData folder.
//
// Keys: Space pause, Left/Right seek one second (with Alt a hundredth), Up/Down speed, R restart,
// F11 or Alt+Enter full screen, F12 the frame time and memory overlay, Esc quit.
// The scenes' textures are loaded and freed while the demo plays, at the load points of the PSP release;
// --preload-textures loads them all before the demo starts instead.
// --record video.mp4 renders the demo without the intro into a video, encoded by ffmpeg, which must be on the PATH;
// --record-size 3840x2176 sets its size, by default 1920x1088, and --record-fps 120 its frame rate, by default 60.
// The textures are preloaded while recording.

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "Blinky.h"
#include "Intro.h"
#include "TestDemo.h"
#include <Modules/debug/Overlay.h>
#include <Modules/player/DemoRecorder.h>
#include <Modules/player/MusicPlayer.h>
#include <Modules/player/vkScenePlayer.h>
#include <Modules/player/vkScreenEffects.h>
#include <Modules/player/vkTextureStreamer.h>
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
#include <string>

namespace
{
int const ScreenWidth = 480;
int const ScreenHeight = 272;
int const WindowScale = 3;
  // uniforms, skinned vertices and particles of one frame
VkDeviceSize const FrameArenaBytes = 64 * 1024 * 1024;
  // the antialiasing of the scenes, lowered to what the GPU supports
VkSampleCountFlagBits const SceneSamples = VK_SAMPLE_COUNT_4_BIT;
unsigned const DefaultRecordingFramesPerSecond = 60;
unsigned const MaximumRecordingFramesPerSecond = 1000;
VkExtent2D const DefaultRecordingSize = {ScreenWidth * 4, ScreenHeight * 4};

struct DemoOptions
{
    bool streamTextures;
    // empty when the demo is played, not recorded
    std::string recordingPath;
    VkExtent2D recordingSize;
    unsigned recordingFramesPerSecond;

    bool recording() const
    {
        return !recordingPath.empty();
    }
};

  // While the music plays at normal speed it is the clock of the demo, so both stay in step.
class DemoClock
{
  public:
    explicit DemoClock(mutalisk::MusicPlayer &music) : mMusic(music), mTime(0.0), mSpeed(1.0), mPaused(false), mTimeAfterLastFrame(-1.0), mMusicHalted(true)
    {
    }

    double time() const
    {
        return mTime;
    }
    double speed() const
    {
        return mSpeed;
    }
    bool paused() const
    {
        return mPaused;
    }

    void togglePause()
    {
        mPaused = !mPaused;
    }
    void seekTo(double seconds)
    {
        mTime = (seconds > 0.0) ? seconds : 0.0;
    }
    void setSpeed(double speed)
    {
        mSpeed = SDL_clamp(speed, 0.0, MaximumSpeed);
    }

    // The music restarts where the demo is after a pause, a speed change or a seek; once it has played to its end,
    // the time goes on without it.
    void advance(double elapsedSeconds)
    {
        bool const userSeeked = mTime != mTimeAfterLastFrame;
        bool const normalSpeed = std::fabs(mSpeed - 1.0) < SpeedStep / 2;
        if (mPaused || !normalSpeed)
        {
            mMusic.stop();
            mMusicHalted = true;
        }
        else if (userSeeked || mMusicHalted)
        {
            mMusic.play(mTime);
            mMusicHalted = false;
        }

        if (mMusic.isPlaying())
        {
            mTime = mMusic.position();
        }
        else if (!mPaused)
        {
            mTime += elapsedSeconds * mSpeed;
        }
        mTimeAfterLastFrame = mTime;
    }

    static double const SpeedStep;
    static double const MaximumSpeed;

  private:
    mutalisk::MusicPlayer &mMusic;
    double mTime;
    double mSpeed;
    bool mPaused;
    double mTimeAfterLastFrame;
    bool mMusicHalted;
};

double const DemoClock::SpeedStep = 0.02;
double const DemoClock::MaximumSpeed = 4.0;

struct SdlSession
{
    SdlSession()
    {
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
        {
            throw std::runtime_error(std::string("cannot start SDL: ") + SDL_GetError());
        }
    }
    ~SdlSession()
    {
        SDL_Quit();
    }
};

struct WindowDeleter
{
    void operator()(SDL_Window *window) const
    {
        SDL_DestroyWindow(window);
    }
};

std::unique_ptr<SDL_Window, WindowDeleter> createWindow()
{
    SDL_Window *const window = SDL_CreateWindow("Suicide Barbie",
                                                ScreenWidth * WindowScale,
                                                ScreenHeight * WindowScale,
                                                SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_FULLSCREEN);
    if (!window)
    {
        throw std::runtime_error(std::string("cannot open the window: ") + SDL_GetError());
    }
    return std::unique_ptr<SDL_Window, WindowDeleter>(window);
}

VkExtent2D pixelSize(SDL_Window &window)
{
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(&window, &width, &height);
    VkExtent2D extent = {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
    return extent;
}

class DemoApp : public debug::Playback
{
  public:
    explicit DemoApp(DemoOptions const &options)
        : mWindow(createWindow()), mDevice(*mWindow), mSwapchain(mDevice, pixelSize(*mWindow)), mFrames(mDevice, mSwapchain), mArena(mDevice, FrameArenaBytes),
          mTarget(mDevice, options.recording() ? options.recordingSize : screenArea().extent, mutalisk::vulkan::RenderTarget::WithDepth,
                  mutalisk::vulkan::RenderTarget::pickSampleCount(mDevice.physicalDevice(), SceneSamples)),
          mSceneGraphics(mDevice, mFrames, mTarget.format()), mTextures(mDevice, mFrames), mScreenGraphics(mDevice, mArena, mTarget.format()),
          mScreenEffects(mDevice, mScreenGraphics), mIntro(mDevice, mFrames, mScreenGraphics, "intro/"), mClock(mMusic),
          mOverlay(*mWindow, mDevice, mSwapchain, *this), mRecorder(), mRunning(true)
    {
        SDL_Log("Vulkan device: %s, %dx antialiasing, textures %s",
                mDevice.name().c_str(),
                static_cast<int>(mTarget.format().samples),
                options.streamTextures ? "streamed" : "preloaded");
        loadMusic();
        if (options.recording())
        {
            startRecording(options);
        }
        mDemo.platformSetup(mDevice, mFrames, mArena, mSceneGraphics, mTextures);
        mDemo.setTextureStreaming(options.streamTextures);
        mDemo.start();
    }

    ~DemoApp()
    {
        vkDeviceWaitIdle(mDevice.device());
    }

    void run()
    {
        Uint64 previous = SDL_GetTicksNS();
        while (mRunning)
        {
            handleEvents();
            Uint64 const now = SDL_GetTicksNS();
            double const elapsed = static_cast<double>(now - previous) / 1e9;
            previous = now;
            mOverlay.recordFrame(static_cast<float>(elapsed));
            if (mIntro.isFinished())
            {
                advanceDemo(elapsed);
            }
            else
            {
                mIntro.advance(static_cast<float>(elapsed < MaxIntroStep ? elapsed : MaxIntroStep));
            }
            renderFrame();
        }
        if (mRecorder)
        {
            mRecorder->finish();
        }
    }

    // debug::Playback, for the overlay's playback window
    double time() const
    {
        return mClock.time();
    }
    double length() const
    {
        return TestDemo::EndTime;
    }
    bool paused() const
    {
        return mClock.paused();
    }
    void togglePause()
    {
        mClock.togglePause();
    }
    double speed() const
    {
        return mClock.speed();
    }
    void setSpeed(double speed)
    {
        mClock.setSpeed(speed);
    }
    size_t sceneCount() const
    {
        return mDemo.sceneCues().size();
    }
    std::string const &sceneName(size_t scene) const
    {
        return mDemo.sceneCues()[scene].name;
    }
    double sceneStart(size_t scene) const
    {
        return mDemo.sceneCues()[scene].start;
    }

    void jumpTo(double seconds)
    {
        double const time = SDL_clamp(seconds, 0.0, static_cast<double>(TestDemo::EndTime));
        mClock.seekTo(time);
        mDemo.jumpTo(static_cast<float>(time));
    }

  private:
    // the first frame after loading reports the whole loading time
    static double const MaxIntroStep;

    void advanceDemo(double elapsed)
    {
        if (mRecorder)
        {
            mClock.seekTo(mRecorder->time());
        }
        else
        {
            mClock.advance(elapsed);
        }
        showTimeInTitle();
        mDemo.updateFrame(static_cast<float>(mClock.time()));
        if (mDemo.hasEnded())
        {
            mRunning = false;
        }
    }

    // the release packs only the Ogg Vorbis file; a working copy may still have the WAV
    static std::string musicPath()
    {
        char const *const oggPath = "music/suicidebarbie.ogg";
        char const *const wavPath = "music/suicidebarbie.wav";
        return SDL_GetPathInfo(oggPath, 0) ? oggPath : wavPath;
    }

    void loadMusic()
    {
        try
        {
            mMusic.load(musicPath());
        }
        catch (std::exception const &error)
        {
            SDL_Log("%s", error.what());   // the demo still runs, silently
        }
    }

    // the demo clock follows the recorder instead of the music, which is added to the video as it is
    void startRecording(DemoOptions const &options)
    {
        mutalisk::VideoFormat const format = {options.recordingSize.width, options.recordingSize.height, options.recordingFramesPerSecond};
        mutalisk::VideoFiles files = {options.recordingPath, musicPath()};
        if (!SDL_GetPathInfo(files.soundtrack.c_str(), 0))
        {
            SDL_Log("no music found, the video is silent");
            files.soundtrack.clear();
        }
        mRecorder.reset(new mutalisk::DemoRecorder(mDevice, format, files));
        mIntro.skip();
        SDL_Log("recording %ux%u at %u frames a second into %s", format.width, format.height, format.framesPerSecond, files.output.c_str());
    }

    // a minimized window has nothing to draw, so it sleeps until something happens instead of spinning
    void handleEvents()
    {
        SDL_Event event;
        if (isMinimized() && SDL_WaitEvent(&event))
        {
            handleEvent(event);
        }
        while (SDL_PollEvent(&event))
        {
            handleEvent(event);
        }
    }

    bool isMinimized() const
    {
        return (SDL_GetWindowFlags(mWindow.get()) & SDL_WINDOW_MINIMIZED) != 0;
    }

    void handleEvent(SDL_Event const &event)
    {
        mOverlay.handleEvent(event);
        if (event.type == SDL_EVENT_QUIT)
        {
            mRunning = false;
        }
        else if (event.type == SDL_EVENT_KEY_DOWN)
        {
            handleKey(event.key);
        }
    }

    // the window keys work at any time, any other key during the intro skips it
    void handleKey(SDL_KeyboardEvent const &key)
    {
        bool const alt = (key.mod & SDL_KMOD_ALT) != 0;
        if (key.key == SDLK_F12)
        {
            mOverlay.toggle();
        }
        else if (mOverlay.wantsKeyboard())
        {
            return;
        }
        else if (key.key == SDLK_F11 || (alt && key.key == SDLK_RETURN))
        {
            toggleFullscreen();
        }
        else if (!mIntro.isFinished())
        {
            mIntro.skip();
        }
        else
        {
            controlDemo(key.key, alt);
        }
    }

    // while recording, only Esc works: it stops the recording, keeping what was recorded
    void controlDemo(SDL_Keycode key, bool alt)
    {
        if (mRecorder && key != SDLK_ESCAPE)
        {
            return;
        }
        double const seekStep = alt ? 0.01 : 1.0;
        switch (key)
        {
        case SDLK_ESCAPE:
            mRunning = false;
            break;
        case SDLK_SPACE:
            mClock.togglePause();
            break;
        case SDLK_LEFT:
            jumpTo(mClock.time() - seekStep);
            break;
        case SDLK_RIGHT:
            jumpTo(mClock.time() + seekStep);
            break;
        case SDLK_UP:
            mClock.setSpeed(mClock.speed() + DemoClock::SpeedStep);
            break;
        case SDLK_DOWN:
            mClock.setSpeed(mClock.speed() - DemoClock::SpeedStep);
            break;
        case SDLK_R:
            mClock.setSpeed(1.0);
            jumpTo(0.0);
            break;
        default:
            break;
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

    // a recording keeps its own size
    void fitTargetToWindow(VkRect2D const &area)
    {
        if (mRecorder || area.extent.width == mTarget.extent().width && area.extent.height == mTarget.extent().height)
        {
            return;
        }
        vkDeviceWaitIdle(mDevice.device());
        mTarget.resize(area.extent);
    }

    void renderFrame()
    {
        VkExtent2D const windowSize = pixelSize(*mWindow);
        if (windowSize.width == 0 || windowSize.height == 0 || !mFrames.begin(windowSize))
        {
            return;
        }
        if (mRecorder)
        {
            mRecorder->encodeFinishedFrame(mFrames.frameSlot());
        }
        mTextures.update();
        mArena.beginFrame(mFrames.frameSlot());
        VkRect2D const area = mutalisk::vulkan::letterbox(mFrames.windowExtent(), ScreenWidth, ScreenHeight);
        fitTargetToWindow(area);

        VkCommandBuffer const commands = mFrames.commands();
        if (mIntro.isFinished())
        {
            renderDemo(commands, area);
        }
        else
        {
            mIntro.present(commands, mFrames.windowImage(), area);
        }
        mFrames.end(windowSize, drawOverlay(commands));
    }

    // over the finished frame, when shown; returns what the window image was last used for
    mutalisk::vulkan::ImageUse drawOverlay(VkCommandBuffer commands)
    {
        if (!mOverlay.visible())
        {
            return mutalisk::vulkan::use::TransferDestination;
        }
        mOverlay.draw(commands, mFrames.windowImage(), mFrames.windowView(), mFrames.windowExtent());
        return mutalisk::vulkan::use::ColorTarget;
    }

    void renderDemo(VkCommandBuffer commands, VkRect2D const &area)
    {
        beginDrawing(commands);
        mDemo.beginFrame(commands, mTarget.extent());
        mDemo.renderFrame();
        flashOrFade(commands);
        vkCmdEndRendering(commands);

        mScreenEffects.bloom(commands, mTarget, mDemo.ppSettings());
        mutalisk::vulkan::presentToWindow(commands, mTarget, mFrames.windowImage(), area);
        if (mRecorder)
        {
            mRecorder->capture(commands, mTarget, mFrames.frameSlot());
        }
    }

    // the beat synchronised flashes, and the fade at the end
    void flashOrFade(VkCommandBuffer commands)
    {
        uint32_t color = 0;
        float const intensity = blinkyIntensity(static_cast<float>(mClock.time()), color);
        uint32_t const white = 0xffffffff;
        if (intensity > 0.0f)
        {
            mScreenEffects.flash(commands, mTarget.extent(), color, intensity, intensity == 1.0f && color != white);
        }
        else if (intensity < 0.0f)
        {
            mScreenEffects.fade(commands, mTarget.extent(), -intensity);
        }
    }

    // into the render target, cleared to black with the depth at the far plane and no stencil marks;
    // a multisampled target is resolved into its colour image when the drawing ends
    void beginDrawing(VkCommandBuffer commands)
    {
        using namespace mutalisk::vulkan;
        transition(commands, mTarget.colorImage(), VK_IMAGE_ASPECT_COLOR_BIT, use::Nothing, use::ColorTarget);
        if (mTarget.multisampled())
        {
            transition(commands, mTarget.drawingImage(), VK_IMAGE_ASPECT_COLOR_BIT, use::Nothing, use::ColorTarget);
        }
        transition(commands, mTarget.depthImage(), VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT, use::Nothing, use::DepthTarget);

        VkRenderingAttachmentInfo color = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = mTarget.drawingView();
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        if (mTarget.multisampled())
        {
            color.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            color.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
            color.resolveImageView = mTarget.colorView();
            color.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        }

        VkRenderingAttachmentInfo depth = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        depth.imageView = mTarget.depthView();
        depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depth.clearValue.depthStencil.depth = 1.0f;

        VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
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
    mutalisk::TextureStreamer mTextures;
    mutalisk::ScreenGraphics mScreenGraphics;
    mutalisk::ScreenEffects mScreenEffects;
    Intro mIntro;
    mutalisk::MusicPlayer mMusic;
    DemoClock mClock;
    TestDemo mDemo;
    debug::Overlay mOverlay;
    std::unique_ptr<mutalisk::DemoRecorder> mRecorder;
    bool mRunning;
};

double const DemoApp::MaxIntroStep = 0.1;
} // namespace

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
// lists the heap blocks still allocated when the demo exits in the debugger's output
static void reportLeaksAtExit()
{
    _CrtSetDbgFlag(_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG) | _CRTDBG_LEAK_CHECK_DF);
}
#else
static void reportLeaksAtExit()
{
}
#endif

static int findOption(int argc, char *argv[], char const *option)
{
    for (int q = 1; q < argc; ++q)
    {
        if (SDL_strcmp(argv[q], option) == 0)
        {
            return q;
        }
    }
    return 0;
}

// the argument after the option, empty when the option is not given
static std::string optionValue(int argc, char *argv[], char const *option)
{
    int const position = findOption(argc, argv, option);
    if (position == 0)
    {
        return std::string();
    }
    if (position + 1 >= argc)
    {
        throw std::runtime_error(std::string(option) + " needs a value");
    }
    return argv[position + 1];
}

// WIDTHxHEIGHT, both even as the video encoding needs
static VkExtent2D parseRecordingSize(std::string const &size)
{
    unsigned width = 0;
    unsigned height = 0;
    char end = 0;
    if (SDL_sscanf(size.c_str(), "%ux%u%c", &width, &height, &end) != 2 || width == 0 || height == 0 || width % 2 != 0 || height % 2 != 0)
    {
        throw std::runtime_error("--record-size takes an even width and height such as 3840x2176, not " + size);
    }
    VkExtent2D const extent = {width, height};
    return extent;
}

static unsigned parseRecordingFramesPerSecond(std::string const &rate)
{
    unsigned framesPerSecond = 0;
    char end = 0;
    if (SDL_sscanf(rate.c_str(), "%u%c", &framesPerSecond, &end) != 1 || framesPerSecond == 0 || framesPerSecond > MaximumRecordingFramesPerSecond)
    {
        throw std::runtime_error("--record-fps takes a whole number of frames a second such as 120, not " + rate);
    }
    return framesPerSecond;
}

static DemoOptions readOptions(int argc, char *argv[])
{
    DemoOptions options;
    options.recordingPath = optionValue(argc, argv, "--record");
    std::string const size = optionValue(argc, argv, "--record-size");
    options.recordingSize = size.empty() ? DefaultRecordingSize : parseRecordingSize(size);
    std::string const rate = optionValue(argc, argv, "--record-fps");
    options.recordingFramesPerSecond = rate.empty() ? DefaultRecordingFramesPerSecond : parseRecordingFramesPerSecond(rate);
    options.streamTextures = findOption(argc, argv, "--preload-textures") == 0 && !options.recording();
    return options;
}

int main(int argc, char *argv[])
{
    reportLeaksAtExit();
    try
    {
        DemoApp app(readOptions(argc, argv));
        app.run();
    }
    catch (std::exception const &error)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Suicide Barbie", error.what(), 0);
        return 1;
    }
    return 0;
}
