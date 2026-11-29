// The uniforms of the scene shader, shared by uber.vert and uber.frag.
// Warning: keep in step with mutalisk::effects::UberUniforms (Modules/effects/UberUniforms.h).
// The matrices are row-vector matrices uploaded as they are, so they transform as M * v here.

#define MAX_LIGHTS 4

#define LIGHT_DIRECTIONAL 0
#define LIGHT_POINT 1
#define LIGHT_SPOT 2
#define LIGHT_DIRECTIONAL_EXT 3

#define TEXTURE_PROJECTION_NONE 0
#define TEXTURE_PROJECTION_POSITION 1
#define TEXTURE_PROJECTION_NORMAL 2
#define TEXTURE_PROJECTION_EYE_REFLECT 3
#define TEXTURE_PROJECTION_TEX_COORD0 4

layout(std140, set = 0, binding = 0) uniform UberUniforms
{
  mat4 world;
  mat4 view;
  mat4 worldViewProjection;
  mat4 textureProjection;

  vec4 lightPosition[MAX_LIGHTS];
  vec4 lightDirection[MAX_LIGHTS];
  vec4 lightAttenuation[MAX_LIGHTS];
  vec4 lightSpot[MAX_LIGHTS];          // x: cutoff, y: exponent
  vec4 lightDiffuse[MAX_LIGHTS];
  vec4 lightSpecular[MAX_LIGHTS];
  vec4 lightDiffuseAux0[MAX_LIGHTS];
  vec4 lightDiffuseAux1[MAX_LIGHTS];
  ivec4 lightType;
  vec4 lightAmbient;

  vec4 materialAmbient;
  vec4 materialDiffuse;
  vec4 materialSpecular;
  vec4 materialEmissive;
  vec4 uvScaleOffset;                  // xy: scale, zw: offset
  vec4 alphas;                         // x: lit alpha, y: opacity
  ivec4 switches;                      // x: light count, y: texture projection, z: diffuse texture, w: vertex color
} u;
