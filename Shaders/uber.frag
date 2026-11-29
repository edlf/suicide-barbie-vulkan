#version 450

#include "uber.glsl"

layout(set = 0, binding = 1) uniform sampler2D diffuseTexture;

layout(location = 0) in vec4 inDiffuse;
layout(location = 1) in vec4 inTexCoord;

layout(location = 0) out vec4 outColor;

void main()
{
  vec4 diffuse = vec4(1.0);
  if(u.switches.z != 0)
  {
    if(u.switches.y == TEXTURE_PROJECTION_NONE)
      diffuse = texture(diffuseTexture, inTexCoord.xy);
    else
      diffuse = textureProj(diffuseTexture, inTexCoord);
  }
  outColor.rgb = diffuse.rgb * inDiffuse.rgb;
  outColor.a = u.alphas.y * diffuse.a * inDiffuse.a;
}
