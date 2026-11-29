#include "vulkan/include/VulkanShaderModule.h"
#include "vulkan/include/VulkanCheck.h"
#include "RHILog.h"

void EnigmaRHI::VulkanShaderModule::Create(IDevice* device, const std::string& filename, const char* entryName)
{
	if (module != VK_NULL_HANDLE)
		Destroy(device);

	const std::vector<uint32_t> code = ReadShader(filename);

	CreateShaderModule(device->API_Vulkan().GetHandle(), code, filename);
	this->entryName = (entryName && entryName[0] != '\0') ? entryName : "main";
}

void EnigmaRHI::VulkanShaderModule::Destroy(IDevice* device)
{
	if (module == VK_NULL_HANDLE)
		return;

	vkDestroyShaderModule(device->API_Vulkan().GetHandle(), module, nullptr);
	module = VK_NULL_HANDLE;
}

void EnigmaRHI::VulkanShaderModule::CreateShaderModule(VkDevice vulkanDevice, const std::vector<uint32_t>& code, const std::string& filename)
{
	VkShaderModuleCreateInfo createInfo
	{
		.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
		.codeSize = code.size() * sizeof(uint32_t),
		.pCode = code.data(),
	};

	VK_CHECK(vkCreateShaderModule(vulkanDevice, &createInfo, nullptr, &module),
		std::format("Failed to create shader module from '{}'", filename));
}

std::vector<uint32_t> EnigmaRHI::VulkanShaderModule::ReadShader(const std::string& filename)
{
	std::ifstream file(filename, std::ios::ate | std::ios::binary);

	if (!file.is_open())
		LOG_FATAL(ELogCategory::VULKAN, std::format("Failed to open shader file '{}'", filename));

	//Start at the end to read file size
	const std::streamsize fileSize = file.tellg();

	//SPIR-V is a stream of 32-bit words (and starts with the magic number)
	if (fileSize <= 0 || fileSize % 4 != 0)
		LOG_FATAL(ELogCategory::VULKAN, std::format("Shader file '{}' is not valid SPIR-V (size {} bytes is not a non-zero multiple of 4)", filename, static_cast<long long>(fileSize)));

	//Read directly into uint32_t storage -> guarantees the alignment required by vkCreateShaderModule
	std::vector<uint32_t> buffer(static_cast<size_t>(fileSize) / sizeof(uint32_t));

	file.seekg(0);
	file.read(reinterpret_cast<char*>(buffer.data()), fileSize);

	if (!file)
		LOG_FATAL(ELogCategory::VULKAN, std::format("Failed to read shader file '{}'", filename));

	//0x07230203u is the magic number for SPIR_V file. If there is not this magic number at the begging of the file, shader is not a SPIR_V file
	if (buffer[0] != 0x07230203u)
		LOG_FATAL(ELogCategory::VULKAN, std::format("Shader file '{}' is not SPIR-V (bad magic number) : was it compiled with glslc/glslangValidator ?", filename));

	return buffer;
}
