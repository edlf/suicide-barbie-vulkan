// The uniforms of the 2D passes: screen effects and the intro.
// Warning: keep in step with mutalisk::ScreenUniforms (Modules/player/vkScreenPass.h).

#define BLUR_SAMPLES 8

layout(std140, set = 0, binding = 0) uniform ScreenUniforms
{
  vec4 rectangle;                 // left, top, width and height in pixels of the target
  vec4 targetSize;                // xy: width and height in pixels
  vec4 color;                     // drawn, or multiplied with the texture
  vec4 threshold;                 // rgb: subtracted before the blur
  vec4 samples[BLUR_SAMPLES];     // xy: texture coordinate offset, z: weight
} u;
