#include "vkTextureStreamer.h"
#include "vkScenePlayer.h"

#include <Modules/vulkan/FrameLoop.h>

#include <algorithm>
#include <stdexcept>
#include <stdio.h>

namespace mutalisk
{

TextureStreamer::TextureStreamer(vulkan::Device const &device, vulkan::FrameLoop &frames) : mDevice(device), mFrames(frames), mFrame(0), mQuit(false)
{
    mThread = std::thread(&TextureStreamer::readFiles, this);
}

TextureStreamer::~TextureStreamer()
{
    {
        std::lock_guard<std::mutex> lock(mLock);
        mQuit = true;
    }
    mWake.notify_all();
    mThread.join();
}

void TextureStreamer::request(VulkanRenderableScene &scene)
{
    if (scene.mTexturesLoaded || scene.mTextureJob)
    {
        return;
    }
    scene.mTextureJob = std::make_shared<TextureJob>(scene.mTexturePaths);
    mPending.push_back(scene.mTextureJob);
    {
        std::lock_guard<std::mutex> lock(mLock);
        mQueue.push_back(scene.mTextureJob);
    }
    mWake.notify_one();
}

void TextureStreamer::release(VulkanRenderableScene &scene)
{
    scene.mTextureJob.reset();
    if (!scene.mTexturesLoaded || scene.mTexturePaths.empty())
    {
        return;
    }
    scene.mTexturesLoaded = false;
    std::vector<std::unique_ptr<vulkan::Texture>> &textures = scene.mNativeResources.textures;
    for (size_t q = 0; q < textures.size(); ++q)
    {
        if (!textures[q])
        {
            continue;
        }
        RetiredTexture retired;
        retired.texture = std::move(textures[q]);
        retired.releasedInFrame = mFrame;
        mRetired.push_back(std::move(retired));
    }
}

void TextureStreamer::makeReady(VulkanRenderableScene &scene)
{
    if (scene.mTexturesLoaded)
    {
        return;
    }
    request(scene);
    TextureJob &job = *scene.mTextureJob;
    {
        std::unique_lock<std::mutex> lock(mLock);
        while (!job.read)
        {
            mRead.wait(lock);
        }
    }
    if (!job.uploaded)
    {
        upload(job);
    }
    for (size_t q = 0; q < job.textures.size() && q < scene.mNativeResources.textures.size(); ++q)
    {
        scene.mNativeResources.textures[q] = std::move(job.textures[q]);
    }
    scene.mTextureJob.reset();
    scene.mTexturesLoaded = true;
}

void TextureStreamer::update()
{
    ++mFrame;
    freeRetired();
    uploadOneReadJob();
}

// a frame slot is reused FramesInFlight frames later, once its commands are done: a texture released while a frame was
// prepared may still be drawn by the frames before it
void TextureStreamer::freeRetired()
{
    size_t kept = 0;
    for (size_t q = 0; q < mRetired.size(); ++q)
    {
        if (mRetired[q].releasedInFrame + vulkan::FrameLoop::FramesInFlight + 1 > mFrame)
        {
            mRetired[kept++] = std::move(mRetired[q]);
        }
    }
    mRetired.resize(kept);
}

// one scene a frame, as making the textures waits for the GPU; the jobs no scene waits for any more are dropped once read
void TextureStreamer::uploadOneReadJob()
{
    for (size_t q = 0; q < mPending.size(); ++q)
    {
        std::shared_ptr<TextureJob> const job = mPending[q];
        if (!job->read)
        {
            continue;
        }
        mPending.erase(mPending.begin() + q);
    // held here and by the scene that still wants it
        if (job.use_count() > 1)
        {
            upload(*job);
            return;
        }
        --q;
    }
}

void TextureStreamer::upload(TextureJob &job)
{
    job.uploaded = true;
    job.textures.resize(job.images.size());
    for (size_t q = 0; q < job.images.size(); ++q)
    {
        vulkan::Image const &image = job.images[q];
        if (image.pixels.empty())
        {
            continue;
        }
        job.textures[q].reset(new vulkan::Texture(mDevice, mFrames, image.width, image.height, &image.pixels[0], vulkan::Texture::WithMipmaps));
    }
    job.images.clear();
}

std::shared_ptr<TextureJob> TextureStreamer::nextJob()
{
    std::unique_lock<std::mutex> lock(mLock);
    while (mQueue.empty() && !mQuit)
    {
        mWake.wait(lock);
    }
    if (mQuit)
    {
        return std::shared_ptr<TextureJob>();
    }
    std::shared_ptr<TextureJob> const job = mQueue.front();
    mQueue.pop_front();
    return job;
}

// on the streamer's thread; a job is let go before waiting for the next, so that a job no scene wants is dropped
void TextureStreamer::readFiles()
{
    for (;;)
    {
        std::shared_ptr<TextureJob> const job = nextJob();
        if (!job)
        {
            return;
        }
        job->images.resize(job->paths.size());
        for (size_t q = 0; q < job->paths.size(); ++q)
        {
            try
            {
                job->images[q] = vulkan::readImage(job->paths[q]);
            }
            catch (std::exception const &error)
            {
                fprintf(stderr, "%s\n", error.what());   // drawn untextured
            }
        }
        {
            std::lock_guard<std::mutex> lock(mLock);
            job->read = true;
        }
        mRead.notify_all();
    }
}

} // namespace mutalisk
