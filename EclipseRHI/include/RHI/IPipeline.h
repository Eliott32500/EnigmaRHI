#pragma once

namespace EnigmaRHI
{
	struct VulkanPipeline;

	class IPipeline
	{
	public:
		virtual ~IPipeline() = default;

		virtual VulkanPipeline& API_Vulkan() = 0;
	};
}