#pragma once

#include <iostream>
#include <vector>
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
		virtual void Create(IShaderModule& computeShaderModule, IDevice* device, IBindingLayout* layout, const std::vector<PushConstantRange>& pushConstants = {}) = 0;
		virtual void Destroy(IDevice* device) = 0;
	};
}
