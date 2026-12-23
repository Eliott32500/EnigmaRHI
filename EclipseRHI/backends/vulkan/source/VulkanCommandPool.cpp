#include "vulkan/include/VulkanCommandPool.h"
#include "RHI/RHIConfig.h"
#include "RHILog.h"
#include "vulkan/include/VulkanCheck.h"

void EnigmaRHI::VulkanCommandPool::Create(IDevice* device, ECommandQueueType type)
{
	if (commandPool != VK_NULL_HANDLE)
		Destroy(device);

	queueType = type;

	VulkanDevice* vulkanDevice = &device->API_Vulkan();

	CreateCommandPool(vulkanDevice);

	AllocateCommandBuffers(
		vulkanDevice,
		EnigmaRHI::MAX_FRAMES_IN_FLIGHT
	);
}

void EnigmaRHI::VulkanCommandPool::CreateCommandPool(VulkanDevice* device)
{
	VkCommandPoolCreateInfo poolInfo
	{
		.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
		.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
		.queueFamilyIndex = device->GetVulkanQueue(queueType).FamilyIndex(),
	};
	
	VK_CHECK(vkCreateCommandPool(device->GetHandle(), &poolInfo, nullptr, &commandPool), "Failed to create command pool");
}

void EnigmaRHI::VulkanCommandPool::Reset(IDevice* device)
{
	VK_CHECK(vkResetCommandPool(device->API_Vulkan().GetHandle(), commandPool, 0), "Failed to reset command pool");
}

VkCommandBuffer EnigmaRHI::VulkanCommandPool::BeginSingleTimeCommands(VulkanDevice* device, VkCommandBuffer commandBuffer)
{
	VkCommandBufferAllocateInfo allocInfo
	{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = commandPool,
		.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = 1,
	};
	
	VK_CHECK(vkAllocateCommandBuffers(device->GetHandle(), &allocInfo, &commandBuffer), "Failed to allocate single-time command buffer");
	
	VkCommandBufferBeginInfo beginInfo
	{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
	};
	
	VK_CHECK(vkBeginCommandBuffer(commandBuffer, &beginInfo), "Failed to begin single-time command buffer");
	
	return commandBuffer;
}

void EnigmaRHI::VulkanCommandPool::AllocateCommandBuffers(VulkanDevice* device, uint32_t count)
{
	commandBuffers.resize(count);

	for (auto& commandBuffer : commandBuffers)
	{
		commandBuffer.Create(device, this);
	}
}

void EnigmaRHI::VulkanCommandPool::EndSingleTimeCommands(VulkanDevice* device, VkCommandBuffer commandBuffer) const
{
	VK_CHECK(vkEndCommandBuffer(commandBuffer), "Failed to end single-time command buffer");
	
	VkSubmitInfo submitInfo
	{
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
		.commandBufferCount = 1,
		.pCommandBuffers = &commandBuffer,
	};
	
	VkFenceCreateInfo fenceInfo{ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
	VkFence fence = VK_NULL_HANDLE;
	VK_CHECK(vkCreateFence(device->GetHandle(), &fenceInfo, nullptr, &fence), "Failed to create single-time fence");

	VK_CHECK(vkQueueSubmit(device->GetVulkanQueue(queueType).GetHandle(), 1, &submitInfo, fence), "Failed to submit single-time command buffer");
	VK_CHECK(vkWaitForFences(device->GetHandle(), 1, &fence, VK_TRUE, UINT64_MAX), "Failed to wait for single-time command buffer");
	vkDestroyFence(device->GetHandle(), fence, nullptr);
	
	vkFreeCommandBuffers(device->GetHandle(), commandPool, 1, &commandBuffer);
}

void EnigmaRHI::VulkanCommandPool::Destroy(IDevice* device)
{
	if (commandPool == VK_NULL_HANDLE)
		return;

	vkDestroyCommandPool(device->API_Vulkan().GetHandle(), commandPool, nullptr);

	commandPool = VK_NULL_HANDLE;
	commandBuffers.clear();
}
