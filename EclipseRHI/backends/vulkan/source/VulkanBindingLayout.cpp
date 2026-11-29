#include "vulkan/include/VulkanBindingLayout.h"
#include "vulkan/include/VulkanDevice.h"
#include "vulkan/include/types/VulkanShaderTypes.h"
#include "vulkan/include/types/VulkanDescriptorTypes.h"
#include "RHILog.h"
#include "vulkan/include/VulkanCheck.h"

void EnigmaRHI::VulkanBindingLayout::Create(IDevice* device, const BindingLayoutDesc& desc)
{
	if (layout != VK_NULL_HANDLE)
		Destroy(device);

	std::vector<VkDescriptorSetLayoutBinding> bindings;

	for (const auto& item : desc.items)
	{
		bindings.push_back(
			{
			.binding = item.slot,
			.descriptorType = Utilities::ToVkDescriptorType(item.type),
			.descriptorCount = item.count,
			.stageFlags = Utilities::ToVulkanShaderType(item.stages),
			}
		);
	}

	VkDescriptorSetLayoutCreateInfo info
	{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.bindingCount = static_cast<uint32_t>(bindings.size()),
		.pBindings = bindings.data(),
	};

	VK_CHECK(vkCreateDescriptorSetLayout(device->API_Vulkan().GetHandle(), &info, nullptr, &layout), "Failed to create descriptor set layout");
}

void EnigmaRHI::VulkanBindingLayout::Destroy(IDevice* device)
{
	if (layout == VK_NULL_HANDLE) 
		return;

	vkDestroyDescriptorSetLayout(device->API_Vulkan().GetHandle(), layout, nullptr);
	layout = VK_NULL_HANDLE;
}