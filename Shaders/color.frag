#version 450

#include "screen.glsl"

layout(location = 0) in vec2 inTexCoord;
layout(location = 0) out vec4 outColor;

void main()
{
  outColor = u.color;
}
