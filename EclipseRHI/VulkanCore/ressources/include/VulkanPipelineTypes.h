#pragma once

#include <vulkan/vulkan.h>
#include "RasterizationTypes.h"
#include "BlendTypes.h"
#include "DepthStencilTypes.h"
#include "PipelineDynamicState.h"
#include "PipelineStates.h"
#include "RenderTypes.h"
#include "VertexInputTypes.h"
#include <vector>

namespace EnigmaRHI::Utilities
{
    struct VulkanColorBlendState
    {
        std::vector<VkPipelineColorBlendAttachmentState> attachments;
        VkPipelineColorBlendStateCreateInfo info{};
    };

    VkCullModeFlags ToVulkanCullMode(ECullMode mode);
    VkPolygonMode ToVulkanPolygonMode(EPolygonMode mode);
    VkPrimitiveTopology ToVulkanTopology(ETopologyMode mode);
    VkFrontFace ToVulkanFrontFace(EFrontFaceMode mode);
    VkBlendFactor ToVulkanBlendFactor(EBlendFactor factor);
    VkBlendOp ToVulkanBlendOp(EBlendOp operation);
    VkDynamicState ToVulkanDynamicState(EDynamicState dynamicState);
    std::vector<VkDynamicState> ToVulkanDynamicStates(const std::vector<EDynamicState>& dynamicStates);
    VkColorComponentFlags ToVulkanColorComponent(EColorMask colorComponents);

    VkPipelineRasterizationStateCreateInfo ToVulkanRasterizationState(RasterizerPipelineState rasterization);
    VkPipelineColorBlendAttachmentState ToVulkanColorBlendAttachment(ColorBlendAttachmentState colorBlendAttachment);
    VulkanColorBlendState ToVulkanColorBlendState(const std::vector<ColorBlendAttachmentState>& colorBlendAttachmentList);
    VkPipelineMultisampleStateCreateInfo ToVulkanMultisampleState(MultisamplePipelineState multisampleState);
    VkPipelineDepthStencilStateCreateInfo ToVulkanDepthStencilPipelineState(DepthStencilPipelineState depthStencilState);

    VkVertexInputRate ToVulkanVertexInputRate(EVertexInputRate rate);
    VkFormat ToVulkanVertexFormat(EVertexFormat format);
}