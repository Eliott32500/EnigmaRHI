#include "vulkan/include/VulkanPipelineLayout.h"
#include "vulkan/include/VulkanDevice.h"
#include "vulkan/include/VulkanBindingLayout.h"
#include "vulkan/include/VulkanCheck.h"
#include "vulkan/include/types/VulkanShaderTypes.h"
#include "RHILog.h"

#include <format>

VkPipelineLayout EnigmaRHI::Utilities::CreateVulkanPipelineLayout(IDevice* device, std::span<IBindingLayout* const> layouts, const std::vector<PushConstantRange>& pushConstants, const char* owner)
{
	const DeviceLimits& limits = device->GetCapabilities().limits;

	if (layouts.size() > limits.maxBoundDescriptorSets)
		LOG_FATAL(ELogCategory::VULKAN, std::format("{} : {} binding layouts given, the device supports {} descriptor sets", owner, layouts.size(), limits.maxBoundDescriptorSets));

	std::vector<VkDescriptorSetLayout> setLayouts;
	setLayouts.reserve(layouts.size());

	for (size_t i = 0; i < layouts.size(); i++)
	{
		if (!layouts[i])
			LOG_FATAL(ELogCategory::VULKAN, std::format("{} : binding layout of set {} is null", owner, i));

		setLayouts.push_back(layouts[i]->API_Vulkan().GetHandle());
	}

	std::vector<VkPushConstantRange> pushRanges;
	pushRanges.reserve(pushConstants.size());

	for (const PushConstantRange& r : pushConstants)
	{
		if (r.size == 0 || (r.offset % 4) != 0 || (r.size % 4) != 0)
			LOG_FATAL(ELogCategory::VULKAN, std::format("{} : invalid push constant range (offset {}, size {}) : size must be > 0, offset and size multiples of 4", owner, r.offset, r.size));

		if (r.offset + r.size > limits.maxPushConstantsSize)
			LOG_FATAL(ELogCategory::VULKAN, std::format("{} : push constant range (offset {}, size {}) exceeds the device limit of {} bytes", owner, r.offset, r.size, limits.maxPushConstantsSize));

		pushRanges.push_back({ ToVulkanShaderType(r.stages), r.offset, r.size });
	}

	VkPipelineLayoutCreateInfo info
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = static_cast<uint32_t>(setLayouts.size()),
		.pSetLayouts = setLayouts.empty() ? nullptr : setLayouts.data(),
		.pushConstantRangeCount = static_cast<uint32_t>(pushRanges.size()),
		.pPushConstantRanges = pushRanges.empty() ? nullptr : pushRanges.data(),
	};

	VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
	VK_CHECK(vkCreatePipelineLayout(device->API_Vulkan().GetHandle(), &info, nullptr, &pipelineLayout),
		std::format("{} : failed to create the pipeline layout", owner).c_str());

	return pipelineLayout;
}
