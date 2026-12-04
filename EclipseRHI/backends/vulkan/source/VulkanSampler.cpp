#include "vulkan/include/VulkanSampler.h"
#include "vulkan/include/VulkanDevice.h"
#include "vulkan/include/types/VulkanImageTypes.h"
#include "vulkan/include/types/VulkanDepthStencilTypes.h"
#include "vulkan/include/VulkanCheck.h"
#include <algorithm>

void EnigmaRHI::VulkanSampler::Create(IDevice* device, const SamplerDesc& samplerDesc)
{
	if (sampler != VK_NULL_HANDLE)
		Destroy(device);

	desc = samplerDesc;
	VulkanDevice& dev = device->API_Vulkan();

	//maxAnisotropy : 0 = desactive, 1 = maximum du device, >1 = valeur demandee (clampee)
	const float deviceMax = dev.GetCapabilities().limits.maxSamplerAnisotropy;
	const bool  useAniso = desc.maxAnisotropy > 0.f;
	const float aniso = (desc.maxAnisotropy == 1.f) ? deviceMax : (std::min)(desc.maxAnisotropy, deviceMax);

	VkSamplerCreateInfo info
	{
		.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
		.magFilter = Utilities::ToVulkanFilter(desc.magFilter),
		.minFilter = Utilities::ToVulkanFilter(desc.minFilter),
		.mipmapMode = Utilities::ToVulkanMipmapMode(desc.mipMapMode),
		.addressModeU = Utilities::ToVulkanWrapMode(desc.wrapU),
		.addressModeV = Utilities::ToVulkanWrapMode(desc.wrapV),
		.addressModeW = Utilities::ToVulkanWrapMode(desc.wrapW),
		.mipLodBias = desc.mipLodBias,
		.anisotropyEnable = useAniso ? VK_TRUE : VK_FALSE,
		.maxAnisotropy = useAniso ? aniso : 1.0f,
		.compareEnable = desc.compareEnable,
		.compareOp = Utilities::ToVulkanCompareOp(desc.compareOp),
		.minLod = desc.minLod,
		.maxLod = desc.maxLod,
		.borderColor = Utilities::ToVulkanBorderColor(desc.borderColor),
		.unnormalizedCoordinates = VK_FALSE,
	};

	VK_CHECK(vkCreateSampler(dev.GetHandle(), &info, nullptr, &sampler), "Failed to create sampler");
}

void EnigmaRHI::VulkanSampler::Destroy(IDevice* device)
{
	if (sampler == VK_NULL_HANDLE)
		return;

	vkDestroySampler(device->API_Vulkan().GetHandle(), sampler, nullptr);
	sampler = VK_NULL_HANDLE;
}
