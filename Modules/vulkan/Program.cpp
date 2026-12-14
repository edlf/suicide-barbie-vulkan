#include "Program.h"

#include <SDL3/SDL_filesystem.h>
#include <fstream>
#include <stdexcept>
#include <string.h>
#include <tuple>

namespace mutalisk
{
namespace vulkan
{

namespace
{
VkShaderModule loadShader(VkDevice device, std::string const &path)
{
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    if (!file)
    {
        throw std::runtime_error("cannot open the shader " + path);
    }
    std::vector<char> code(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    file.read(code.data(), code.size());

    VkShaderModuleCreateInfo info = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize = code.size();
    info.pCode = reinterpret_cast<uint32_t const *>(code.data());
    VkShaderModule module = VK_NULL_HANDLE;
    check(vkCreateShaderModule(device, &info, 0, &module), ("vkCreateShaderModule for " + path).c_str());
    return module;
}

VkStencilOpState stencilFor(DrawState::Stencil stencil)
{
    VkStencilOpState state = {};
    state.compareMask = state.writeMask = 0xff;
    state.reference = 1;
    state.failOp = state.passOp = state.depthFailOp = VK_STENCIL_OP_KEEP;
    state.compareOp = VK_COMPARE_OP_ALWAYS;
    if (stencil == DrawState::StencilMark)
    {
        state.passOp = VK_STENCIL_OP_REPLACE;
    }
    else if (stencil == DrawState::StencilTestMarked)
    {
        state.compareOp = VK_COMPARE_OP_EQUAL;
    }
    return state;
}

  // The viewport flips y, so the clockwise front faces of the scenes keep their winding.
VkCullModeFlags cullModeFor(DrawState::Cull cull)
{
    switch (cull)
    {
    case DrawState::CullClockwise:
        return VK_CULL_MODE_FRONT_BIT;
    case DrawState::CullCounterClockwise:
        return VK_CULL_MODE_BACK_BIT;
    default:
        return VK_CULL_MODE_NONE;
    }
}
} // namespace

std::string shaderFolder()
{
    char const *const base = SDL_GetBasePath();
    return std::string(base ? base : "") + "shaders/";
}

Program::Program(Device const &device, std::string const &vertexShaderPath, std::string const &fragmentShaderPath, uint32_t textureCount,
                 TargetFormat const &target)
    : mDevice(device.device()), mPushDescriptorSet(device.pushDescriptorSet()), mVertexShader(VK_NULL_HANDLE), mFragmentShader(VK_NULL_HANDLE),
      mResourceLayout(VK_NULL_HANDLE), mLayout(VK_NULL_HANDLE), mTextureCount(textureCount), mTarget(target)
{
    mVertexShader = loadShader(mDevice, vertexShaderPath);
    mFragmentShader = loadShader(mDevice, fragmentShaderPath);

    std::vector<VkDescriptorSetLayoutBinding> bindings(1 + textureCount);
    bindings[0].binding = 0;
    bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    for (uint32_t q = 1; q <= textureCount; ++q)
    {
        bindings[q].binding = q;
        bindings[q].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindings[q].descriptorCount = 1;
        bindings[q].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    }
    VkDescriptorSetLayoutCreateInfo setInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    setInfo.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
    setInfo.bindingCount = static_cast<uint32_t>(bindings.size());
    setInfo.pBindings = bindings.data();
    check(vkCreateDescriptorSetLayout(mDevice, &setInfo, 0, &mResourceLayout), "vkCreateDescriptorSetLayout");

    VkPipelineLayoutCreateInfo layoutInfo = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &mResourceLayout;
    check(vkCreatePipelineLayout(mDevice, &layoutInfo, 0, &mLayout), "vkCreatePipelineLayout");
}

Program::~Program()
{
    for (std::map<KeyT, VkPipeline>::const_iterator it = mPipelines.begin(); it != mPipelines.end(); ++it)
    {
        vkDestroyPipeline(mDevice, it->second, 0);
    }
    vkDestroyPipelineLayout(mDevice, mLayout, 0);
    vkDestroyDescriptorSetLayout(mDevice, mResourceLayout, 0);
    vkDestroyShaderModule(mDevice, mFragmentShader, 0);
    vkDestroyShaderModule(mDevice, mVertexShader, 0);
}

VkPipeline Program::pipeline(DrawState const &state, VertexLayout const &vertices)
{
    KeyT const key(state, vertices);
    std::map<KeyT, VkPipeline>::const_iterator const found = mPipelines.find(key);
    if (found != mPipelines.end())
    {
        return found->second;
    }
    VkPipeline const created = createPipeline(state, vertices);
    mPipelines[key] = created;
    return created;
}

void Program::bind(VkCommandBuffer commands, DrawState const &state, VertexLayout const &vertices)
{
    vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline(state, vertices));
}

void Program::pushResources(VkCommandBuffer commands, VkBuffer uniforms, VkDeviceSize offset, VkDeviceSize size, VkImageView const *textures,
                            VkSampler const *samplers) const
{
    VkDescriptorBufferInfo bufferInfo = {uniforms, offset, size};
    std::vector<VkDescriptorImageInfo> imageInfos(mTextureCount);
    std::vector<VkWriteDescriptorSet> writes(1 + mTextureCount, VkWriteDescriptorSet{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET});
    writes[0].dstBinding = 0;
    writes[0].descriptorCount = 1;
    writes[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    writes[0].pBufferInfo = &bufferInfo;
    for (uint32_t q = 0; q < mTextureCount; ++q)
    {
        imageInfos[q].sampler = samplers[q];
        imageInfos[q].imageView = textures[q];
        imageInfos[q].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        writes[q + 1].dstBinding = q + 1;
        writes[q + 1].descriptorCount = 1;
        writes[q + 1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[q + 1].pImageInfo = &imageInfos[q];
    }
    mPushDescriptorSet(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, mLayout, 0, static_cast<uint32_t>(writes.size()), writes.data());
}

VkPipeline Program::createPipeline(DrawState const &state, VertexLayout const &vertices) const
{
    VkPipelineShaderStageCreateInfo stages[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = mVertexShader;
    stages[0].pName = "main";
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = mFragmentShader;
    stages[1].pName = "main";

    VkVertexInputBindingDescription bindings[2] = {};
    for (uint32_t q = 0; q < vertices.bindingCount; ++q)
    {
        bindings[q].binding = q;
        bindings[q].stride = vertices.strides[q];
        bindings[q].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    }
    std::vector<VkVertexInputAttributeDescription> attributes(vertices.attributes.size());
    for (size_t q = 0; q < attributes.size(); ++q)
    {
        attributes[q].location = vertices.attributes[q].location;
        attributes[q].binding = vertices.attributes[q].binding;
        attributes[q].format = vertices.attributes[q].format;
        attributes[q].offset = vertices.attributes[q].offset;
    }
    VkPipelineVertexInputStateCreateInfo vertexInput = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertexInput.vertexBindingDescriptionCount = vertices.bindingCount;
    vertexInput.pVertexBindingDescriptions = bindings;
    vertexInput.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributes.size());
    vertexInput.pVertexAttributeDescriptions = attributes.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    inputAssembly.topology = state.topology;

    VkPipelineViewportStateCreateInfo viewport = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = 1;
    viewport.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterization = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  // as on the PSP, which never enables its clip planes: geometry nearer than the near plane is drawn, not clipped
    rasterization.depthClampEnable = VK_TRUE;
    rasterization.polygonMode = VK_POLYGON_MODE_FILL;
    rasterization.cullMode = cullModeFor(state.cull);
    rasterization.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rasterization.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisample = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisample.rasterizationSamples = mTarget.samples;

    VkPipelineDepthStencilStateCreateInfo depthStencil = {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depthStencil.depthTestEnable = state.depthTest;
    depthStencil.depthWriteEnable = state.depthWrite;
    depthStencil.depthCompareOp = state.depthEqual ? VK_COMPARE_OP_EQUAL : VK_COMPARE_OP_LESS_OR_EQUAL;
    depthStencil.stencilTestEnable = state.stencil != DrawState::StencilOff;
    depthStencil.front = depthStencil.back = stencilFor(state.stencil);

    VkPipelineColorBlendAttachmentState blend = {};
    blend.blendEnable = state.blend;
    blend.srcColorBlendFactor = blend.srcAlphaBlendFactor = state.sourceBlend;
    blend.dstColorBlendFactor = blend.dstAlphaBlendFactor = state.destinationBlend;
    blend.colorBlendOp = blend.alphaBlendOp = VK_BLEND_OP_ADD;
    blend.colorWriteMask = state.colorWrite ? (VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT) : 0;
    VkPipelineColorBlendStateCreateInfo colorBlend = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    colorBlend.attachmentCount = 1;
    colorBlend.pAttachments = &blend;

    VkDynamicState const dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_BLEND_CONSTANTS};
    VkPipelineDynamicStateCreateInfo dynamic = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 3;
    dynamic.pDynamicStates = dynamicStates;

    VkPipelineRenderingCreateInfo rendering = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    rendering.colorAttachmentCount = 1;
    rendering.pColorAttachmentFormats = &mTarget.color;
    rendering.depthAttachmentFormat = mTarget.depthStencil;
    rendering.stencilAttachmentFormat = mTarget.depthStencil;

    VkGraphicsPipelineCreateInfo info = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.pNext = &rendering;
    info.stageCount = 2;
    info.pStages = stages;
    info.pVertexInputState = &vertexInput;
    info.pInputAssemblyState = &inputAssembly;
    info.pViewportState = &viewport;
    info.pRasterizationState = &rasterization;
    info.pMultisampleState = &multisample;
    info.pDepthStencilState = &depthStencil;
    info.pColorBlendState = &colorBlend;
    info.pDynamicState = &dynamic;
    info.layout = mLayout;
    VkPipeline pipeline = VK_NULL_HANDLE;
    check(vkCreateGraphicsPipelines(mDevice, VK_NULL_HANDLE, 1, &info, 0, &pipeline), "vkCreateGraphicsPipelines");
    return pipeline;
}

} // namespace vulkan
} // namespace mutalisk
