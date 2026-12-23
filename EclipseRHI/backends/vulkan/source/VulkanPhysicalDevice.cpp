#include "vulkan/include/VulkanPhysicalDevice.h"
#include "vulkan/include/VulkanInstance.h"
#include "vulkan/include/VulkanSurface.h"
#include "RHILog.h"
#include <map>
#include <set>
#include <string>

namespace EnigmaRHI
{
    const std::vector<const char*> VulkanPhysicalDevice::requiredDeviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_EXT_MESH_SHADER_EXTENSION_NAME };

    void VulkanPhysicalDevice::Pick(VulkanInstance* instance, VulkanSurface* surface)
    {
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(instance->GetHandle(), &deviceCount, nullptr);
        if (deviceCount == 0)
            LOG_FATAL(ELogCategory::VULKAN, "Failed to find GPUs with Vulkan support !");

        std::vector<VkPhysicalDevice> devices(deviceCount);
        vkEnumeratePhysicalDevices(instance->GetHandle(), &deviceCount, devices.data());

        std::multimap<int, VkPhysicalDevice> candidates;
        for (VkPhysicalDevice device : devices)
            candidates.emplace(RateDeviceSuitability(device, surface->GetHandle()), device);

        if (candidates.rbegin()->first <= 0)
            LOG_FATAL(ELogCategory::VULKAN, "Failed to find a suitable GPU !");

        handle = candidates.rbegin()->second;

        vkGetPhysicalDeviceProperties(handle, &properties);
        LOG_INFO(ELogCategory::RHI, "Selected GPU : " + std::string(properties.deviceName));

        vkGetPhysicalDeviceMemoryProperties(handle, &memoryProperties);
        queueFamilies = FindQueueFamilies(handle, surface->GetHandle());
    }

    int VulkanPhysicalDevice::RateDeviceSuitability(VkPhysicalDevice device, VkSurfaceKHR surface)
    {
        if (!IsDeviceSuitable(device, surface))
            return 0;

        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(device, &props);

        int score = 0;
        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
            score += 1000;

        score += static_cast<int>(props.limits.maxImageDimension2D);

        return score;
    }

    bool VulkanPhysicalDevice::IsDeviceSuitable(VkPhysicalDevice device, VkSurfaceKHR surface)
    {
        QueueFamilyIndices indices = FindQueueFamilies(device, surface);

        bool extensionsSupported = CheckDeviceExtensionSupport(device);
        bool swapChainAdequate = false;
        if (extensionsSupported)
        {
            SwapChainSupportDetails support = QuerySwapChainSupport(device, surface);
            swapChainAdequate = !support.formats.empty() && !support.presentModes.empty();
        }

        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(device, &props);

        if (props.apiVersion < VK_API_VERSION_1_3) 
            return false;

        const DeviceFeatures requiredFeatures = GetRequiredFeatures();

        return indices.isComplete() && extensionsSupported && swapChainAdequate
            && SupportsRequiredFeatures(device, requiredFeatures);
    }

    bool VulkanPhysicalDevice::SupportsRequiredFeatures(VkPhysicalDevice device, const DeviceFeatures& required)
    {
        VkPhysicalDeviceMeshShaderFeaturesEXT fMesh
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT,
        };

        VkPhysicalDeviceVulkan13Features f13
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
            .pNext = &fMesh,
        };

        VkPhysicalDeviceVulkan12Features f12
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
            .pNext = &f13,
        };

        VkPhysicalDeviceFeatures2 f2
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &f12,
        };

        vkGetPhysicalDeviceFeatures2(device, &f2);

        auto Check = [](bool needed, VkBool32 supported, const char* name)
            {
                if (needed && !supported)
                {
                    LOG_WARNING(ELogCategory::VULKAN, std::string("Missing required feature: ") + name);
                    return false;
                }
                return true;
            };

        return Check(required.samplerAnisotropy, f2.features.samplerAnisotropy, "samplerAnisotropy")
            && Check(required.dynamicRendering, f13.dynamicRendering, "dynamicRendering")
            && Check(required.synchronization2, f13.synchronization2, "synchronization2")
            && Check(required.timelineSemaphore, f12.timelineSemaphore, "timelineSemaphore")
            && Check(required.taskShader, fMesh.taskShader, "taskShader")
            && Check(required.maintenance4, f13.maintenance4, "maintenance4");
    }

    bool VulkanPhysicalDevice::CheckDeviceExtensionSupport(VkPhysicalDevice device)
    {
        uint32_t count = 0;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);
        std::vector<VkExtensionProperties> available(count);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &count, available.data());

        std::set<std::string> required(requiredDeviceExtensions.begin(), requiredDeviceExtensions.end());
        for (const auto& ext : available)
            required.erase(ext.extensionName);
        return required.empty();
    }

    QueueFamilyIndices VulkanPhysicalDevice::FindQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface)
    {
        QueueFamilyIndices indices;

        uint32_t count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
        std::vector<VkQueueFamilyProperties> families(count);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());

        for (uint32_t i = 0; i < count; i++)
        {
            const bool graphics = families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT;
            VkBool32 present = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &present);

            if (graphics && present)
            {
                indices.graphicsFamily = i;
                indices.presentFamily = i;
                break;
            }

            if (graphics && !indices.graphicsFamily) 
                indices.graphicsFamily = i;
            if (present && !indices.presentFamily)  
                indices.presentFamily = i;
        }

        for (uint32_t i = 0; i < count; i++)
        {
            const VkQueueFlags flags = families[i].queueFlags;

            if ((flags & VK_QUEUE_COMPUTE_BIT) && !(flags & VK_QUEUE_GRAPHICS_BIT) && !indices.computeFamily)
                indices.computeFamily = i;

            if ((flags & VK_QUEUE_TRANSFER_BIT) && !(flags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) && !indices.transferFamily)
                indices.transferFamily = i;
        }
        return indices;
    }

    uint32_t VulkanPhysicalDevice::FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props) const
    {
        for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; i++)
        {
            if ((typeFilter & (1u << i)) &&
                (memoryProperties.memoryTypes[i].propertyFlags & props) == props)
                return i;
        }
        LOG_FATAL(ELogCategory::VULKAN, "Failed to find suitable memory type!");
        return 0;
    }

    EImageFormat VulkanPhysicalDevice::FindDepthFormat() const
    {
        return FindSupportedFormat(
            { EImageFormat::D32_SFLOAT, EImageFormat::D32_SFLOAT_S8_UINT, EImageFormat::D24_UNORM_S8_UINT },
            VK_IMAGE_TILING_OPTIMAL,
            VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
    }

    EImageFormat VulkanPhysicalDevice::FindSupportedFormat(const std::vector<EImageFormat>& candidates,
        VkImageTiling tiling, VkFormatFeatureFlags features) const
    {
        for (EImageFormat format : candidates)
        {
            VkFormatProperties props;
            vkGetPhysicalDeviceFormatProperties(handle, Utilities::ToVulkanFormat(format), &props);

            const VkFormatFeatureFlags supported = (tiling == VK_IMAGE_TILING_LINEAR)
                ? props.linearTilingFeatures : props.optimalTilingFeatures;
            if ((supported & features) == features)
                return format;
        }
        LOG_FATAL(ELogCategory::VULKAN, "Failed to find supported format!");
        return candidates.front();
    }

    EnigmaRHI::SwapChainSupportDetails VulkanPhysicalDevice::QuerySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface)
    {
        SwapChainSupportDetails details;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);

        uint32_t count = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &count, nullptr);
        if (count != 0)
        {
            details.formats.resize(count);
            vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &count, details.formats.data());
        }

        count = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &count, nullptr);
        if (count != 0)
        {
            details.presentModes.resize(count);
            vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &count, details.presentModes.data());
        }
        return details;
    }

}