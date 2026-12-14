#ifndef MUTALISK_EFFECTS__UBER_UNIFORMS_H_
#define MUTALISK_EFFECTS__UBER_UNIFORMS_H_

#include <Base/Math/Mat44.hpp>
#include <stdint.h>

namespace mutalisk
{
namespace effects
{

  // The uniforms of Shaders/uber.vert and uber.frag, in std140 layout: everything is a matrix or a group of four.
  // Warning: keep in step with Shaders/uber.glsl.
struct UberUniforms
{
    enum
    {
        MaxLights = 4
    };
    enum LightType
    {
        Directional = 0,
        Point = 1,
        Spot = 2,
        DirectionalExt = 3
    };
    enum TextureProjection
    {
        ProjectionNone = 0,
        ProjectionPosition = 1,
        ProjectionNormal = 2,
        ProjectionEyeReflect = 3,
        ProjectionTexCoord0 = 4
    };

    Mat44 world;
    Mat44 view;
    Mat44 worldViewProjection;
    Mat44 textureProjection;

    Vec4 lightPosition[MaxLights];
    Vec4 lightDirection[MaxLights];
    Vec4 lightAttenuation[MaxLights];
    Vec4 lightSpot[MaxLights];            // x: cutoff, y: exponent
    Vec4 lightDiffuse[MaxLights];
    Vec4 lightSpecular[MaxLights];
    Vec4 lightDiffuseAux0[MaxLights];
    Vec4 lightDiffuseAux1[MaxLights];
    int32_t lightType[MaxLights];
    Vec4 lightAmbient;

    Vec4 materialAmbient;
    Vec4 materialDiffuse;
    Vec4 materialSpecular;
    Vec4 materialEmissive;
    Vec4 uvScaleOffset;                   // xy: scale, zw: offset
    float litAlpha;
    float opacity;
    float unusedAlphas[2];
    int32_t lightCount;
    int32_t textureProjectionType;
    int32_t diffuseTextureEnabled;
    int32_t vertexColorEnabled;
};

} // namespace effects
} // namespace mutalisk

#endif // MUTALISK_EFFECTS__UBER_UNIFORMS_H_
