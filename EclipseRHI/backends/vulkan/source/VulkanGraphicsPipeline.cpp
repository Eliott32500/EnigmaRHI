#include "vulkan/include/VulkanGraphicsPipeline.h"
#include "vulkan/include/types/VulkanPipelineTypes.h"
#include "RHILog.h"
#include "vulkan/include/types/VulkanDeviceCapabilities.h"
#include "vulkan/include/VulkanBindingLayout.h"
#include "vulkan/include/types/VulkanImageTypes.h"
#include "vulkan/include/VulkanCheck.h"
#include "vulkan/include/types/VulkanShaderTypes.h"
#include <cstring>

void EnigmaRHI::VulkanGraphicsPipeline::Create(const GraphicsPipelineDesc& gp, const Shader& shader, IDevice* device, IBindingLayout* layout)
{
	if (pipeline.handle != VK_NULL_HANDLE || pipeline.layout != VK_NULL_HANDLE)
		Destroy(device);

	if (!shader.meshShader && !shader.vertShader)
		LOG_FATAL(ELogCategory::VULKAN, "GraphicsPipeline::Create : Shader::vertShader or Shader::meshShader is required");

	if (!layout)
		LOG_FATAL(ELogCategory::VULKAN, "GraphicsPipeline::Create : binding layout is null");

	pipeline.bindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;

	const DeviceFeatures& features = device->GetCapabilities().features;
	const DeviceLimits& limits = device->GetCapabilities().limits;

	const uint32_t colorCount = static_cast<uint32_t>(gp.colorFormats.size());

	if (colorCount > limits.maxColorAttachments)
		LOG_FATAL(ELogCategory::VULKAN, std::format("GraphicsPipeline::Create : {} color attachments requested, the device supports {}", colorCount, limits.maxColorAttachments));

	std::vector<VkFormat> vkColorFormats;
	vkColorFormats.reserve(colorCount);

	for (const EImageFormat format : gp.colorFormats)
	{
		if (format == EImageFormat::UNDEFINED || Utilities::HasDepthComponent(format))
			LOG_FATAL(ELogCategory::VULKAN, "GraphicsPipeline::Create : colorFormats must only contain color formats");

		vkColorFormats.push_back(Utilities::ToVulkanFormat(format));
	}

	const bool hasDepthStencil = gp.depthFormat != EImageFormat::UNDEFINED;

	if (hasDepthStencil && !Utilities::HasDepthComponent(gp.depthFormat))
		LOG_FATAL(ELogCategory::VULKAN, "GraphicsPipeline::Create : depthFormat must be a depth(/stencil) format or UNDEFINED");

	if (colorCount == 0 && !hasDepthStencil)
		LOG_FATAL(ELogCategory::VULKAN, "GraphicsPipeline::Create : the pipeline has no attachment (set colorFormats and/or depthFormat)");

	const VkFormat vkDepthFormat = hasDepthStencil ? Utilities::ToVulkanFormat(gp.depthFormat) : VK_FORMAT_UNDEFINED;
	const VkFormat vkStencilFormat = (hasDepthStencil && Utilities::HasStencilComponent(gp.depthFormat)) ? vkDepthFormat : VK_FORMAT_UNDEFINED;

	std::vector<VkPipelineShaderStageCreateInfo> shaderStages = CreateShaderInfo(shader, features);

	std::vector<VkVertexInputBindingDescription> bindings;

	for (const auto& binding : gp.vertexBindings)
	{
		bindings.push_back({
			.binding = binding.binding,
			.stride = binding.stride,
			.inputRate = Utilities::ToVulkanVertexInputRate(binding.inputRate)
			});
	}

	std::vector<VkVertexInputAttributeDescription> attributes;

	for (const auto& attribute : gp.vertexAttributes)
	{
		attributes.push_back({
			.location = attribute.location,
			.binding = attribute.binding,
			.format = Utilities::ToVulkanVertexFormat(attribute.format),
			.offset = attribute.offset
			});
	}

	VkPipelineVertexInputStateCreateInfo vertexInputInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
	};

	if (!shader.meshShader)
	{
		vertexInputInfo.vertexBindingDescriptionCount = static_cast<uint32_t>(bindings.size());
		vertexInputInfo.pVertexBindingDescriptions = bindings.data();
		vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributes.size());
		vertexInputInfo.pVertexAttributeDescriptions = attributes.data();
	}

	std::vector<VkDynamicState> dynamicStates = Utilities::ToVulkanDynamicStates(gp.dynamicStates);

	VkPipelineDynamicStateCreateInfo dynamicState
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
		.pDynamicStates = dynamicStates.data(),
	};

	const bool hasTessellation = shader.tessControlShader && shader.tessEvalShader;

	if ((shader.tessControlShader == nullptr) != (shader.tessEvalShader == nullptr))
		LOG_FATAL(ELogCategory::VULKAN, "GraphicsPipeline::Create : tessControlShader and tessEvalShader must be provided together");

	if (hasTessellation && !features.tessellationShader)
		LOG_FATAL(ELogCategory::VULKAN, "GraphicsPipeline::Create : tessellation shaders provided but tessellationShader is not supported by this device");

	if (hasTessellation != (gp.topologyMode == ETopologyMode::PATCH_LIST))
		LOG_FATAL(ELogCategory::VULKAN, "GraphicsPipeline::Create : ETopologyMode::PATCH_LIST must be used with (and only with) tessellation shaders");

	if (hasTessellation && (gp.patchControlPoints == 0 || gp.patchControlPoints > limits.maxTessellationPatchSize))
		LOG_FATAL(ELogCategory::VULKAN, std::format("GraphicsPipeline::Create : patchControlPoints {} is out of range [1, {}]", gp.patchControlPoints, limits.maxTessellationPatchSize));

	VkPipelineTessellationStateCreateInfo tessellationState
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO,
		.patchControlPoints = gp.patchControlPoints,
	};

	const bool isStrip = gp.topologyMode == ETopologyMode::LINE_STRIP || gp.topologyMode == ETopologyMode::TRIANGLE_STRIP;
	bool primitiveRestart = gp.primitiveRestartEnable;

	if (primitiveRestart && !isStrip)
	{
		LOG_WARNING(ELogCategory::VULKAN, "primitiveRestartEnable is only supported with strip topologies : disabled");
		primitiveRestart = false;
	}

	//Input Assembly
	VkPipelineInputAssemblyStateCreateInfo inputAssembly
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
	};

	if (!shader.meshShader)
	{
		inputAssembly.topology = Utilities::ToVulkanTopology(gp.topologyMode);
		inputAssembly.primitiveRestartEnable = primitiveRestart ? VK_TRUE : VK_FALSE;
	}

	//Viewport
	VkPipelineViewportStateCreateInfo viewportState
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = gp.viewportCount,
		.scissorCount = gp.scissorCount,
	};

	//Rasterization
	VkPipelineRasterizationStateCreateInfo rasterizer = Utilities::ToVulkanRasterizationState(gp.rasterizerState, limits);

	//Multisampling
	VkPipelineMultisampleStateCreateInfo multisampling = Utilities::ToVulkanMultisampleState(gp.multisampleState);

	//Color blending
	std::vector<ColorBlendAttachmentState> blendStates = gp.blendStates;

	if (blendStates.empty())
	{
		blendStates.assign(colorCount, ColorBlendAttachmentState{});
	}
	else if (blendStates.size() == 1)
	{
		const ColorBlendAttachmentState single = blendStates[0];
		blendStates.assign(colorCount, single);
	}

	if (blendStates.size() != colorCount)
		LOG_FATAL(ELogCategory::VULKAN, std::format("GraphicsPipeline::Create : blendStates has {} entries but the pipeline has {} color attachment(s)", gp.blendStates.size(), colorCount));

	EnigmaRHI::Utilities::VulkanColorBlendState colorBlending = Utilities::ToVulkanColorBlendState(blendStates);

	for (size_t i = 0; i < 4; i++)
		colorBlending.info.blendConstants[i] = gp.blendConstants[i];

	if (!features.independentBlend)
	{
		for (size_t i = 1; i < colorBlending.attachments.size(); i++)
		{
			if (std::memcmp(&colorBlending.attachments[i], &colorBlending.attachments[0], sizeof(VkPipelineColorBlendAttachmentState)) != 0)
				LOG_FATAL(ELogCategory::VULKAN, "GraphicsPipeline::Create : different blend states per attachment need DeviceFeatures::independentBlend (not supported by this device)");
		}
	}

	//Pipeline layout
	VkDescriptorSetLayout setLayout = layout->API_Vulkan().GetHandle();

	std::vector<VkPushConstantRange> pushRanges;
	for (const auto& r : gp.pushConstants)
		pushRanges.push_back({ Utilities::ToVulkanShaderType(r.stages), r.offset, r.size });

	VkPipelineLayoutCreateInfo pipelineLayoutInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = 1,
		.pSetLayouts = &setLayout,
		.pushConstantRangeCount = static_cast<uint32_t>(pushRanges.size()),
		.pPushConstantRanges = pushRanges.empty() ? nullptr : pushRanges.data(),
	};

	VK_CHECK(vkCreatePipelineLayout(device->API_Vulkan().GetHandle(), &pipelineLayoutInfo, nullptr, &pipeline.layout),
		"Failed to create pipeline layout");

	VkPipelineDepthStencilStateCreateInfo depthStencil = Utilities::ToVulkanDepthStencilPipelineState(gp.depthStencilState);

	if (rasterizer.polygonMode != VK_POLYGON_MODE_FILL && !features.fillModeNonSolid)
	{
		LOG_WARNING(ELogCategory::VULKAN, "fillModeNonSolid is not supported : polygon mode forced to FILL");
		rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
	}

	if (rasterizer.depthClampEnable && !features.depthClamp)
	{
		LOG_WARNING(ELogCategory::VULKAN, "depthClamp is not supported : depth clamp disabled");
		rasterizer.depthClampEnable = VK_FALSE;
	}

	if (rasterizer.lineWidth != 1.0f && !features.wideLines)
	{
		LOG_WARNING(ELogCategory::VULKAN, "wideLines is not supported : line width forced to 1.0");
		rasterizer.lineWidth = 1.0f;
	}

	if (multisampling.sampleShadingEnable && !features.sampleRateShading)
	{
		LOG_WARNING(ELogCategory::VULKAN, "sampleRateShading is not supported : sample shading disabled");
		multisampling.sampleShadingEnable = VK_FALSE;
	}

	if (hasDepthStencil && depthStencil.depthBoundsTestEnable && !features.depthBounds)
	{
		LOG_WARNING(ELogCategory::VULKAN, "depthBounds is not supported : depth bounds test disabled");
		depthStencil.depthBoundsTestEnable = VK_FALSE;
	}

	VkPipelineRenderingCreateInfoKHR renderingPipelineInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
		.colorAttachmentCount = colorCount,
		.pColorAttachmentFormats = vkColorFormats.data(),
		.depthAttachmentFormat = vkDepthFormat,
		.stencilAttachmentFormat = vkStencilFormat,
	};

	VkGraphicsPipelineCreateInfo graphicsPipelineInfo
	{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &renderingPipelineInfo,
		// Only if the two last Optionnal parameters are non-NULL and non-equal -1 (Create a Graphics Pipeline based on another one)
		//.flags = VK_PIPELINE_CREATE_DERIVATIVE_BIT,
		.stageCount = static_cast<uint32_t>(shaderStages.size()),
		.pStages = shaderStages.data(),
		.pVertexInputState = &vertexInputInfo,
		.pInputAssemblyState = &inputAssembly,
		.pTessellationState = hasTessellation ? &tessellationState : nullptr,
		.pViewportState = &viewportState,
		.pRasterizationState = &rasterizer,
		.pMultisampleState = &multisampling,
		.pDepthStencilState = hasDepthStencil ? &depthStencil : nullptr,
		.pColorBlendState = colorCount > 0 ? &colorBlending.info : nullptr,
		.pDynamicState = &dynamicState,
		.layout = pipeline.layout,
		.renderPass = nullptr,
		.subpass = 0,
		.basePipelineHandle = VK_NULL_HANDLE, // Optional
		.basePipelineIndex = -1, // Optional
	};

	VK_CHECK(vkCreateGraphicsPipelines(device->API_Vulkan().GetHandle(), device->API_Vulkan().GetPipelineCache(), 1, &graphicsPipelineInfo, nullptr, &pipeline.handle),
		"Failed to create graphics pipeline");
}

