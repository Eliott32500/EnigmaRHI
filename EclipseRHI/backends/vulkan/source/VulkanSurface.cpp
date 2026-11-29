#include "vulkan/include/VulkanSurface.h"
#include "vulkan/include/VulkanInstance.h"
#include "vulkan/include/VulkanCheck.h"

void EnigmaRHI::VulkanSurface::Create(IInstance* instance, WindowInfo windowInfo)
{
	if (surface != VK_NULL_HANDLE)
		Destroy(instance);

	if (windowInfo.nativeWindow == nullptr)
		LOG_FATAL(ELogCategory::VULKAN, "VulkanSurface::Create : WindowInfo::nativeWindow is null (expected an HWND)");

	VkWin32SurfaceCreateInfoKHR createInfo
	{
		.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
		.hinstance = static_cast<HINSTANCE>(windowInfo.nativeInstance),
		.hwnd = static_cast<HWND>(windowInfo.nativeWindow),
	};

	VK_CHECK(vkCreateWin32SurfaceKHR(instance->API_Vulkan().GetHandle(), &createInfo, nullptr, &surface),
		"Failed to create window surface");
}

void EnigmaRHI::VulkanSurface::Destroy(IInstance* instance)
{
	if (surface == VK_NULL_HANDLE)
		return;

	vkDestroySurfaceKHR(instance->API_Vulkan().GetHandle(), surface, nullptr);
	surface = VK_NULL_HANDLE;
}
