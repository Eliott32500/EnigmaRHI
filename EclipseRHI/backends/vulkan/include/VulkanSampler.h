#pragma once

#include "RHI/ISampler.h"
#include "volk.h"

namespace EnigmaRHI
{
	class VulkanSampler : public ISampler
	{
	public:
		void Create(IDevice* device, const SamplerDesc& desc) override;
		void Destroy(IDevice* device) override;

		VkSampler GetHandle() const { return sampler; }
		VulkanSampler& API_Vulkan() override { return *this; }

	private:
		VkSampler sampler = VK_NULL_HANDLE;
	};
}
