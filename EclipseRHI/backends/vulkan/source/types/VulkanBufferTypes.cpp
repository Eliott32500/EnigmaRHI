#include "vulkan/include/types/VulkanBufferTypes.h"
#include "RHILog.h"

VkBufferUsageFlags EnigmaRHI::Utilities::ToVkBufferUsage(EBufferUsage usage)
{
    VkBufferUsageFlags f = 0;
    if (HasFlag(usage, EBufferUsage::VERTEX))           f |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    if (HasFlag(usage, EBufferUsage::INDEX))            f |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    if (HasFlag(usage, EBufferUsage::UNIFORM))          f |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    if (HasFlag(usage, EBufferUsage::STORAGE))          f |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    if (HasFlag(usage, EBufferUsage::TRANSFER_SRC))     f |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    if (HasFlag(usage, EBufferUsage::TRANSFER_DST))     f |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    if (HasFlag(usage, EBufferUsage::INDIRECT))         f |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
    return f;
}

VkMemoryPropertyFlags EnigmaRHI::Utilities::ToVkMemory(EMemoryAccess access)
{
    switch (access)
    {
    case EnigmaRHI::EMemoryAccess::CPU_TO_GPU:
    case EnigmaRHI::EMemoryAccess::GPU_TO_CPU:
        return VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    }

    LOG_FATAL(ELogCategory::VULKAN, "Unsupported vulkan memory !");
    return VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
}

VkIndexType EnigmaRHI::Utilities::ToVkIndexType(EIndexType type)
{
    using E = EnigmaRHI::EIndexType;
    switch (type)
    {
    case E::NONE:       return VK_INDEX_TYPE_NONE_KHR;
    case E::UINT8:      return VK_INDEX_TYPE_UINT8_EXT;
    case E::UINT16:     return VK_INDEX_TYPE_UINT16;
    case E::UINT32:     return VK_INDEX_TYPE_UINT32;
    }

    LOG_FATAL(ELogCategory::VULKAN, "Unsupported vulkan index type !");
    return VK_INDEX_TYPE_NONE_KHR;
}
