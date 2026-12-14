#ifndef MUTALISK__DEMOPLAYER_H_
#define MUTALISK__DEMOPLAYER_H_

#include "cfg.h"
#include "platform.h"
#include <Modules/mutalisk/mutalisk.h>

namespace mutalisk
{
class BaseDemoPlayer
{
  public:
    struct Scene
    {
        std::auto_ptr<mutalisk::data::scene> blueprint;
        mutable std::unique_ptr<RenderableSceneT> renderable;
        mutable float startTime;
        std::string pathPrefix;
        float znear;
        float zfar;
      // whether the load points played by a texture plan leave its textures loaded
        mutable bool texturesWanted;

        Scene() : startTime(-1.0f), znear(1.0f), zfar(50.0f), texturesWanted(false)
        {
        }
    };
    typedef void (*OnDrawT)(mutalisk::RenderableSceneT const &);

    struct PostProcessSettings
    {
        PostProcessSettings() : strength(0), threshold(0), srcModifier(0), dstModifier(255), quality(3)
        {
        }
        float strength;
        unsigned threshold;
        unsigned srcModifier;
        unsigned dstModifier;
        unsigned quality;
    };

  public:
    virtual ~BaseDemoPlayer()
    {
    }

    // script interface
    void clear();
    void clearZ();
    void clearColor();

    Scene const &load(Scene &scene, std::string const &sceneName);
    // the textures of a loaded scene, at the load points of the PSP release (TestDemo.cpp), when they are streamed;
    // in the ClockPhase they only change the texture plan
    void loadTextures(Scene &scene);
    void unloadTextures(Scene &scene);
    void draw(Scene const &scene, OnDrawT onDraw, float timeScale = 1.0f);
    void draw(Scene const &scene, float timeScale = 1.0f);
    void pause(Scene const &scene)
    {
        (void)scene;
    }
    void restart(Scene const &scene);
    float sceneTime(Scene const &scene);

    void ppBloom(float strength, unsigned threshold = 0, unsigned srcModifier = 0, unsigned dstModifier = 255, unsigned quality = 3);
    void blink()
    {
    }

    // getters
    unsigned frame() const
    {
        return mCurrFrame;
    }
    float time() const
    {
        return mCurrTime;
    }
    PostProcessSettings const &ppSettings() const
    {
        return mPPSettings;
    }

  public:
    // system interface
    // ClockPhase only starts the clocks of the scenes drawn, for replaying the script up to a time after a jump
    enum nPhase
    {
        UpdatePhase,
        RenderPhase,
        ClockPhase
    };
    void setPhase(nPhase phase);
    void setTime(float t);
    void setPath(std::string const &pathPrefix);
    void platformSetup(vulkan::Device const &device, vulkan::FrameLoop &frames, vulkan::FrameArena &arena, SceneGraphics &graphics, TextureStreamer &textures);
    // on, the default: the load points load and free the scenes' textures while the demo plays;
    // off: every scene's textures are loaded with it, before the demo starts. Set before start().
    void setTextureStreaming(bool streaming);
    // the commands the render phase records into, inside the rendering of a target of this size
    void beginFrame(VkCommandBuffer commands, VkExtent2D targetSize);
    void start()
    {
        onStart();
    }
    void processJobQueue();

  protected:
    virtual void onStart() = 0;
    // every loaded scene starts its clock again the next time it is drawn
    void restartAllScenes();
    // a plan wants no textures, then the load points played in the ClockPhase add and remove them;
    // applying it frees the textures it does not want and loads those it does
    void startTexturePlan();
    void applyTexturePlan();

  protected:
    RenderContextT renderContext;
    float mCurrTime;
    unsigned mCurrFrame;
    std::string mPathPrefix;
    PostProcessSettings mPPSettings;
    nPhase mPhase;
    std::vector<Scene const *> mLoadedScenes;
    bool mTextureStreaming = true;

  private:
    void startClock(Scene const &scene);

  public:
    struct IJob
    {
        virtual ~IJob()
        {
        }
        virtual void process() = 0;
    };
    std::vector<IJob *> mJobQueue;
};

} // namespace mutalisk

#endif // MUTALISK__DEMOPLAYER_H_
