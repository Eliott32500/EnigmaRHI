#pragma once

#include <iostream>
#include <string>
#include <stdexcept>
#include "RHI/IDevice.h"
#include "RHI/ISwapChain.h"
#include "RHI/types/ShaderTypes.h"


namespace EnigmaRHI
{
	class VulkanShaderModule;

	class IShaderModule
	{
	public:

		virtual ~IShaderModule() = default;
		virtual void Create(IDevice* device, const std::string& filename, const char* entryName = "main") = 0;
		virtual void Destroy(IDevice* device) = 0;

		const char* GetEntryName() const { return entryName.c_str(); }

		virtual VulkanShaderModule& API_Vulkan() { throw std::runtime_error("Bad API Call: object is not a VulkanShaderModule"); }

	protected:

		std::string entryName = "main";
	};
}
