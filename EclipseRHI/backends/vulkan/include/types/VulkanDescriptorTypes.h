#pragma once

#include "RHI/types/DescriptorTypes.h"
#include "vulkan/vulkan.h"

namespace EnigmaRHI::Utilities
{
	VkDescriptorType ToVkDescriptorType(EBindingType type);
}