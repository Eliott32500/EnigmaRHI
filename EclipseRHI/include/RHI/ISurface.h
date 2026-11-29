#pragma once

#include "RHI/IInstance.h"
#include <iostream>
#include <stdexcept>


namespace EnigmaRHI
{
	class VulkanSurface;

	struct WindowInfo
	{
		void* nativeInstance = nullptr;
		void* nativeWindow = nullptr;
	};

	class ISurface
	{
	public:

		virtual ~ISurface() = default;
		virtual void Create(IInstance* instance, WindowInfo windowInfo) = 0;
		virtual void Destroy(IInstance* instance) = 0;

		virtual VulkanSurface& API_Vulkan() { throw std::runtime_error("Bad API Call: object is not a VulkanSurface"); }
	};
}
