#pragma once
#include "VulkanShaderModule.h"
#include "VulkanSwapChain.h"
#include "RHI/IGraphicsPipeline.h"
#include "VulkanPipeline.h"
#include <vector>

namespace EnigmaRHI
{
	class VulkanGraphicsPipeline : public IGraphicsPipeline
	{
	public:

		VulkanGraphicsPipeline() = default;

		void Create(const GraphicsPipelineDesc& gp, const Shader& shader, IDevice* device, std::span<IBindingLayout* const> layouts) override;
		void Destroy(IDevice* device) override;

		VulkanPipeline& API_Vulkan() override { return pipeline; }

	private:

		std::vector<VkPipelineShaderStageCreateInfo> CreateShaderInfo(const Shader& shader, const DeviceFeatures& features);
		VulkanPipeline pipeline;
	};
}