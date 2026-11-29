#version 450
// Per vertex lighting of the demo scenes, ported from MutaliskUberShader.fx.

#include "uber.glsl"

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec4 inColor;
layout(location = 3) in vec2 inTexCoord;

layout(location = 0) out vec4 outDiffuse;
layout(location = 1) out vec4 outTexCoord;

float attenuation(float distance, vec3 attenuation)
{
  return 1.0 / (attenuation.x + attenuation.y * distance + attenuation.z * (distance * distance));
}

vec3 diffuseLight(vec3 position, vec3 normal, int light)
{
  int type = u.lightType[light];
  if(type == LIGHT_DIRECTIONAL)
    return max(0.0, dot(normal, u.lightDirection[light].xyz)) * u.lightDiffuse[light].rgb;

  if(type == LIGHT_DIRECTIONAL_EXT)
  {
    float facing = dot(normal, u.lightDirection[light].xyz);
    if(facing >= 0.0)
      return mix(u.lightDiffuseAux1[light].rgb, u.lightDiffuse[light].rgb, facing);
    return mix(u.lightDiffuseAux1[light].rgb, u.lightDiffuseAux0[light].rgb, -facing);
  }

  vec3 toLight = u.lightPosition[light].xyz - position;
  vec3 lit = max(0.0, dot(normal, normalize(toLight))) * attenuation(length(toLight), u.lightAttenuation[light].xyz) * u.lightDiffuse[light].rgb;
  if(type == LIGHT_SPOT)
    lit *= pow(max(0.0, dot(-u.lightDirection[light].xyz, normalize(toLight)) - u.lightSpot[light].x), u.lightSpot[light].y);
  return lit;
}

vec4 projectedTexCoord(vec2 texCoord, vec3 worldPosition, vec3 worldNormal, vec3 eyeToPosition)
{
  int projection = u.switches.y;
  if(projection == TEXTURE_PROJECTION_NONE)
    return vec4(texCoord * u.uvScaleOffset.xy + u.uvScaleOffset.zw, 0.0, 0.0);

  if(projection == TEXTURE_PROJECTION_NORMAL)
  {
    // sphere mapping along the screen axes of the camera, as the PSP environment map does it
    vec3 right = vec3(u.view[0][0], u.view[1][0], u.view[2][0]) * vec3(1.0, -1.0, 1.0);
    vec3 up = vec3(u.view[0][1], u.view[1][1], u.view[2][1]) * vec3(1.0, -1.0, 1.0);
    return vec4(0.5 + 0.5 * dot(worldNormal, right), 0.5 + 0.5 * dot(worldNormal, up), 0.0, 1.0);
  }

  vec4 source = vec4(0.0);
  if(projection == TEXTURE_PROJECTION_POSITION)
    source = vec4(worldPosition, 1.0);
  else if(projection == TEXTURE_PROJECTION_EYE_REFLECT)
    source = vec4(normalize(reflect(normalize(eyeToPosition), worldNormal)), 1.0);
  else if(projection == TEXTURE_PROJECTION_TEX_COORD0)
    source.xy = texCoord;
  return u.textureProjection * source;
}

void main()
{
  gl_Position = u.worldViewProjection * vec4(inPosition, 1.0);
  vec3 worldPosition = (u.world * vec4(inPosition, 1.0)).xyz;
  vec3 worldNormal = normalize(mat3(u.world) * inNormal);
  vec3 eyeToPosition = (u.view * vec4(worldPosition, 1.0)).xyz;

  vec3 totalDiffuse = vec3(0.0);
  for(int light = 0; light < u.switches.x; ++light)
    totalDiffuse += diffuseLight(worldPosition, worldNormal, light);

  outDiffuse.rgb = u.materialDiffuse.rgb * totalDiffuse + u.materialAmbient.rgb * u.lightAmbient.rgb + u.materialEmissive.rgb;
  if(u.switches.w != 0)
    outDiffuse.rgb *= inColor.rgb;
  outDiffuse.a = u.alphas.x;

  outTexCoord = projectedTexCoord(inTexCoord, worldPosition, worldNormal, eyeToPosition);
}
