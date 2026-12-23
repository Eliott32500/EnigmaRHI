#pragma once

#include "RHI/ISwapChain.h"
#include "VulkanDevice.h"
#include "VulkanImage.h"
#include <cstdint>

namespace EnigmaRHI
{
	class VulkanSwapChain : public ISwapChain
	{
	public:

		void Create(IDevice* device, ISurface* surface, Extent2D windowExtent) override;
		void Destroy(IDevice* device) override;
		void Resize(IDevice* device, ISurface* surface, Extent2D newExtent) override;
		EAcquireResult Acquire(IDevice* device, uint32_t frame) override;
		EPresentResult Present(IDevice* device, IQueue* queue) override;

		VkSemaphore GetImageAvailable() const { return imageAvailableSemaphores[currentFrame]; }
		VkSemaphore GetRenderFinished() const { return renderFinishedSemaphores[currentImageIndex]; }
		IImage* GetCurrentImage() override { return swapChainImages[currentImageIndex]; }
		EImageFormat GetSwapChainImageFormat() override { return swapChainImageFormat; };
		VkSwapchainKHR GetHandle() const { return swapChain; };
		uint32_t GetImageCount() const { return static_cast<uint32_t>(swapChainImages.size()); }
		uint32_t GetMinImageCount() const { return minImageCount; }

		VulkanSwapChain& API_Vulkan() override { return (*this); }

	private:

		void CreateSyncObjects(IDevice* device, uint32_t imageCount);
		uint32_t CreateVulkanImages(VulkanDevice* device, uint32_t requestedImageCount);
		void DestroyResources(IDevice* device);

		VkSurfaceFormatKHR ChooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
		VkPresentModeKHR ChooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
		Extent2D ChooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, Extent2D windowExtent);
		uint32_t ChooseSwapMinImageCount(const VkSurfaceCapabilitiesKHR& surfaceCapabilities);

		VkSwapchainKHR swapChain = VK_NULL_HANDLE;

		VkSurfaceFormatKHR swapChainSurfaceFormat{};

		EImageFormat swapChainImageFormat{};

		std::vector<VkSemaphore> imageAvailableSemaphores;
		std::vector<VkSemaphore> renderFinishedSemaphores;

		uint32_t currentFrame = 0;
		uint32_t currentImageIndex = 0;
		uint32_t minImageCount = 0;
	};
}