#include "vulkan/include/types/VulkanDescriptorTypes.h"
#include "RHILog.h"

VkDescriptorType EnigmaRHI::Utilities::ToVkDescriptorType(EBindingType type)
{
	switch (type)
	{
	case EBindingType::UNIFORM_BUFFER:			return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	case EBindingType::COMBINED_IMAGE_SAMPLER:	return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	case EBindingType::SAMPLED_IMAGE:			return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
	case EBindingType::SAMPLER:					return VK_DESCRIPTOR_TYPE_SAMPLER;
	case EBindingType::STORAGE_BUFFER:			return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	}

	LOG_FATAL(ELogCategory::VULKAN, "Unsupported vulkan descriptor type !");
	return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
}
