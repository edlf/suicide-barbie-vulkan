#version 450
// the bright areas the bloom spreads

#include "screen.glsl"

layout(set = 0, binding = 1) uniform sampler2D source;

layout(location = 0) in vec2 inTexCoord;
layout(location = 0) out vec4 outColor;

void main()
{
  outColor = vec4(clamp(texture(source, inTexCoord).rgb - u.threshold.rgb, 0.0, 1.0), 1.0);
}
