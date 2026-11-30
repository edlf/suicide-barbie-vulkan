#include <algorithm>
#include <cmath>
#include "TestDemo.h"

#include <Modules/player/vkParticles.h>

#define S_FUNC(f) (&SelfT::f)

float const TestDemo::EndTime = 557.0f;

namespace
{
  // a scene's clock started at 0 would read as not started
  float const FirstFrameDelay = 0.001f;
}

// Plays the script from the start up to the time, only starting the scenes' clocks, so that every scene
// continues as if the demo had played up to there.
void TestDemo::jumpTo(float t)
{
  restartAllScenes();
  for(size_t q = 0; q < mSceneItems.size() && mSceneItems[q].startFrame <= mutalisk::timeToFrame(t); ++q)
  {
    setTime(static_cast<float>(mSceneItems[q].startFrame) / mutalisk::FramesPerSecond + FirstFrameDelay);
    setPhase(ClockPhase);
    (this->*mSceneItems[q].func)();
  }
  timeline.jump(*this, mutalisk::timeToFrame(t));
  setTime(t);
}

void TestDemo::updateFrame(float t)
{
  setTime(t + timeOffset);
  timeline.gather(*this, frame());
  setPhase(UpdatePhase);
  timeline.run(*this);
}

namespace
{
  unsigned findActor(TestDemo::Scene const& scene, std::string const& actorName)
  {
    unsigned actorId = ~0U;
    for(size_t q = 0; q < scene.blueprint->actors.size(); ++q) {
      if(scene.blueprint->actors[q].nodeName.find(actorName) != std::string::npos) {
        actorId = static_cast<unsigned>(q);
      }
    }
    return actorId;
  }

} // namespace

void TestDemo::renderFrame()
{
  setPhase(RenderPhase);
  timeline.run(*this);
}

namespace
{
  // reflection about the plane of the mirror in the phone scene
  Mat34 mirrorReflection(CTransform::t_matrix const& mirrorMatrix)
  {
    Vec3 point = mirrorMatrix.Move;
    point.y -= 1.35f;

    Vec3 normal;
    normal.x = -0.97789f;
    normal.y = 0.159117f;
    normal.z = 0.0f;
    Vec3_normalize(&normal, &normal);

    float a = normal.x;
    float b = normal.y;
    float c = normal.z;
    float d = -(point.x * normal.x + point.y * normal.y + point.z * normal.z);
    // matches the PSP release, which normalizes all four plane coefficients
    float const inverseLength = 1.0f / sqrtf(a*a + b*b + c*c + d*d);
    a *= inverseLength;
    b *= inverseLength;
    c *= inverseLength;
    d *= inverseLength;

    Mat34 reflection;
    reflection.Rot.Row[0].x = 1 - 2 * a * a;
    reflection.Rot.Row[0].y = -2 * b * a;
    reflection.Rot.Row[0].z = -2 * c * a;
    reflection.Rot.Row[1].x = -2 * a * b;
    reflection.Rot.Row[1].y = 1 - 2 * b * b;
    reflection.Rot.Row[1].z = -2 * c * b;
    reflection.Rot.Row[2].x = -2 * a * c;
    reflection.Rot.Row[2].y = -2 * b * c;
    reflection.Rot.Row[2].z = 1 - 2 * c * c;
    reflection.Move.x = -2 * a * d;
    reflection.Move.y = -2 * b * d;
    reflection.Move.z = -2 * c * d;
    return reflection;
  }

  void showOnly(TestDemo::Scene const& scene, unsigned visibleActorId)
  {
    for(size_t q = 0; q < scene.blueprint->actors.size(); ++q)
      scene.blueprint->actors[q].active = (q == visibleActorId);
  }

  void showAll(TestDemo::Scene const& scene)
  {
    for(size_t q = 0; q < scene.blueprint->actors.size(); ++q)
      scene.blueprint->actors[q].active = true;
  }
}

// draws the reflected actor into the pixels which the mirror marked in the stencil buffer
void TestDemo::drawMirrorFrame(Scene const& scene, unsigned mirrorActorId, unsigned reflectedActorId)
{
  if(mPhase != RenderPhase)
    return;

  Mat34 reflection = mirrorReflection(
    scene.renderable->mState.matrices[scene.renderable->mState.actor2XformIndex[mirrorActorId]]);

  clearZ();

  showOnly(scene, reflectedActorId);
  renderContext.znear = scene.znear;
  renderContext.zfar = scene.zfar;
  // with a reflection the scene is drawn with reversed winding, only where the mirror marked the stencil
  renderContext.cameraReflection = &reflection;
  mutalisk::render(renderContext, *scene.renderable);
  renderContext.cameraReflection = 0;
  showAll(scene);
}