void EnigmaRHI::VulkanGraphicsPipeline::Destroy(IDevice* device)
{
	VkDevice vkDevice = device->API_Vulkan().GetHandle();

	if (pipeline.handle != VK_NULL_HANDLE)
		vkDestroyPipeline(vkDevice, pipeline.handle, nullptr);

	if (pipeline.layout != VK_NULL_HANDLE)
		vkDestroyPipelineLayout(vkDevice, pipeline.layout, nullptr);

	pipeline.handle = VK_NULL_HANDLE;
	pipeline.layout = VK_NULL_HANDLE;
}

std::vector<VkPipelineShaderStageCreateInfo> EnigmaRHI::VulkanGraphicsPipeline::CreateShaderInfo(const Shader& shader, const DeviceFeatures& features)
{
	std::vector<VkPipelineShaderStageCreateInfo> shaderStages;

	if (shader.vertShader)
	{
		VkPipelineShaderStageCreateInfo vertShaderStageInfo
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_VERTEX_BIT,
			.module = shader.vertShader->API_Vulkan().GetHandle(),
			.pName = shader.vertShader->GetEntryName(),
		};

		shaderStages.push_back(vertShaderStageInfo);
	}

	if (shader.tessControlShader && shader.tessEvalShader)
	{
		shaderStages.push_back(VkPipelineShaderStageCreateInfo
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT,
			.module = shader.tessControlShader->API_Vulkan().GetHandle(),
			.pName = shader.tessControlShader->GetEntryName(),
		});

		shaderStages.push_back(VkPipelineShaderStageCreateInfo
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT,
			.module = shader.tessEvalShader->API_Vulkan().GetHandle(),
			.pName = shader.tessEvalShader->GetEntryName(),
		});
	}

	if (shader.fragShader)
	{
		VkPipelineShaderStageCreateInfo fragShaderStageInfo
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
			.module = shader.fragShader->API_Vulkan().GetHandle(),
			.pName = shader.fragShader->GetEntryName(),
		};

		shaderStages.push_back(fragShaderStageInfo);
	}

	if (shader.geomShader && !features.geometryShader)
		LOG_FATAL(ELogCategory::VULKAN, "Shader::geomShader provided but geometryShader is not supported by this device");

	if (shader.geomShader)
	{
		VkPipelineShaderStageCreateInfo geomShaderStageInfo
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_GEOMETRY_BIT,
			.module = shader.geomShader->API_Vulkan().GetHandle(),
			.pName = shader.geomShader->GetEntryName(),
		};

		shaderStages.push_back(geomShaderStageInfo);
	}

	if (shader.meshShader)
	{
		VkPipelineShaderStageCreateInfo meshShaderStageInfo
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_MESH_BIT_EXT,
			.module = shader.meshShader->API_Vulkan().GetHandle(),
			.pName = shader.meshShader->GetEntryName(),
		};

		shaderStages.push_back(meshShaderStageInfo);
	}

	if (shader.taskShader)
	{
		VkPipelineShaderStageCreateInfo taskShaderStageInfo
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_TASK_BIT_EXT,
			.module = shader.taskShader->API_Vulkan().GetHandle(),
			.pName = shader.taskShader->GetEntryName(),
		};

		shaderStages.push_back(taskShaderStageInfo);
	}

	return shaderStages;
}
