#include "vulkan/include/VulkanFence.h"
#include "vulkan/include/VulkanDevice.h"
#include "RHILog.h"
#include "vulkan/include/VulkanCheck.h"

void EnigmaRHI::VulkanFence::Create(IDevice* device, bool signaled)
{
    VkFenceCreateInfo info{ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
                            .flags = signaled ? VK_FENCE_CREATE_SIGNALED_BIT : 0u };

    if (fence != VK_NULL_HANDLE)
        Destroy(device);

    VK_CHECK(vkCreateFence(device->API_Vulkan().GetHandle(), &info, nullptr, &fence), "Failed to create fence");
}

void EnigmaRHI::VulkanFence::Destroy(IDevice* device)
{
    if (fence == VK_NULL_HANDLE)
        return;

    vkDestroyFence(device->API_Vulkan().GetHandle(), fence, nullptr);
    fence = VK_NULL_HANDLE;
}

bool EnigmaRHI::VulkanFence::Wait(IDevice* device, uint64_t timeout)
{
    const VkResult result = vkWaitForFences(device->API_Vulkan().GetHandle(), 1, &fence, VK_TRUE, timeout);

    if (result == VK_SUCCESS)
        return true;

    if (result != VK_TIMEOUT)
        LOG_FATAL(ELogCategory::VULKAN, std::format("Failed to wait for fence [{}]", Utilities::VkResultToString(result)));

    return false;
}

void EnigmaRHI::VulkanFence::Reset(IDevice* device)
{
    VK_CHECK(vkResetFences(device->API_Vulkan().GetHandle(), 1, &fence), "Failed to reset fence");
}

bool EnigmaRHI::VulkanFence::IsSignaled(IDevice* device) const
{
    const VkResult result = vkGetFenceStatus(device->API_Vulkan().GetHandle(), fence);

    if (result == VK_SUCCESS)
        return true;

    if (result != VK_NOT_READY)
        LOG_FATAL(ELogCategory::VULKAN, std::format("Failed to query fence status [{}]", Utilities::VkResultToString(result)));

    return false;
}