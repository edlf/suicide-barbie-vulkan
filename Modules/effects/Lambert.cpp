#include "library/Lambert.h"
#include "CommonEffectImpl.h"

#include <algorithm>

using namespace mutalisk;
using namespace mutalisk::effects;

struct Lambert::Impl : public CommonEffectImpl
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
};

Lambert::Lambert() : mImpl(new Impl())
{
}

Lambert::~Lambert()
{
}

void Lambert::begin()
{
    mImpl->passIndex = ~0U;
}

unsigned Lambert::passCount(Input const &i)
{
    return static_cast<unsigned>(mImpl->processLights(i.lights).size());
}

BaseEffect::PassInfo const &Lambert::passInfo(Input const &i, unsigned passIndex)
{
    (void)i;
    (void)passIndex;
    return mImpl->passInfo;
}

void Lambert::pass(Input const &i, unsigned passIndex)
{
    mImpl->passIndex = passIndex;
    mImpl->setupLights(mImpl->processLights(i.lights)[passIndex]);
    mImpl->setupSurface(i);
    mImpl->setupGeometry(i);
    mImpl->setupBuffers(i);
}

void Lambert::captureState()
{
}

void Lambert::end()
{
    mImpl->prevLights = 0;
}