namespace {
  int ms(int v) {
    return static_cast<int>(floor(0.5f + static_cast<float>(v) * 0.3f));
  }
}

void TestDemo::onStart() {
  timeOffset = 0;

  // the scenes of the demo and when they start; the names are shown by the debug overlay
#define SCENE(seconds, hundredths, function) { Item(seconds, ms(hundredths), S_FUNC(function)), #function }
  ScriptEntry const entries[] = {
    SCENE(0, 00, walk),
    SCENE(11, 00, walk_far),
    SCENE(23, 05, logo),
    SCENE(32, 75, logo_x_flower),
    SCENE(35, 71, face_on_flower),
    SCENE(48, 80, flower),
    SCENE(50, 00, flower_x_spiral),
    SCENE(55, 00, spiral),
    SCENE(61, 46, phone1),
    SCENE(68, 64, phone1_x__),
    SCENE(69, 14, phone__x_2),
    SCENE(69, 64, phone2), // 14 + (114 - 64)
    SCENE(76, 32, phone2_x__),
    SCENE(76, 82, phone__x_3),
    SCENE(77, 32, phone3), // 82 + (82 - 32)
    SCENE(84, 00, phone3_x__),
    SCENE(84, 50, phone__x_4),
    SCENE(85, 00, phone4), // (32 + 82)/2
    SCENE(92, 18, text0),
    SCENE(93, 0, text),
    SCENE(115, 22, jealousy),
    SCENE(122, 90, beer1),
    SCENE(129.75, 71, beer2),
    SCENE(137.75, 51, garlic1),
    SCENE(145.60f, 32, garlic2),
    SCENE(153.50, 13, mix1),
    SCENE(164.25, 13, mix2),
    SCENE(169.25, 13, mix3),
    SCENE(184, 34, reload),
    SCENE(186, 50, gun),
    SCENE(196, 94, m16),
    SCENE(207, 38, bullet1),
    SCENE(217, 06, explodeGirl1),
    SCENE(225, 35, bullet2),
    SCENE(233, 64, explodeGirl2),
    SCENE(241, 94, windowBarbie1),
    SCENE(245, 94, windowBarbie2),
    SCENE(250, 20, endBarbie1),
    SCENE(286, 64, endBarbie2),
  };
#undef SCENE
  for(size_t q = 0; q < sizeof(entries) / sizeof(entries[0]); ++q)
  {
    mSceneItems.push_back(entries[q].item);
    SceneCue const cue = { entries[q].name, static_cast<float>(entries[q].item.startFrame) / mutalisk::FramesPerSecond };
    mSceneCues.push_back(cue);
  }
  std::vector<Item> sceneScript(mSceneItems);
  sceneScript.push_back(Item());
  timeline.addScript(&sceneScript[0]);

  // as the PSP release: the demo ends when the music has faded out
  {Item items[] = {
    Item(EndTime, 0, S_FUNC(quitDemo), Item::Once),
    Item()
  };
  timeline.addScript(items);}

  bool doShowText = true;
  bool doShowGun = true;
  bool doShowExplode = true;
  bool doShowWindow = true;


  if(timeOffset >= 242)
  {
    goto __skipUntilWindow;
  }
  if(timeOffset >= 208)
  {
    doShowWindow = false;
    goto __skipUntilExpode;
  }
  if(timeOffset >= 184)
  {
    doShowExplode = false;
    doShowWindow = false;
    goto __skipUntilGun;
  }
  if(timeOffset >= 93)
  {
    doShowGun = false;
    doShowExplode = false;
    doShowWindow = false;
    goto __skipUntilText;
  }
  if(timeOffset >= 63)
  {
    doShowText = false;
    doShowGun = false;
    doShowExplode = false;
    doShowWindow = false;
    goto __skipUntilPhone;
  }

  load(scn.walk,    "walk/vulkan/walk.msk");
  load(scn.walkBG,  "walk/vulkan/back.msk");
  load(scn.logo,    "logo/vulkan/logo.msk");

  load(scn.flower,  "flower/vulkan/flower.msk");
  load(scn.face,    "head/vulkan/head.msk");
  mutalisk::prepareBalls(renderContext, *scn.face.renderable);

  load(scn.spiral,  "Snake/vulkan/snake.msk");

__skipUntilPhone:
  load(scn.phone1,  "telephone_s1/vulkan/telephone_s1.msk");
  load(scn.phone2,  "telephone_s2/vulkan/telephone_s2.msk");
  load(scn.phone3,  "telephone_s3/vulkan/telephone_s3.msk");
  load(scn.phone4,  "telephone_s4/vulkan/telephone_s4.msk");
  load(scn.phoneTrans,"telephone_trans/vulkan/telephone_trans.msk");
  mutalisk::prepareSprites(renderContext, *scn.phone1.renderable);
  mutalisk::prepareSprites(renderContext, *scn.phone2.renderable);
  mutalisk::prepareSprites(renderContext, *scn.phone3.renderable);

  phone2MirrorActorId = findActor(scn.phone2, "mirror");
  phone2ReflectorActorId = findActor(scn.phone2, "dfs");

__skipUntilText:
  if(doShowText)
  {
    load(scn.textWalk,  "text/vulkan/text.msk");
    mutalisk::prepareChars(renderContext, *scn.textWalk.renderable);

    load(scn.textBG,  "text/vulkan/back.msk");
    load(scn.text,    "text/vulkan/undertext.msk");
    load(scn.jealousy,  "jealousy/vulkan/jealousy.msk");

    load(scn.beer1,    "beer/beer1/vulkan/beer1.msk");
    load(scn.beer2,    "beer/beer2/vulkan/beer2.msk");

    load(scn.garlic1,  "garlic/garlic1/vulkan/garlic1.msk");
    load(scn.garlic2,  "garlic/garlic2/vulkan/garlic2.msk");

    load(scn.mix1,    "mix/mix1/vulkan/mix1.msk");
    load(scn.mix2,    "mix/mix2/vulkan/mix2.msk");
    load(scn.mix3,    "mix/mix3/vulkan/mix3.msk");
  }

__skipUntilGun:
  if(doShowGun)
  {
    load(scn.reload,  "reload/vulkan/reload.msk");
    load(scn.m16,    "weapon3/vulkan/weapon3.msk");
    load(scn.gun,    "weapon2/vulkan/gun.msk");
  }

__skipUntilExpode:
  if(doShowExplode)
  {
    load(scn.bullet1,  "bull1/vulkan/bull1.msk");
    load(scn.bullet2,  "bull2/vulkan/bull2.msk");
    load(scn.expGirl1BG,"back_01/vulkan/back_01.msk");
    load(scn.expGirl2BG,"back_02/vulkan/back_02.msk");
    load(scn.expGirl1,  "exgirl1/vulkan/exgirl1.msk");
    load(scn.expGirl2,  "exgirl2/vulkan/exgirl2.msk");
  }

__skipUntilWindow:
  if(doShowWindow)
  {
    load(scn.windowBarbie, "suicidebarbie1/vulkan/suicidebarbie1.msk");
    load(scn.window,  "window/vulkan/window.msk");
    load(scn.endBack,  "suicidebarbie2/vulkan/suicidebarbie_back2.msk");
    load(scn.end,    "suicidebarbie2/vulkan/suicidebarbie2.msk");
  }

  if(timeOffset > 0)
  {
    timeline.jump(*this, mutalisk::timeToFrame(timeOffset));
  }
}

