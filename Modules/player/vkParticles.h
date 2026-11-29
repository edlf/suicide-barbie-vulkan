#ifndef MUTALISK_PLAYER__VK_PARTICLES_H_
#define MUTALISK_PLAYER__VK_PARTICLES_H_

#include "vkScenePlayer.h"

namespace mutalisk
{

// Billboard effects ported from the PSP release. Prepare a scene once after loading it,
// then call the matching render function after each animation update.

// quads of the meshes named "*_sprite*" become camera facing sprites
void prepareSprites(RenderContext& rc, VulkanRenderableScene& scene);
void renderSprites(VulkanRenderableScene const& scene);

// every triangle becomes a ball with the color of its vertex, popping up over time
void prepareBalls(RenderContext& rc, VulkanRenderableScene& scene);
void renderBalls(VulkanRenderableScene const& scene);

// the skinned characters become clouds of letters which morph into each other
void prepareChars(RenderContext& rc, VulkanRenderableScene& scene);
void renderChars(VulkanRenderableScene const& scene);

} // namespace mutalisk

#endif // MUTALISK_PLAYER__VK_PARTICLES_H_
