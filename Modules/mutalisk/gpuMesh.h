#ifndef MUTALISK_DATA_GPU_MESH_H_
#define MUTALISK_DATA_GPU_MESH_H_

#include "common.h"
#include "mesh.h"

namespace mutalisk { namespace data
{
  // The mesh of the .msh files, ready to be copied into vertex and index buffers.
  // The vertex format and primitive type keep the numbering the .msh files were written with.
  struct gpu_mesh : public parent<base_mesh>
  {
    enum { Version = 0x0102 };

    enum VertexFormat {
      vfPosition         = 0x002,
      vfPositionWeights5 = 0x00e,   // position followed by four blend weights and the bone indices
      vfNormal           = 0x010,
      vfColor            = 0x040,
      vfOneTexCoord      = 0x100,
      vfBoneIndexBytes   = 0x1000   // the last of the five weights holds four bone indices as bytes
    };
    enum PrimitiveType {
      ptPointList     = 1,
      ptLineList      = 2,
      ptLineStrip     = 3,
      ptTriangleList  = 4,
      ptTriangleStrip = 5,
      ptTriangleFan   = 6
    };

    unsigned int vertexFormat;
    unsigned int primitiveType;
    skin_info* skinInfo;

    bool has(VertexFormat element) const { return (vertexFormat & element) == element; }

    gpu_mesh();
    ~gpu_mesh();

  private:
    gpu_mesh(gpu_mesh const&);
    gpu_mesh& operator=(gpu_mesh const&);
  };

  // I/O
  template <typename In> In& operator>> (In& i, gpu_mesh& data);
  template <typename Out> Out& operator<< (Out& o, gpu_mesh const& data);

  // memory management
  void clear(gpu_mesh& data);

} // namespace data
} // namespace mutalisk

#include "gpuMesh.inl"

#endif // MUTALISK_DATA_GPU_MESH_H_
