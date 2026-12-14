#ifndef MUTALISK_EFFECTS__COMMON_EFFECT_IMPL_H_
#define MUTALISK_EFFECTS__COMMON_EFFECT_IMPL_H_

#include "cfg.h"
#include "BaseEffect.h"
#include "platform.h"
#include <vector>

namespace mutalisk
{
namespace effects
{

// Fills gContext.draw for the effects. What one draw sets stays for the next, as the effects expect.
struct CommonEffectImpl
{
    enum
    {
        MAX_LIGHTS = UberUniforms::MaxLights
    };
    struct LightsPerPass
    {
        LightT const *lights[MAX_LIGHTS];
        MatrixT const *matrices[MAX_LIGHTS];
        size_t count;
    };
    typedef std::vector<LightsPerPass> LightsInPassesT;

    size_t organizeLightsInPasses(BaseEffect::Input::Lights const &lights, LightsInPassesT &lightsInPasses);

    void setupLights(LightsPerPass const &input);
    void setupSurface(BaseEffect::Input const &input);
    void setupGeometry(BaseEffect::Input const &input);
    void setupBuffers(BaseEffect::Input const &input);

    UberUniforms &uniforms() const
    {
        return gContext.draw.uniforms;
    }
    vulkan::DrawState &state() const
    {
        return gContext.draw.state;
    }

    unsigned passIndex;
};

} // namespace effects
} // namespace mutalisk

#endif // MUTALISK_EFFECTS__COMMON_EFFECT_IMPL_H_
