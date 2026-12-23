#pragma once

#include <vulkan/vulkan.h>
#include "RHI/types/RasterizationTypes.h"
#include "RHI/types/BlendTypes.h"
#include "RHI/types/DepthStencilTypes.h"
#include "RHI/types/PipelineDynamicState.h"
#include "RHI/PipelineStates.h"
#include "RHI/DeviceCapabilities.h"
#include "RHI/types/RenderTypes.h"
#include "RHI/types/VertexInputTypes.h"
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

    VkPipelineRasterizationStateCreateInfo ToVulkanRasterizationState(RasterizerPipelineState rasterization, const DeviceLimits& limits);
    VkPipelineColorBlendAttachmentState ToVulkanColorBlendAttachment(ColorBlendAttachmentState colorBlendAttachment);
    VulkanColorBlendState ToVulkanColorBlendState(const std::vector<ColorBlendAttachmentState>& colorBlendAttachmentList);
    VkPipelineMultisampleStateCreateInfo ToVulkanMultisampleState(MultisamplePipelineState multisampleState);
    VkPipelineDepthStencilStateCreateInfo ToVulkanDepthStencilPipelineState(DepthStencilPipelineState depthStencilState);

    VkVertexInputRate ToVulkanVertexInputRate(EVertexInputRate rate);
    VkFormat ToVulkanVertexFormat(EVertexFormat format);
}