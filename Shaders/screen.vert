#version 450
// A rectangle in pixels, drawn as a strip of four vertices without a vertex buffer. Texture coordinates run from the top left.

#include "screen.glsl"

layout(location = 0) out vec2 outTexCoord;

void main()
{
  vec2 corner = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
  vec2 pixel = u.rectangle.xy + corner * u.rectangle.zw;
  gl_Position = vec4(pixel / u.targetSize.xy * 2.0 - 1.0, 0.0, 1.0);
  outTexCoord = corner;
}
