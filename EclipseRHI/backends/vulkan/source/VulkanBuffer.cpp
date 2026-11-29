#include <cstring>
#include "vulkan/include/VulkanBuffer.h"
#include "RHILog.h"
#include "vulkan/include/VulkanCheck.h"
#include "vulkan/include/types/VulkanBufferTypes.h"

void EnigmaRHI::VulkanBuffer::Create(IDevice* device, const BufferDesc& d)
{
    if (buffer != VK_NULL_HANDLE)
        Destroy(device);

    if (d.size == 0)
        LOG_FATAL(ELogCategory::VULKAN, "Buffer::Create : size must be > 0");

    VulkanDevice& dev = device->API_Vulkan();
    VkDevice vk = dev.GetHandle();
    desc = d;

    VkBufferCreateInfo info
    {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = d.size,
        .usage = Utilities::ToVkBufferUsage(d.usage),
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };

    VK_CHECK(vkCreateBuffer(vk, &info, nullptr, &buffer), "Failed to create buffer");

    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(vk, buffer, &req);

    VkMemoryAllocateInfo alloc
    {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = req.size,
        .memoryTypeIndex = dev.GetPhysicalDevice().FindMemoryType(req.memoryTypeBits, Utilities::ToVkMemory(d.access)),
    };

    VK_CHECK(vkAllocateMemory(vk, &alloc, nullptr, &memory), "Failed to allocate buffer memory");

    VK_CHECK(vkBindBufferMemory(vk, buffer, memory, 0), "Failed to bind buffer memory");

    if (d.persistentMap && d.access != EMemoryAccess::GPU_ONLY)
        VK_CHECK(vkMapMemory(vk, memory, 0, VK_WHOLE_SIZE, 0, &mapped), "Failed to map buffer memory");
}

void EnigmaRHI::VulkanBuffer::Destroy(IDevice* device)
{
    if (buffer == VK_NULL_HANDLE)
        return;

    VkDevice vk = device->API_Vulkan().GetHandle();

    if (mapped)
    {
        vkUnmapMemory(vk, memory);
        mapped = nullptr;
    }
    vkDestroyBuffer(vk, buffer, nullptr);
    vkFreeMemory(vk, memory, nullptr);
    buffer = VK_NULL_HANDLE;
    memory = VK_NULL_HANDLE;
}

void* EnigmaRHI::VulkanBuffer::Map(IDevice* device)
{
    if (desc.access == EMemoryAccess::GPU_ONLY)
        LOG_FATAL(ELogCategory::VULKAN, "Cannot map a GPU_ONLY buffer !");

    if (!mapped)
        VK_CHECK(vkMapMemory(device->API_Vulkan().GetHandle(), memory, 0, VK_WHOLE_SIZE, 0, &mapped), "Failed to map buffer memory");
    return mapped;
}

void EnigmaRHI::VulkanBuffer::Unmap(IDevice* device)
{
    if (!mapped || desc.persistentMap)
        return;

    vkUnmapMemory(device->API_Vulkan().GetHandle(), memory);
    mapped = nullptr;
}

void EnigmaRHI::VulkanBuffer::Write(IDevice* device, const void* data, size_t size, size_t offset)
{
    if (!data)
        LOG_FATAL(ELogCategory::VULKAN, "Buffer::Write : data is null");

    if (offset + size > desc.size)
        LOG_FATAL(ELogCategory::VULKAN, "Buffer write out of range !");

    std::memcpy(static_cast<char*>(Map(device)) + offset, data, size);
    Unmap(device);
}

void EnigmaRHI::VulkanBuffer::CopyTo(VulkanDevice* device, VulkanCommandPool* commandPool, VulkanBuffer& dst, size_t size, size_t srcOffset, size_t dstOffset)
{
    VkCommandBuffer cmd = commandPool->BeginSingleTimeCommands(device, commandPool->GetCommandBuffer(0)->API_Vulkan().GetHandle());

    VkBufferCopy region
    { 
        .srcOffset = srcOffset, 
        .dstOffset = dstOffset, 
        .size = size 
    };
    vkCmdCopyBuffer(cmd, buffer, dst.buffer, 1, &region);

    commandPool->EndSingleTimeCommands(device, cmd);
}