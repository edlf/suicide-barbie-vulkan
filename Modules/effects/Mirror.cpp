#include "library/Mirror.h"
#include "CommonEffectImpl.h"

using namespace mutalisk;
using namespace mutalisk::effects;

// The mirror surface is not visible itself, it only marks the pixels of the reflection in the stencil buffer.
struct Mirror::Impl : public CommonEffectImpl
{
    PassInfo passInfo;

    void markStencilOnly()
    {
        vulkan::DrawState &s = state();
        s.colorWrite = false;
        s.stencil = vulkan::DrawState::StencilMark;
    }
};

Mirror::Mirror() : mImpl(new Impl())
{
}

Mirror::~Mirror()
{
}

void Mirror::begin()
{
    mImpl->passIndex = ~0U;
}

unsigned Mirror::passCount(Input const &i)
{
    (void)i;
    return 1;
}

BaseEffect::PassInfo const &Mirror::passInfo(Input const &i, unsigned passIndex)
{
    (void)i;
    (void)passIndex;
    return mImpl->passInfo;
}

void Mirror::pass(Input const &i, unsigned passIndex)
{
    mImpl->passIndex = passIndex;
    mImpl->setupSurface(i);
    mImpl->setupGeometry(i);
    mImpl->setupBuffers(i);
    mImpl->markStencilOnly();
}

void Mirror::captureState()
{
}

void Mirror::end()
{
}