namespace {
  float gVScale = 1.0f;
  void updateAnimatedVisibility(mutalisk::RenderableSceneT const& scene)
  {
    const mutalisk::array<mutalisk::data::scene::Actor>& actors = scene.mBlueprint.actors;
    float time = scene.mState.time;

    // update properties
    for(size_t q = 0; q < actors.size(); ++q)
    {
      mutalisk::data::scene::Actor& actor = const_cast<mutalisk::data::scene::Actor&>(actors[q]);
      actor.active = (scene.mState.sampleAnimation(actor.nodeName, "Visibility", time, 1.0f) > 0.0f);
    }
  }

  void updateAnimatedProperties(mutalisk::RenderableSceneT const& scene)
  {
    float vScale = gVScale;

    const mutalisk::array<mutalisk::data::scene::Actor>& actors = scene.mBlueprint.actors;
    float time = scene.mState.time;

    // update properties
    for(size_t q = 0; q < actors.size(); ++q)
    {
      mutalisk::data::scene::Actor& actor = const_cast<mutalisk::data::scene::Actor&>(actors[q]);

      bool hasUVScroll = scene.mState.hasAnimation(actor.nodeName, "UVScroll");
      float v = scene.mState.sampleAnimation(actor.nodeName, "UVScroll", time);
      float fadeOut = scene.mState.sampleAnimation(actor.nodeName, "Fadeout", time, 0.0f);
      float fadeIn = scene.mState.sampleAnimation(actor.nodeName, "Fadein", time, 1.0f);
      for(size_t w = 0; w < actor.materials.size(); ++w)
      {
        if(hasUVScroll)
        {
          actor.materials[w].shaderInput.vOffset = 1.0f - v*(vScale + 1.0f);
          actor.materials[w].shaderInput.vScale = vScale;
        }
        actor.materials[w].shaderInput.transparency = 1.0f - ((1.0f - fadeOut) * fadeIn);
      }
      //actor.active = (scene.mState.sampleAnimation(actor.nodeName, "Fadein", time+1.0f, 1.0f) > 0.0f);
    }
  }

