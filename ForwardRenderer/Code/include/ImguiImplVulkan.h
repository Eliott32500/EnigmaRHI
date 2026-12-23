#pragma once

#ifndef IMGUI_DISABLE
#include <imgui.h>
#endif

#if defined(IMGUI_IMPL_VULKAN_NO_PROTOTYPES) && !defined(VK_NO_PROTOTYPES)
#define VK_NO_PROTOTYPES
#endif

#if defined(VK_USE_PLATFORM_WIN32_KHR) && !defined(NOMINMAX)
#define NOMINMAX
#endif

#ifdef IMGUI_IMPL_VULKAN_USE_VOLK
#ifdef IMGUI_IMPL_VULKAN_VOLK_FILENAME
#include IMGUI_IMPL_VULKAN_VOLK_FILENAME
#else

#include <volk.h>
#endif
#else
#include <vulkan/vulkan.h>
#endif

#if defined(VK_VERSION_1_3) || defined(VK_KHR_dynamic_rendering)
#define IMGUI_IMPL_VULKAN_HAS_DYNAMIC_RENDERING
#endif

#if defined(VK_EXT_descriptor_heap)
#define IMGUI_IMPL_VULKAN_HAS_DESCRIPTOR_HEAP
#endif

#include "window.h"
#include "RHI/IDevice.h"
#include "RHI/IInstance.h"
#include "RHI/ISwapChain.h"

class ImguiImplVulkan
{
public:

    void InitImGui(Window* window, EnigmaRHI::IDevice* device, EnigmaRHI::IInstance* instance, EnigmaRHI::ISwapChain* swapchain);
    void NewFrame();
    void RenderDemoScene(EnigmaRHI::ICommandBuffer* cmd);
    void Destroy();
};