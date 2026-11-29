#ifndef MUTALISK_DATA_PLATFORM_H_
#define MUTALISK_DATA_PLATFORM_H_

#include "cfg.h"
#include "gpuMesh.h"

namespace mutalisk { namespace data
{
  typedef gpu_mesh mesh;

  // textures are read straight from their image files, there is no blueprint data to load
  struct texture
  {
  };

  template <typename In> In& operator>> (In& i, texture& data)
  {
    (void) data;
    return i;
  }

} // namespace data
} // namespace mutalisk

#endif // MUTALISK_DATA_PLATFORM_H_
