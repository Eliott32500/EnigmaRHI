#pragma once

#include "RHI/types/BufferTypes.h"
#include "vulkan/vulkan.h"

namespace EnigmaRHI::Utilities
{
	VkBufferUsageFlags ToVkBufferUsage(EBufferUsage usage);
	VkMemoryPropertyFlags ToVkMemory(EMemoryAccess access);
	VkIndexType ToVkIndexType(EIndexType type);
}