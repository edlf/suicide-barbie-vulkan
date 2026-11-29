#version 450

#include "screen.glsl"

layout(set = 0, binding = 1) uniform sampler2D source;

layout(location = 0) in vec2 inTexCoord;
layout(location = 0) out vec4 outColor;

void main()
{
  outColor = texture(source, inTexCoord) * u.color;
}
