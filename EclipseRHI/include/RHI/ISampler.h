#pragma once

#include <stdexcept>
#include "RHI/SamplerDesc.h"

namespace EnigmaRHI
{
	class IDevice;
	class VulkanSampler;

	class ISampler
	{
	public:
		virtual ~ISampler() = default;

		virtual void Create(IDevice* device, const SamplerDesc& desc) = 0;
		virtual void Destroy(IDevice* device) = 0;

		const SamplerDesc& GetDesc() const { return desc; }

		virtual VulkanSampler& API_Vulkan() { throw std::runtime_error("Bad API Call: object is not a VulkanSampler"); }

	protected:
		SamplerDesc desc{};
	};
}
