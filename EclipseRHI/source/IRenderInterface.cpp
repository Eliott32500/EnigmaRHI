#include "RHI/IRenderInterface.h"
#include "vulkan/include/VulkanRenderInterface.h"
#include "RHILog.h"

EnigmaRHI::IRenderInterface* EnigmaRHI::IRenderInterface::CreateRenderInterface(ERenderAPI api)
{
	switch (api)
	{
		case ERenderAPI::Vulkan:
			return new VulkanRenderInterface();

		default:
			LOG_FATAL(ELogCategory::RHI, "IRenderInterface::CreateRenderInterface : unsupported API");
	}
}