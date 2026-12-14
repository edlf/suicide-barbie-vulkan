#include "library/Shiny.h"
#include "CommonEffectImpl.h"

using namespace mutalisk;
using namespace mutalisk::effects;

// Lit like Lambert, then a pass that adds the environment map.
struct Shiny::Impl : public CommonEffectImpl
{
    PassInfo passInfo;
    LightsInPassesT lightsInPasses;
    BaseEffect::Input::Lights const *prevLights;

    Impl() : prevLights(0)
    {
    }

    LightsInPassesT &processLights(BaseEffect::Input::Lights const &lights)
    {
        if (this->prevLights == &lights)
        {
            return this->lightsInPasses;
        }

        this->lightsInPasses.resize(0);
        organizeLightsInPasses(lights, this->lightsInPasses);
        this->prevLights = &lights;
        return this->lightsInPasses;
    }

    void setupEnvironmentMap(BaseEffect::Input const &input)
    {
        ASSERT(input.surface);
        BaseEffect::Input::Surface const &surface = *input.surface;
        Vec4 const white = {1, 1, 1, 1};
        Vec4 const black = {0, 0, 0, 0};
        UberUniforms &u = uniforms();
        u.lightAmbient = white;
        u.materialAmbient.x = surface.ambient.r;
        u.materialAmbient.y = surface.ambient.g;
        u.materialAmbient.z = surface.ambient.b;
        u.materialAmbient.w = surface.ambient.a;
        u.materialDiffuse = u.materialSpecular = u.materialEmissive = black;
        u.diffuseTextureEnabled = surface.envmapTexture != 0;
        u.opacity = 1.0f;
        u.litAlpha = 1.0f;
        u.uvScaleOffset.x = u.uvScaleOffset.y = 1.0f;
        u.uvScaleOffset.z = u.uvScaleOffset.w = 0.0f;
        u.textureProjectionType = UberUniforms::ProjectionNormal;

        gContext.draw.texture = surface.envmapTexture;
        gContext.draw.repeatU = gContext.draw.repeatV = false;
        gContext.draw.fullSizeOnly = false;

        vulkan::DrawState &s = state();
        s.blend = true;
        s.sourceBlend = s.destinationBlend = VK_BLEND_FACTOR_ONE;
    }
};

Shiny::Shiny() : mImpl(new Impl())
{
}

Shiny::~Shiny()
{
}

void Shiny::begin()
{
    mImpl->passIndex = ~0U;
}

unsigned Shiny::passCount(Input const &i)
{
    return static_cast<unsigned>(mImpl->processLights(i.lights).size()) + 1;
}

BaseEffect::PassInfo const &Shiny::passInfo(Input const &i, unsigned passIndex)
{
    (void)i;
    (void)passIndex;
    return mImpl->passInfo;
}

void Shiny::pass(Input const &i, unsigned passIndex)
{
    mImpl->passIndex = passIndex;
    Shiny::Impl::LightsInPassesT const &lightsInPasses = mImpl->processLights(i.lights);
    if (passIndex < lightsInPasses.size())
    {
        mImpl->setupLights(lightsInPasses[passIndex]);
        mImpl->setupSurface(i);
    }
    else
    {
        mImpl->setupEnvironmentMap(i);
    }
    mImpl->setupGeometry(i);
    mImpl->setupBuffers(i);
}

void Shiny::captureState()
{
}

void Shiny::end()
{
    mImpl->prevLights = 0;
}
