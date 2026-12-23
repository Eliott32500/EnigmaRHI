#pragma once

#include "RHI/types/ShaderTypes.h"
#include <vector>

namespace EnigmaRHI
{
	class IBuffer;
	class IImage;
	class ISampler;

	enum class EBindingType
	{
        COMBINED_IMAGE_SAMPLER,		//texture + sampler in  a unique descritor (sampler2D)
        SAMPLED_IMAGE,				//texture only   (texture2D)
        SAMPLER,					//sampler only    (sampler)
		UNIFORM_BUFFER,				//UBO
		STORAGE_BUFFER,				//SSBO
	};

	struct BindingLayoutItem
	{
		uint32_t     slot;
		EBindingType type;
		EShaderType  stages;
		uint32_t     count = 1;
	};

	struct BindingLayoutDesc 
	{ 
		std::vector<BindingLayoutItem> items;
	};

	struct BindingSetItem
	{
		uint32_t     slot;
		EBindingType type;
		IBuffer* buffer = nullptr;
		IImage* image = nullptr;
		size_t       offset = 0;
		size_t       range = 0;
		ISampler*    sampler = nullptr;

		static BindingSetItem UniformBuffer(uint32_t slot, IBuffer* b, size_t offset = 0, size_t range = 0)
		{
			return { slot, EBindingType::UNIFORM_BUFFER, b, nullptr, offset, range };
		}

		static BindingSetItem Texture(uint32_t slot, IImage* img, ISampler* sampler = nullptr)
		{
			return { slot, EBindingType::COMBINED_IMAGE_SAMPLER, nullptr, img, 0, 0, sampler };
		}

		static BindingSetItem SampledImage(uint32_t slot, IImage* img)
		{
			return { slot, EBindingType::SAMPLED_IMAGE, nullptr, img, 0, 0, nullptr };
		}

		static BindingSetItem Sampler(uint32_t slot, ISampler* s)
		{
			return { slot, EBindingType::SAMPLER, nullptr, nullptr, 0, 0, s };
		}

		static BindingSetItem StorageBuffer(uint32_t slot, IBuffer* b, size_t offset = 0, size_t range = 0)
		{
			return { slot, EBindingType::STORAGE_BUFFER, b, nullptr, offset, range };
		}
	};

	struct BindingSetDesc 
	{ 
		std::vector<BindingSetItem> items; 
	};
}