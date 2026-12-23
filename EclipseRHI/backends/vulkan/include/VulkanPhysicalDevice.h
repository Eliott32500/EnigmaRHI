#pragma once
#include "volk.h"
#include "types/VulkanImageTypes.h"
#include "RHI/DeviceCapabilities.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace EnigmaRHI
{
    class VulkanInstance;
    class VulkanSurface;

    struct QueueFamilyIndices
    {
        std::optional<uint32_t> graphicsFamily;
        std::optional<uint32_t> presentFamily;
        std::optional<uint32_t> computeFamily;    //dedicated compute family (without graphics)
        std::optional<uint32_t> transferFamily;   //dedicated transfer familty (without graphics or compute)
        bool isComplete() const { return graphicsFamily.has_value() && presentFamily.has_value(); }
    };

    struct SwapChainSupportDetails
    {
        VkSurfaceCapabilitiesKHR capabilities{};
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
    };

    class VulkanPhysicalDevice
    {
    public:
        void Pick(VulkanInstance* instance, VulkanSurface* surface);

        VkPhysicalDevice GetHandle() const { return handle; }
        const QueueFamilyIndices& Queues() const { return queueFamilies; }

        VkPhysicalDeviceLimits GetLimits() const { return properties.limits; }

        uint32_t     FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const;
        EImageFormat FindDepthFormat() const;
        EImageFormat FindSupportedFormat(const std::vector<EImageFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features) const;

        static QueueFamilyIndices FindQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface);
        static SwapChainSupportDetails QuerySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface);

        static const std::vector<const char*> requiredDeviceExtensions;

    private:
        int  RateDeviceSuitability(VkPhysicalDevice device, VkSurfaceKHR surface);
        bool IsDeviceSuitable(VkPhysicalDevice device, VkSurfaceKHR surface);
        bool SupportsRequiredFeatures(VkPhysicalDevice device, const DeviceFeatures& required);
        bool CheckDeviceExtensionSupport(VkPhysicalDevice device);


        VkPhysicalDevice                 handle = VK_NULL_HANDLE;
        VkPhysicalDeviceProperties       properties{};
        VkPhysicalDeviceMemoryProperties memoryProperties{};
        QueueFamilyIndices               queueFamilies;
    };
}