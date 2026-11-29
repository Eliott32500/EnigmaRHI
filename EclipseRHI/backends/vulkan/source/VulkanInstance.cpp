#include "vulkan/include/VulkanInstance.h"
#include <cstring>
#include <string>
#include "RHILog.h"
#include "vulkan/include/VulkanCheck.h"

void EnigmaRHI::VulkanInstance::Create(InstanceCreateInfo instanceInfo)
{
	if (instance != VK_NULL_HANDLE)
		Destroy();

	//Without the Vulkan SDK the validation layer is missing so disabled
	if (enableValidationLayers && !CheckValidationLayerSupport())
	{
		LOG_WARNING(ELogCategory::VULKAN, "VK_LAYER_KHRONOS_validation is not installed : validation layers disabled");
		enableValidationLayers = false;
	}

	CheckSupportedVersion();

	VkApplicationInfo appInfo
	{
		.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
		.pApplicationName = instanceInfo.applicationName,
		.applicationVersion = instanceInfo.applicationVersion,
		.pEngineName = instanceInfo.engineName,
		.engineVersion = instanceInfo.engineVersion,
		.apiVersion = requiredVulkanVersion
	};

	VkInstanceCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pApplicationInfo = &appInfo,
	};


	VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};

	if (enableValidationLayers)
		instanceInfo.extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

	createInfo.enabledExtensionCount = static_cast<uint32_t>(instanceInfo.extensions.size());
	createInfo.ppEnabledExtensionNames = instanceInfo.extensions.data();

	if (enableValidationLayers)
	{
		createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
		createInfo.ppEnabledLayerNames = validationLayers.data();

		PopulateDebugMessengerCreateInfo(debugCreateInfo);
		createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*)&debugCreateInfo;
	}
	else
	{
		createInfo.enabledLayerCount = 0;
		createInfo.pNext = nullptr;
	}

	VK_CHECK(vkCreateInstance(&createInfo, nullptr, &instance), "Failed to create instance");

	volkLoadInstance(instance);

	CreateDebugMessenger();
}

void EnigmaRHI::VulkanInstance::Destroy()
{
	if (instance == VK_NULL_HANDLE)
		return;

	DestroyDebugMessenger();

	vkDestroyInstance(instance, nullptr);
	instance = VK_NULL_HANDLE;
}

void EnigmaRHI::VulkanInstance::CheckSupportedVersion()
{
	uint32_t supportedVersion = VK_API_VERSION_1_0;

	if (vkEnumerateInstanceVersion)
		vkEnumerateInstanceVersion(&supportedVersion);

	if (supportedVersion < requiredVulkanVersion)
	{
		uint32_t major = VK_API_VERSION_MAJOR(requiredVulkanVersion);
		uint32_t minor = VK_API_VERSION_MINOR(requiredVulkanVersion);
		uint32_t patch = VK_API_VERSION_PATCH(requiredVulkanVersion);

		LOG_FATAL(ELogCategory::VULKAN,
			"Vulkan " +
			std::to_string(major) + "." +
			std::to_string(minor) + "." +
			std::to_string(patch) +
			" is required"
		);
	}
}

bool EnigmaRHI::VulkanInstance::CheckValidationLayerSupport()
{
	uint32_t layerCount;
	vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

	std::vector<VkLayerProperties> availableLayers(layerCount);
	vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

	for (const char* layerName : validationLayers)
	{
		bool layerFound = false;

		for (const auto& layerProperties : availableLayers)
		{
			if (strcmp(layerName, layerProperties.layerName) == 0)
			{
				layerFound = true;
				break;
			}
		}

		if (!layerFound)
		{
			return false;
		}
	}

	return true;
}

void EnigmaRHI::VulkanInstance::CreateDebugMessenger()
{
	if (!enableValidationLayers) return;

	VkDebugUtilsMessengerCreateInfoEXT createInfo;
	PopulateDebugMessengerCreateInfo(createInfo);

	VK_CHECK(CreateDebugUtilsMessengerEXT(instance, &createInfo, nullptr, &debugMessenger), "Failed to set up debug messenger");
}

void EnigmaRHI::VulkanInstance::DestroyDebugMessenger()
{
	if (debugMessenger == VK_NULL_HANDLE)
		return;

	DestroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr);
	debugMessenger = VK_NULL_HANDLE;
}

VkResult EnigmaRHI::VulkanInstance::CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger)
{
	auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
	if (func != nullptr)
		return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
	else
		return VK_ERROR_EXTENSION_NOT_PRESENT;
}

VKAPI_ATTR VkBool32 VKAPI_CALL EnigmaRHI::VulkanInstance::DebugCallback(
	VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
	VkDebugUtilsMessageTypeFlagsEXT messageType,
	const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
	void* pUserData)
{
	switch (messageSeverity)
	{
	case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
		LOG_INFO(ELogCategory::VULKAN, "Validation layer: " + std::string(pCallbackData->pMessage));
		break;
	case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
		LOG_WARNING(ELogCategory::VULKAN, "Validation layer: " + std::string(pCallbackData->pMessage));
		break;
	case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
		LOG_ERROR(ELogCategory::VULKAN, "Validation layer: " + std::string(pCallbackData->pMessage));
		break;
	default:
		break;
	}

	return VK_FALSE;
}

void EnigmaRHI::VulkanInstance::PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo)
{
	createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
	createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
	createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
	createInfo.pfnUserCallback = DebugCallback;
}

void EnigmaRHI::VulkanInstance::DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator)
{
	auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
	if (func != nullptr)
		func(instance, debugMessenger, pAllocator);
}

