#include "gpuMesh.h"

namespace mutalisk
{
namespace data
{

gpu_mesh::gpu_mesh() : vertexFormat(0), primitiveType(ptTriangleList), skinInfo(0)
{
}

gpu_mesh::~gpu_mesh()
{
    clear(*this);
}

void clear(gpu_mesh &data)
{
    delete data.skinInfo;
    data.skinInfo = 0;
}

} // namespace data
} // namespace mutalisk
