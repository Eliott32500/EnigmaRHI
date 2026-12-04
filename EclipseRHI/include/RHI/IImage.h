#pragma once

#include <cstdint>
#include <stdexcept>

#include "RHI/types/ImageTypes.h"
#include "RHI/ImageSampler.h"
#include "RHI/types/CommonTypes.h"

namespace EnigmaRHI
{
	class IDevice;
	class VulkanImage;
	class VulkanCommandPool;

	struct ImageDesc
	{
		EImageType type = EImageType::TYPE_2D;
		EImageViewType viewType = EImageViewType::VIEW_2D;
		EImageFormat format;
		EImageUsage usage;
		ImageSampler sampler;
		Extent3D extent{0, 0, 1};
		uint32_t mipLevels = 1;
		uint32_t arrayLayers = 1;
		uint32_t sampleCount = 1;
	};

	class IImage
	{
	public:

		virtual ~IImage() = default;

		virtual void Create(IDevice* device, ImageDesc& imageDesc) = 0;
		virtual void UploadData(IDevice* device, VulkanCommandPool* commandPool, const ImageDesc& desc, const void* data) = 0;

		const ImageDesc& GetDesc() const { return desc; }
		Extent3D     GetExtent() const { return desc.extent; }
		EImageFormat GetFormat() const { return desc.format; }
		uint32_t     GetMipLevels() const { return desc.mipLevels; }
		uint32_t     GetArrayLayers() const { return desc.arrayLayers; }
		uint32_t     GetSampleCount() const { return desc.sampleCount; }

		virtual void Destroy(IDevice* device) = 0;

		virtual VulkanImage& API_Vulkan() { throw std::runtime_error("Bad API Call: object is not a VulkanImage"); }

	protected:

		ImageDesc desc{};
	};
}