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

    VmaAllocationCreateInfo allocInfo{};
    switch (d.access)
    {
    case EMemoryAccess::CPU_TO_GPU:
        allocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
        allocInfo.requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        break;
    case EMemoryAccess::GPU_TO_CPU:
        allocInfo.usage = VMA_MEMORY_USAGE_GPU_TO_CPU;
        allocInfo.requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        break;
    default:
        allocInfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;
        break;
    }

    VK_CHECK(vmaAllocateMemoryForBuffer(dev.GetAllocator(), buffer, &allocInfo, &allocation, nullptr), "Failed to allocate buffer memory");
    VK_CHECK(vmaBindBufferMemory(dev.GetAllocator(), allocation, buffer), "Failed to bind buffer memory");

    if (d.persistentMap && d.access != EMemoryAccess::GPU_ONLY)
        VK_CHECK(vmaMapMemory(dev.GetAllocator(), allocation, &mapped), "Failed to map buffer memory");
}

void EnigmaRHI::VulkanBuffer::Destroy(IDevice* device)
{
    if (buffer == VK_NULL_HANDLE)
        return;

    VulkanDevice& dev = device->API_Vulkan();

    if (mapped)
    {
        vmaUnmapMemory(dev.GetAllocator(), allocation);
        mapped = nullptr;
    }
    vkDestroyBuffer(dev.GetHandle(), buffer, nullptr);
    vmaFreeMemory(dev.GetAllocator(), allocation);
    buffer = VK_NULL_HANDLE;
    allocation = VK_NULL_HANDLE;
}

void* EnigmaRHI::VulkanBuffer::Map(IDevice* device)
{
    if (desc.access == EMemoryAccess::GPU_ONLY)
        LOG_FATAL(ELogCategory::VULKAN, "Cannot map a GPU_ONLY buffer !");

    if (!mapped)
        VK_CHECK(vmaMapMemory(device->API_Vulkan().GetAllocator(), allocation, &mapped), "Failed to map buffer memory");
    return mapped;
}

void EnigmaRHI::VulkanBuffer::Unmap(IDevice* device)
{
    if (!mapped || desc.persistentMap)
        return;

    vmaUnmapMemory(device->API_Vulkan().GetAllocator(), allocation);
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