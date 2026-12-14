#include "DemoPlayer.h"

#include "Timeline.h"
#include "ScenePlayer.h"
#include "vkScenePlayer.h"
#include "vkTextureStreamer.h"

#include <algorithm>

using namespace mutalisk;
namespace
{
void splitFilename(std::string const &fullPath, std::string &path, std::string &fileName)
{
    size_t const offset0 = fullPath.find_last_of('/');
    size_t const offset1 = fullPath.find_last_of('\\');

    size_t offset = (std::max)(offset0, offset1);
    if (offset == std::string::npos)
    {
        offset = (std::min)(offset0, offset1);
    }

    path = "";
    fileName = fullPath;
    if (offset == std::string::npos)
    {
        return;
    }

    ++offset;
    path = fullPath.substr(0, offset);
    fileName = fullPath.substr(offset);
}

void onDrawDefault(RenderableSceneT const &)
{
}
} // namespace

void BaseDemoPlayer::platformSetup(vulkan::Device const &device, vulkan::FrameLoop &frames, vulkan::FrameArena &arena, SceneGraphics &graphics,
                                   TextureStreamer &textures)
{
    renderContext.device = &device;
    renderContext.frames = &frames;
    renderContext.arena = &arena;
    renderContext.graphics = &graphics;
    renderContext.textures = &textures;
}

void BaseDemoPlayer::setTextureStreaming(bool streaming)
{
    mTextureStreaming = streaming;
}

void BaseDemoPlayer::beginFrame(VkCommandBuffer commands, VkExtent2D targetSize)
{
    renderContext.commands = commands;
    renderContext.targetSize = targetSize;
}

BaseDemoPlayer::Scene const &BaseDemoPlayer::load(Scene &scene, std::string const &sceneName)
{
    std::string path, fileName;
    splitFilename(sceneName, path, fileName);
    scene.pathPrefix = path;
    setResourcePath(mPathPrefix + path);

    scene.renderable.reset();
    scene.blueprint = loadResource<mutalisk::data::scene>(fileName);
    scene.renderable.reset(prepare(renderContext, *scene.blueprint).release());
    scene.startTime = -1.0f;
    scene.znear = 1.0f;
    scene.zfar = 50.0f;
    if (!mTextureStreaming)
    {
        renderContext.textures->makeReady(*scene.renderable);
    }
    if (std::find(mLoadedScenes.begin(), mLoadedScenes.end(), &scene) == mLoadedScenes.end())
    {
        mLoadedScenes.push_back(&scene);
    }
    return scene;
}

void BaseDemoPlayer::loadTextures(Scene &scene)
{
    if (!mTextureStreaming || !scene.renderable)
    {
        return;
    }
    if (mPhase == ClockPhase)
    {
        scene.texturesWanted = true;
    }
    else
    {
        renderContext.textures->request(*scene.renderable);
    }
}

void BaseDemoPlayer::unloadTextures(Scene &scene)
{
    if (!mTextureStreaming || !scene.renderable)
    {
        return;
    }
    if (mPhase == ClockPhase)
    {
        scene.texturesWanted = false;
    }
    else
    {
        renderContext.textures->release(*scene.renderable);
    }
}

void BaseDemoPlayer::startTexturePlan()
{
    for (size_t q = 0; q < mLoadedScenes.size(); ++q)
    {
        mLoadedScenes[q]->texturesWanted = false;
    }
}

// the releasing first, so that the memory is free for the loading
void BaseDemoPlayer::applyTexturePlan()
{
    if (!mTextureStreaming)
    {
        return;
    }
    for (size_t q = 0; q < mLoadedScenes.size(); ++q)
    {
        if (!mLoadedScenes[q]->texturesWanted && mLoadedScenes[q]->renderable)
        {
            renderContext.textures->release(*mLoadedScenes[q]->renderable);
        }
    }
    for (size_t q = 0; q < mLoadedScenes.size(); ++q)
    {
        if (mLoadedScenes[q]->texturesWanted && mLoadedScenes[q]->renderable)
        {
            renderContext.textures->request(*mLoadedScenes[q]->renderable);
        }
    }
}

void BaseDemoPlayer::restart(Scene const &scene)
{
    scene.startTime = -1.0f;
}

void BaseDemoPlayer::restartAllScenes()
{
    for (size_t q = 0; q < mLoadedScenes.size(); ++q)
    {
        restart(*mLoadedScenes[q]);
    }
}

void BaseDemoPlayer::startClock(Scene const &scene)
{
    if (scene.startTime <= 0.0f)
    {
        scene.startTime = time();
    }
}

void BaseDemoPlayer::processJobQueue()
{
    for (size_t q = 0; q < mJobQueue.size(); ++q)
    {
        ASSERT(mJobQueue[q]);
        mJobQueue[q]->process();
    }
    mJobQueue.resize(0);
}

void BaseDemoPlayer::setPhase(nPhase phase)
{
    mPhase = phase;
}

void BaseDemoPlayer::setTime(float t)
{
    mCurrTime = t;
    mCurrFrame = timeToFrame(t);
}

void BaseDemoPlayer::setPath(std::string const &pathPrefix)
{
    mPathPrefix = pathPrefix;
}

float BaseDemoPlayer::sceneTime(Scene const &scene)
{
    ASSERT(scene.startTime >= 0.0f);
    return time() - scene.startTime;
}

void BaseDemoPlayer::draw(Scene const &scene, float timeScale)
{
    draw(scene, &onDrawDefault, timeScale);
}

void BaseDemoPlayer::draw(Scene const &scene, OnDrawT onDraw, float timeScale)
{
    if (!scene.renderable)
    {
        return;
    }

    renderContext.znear = scene.znear;
    renderContext.zfar = scene.zfar;
    if (mPhase == ClockPhase)
    {
        startClock(scene);
    }
    else if (mPhase == UpdatePhase)
    {
        startClock(scene);
        mutalisk::update(*scene.renderable, (time() - scene.startTime) * timeScale);
        mutalisk::process(*scene.renderable);
        onDraw(*scene.renderable);
    }
    else if (mPhase == RenderPhase)
    {
        mutalisk::render(renderContext, *scene.renderable);
    }
}

// the frame starts cleared, the scripts only ever clear the depth between scenes
void BaseDemoPlayer::clear()
{
}

void BaseDemoPlayer::clearZ()
{
    if (mPhase == RenderPhase)
    {
        clearTarget(renderContext, false, true);
    }
}

void BaseDemoPlayer::clearColor()
{
}

void BaseDemoPlayer::ppBloom(float strength, unsigned threshold, unsigned srcModifier, unsigned dstModifier, unsigned quality)
{
    if (mPhase != RenderPhase)
    {
        return;
    }
    mPPSettings.strength = strength;
    mPPSettings.threshold = threshold;
    mPPSettings.srcModifier = srcModifier;
    mPPSettings.dstModifier = dstModifier;
    mPPSettings.quality = quality;
}
