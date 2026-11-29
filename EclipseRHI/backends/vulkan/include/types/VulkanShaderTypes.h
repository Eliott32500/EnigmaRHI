#pragma once

#include <vulkan/vulkan.h>
#include "RHI/types/ShaderTypes.h"

namespace EnigmaRHI::Utilities
{
	VkShaderStageFlags ToVulkanShaderType(EShaderType type);
}