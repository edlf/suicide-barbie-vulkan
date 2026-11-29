#ifndef MUTALISK_VULKAN_PROGRAM_H_
#define MUTALISK_VULKAN_PROGRAM_H_

#include "Device.h"
#include "DrawState.h"
#include <map>
#include <string>

namespace mutalisk { namespace vulkan
{
  // A vertex and fragment shader pair with its pipelines. Its resources are pushed with every draw:
  // binding 0 is a uniform buffer, the bindings after it are textures with their samplers.
  // The viewport, scissor and blend constants are dynamic state; VK_FORMAT_UNDEFINED draws without a depth buffer.
  class Program
  {
  public:
    Program(Device const& device, std::string const& vertexShaderPath, std::string const& fragmentShaderPath, uint32_t textureCount,
      VkFormat colorFormat, VkFormat depthStencilFormat);
    ~Program();

    VkPipelineLayout layout() const { return mLayout; }
    VkPipeline pipeline(DrawState const& state, VertexLayout const& vertices);
    void bind(VkCommandBuffer commands, DrawState const& state, VertexLayout const& vertices);
    // binding 0 gets the uniforms, the textures follow in order
    void pushResources(VkCommandBuffer commands, VkBuffer uniforms, VkDeviceSize offset, VkDeviceSize size,
      VkImageView const* textures, VkSampler const* samplers) const;

  private:
    Program(Program const&);
    Program& operator=(Program const&);

    VkPipeline createPipeline(DrawState const& state, VertexLayout const& vertices) const;

    typedef std::pair<DrawState, VertexLayout> KeyT;

    VkDevice mDevice;
    PFN_vkCmdPushDescriptorSetKHR mPushDescriptorSet;
    VkShaderModule mVertexShader;
    VkShaderModule mFragmentShader;
    VkDescriptorSetLayout mResourceLayout;
    VkPipelineLayout mLayout;
    uint32_t mTextureCount;
    VkFormat mColorFormat;
    VkFormat mDepthStencilFormat;
    std::map<KeyT, VkPipeline> mPipelines;
  };

  // the folder the shaders were installed in, next to the executable
  std::string shaderFolder();

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_PROGRAM_H_
