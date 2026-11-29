#version 450
// one direction of the bloom blur

#include "screen.glsl"

layout(set = 0, binding = 1) uniform sampler2D source;

layout(location = 0) in vec2 inTexCoord;
layout(location = 0) out vec4 outColor;

void main()
{
  vec3 sum = vec3(0.0);
  for(int tap = 0; tap < BLUR_SAMPLES; ++tap)
    sum += texture(source, inTexCoord + u.samples[tap].xy).rgb * u.samples[tap].z;
  outColor = vec4(sum, 1.0);
}
