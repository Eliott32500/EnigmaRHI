#pragma once

#include "RHI/IComputePipeline.h"
#include "VulkanPipeline.h"

namespace EnigmaRHI
{
	class VulkanComputePipeline : public IComputePipeline
	{
	public:

		void Create(IShaderModule& computeShaderModule, IDevice* device, std::span<IBindingLayout* const> layouts, const std::vector<PushConstantRange>& pushConstants = {}) override;
		void Destroy(IDevice* device) override;

		VulkanPipeline& API_Vulkan() override { return pipeline; }

	private:

		VulkanPipeline pipeline{ VK_NULL_HANDLE, VK_NULL_HANDLE, VK_PIPELINE_BIND_POINT_COMPUTE, 0 };
	};
}