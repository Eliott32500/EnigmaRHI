#pragma once

#include <vulkan/vulkan.h>
#include "volk.h"

#include "RHI/IInstance.h"

namespace EnigmaRHI
{
	class VulkanInstance : public IInstance
	{
	public:

		VulkanInstance() = default;

		void Create(InstanceCreateInfo instanceInfo) override;
		void Destroy() override;

		void CreateDebugMessenger();
		void DestroyDebugMessenger();

		VulkanInstance& API_Vulkan() override { return (*this); }

		VkInstance GetHandle() const { return instance; }
		VkDebugUtilsMessengerEXT GetDebugMessenger() const { return debugMessenger; }

	private:

		VkInstance instance = VK_NULL_HANDLE;

		const std::vector<const char*> validationLayers = { "VK_LAYER_KHRONOS_validation" };
		static constexpr uint32_t requiredVulkanVersion = VK_MAKE_API_VERSION(0, 1, 3, 0);
		VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;

#ifdef NDEBUG
		bool enableValidationLayers = false;
#else
		bool enableValidationLayers = true;
#endif

		VkResult CreateDebugUtilsMessengerEXT(VkInstance instance,
			const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
			const VkAllocationCallbacks* pAllocator,
			VkDebugUtilsMessengerEXT* pDebugMessenger);

		static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
			VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
			VkDebugUtilsMessageTypeFlagsEXT messageType,
			const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
			void* pUserData);

		void PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
		void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator);
		bool CheckValidationLayerSupport();
		void CheckSupportedVersion();
	};
}