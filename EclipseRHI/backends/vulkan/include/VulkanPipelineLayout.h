#pragma once

#include <span>
#include <vector>
#include <volk.h>

#include "RHI/IDevice.h"
#include "RHI/IBindingLayout.h"
#include "RHI/types/ShaderTypes.h"

namespace EnigmaRHI::Utilities
{
	VkPipelineLayout CreateVulkanPipelineLayout(IDevice* device, std::span<IBindingLayout* const> layouts, const std::vector<PushConstantRange>& pushConstants, const char* owner);
}
