#ifndef MUTALISK_PLAYER__VK_SCREEN_PASS_H_
#define MUTALISK_PLAYER__VK_SCREEN_PASS_H_

#include <Base/Math/Mat44.hpp>
#include <Modules/vulkan/FrameArena.h>
#include <Modules/vulkan/Program.h>
#include <memory>
#include <stdint.h>

namespace mutalisk
{

// The uniforms of Shaders/screen.*, in std140 layout.
// Warning: keep in step with Shaders/screen.glsl.
struct ScreenUniforms
{
    enum
    {
        BlurSamples = 8
    };

    Vec4 rectangle;                 // left, top, width and height in pixels of the target
    Vec4 targetSize;
    Vec4 color;
    Vec4 threshold;
    Vec4 samples[BlurSamples];      // xy: texture coordinate offset, z: weight

    ScreenUniforms(float left, float top, float width, float height, VkExtent2D target);
};

// an ARGB colour, blue in the lowest byte, as the four floats a shader takes
Vec4 colorOf(uint32_t argbColor);
Vec4 grey(float level);

// Draws the rectangles of the screen effects and the intro, without depth.
class ScreenGraphics
{
  public:
    enum Shader
    {
        Textured,
        Threshold,
        Blur
    };

  // the colour rectangles are drawn over the scene, so they are made for its target; the textured ones for single sampled colour images
    ScreenGraphics(vulkan::Device const &device, vulkan::FrameArena &arena, vulkan::TargetFormat const &scene);
    ~ScreenGraphics();

  // into the scene being drawn
    void drawColor(VkCommandBuffer commands, vulkan::DrawState const &state, ScreenUniforms const &uniforms);
  // into a target drawn without depth
    void drawTexture(VkCommandBuffer commands, Shader shader, vulkan::DrawState const &state, ScreenUniforms const &uniforms, VkImageView texture);

  // a 2D pass starts like this: the colour drawn on, kept or cleared to black
    static void beginRendering(VkCommandBuffer commands, VkImageView target, VkExtent2D extent, VkAttachmentLoadOp load);
    static vulkan::DrawState overwriting();
    static vulkan::DrawState blending(VkBlendFactor source, VkBlendFactor destination);

  private:
    ScreenGraphics(ScreenGraphics const &);
    ScreenGraphics &operator=(ScreenGraphics const &);

    void draw(VkCommandBuffer commands, vulkan::Program &program, vulkan::DrawState const &state, ScreenUniforms const &uniforms, VkImageView texture);

    VkDevice mDevice;
    vulkan::FrameArena &mArena;
    std::unique_ptr<vulkan::Program> mColor;
    std::unique_ptr<vulkan::Program> mTextured[3];
    VkSampler mSampler;
};

} // namespace mutalisk

#endif // MUTALISK_PLAYER__VK_SCREEN_PASS_H_