  void updateAnimatedProperties2(mutalisk::RenderableSceneT const& scene)
  {
    float vScale = gVScale;

    const mutalisk::array<mutalisk::data::scene::Actor>& actors = scene.mBlueprint.actors;
    float time = scene.mState.time;

    // update properties
    for(size_t q = 0; q < actors.size(); ++q)
    {
      mutalisk::data::scene::Actor& actor = const_cast<mutalisk::data::scene::Actor&>(actors[q]);

      bool hasUVScroll = scene.mState.hasAnimation(actor.nodeName, "UVScroll");
      float v = scene.mState.sampleAnimation(actor.nodeName, "UVScroll", time);
      float fadeOut = scene.mState.sampleAnimation(actor.nodeName, "Fadeout", time, 0.0f);
      float fadeIn = scene.mState.sampleAnimation(actor.nodeName, "Fadein", time, 1.0f);
      for(size_t w = 0; w < actor.materials.size(); ++w)
      {
        if(hasUVScroll)
        {
          actor.materials[w].shaderInput.vOffset = (vScale + 1.0f) - v*(vScale + 1.0f);//- v*2.0f;
          actor.materials[w].shaderInput.vScale = -vScale;
          //actor.materials[w].shaderInput.vOffset = 1.0f - v*(vScale + 1.0f);
          //actor.materials[w].shaderInput.vScale = vScale;
        }
        actor.materials[w].shaderInput.transparency = 1.0f - ((1.0f - fadeOut) * fadeIn);
      }
      //actor.active = (scene.mState.sampleAnimation(actor.nodeName, "Fadein", time+1.0f, 1.0f) > 0.0f);
    }
  }
  void updateAnimatedProperties3(mutalisk::RenderableSceneT const& scene)
  {
    const mutalisk::array<mutalisk::data::scene::Actor>& actors = scene.mBlueprint.actors;
    float time = scene.mState.time;

    // update properties
    for(size_t q = 0; q < actors.size(); ++q)
    {
      float f = (std::min)(time * 0.4f, 1.0f);

      mutalisk::data::scene::Actor& actor = const_cast<mutalisk::data::scene::Actor&>(actors[q]);
      for(size_t w = 0; w < actor.materials.size(); ++w)
      {
        actor.materials[w].shaderInput.diffuse.r = f;
        actor.materials[w].shaderInput.diffuse.g = f;
        actor.materials[w].shaderInput.diffuse.b = f;
      }
    }
  }

  void updateAnimatedProperties4(mutalisk::RenderableSceneT const& scene)
  {
    const mutalisk::array<mutalisk::data::scene::Actor>& actors = scene.mBlueprint.actors;
    float time = scene.mState.time;

    // update properties
    for(size_t q = 0; q < actors.size(); ++q)
    {
      float f = (std::max)((std::min)(8.0f - time, 1.0f), 0.0f);

      mutalisk::data::scene::Actor& actor = const_cast<mutalisk::data::scene::Actor&>(actors[q]);
      for(size_t w = 0; w < actor.materials.size(); ++w)
      {
        actor.materials[w].shaderInput.diffuse.r = f;
        actor.materials[w].shaderInput.diffuse.g = f;
        actor.materials[w].shaderInput.diffuse.b = f;
      }
    }
  }

