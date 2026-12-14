#include "library/Unlit.h"
#include "CommonEffectImpl.h"

using namespace mutalisk;
using namespace mutalisk::effects;

struct Unlit::Impl : public CommonEffectImpl
{
    PassInfo passInfo;

  // Warning: call after setupSurface(), which overwrites the material ambient.
    void setupAmbientOnly()
    {
        Vec4 const white = {1, 1, 1, 1};
        Vec4 const black = {0, 0, 0, 0};
        UberUniforms &u = uniforms();
        u.materialAmbient = white;
        u.lightAmbient = white;
        u.lightCount = 0;
        u.materialEmissive = black;
        u.litAlpha = 1.0f;
    }
};

Unlit::Unlit() : mImpl(new Impl())
{
}

Unlit::~Unlit()
{
}

void Unlit::begin()
{
    mImpl->passIndex = ~0U;
}

unsigned Unlit::passCount(Input const &i)
{
    (void)i;
    return 1;
}

BaseEffect::PassInfo const &Unlit::passInfo(Input const &i, unsigned passIndex)
{
    (void)i;
    (void)passIndex;
    return mImpl->passInfo;
}

void Unlit::pass(Input const &i, unsigned passIndex)
{
    mImpl->passIndex = passIndex;
    mImpl->setupSurface(i);
    mImpl->setupGeometry(i);
    mImpl->setupBuffers(i);
    mImpl->setupAmbientOnly();
}

void Unlit::captureState()
{
}

void Unlit::end()
{
}
