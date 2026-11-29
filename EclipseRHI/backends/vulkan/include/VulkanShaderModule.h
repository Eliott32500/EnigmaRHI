#pragma once
#include "VulkanDevice.h"
#include "RHI/IShaderModule.h"
#include <fstream>

namespace EnigmaRHI
{
	class VulkanShaderModule : public IShaderModule
	{
	public:

		VulkanShaderModule() = default;

		void Create(IDevice* device, const std::string& filename, const char* entryName = "main") override;
		void Destroy(IDevice* device) override;

		VkShaderModule GetHandle() const { return module; }

		VulkanShaderModule& API_Vulkan() override { return (*this); }

	private:

		std::vector<uint32_t> ReadShader(const std::string& filename);
		void CreateShaderModule(VkDevice device, const std::vector<uint32_t>& code, const std::string& filename);

		VkShaderModule module = VK_NULL_HANDLE;
	};
}