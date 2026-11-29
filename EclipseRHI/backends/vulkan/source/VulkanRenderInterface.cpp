#include "vulkan/include/VulkanRenderInterface.h"
#include "RHILog.h"

EnigmaRHI::VulkanRenderInterface::VulkanRenderInterface()
{
    if (volkInitialize() != VK_SUCCESS)
        LOG_FATAL(ELogCategory::VULKAN, "Failed to initialize Vulkan (volk could not load the Vulkan loader : is a Vulkan driver installed ?)");
}

EnigmaRHI::VulkanRenderInterface::~VulkanRenderInterface()
{
    volkFinalize();
}