  void updateAnimatedProperties5(mutalisk::RenderableScene const& scene)
  {
    const mutalisk::array<mutalisk::data::scene::Actor>& actors = scene.mBlueprint.actors;
    float time = scene.mState.time;

    // update properties
    for(size_t q = 0; q < actors.size(); ++q)
    {
      mutalisk::data::scene::Actor& actor = const_cast<mutalisk::data::scene::Actor&>(actors[q]);

      float fadeIn = scene.mState.sampleAnimation(actor.nodeName, "fadein", time, 1.0f);
      for(size_t w = 0; w < actor.materials.size(); ++w)
      {
        actor.materials[w].shaderInput.transparency = 1.0f - fadeIn;
      }
    }
  }

  void updateAnimatedProperties_sprites(mutalisk::RenderableSceneT const& scene)
  {
    updateAnimatedProperties5(scene);
    mutalisk::renderSprites(scene);
  }

}

void TestDemo::walk()
{
  //  printf("TestDemo::walk\n");

  scn.walk.znear = 1;
  scn.walk.zfar = 15;

  draw(scn.walkBG);
  clearZ();
  draw(scn.walk);

  //  ppBloom(0.1f, 0, 200, 160, 2);
  ppBloom(0);
}
void TestDemo::walk_far()
{
  //  printf("TestDemo::walk_far\n");

  scn.walk.znear = 3;
  scn.walk.zfar = 8;

  draw(scn.walkBG);
  clearZ();
  draw(scn.walk);

  //  ppBloom(0.1f, 0, 200, 160, 2);
  ppBloom(0);
}

void TestDemo::logo()
{
  gVScale = 3.0f;
  draw(scn.logo, updateAnimatedProperties);
  ppBloom(0);
}

void TestDemo::logo_x_flower()
{
  gVScale = 3.0f;
  draw(scn.flower);
  clearZ();
  draw(scn.logo, updateAnimatedProperties);
}

void TestDemo::face_on_flower_w_logo()
{
  gVScale = 3.0f;
  draw(scn.flower);
  draw(scn.face, &mutalisk::renderBalls);
  clearZ();
  draw(scn.logo, updateAnimatedProperties);
}

void TestDemo::face_on_flower()
{
  draw(scn.flower);
  draw(scn.face, &mutalisk::renderBalls);
}

void TestDemo::flower()
{
  draw(scn.flower);
}

void TestDemo::flower_x_spiral()
{
  draw(scn.spiral, updateAnimatedProperties);
  clearZ();
  draw(scn.flower);
}

void TestDemo::spiral()
{
  draw(scn.spiral, updateAnimatedProperties);
}

void TestDemo::phone1()
{
  draw(scn.phone1, updateAnimatedProperties_sprites);
  ppBloom(0.2f, 114, 200, 160);
}
void TestDemo::phone2()
{
  draw(scn.phone2, updateAnimatedProperties_sprites);
  drawMirrorFrame(scn.phone2, phone2MirrorActorId, phone2ReflectorActorId);
  ppBloom(0.2f, 114, 200, 160);
  restart(scn.phoneTrans);
}

void TestDemo::phone3()
{
  draw(scn.phone3, updateAnimatedProperties_sprites);
  ppBloom(0.2f, 114, 200, 160);
  restart(scn.phoneTrans);
}
void TestDemo::phone4()
{
  draw(scn.phone4);
  ppBloom(0.2f, 114, 200, 160);
  restart(scn.phoneTrans);
}

void TestDemo::phone1_x__()
{
  draw(scn.phone1, updateAnimatedProperties_sprites);
  clearZ();
  draw(scn.phoneTrans);
}
void TestDemo::phone2_x__()
{
  draw(scn.phone2, updateAnimatedProperties_sprites);
  clearZ();
  draw(scn.phoneTrans);
}
void TestDemo::phone3_x__()
{
  draw(scn.phone3, updateAnimatedProperties_sprites);
  clearZ();
  draw(scn.phoneTrans);
}

void TestDemo::phone__x_2()
{
  draw(scn.phone2, updateAnimatedProperties_sprites);
  clearZ();
  draw(scn.phoneTrans);
}
void TestDemo::phone__x_3()
{
  draw(scn.phone3, updateAnimatedProperties_sprites);
  clearZ();
  draw(scn.phoneTrans);
}
void TestDemo::phone__x_4()
{
  draw(scn.phone4);
  clearZ();
  draw(scn.phoneTrans);
}


