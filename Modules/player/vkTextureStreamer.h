#ifndef MUTALISK_PLAYER__VK_TEXTURE_STREAMER_H_
#define MUTALISK_PLAYER__VK_TEXTURE_STREAMER_H_

#include <Modules/vulkan/Texture.h>

#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace mutalisk
{
  namespace vulkan { class FrameLoop; }
  struct VulkanRenderableScene;

  // The texture files of a scene: read into pixels on the streamer's thread, then made into textures on the main thread.
  struct TextureJob
  {
    explicit TextureJob(std::vector<std::string> const& paths_) : paths(paths_), read(false), uploaded(false) {}

    std::vector<std::string> const paths;
    // written by the streamer's thread until read is set; an image that could not be read stays empty
    std::vector<vulkan::Image> images;
    std::atomic<bool> read;
    // the main thread's own
    bool uploaded;
    std::vector<std::unique_ptr<vulkan::Texture> > textures;
  };

  // Loads and frees the textures of the scenes while the demo plays, as the PSP release did at its load points:
  // the files are read on a thread of their own, the textures are made from them at the start of a frame, and a
  // scene drawn before its textures are made waits for them.
  class TextureStreamer
  {
  public:
    TextureStreamer(vulkan::Device const& device, vulkan::FrameLoop& frames);
    ~TextureStreamer();

    // starts reading the scene's textures, unless it has them or they are being read
    void request(VulkanRenderableScene& scene);
    // the textures go once the frames in flight are done with them
    void release(VulkanRenderableScene& scene);
    // before the scene is drawn: its textures, read now if they were not asked for
    void makeReady(VulkanRenderableScene& scene);
    // once a frame, after its frame slot is free: makes the textures of one scene read meanwhile, frees the released
    void update();

  private:
    TextureStreamer(TextureStreamer const&);
    TextureStreamer& operator=(TextureStreamer const&);

    struct RetiredTexture
    {
      std::unique_ptr<vulkan::Texture> texture;
      unsigned long long releasedInFrame;
    };

    void readFiles();
    std::shared_ptr<TextureJob> nextJob();
    void upload(TextureJob& job);
    void uploadOneReadJob();
    void freeRetired();

    vulkan::Device const& mDevice;
    vulkan::FrameLoop& mFrames;
    unsigned long long mFrame;
    std::vector<std::shared_ptr<TextureJob> > mPending;
    std::vector<RetiredTexture> mRetired;

    std::mutex mLock;
    std::condition_variable mWake;
    std::condition_variable mRead;
    std::deque<std::shared_ptr<TextureJob> > mQueue;
    bool mQuit;
    std::thread mThread;
  };

} // namespace mutalisk

#endif // MUTALISK_PLAYER__VK_TEXTURE_STREAMER_H_
