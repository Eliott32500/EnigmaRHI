#pragma once

#include <iostream>
#include <vector>
#include <span>
#include "RHI/types/ShaderTypes.h"
#include "RHI/IDevice.h"
#include "RHI/IShader.h"
#include "RHI/IPipeline.h"

namespace EnigmaRHI
{
	class VulkanComputePipeline;
	
	class IComputePipeline : public IPipeline
	{
	public:

		virtual ~IComputePipeline() = default;
		virtual void Create(IShaderModule& computeShaderModule, IDevice* device, std::span<IBindingLayout* const> layouts, const std::vector<PushConstantRange>& pushConstants = {}) = 0;

		void Create(IShaderModule& computeShaderModule, IDevice* device, IBindingLayout* const layout, const std::vector<PushConstantRange>& pushConstants = {})
		{
			IBindingLayout* const layouts[] = { layout };

			Create(computeShaderModule, device, layouts, pushConstants);
		}

		virtual void Destroy(IDevice* device) = 0;
	};
}