void TestDemo::text0()
{
  draw(scn.textBG);
  clearZ();
  draw(scn.text);
  clearZ();
  draw(scn.textWalk, &mutalisk::renderChars);
  ppBloom(0.2f, 114, 200, 160);
}

void TestDemo::text()
{
  draw(scn.textBG);
  clearZ();
  draw(scn.text);
  clearZ();
  draw(scn.textWalk, &mutalisk::renderChars);
  //  ppBloom(0.2f, 114, 200, 160);
  ppBloom(0);
}

void TestDemo::jealousy()
{
  gVScale = 3.0f;
  draw(scn.jealousy, updateAnimatedProperties);
  ppBloom(0.2f, 114, 200, 160);
}

void TestDemo::beer1()
{
  draw(scn.beer1);
  ppBloom(0.9f, 1, 212, 114);
}
void TestDemo::beer2()
{
  draw(scn.beer2);
  ppBloom(0.9f, 1, 212, 114);
}
void TestDemo::garlic1()
{
  draw(scn.garlic1);
  ppBloom(0.9f, 1, 212, 114);
}
void TestDemo::garlic2()
{
  draw(scn.garlic2);
  ppBloom(0.9f, 1, 212, 114);
}
void TestDemo::mix1()
{
  draw(scn.mix1);
  ppBloom(0.9f, 1, 212, 114);
}
void TestDemo::mix2()
{
  draw(scn.mix2, updateAnimatedVisibility);
  ppBloom(0.9f, 1, 212, 114);
}
void TestDemo::mix3()
{
  draw(scn.mix3);
  ppBloom(0.9f, 1, 212, 114);
}

void TestDemo::reload()
{
  scn.reload.znear = 0.1f;
  scn.reload.zfar = 8;

  draw(scn.reload);
  ppBloom(0);
}
void TestDemo::m16()
{
  gVScale = 20.0f;
  draw(scn.m16, updateAnimatedProperties2);
  ppBloom(0);
}
void TestDemo::gun()
{
  gVScale = 20.0f;
  scn.gun.zfar = 75;
  draw(scn.gun, updateAnimatedProperties2);
  ppBloom(0);
}
void TestDemo::bullet1()
{
  gVScale = 3.0f;//3.0f;
  draw(scn.bullet1, updateAnimatedProperties);
  ppBloom(0);
}
void TestDemo::bullet2()
{
  gVScale = 3.0f;
  scn.bullet2.zfar = 100;
  draw(scn.bullet2, updateAnimatedProperties);
  ppBloom(0);
  restart(scn.expGirl1);
}
void TestDemo::explodeGirl1()
{
  draw(scn.expGirl1BG);
  clearZ();
  draw(scn.expGirl1, updateAnimatedVisibility);
  ppBloom(0);
}
void TestDemo::explodeGirl2()
{
  draw(scn.expGirl2BG);
  clearZ();
  draw(scn.expGirl2, updateAnimatedVisibility);
  ppBloom(0);

  restart(scn.window);
  restart(scn.windowBarbie);
}
void TestDemo::windowBarbie1()
{
  draw(scn.windowBarbie, updateAnimatedProperties3);
  ppBloom(0.2f, 114, 200, 160);
}
void TestDemo::windowBarbie2()
{
  draw(scn.windowBarbie);
  draw(scn.windowBarbie, updateAnimatedProperties4);
  clearZ();
  draw(scn.window, 2.1f);
  ppBloom(0.2f, 114, 200, 160);
}

void TestDemo::endBarbie0()
{
  restart(scn.window);
  draw(scn.window, 2.5f);
  ppBloom(0.2f, 114, 200, 160);
}

void TestDemo::endBarbie1()
{
  draw(scn.endBack);
  clearZ();
  draw(scn.end);
  ppBloom(0.2f, 114, 200, 160);
}

void TestDemo::endBarbie2()
{
  draw(scn.endBack);
  ppBloom(0.2f, 114, 200, 160);
}

