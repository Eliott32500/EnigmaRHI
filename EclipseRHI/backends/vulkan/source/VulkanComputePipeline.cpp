#include "vulkan/include/VulkanComputePipeline.h"
#include "vulkan/include/VulkanShaderModule.h"
#include "vulkan/include/types/VulkanPipelineTypes.h"
#include "RHILog.h"
#include "vulkan/include/VulkanCheck.h"
#include "vulkan/include/VulkanBindingLayout.h"

void EnigmaRHI::VulkanComputePipeline::Create(IShaderModule& shader, IDevice* device, IBindingLayout* layout)
{
	if (pipeline.handle != VK_NULL_HANDLE || pipeline.layout != VK_NULL_HANDLE)
		Destroy(device);

	if (!layout)
		LOG_FATAL(ELogCategory::VULKAN, "Binding layout is null");

	pipeline.bindPoint = VK_PIPELINE_BIND_POINT_COMPUTE;

	VkPipelineShaderStageCreateInfo shaderStage
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		.stage = VK_SHADER_STAGE_COMPUTE_BIT,
		.module = shader.API_Vulkan().GetHandle(),
		.pName = shader.GetEntryName(),
	};

	VkDescriptorSetLayout setLayout = layout->API_Vulkan().GetHandle();

	VkPipelineLayoutCreateInfo pipelineLayoutInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = 1,
		.pSetLayouts = &setLayout,
	};

	VkDevice vkDevice = device->API_Vulkan().GetHandle();

	VK_CHECK(vkCreatePipelineLayout(vkDevice, &pipelineLayoutInfo, nullptr, &pipeline.layout),
		"Failed to create compute pipeline layout");

	VkComputePipelineCreateInfo pipelineInfo
	{
		.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
		.stage = shaderStage,
		.layout = pipeline.layout,
	};

	VK_CHECK(vkCreateComputePipelines(vkDevice, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline.handle),
		"Failed to create compute pipeline");
}

void EnigmaRHI::VulkanComputePipeline::Destroy(IDevice* device)
{
	VkDevice vkDevice = device->API_Vulkan().GetHandle();

	if (pipeline.handle != VK_NULL_HANDLE)
		vkDestroyPipeline(vkDevice, pipeline.handle, nullptr);

	if (pipeline.layout != VK_NULL_HANDLE)
		vkDestroyPipelineLayout(vkDevice, pipeline.layout, nullptr);

	pipeline.handle = VK_NULL_HANDLE;
	pipeline.layout = VK_NULL_HANDLE;
}
