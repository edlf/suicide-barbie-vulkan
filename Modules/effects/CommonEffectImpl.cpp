#include "CommonEffectImpl.h"

#include <algorithm>
#include <math.h>

using namespace mutalisk;
using namespace mutalisk::effects;

Context mutalisk::effects::gContext;

namespace
{
Vec4 toVec4(float x, float y, float z, float w)
{
    Vec4 v = {x, y, z, w};
    return v;
}

Vec4 toVec4(data::Color const &color)
{
    return toVec4(color.r, color.g, color.b, color.a);
}

Vec4 toVec4(Vec3 const &v)
{
    return toVec4(v.x, v.y, v.z, 0.0f);
}

Vec4 add(Vec4 const &a, data::Color const &b)
{
    return toVec4(a.x + b.r, a.y + b.g, a.z + b.b, a.w + b.a);
}
} // namespace

size_t CommonEffectImpl::organizeLightsInPasses(BaseEffect::Input::Lights const &lights, LightsInPassesT &lightsInPasses)
{
    size_t const passCount = ((std::max)(size_t(1), lights.count) - 1) / MAX_LIGHTS + 1;
    lightsInPasses.reserve(passCount);
    unsigned light = 0;
    for (unsigned q = 0; q < passCount; ++q)
    {
        LightsPerPass pass;
        pass.count = 0;
        for (unsigned w = 0; w < MAX_LIGHTS && light < lights.count; ++w, ++light)
        {
            pass.lights[w] = &lights.data[light];
            pass.matrices[w] = &lights.matrices[light];
            ++pass.count;
        }
        lightsInPasses.push_back(pass);
    }
    return passCount;
}

void CommonEffectImpl::setupLights(LightsPerPass const &input)
{
    UberUniforms &u = uniforms();
    Vec4 ambient = toVec4(0, 0, 0, 0);
    for (unsigned q = 0; q < input.count; ++q)
    {
        ASSERT(q < MAX_LIGHTS);
        data::scene::Light const &light = *input.lights[q];
        MatrixT const &worldMatrix = *input.matrices[q];

        Vec3 direction = {worldMatrix.m[2][0], worldMatrix.m[2][1], worldMatrix.m[2][2]};
        Vec3_normalize(&direction, &direction);
        u.lightPosition[q] = toVec4(Mat44_translationOf(worldMatrix));
        u.lightDirection[q] = toVec4(direction);
        u.lightDiffuse[q] = toVec4(light.diffuse);
        u.lightSpecular[q] = toVec4(light.specular);
        u.lightAttenuation[q] = toVec4(light.attenuation[0], light.attenuation[1], light.attenuation[2], 0.0f);
        u.lightSpot[q] = toVec4(cosf(light.phi), 2.0f, 0.0f, 0.0f);

        switch (light.type)
        {
        case data::scene::Light::Directional:
            u.lightType[q] = UberUniforms::Directional;
            break;
        case data::scene::Light::Spot:
            u.lightType[q] = UberUniforms::Spot;
            break;
        case data::scene::Light::Point:
            u.lightType[q] = UberUniforms::Point;
            break;
        case data::scene::Light::DirectionalExt:
            u.lightType[q] = UberUniforms::DirectionalExt;
            break;
        }

        if (light.type == data::scene::Light::DirectionalExt)
        {
            u.lightDiffuseAux0[q] = toVec4(light.diffuseAux0);
            u.lightDiffuseAux1[q] = toVec4(light.ambient);
        }
        else
        {
            ambient = add(ambient, light.ambient);
            u.lightDiffuseAux0[q] = u.lightDiffuseAux1[q] = toVec4(0, 0, 0, 0);
        }
    }
    u.lightAmbient = ambient;

  // As on PSP: the alpha of a lit surface comes from the ambient alpha of the lights,
  // without lights blended materials (glass) are invisible apart from their reflection.
    float litAlpha = 0.0f;
    for (unsigned q = 0; q < input.count; ++q)
    {
        litAlpha += input.lights[q]->ambient.a;
    }
    u.litAlpha = (std::min)(litAlpha, 1.0f);
    u.lightCount = static_cast<int32_t>(input.count);
}

void CommonEffectImpl::setupSurface(BaseEffect::Input const &input)
{
    ASSERT(input.surface);
    BaseEffect::Input::Surface const &surface = *input.surface;
    UberUniforms &u = uniforms();

  // the ambient color of a material was never used, the diffuse one stands in for it
    u.materialAmbient = toVec4(surface.diffuse);
    u.materialDiffuse = toVec4(surface.diffuse);
    u.materialSpecular = toVec4(surface.specular);
    u.materialEmissive = toVec4(surface.emissive);
    u.uvScaleOffset = toVec4(surface.uScale, surface.vScale, surface.uOffset, surface.vOffset);
    u.opacity = 1.0f - surface.transparency;
    u.diffuseTextureEnabled = surface.diffuseTexture != 0;
    u.textureProjectionType = UberUniforms::ProjectionNone;

    gContext.draw.texture = surface.diffuseTexture;
    gContext.draw.repeatU = surface.repeatU;
    gContext.draw.repeatV = surface.repeatV;
  // Warning: a scrolled texture (the logo's letters) clamps to one texel thick edge rows, as on the PSP: an outline row
  // on one side, a transparent one on the other. The smaller mip levels blur them, and the hidden letters would show early.
    gContext.draw.fullSizeOnly = surface.uOffset != 0.0f || surface.vOffset != 0.0f || surface.uScale != 1.0f || surface.vScale != 1.0f;

    vulkan::DrawState &s = state();
    s.sourceBlend = surface.srcBlend;
    s.destinationBlend = surface.dstBlend;
    s.blend = !(surface.srcBlend == VK_BLEND_FACTOR_ONE && surface.dstBlend == VK_BLEND_FACTOR_ZERO);
}

void CommonEffectImpl::setupGeometry(BaseEffect::Input const &input)
{
    ASSERT(input.matrices);
    UberUniforms &u = uniforms();
    u.world = input.matrices[BaseEffect::WorldMatrix];
    u.view = input.matrices[BaseEffect::ViewMatrix];
    u.worldViewProjection = input.matrices[BaseEffect::WorldViewProjMatrix];
}

void CommonEffectImpl::setupBuffers(BaseEffect::Input const &input)
{
    ASSERT(input.bufferControl);
    BaseEffect::Input::BufferControl const &control = *input.bufferControl;
    vulkan::DrawState &s = state();
    s.colorWrite = control.colorWriteEnable;
    s.depthWrite = control.zWriteEnable;
    s.depthTest = control.zReadEnable;
    s.depthEqual = control.zEqual;
    s.cull = gContext.cull;
    s.stencil = gContext.stencil;
}
