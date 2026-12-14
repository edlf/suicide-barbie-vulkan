#ifndef MUTALISK_EFFECTS__PLATFORM_H_
#define MUTALISK_EFFECTS__PLATFORM_H_

#include "cfg.h"
#include "UberUniforms.h"
#include <Base/Math/Mat44.hpp>
#include <Modules/mutalisk/platform.h>
#include <Modules/mutalisk/scene.h>
#include <Modules/vulkan/DrawState.h>

namespace mutalisk { namespace vulkan { class Texture; } }

namespace mutalisk { namespace effects {

  typedef mutalisk::data::scene::Light  LightT;
  typedef vulkan::Texture               TextureT;
  typedef Mat44                         MatrixT;
  typedef ::Vec4                        VecT;
  typedef mutalisk::data::Color         ColorT;

  // What the effects decide about the next draw. The scene renderer issues the draw with it.
  struct DrawSetup
  {
    UberUniforms uniforms;
    vulkan::DrawState state;
    TextureT const* texture;
    bool repeatU;
    bool repeatV;
    bool fullSizeOnly;
  };

  struct Context
  {
    DrawSetup draw;
    // set by the scene renderer for everything it draws: the mirror reverses the culling and limits drawing to its stencil
    vulkan::DrawState::Cull cull;
    vulkan::DrawState::Stencil stencil;
  };
  extern Context gContext;

} // namespace effects
} // namespace mutalisk

#endif // MUTALISK_EFFECTS__PLATFORM_H_