void TestDemo::loadExploScenes()
{
  scn.phone1.renderable->mResources.animCharSet.reset();
  scn.phone2.renderable->mResources.animCharSet.reset();
  scn.phone3.renderable->mResources.animCharSet.reset();
  scn.phone4.renderable->mResources.animCharSet.reset();
  scn.phoneTrans.renderable->mResources.animCharSet.reset();
  scn.phone1.renderable->mResources.meshes.resize(0);
  scn.phone2.renderable->mResources.meshes.resize(0);
  scn.phone3.renderable->mResources.meshes.resize(0);
  scn.phone4.renderable->mResources.meshes.resize(0);
  scn.phoneTrans.renderable->mResources.meshes.resize(0);

  scn.textBG.renderable->mResources.animCharSet.reset();
  scn.text.renderable->mResources.animCharSet.reset();
  scn.jealousy.renderable->mResources.animCharSet.reset();
  scn.beer1.renderable->mResources.animCharSet.reset();
  scn.beer2.renderable->mResources.animCharSet.reset();
  scn.garlic1.renderable->mResources.animCharSet.reset();
  scn.garlic2.renderable->mResources.animCharSet.reset();

  scn.textBG.renderable->mResources.meshes.resize(0);
  scn.text.renderable->mResources.meshes.resize(0);
  scn.jealousy.renderable->mResources.meshes.resize(0);
  scn.beer1.renderable->mResources.meshes.resize(0);
  scn.beer2.renderable->mResources.meshes.resize(0);
  scn.garlic1.renderable->mResources.meshes.resize(0);
  scn.garlic2.renderable->mResources.meshes.resize(0);

  load(scn.bullet1,  "bull1/vulkan/bull1.msk");
  load(scn.bullet2,  "bull2/vulkan/bull2.msk");
  load(scn.expGirl1BG,"back_01/vulkan/back_01.msk");
  load(scn.expGirl2BG,"back_02/vulkan/back_02.msk");
  load(scn.expGirl1,  "exgirl1/vulkan/exgirl1.msk");
  load(scn.expGirl2,  "exgirl2/vulkan/exgirl2.msk");
}

void TestDemo::loadWindowScenes()
{
  scn.mix1.renderable->mResources.animCharSet.reset();
  scn.mix2.renderable->mResources.animCharSet.reset();
  scn.mix3.renderable->mResources.animCharSet.reset();
  scn.reload.renderable->mResources.animCharSet.reset();
  scn.m16.renderable->mResources.animCharSet.reset();
  scn.gun.renderable->mResources.animCharSet.reset();

  scn.mix1.renderable->mResources.meshes.resize(0);
  scn.mix2.renderable->mResources.meshes.resize(0);
  scn.mix3.renderable->mResources.meshes.resize(0);
  scn.reload.renderable->mResources.meshes.resize(0);
  scn.m16.renderable->mResources.meshes.resize(0);
  scn.gun.renderable->mResources.meshes.resize(0);

  //  scn.bullet1.renderable->mResources.animCharSet.reset();
  //  scn.expGirl1BG.renderable->mResources.animCharSet.reset();
  //  scn.expGirl1.renderable->mResources.animCharSet.reset();
  //  scn.bullet2.renderable->mResources.animCharSet.reset();

  load(scn.windowBarbie, "suicidebarbie1/vulkan/suicidebarbie1.msk");
  load(scn.window, "window/vulkan/window.msk");
}

void TestDemo::loadEndScenes() {
  scn.bullet1.renderable->mResources.animCharSet.reset();
  scn.expGirl1BG.renderable->mResources.animCharSet.reset();
  scn.expGirl1.renderable->mResources.animCharSet.reset();
  scn.bullet2.renderable->mResources.animCharSet.reset();

  scn.expGirl1BG.renderable->mResources.meshes.resize(0);
  scn.expGirl1.renderable->mResources.meshes.resize(0);
  scn.bullet2.renderable->mResources.meshes.resize(0);

  load(scn.endBack,  "suicidebarbie2/vulkan/suicidebarbie_back2.msk");
  load(scn.end,  "suicidebarbie2/vulkan/suicidebarbie2.msk");
}

void TestDemo::loadEnd()
{
  //  scn.expGirl2BG.renderable->mResources.animCharSet.reset();
  //  scn.expGirl2.renderable->mResources.animCharSet.reset();

  //  scn.expGirl2BG.renderable->mResources.meshes.resize(0);
  //  scn.expGirl2.renderable->mResources.meshes.resize(0);
}

void TestDemo::quitDemo() {
  ended = true;
}
