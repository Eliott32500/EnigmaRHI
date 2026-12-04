#pragma once

#include "RHI/types/ImageTypes.h"
#include "RHI/types/DepthStencilTypes.h"

namespace EnigmaRHI
{
	struct SamplerDesc
	{
		EFilter minFilter = EFilter::LINEAR;
		EFilter magFilter = EFilter::LINEAR;
		EMipmapMode mipMapMode = EMipmapMode::LINEAR;
		EWrappingMode wrapU = EWrappingMode::REPEAT;
		EWrappingMode wrapV = EWrappingMode::REPEAT;
		EWrappingMode wrapW = EWrappingMode::REPEAT;
		EBorderColor borderColor = EBorderColor::OPAQUE_INT_BLACK;

		float mipLodBias = 0.0f;
		float minLod = 0.0f;
		float maxLod = 1000.0F;

		// 0 disable / 1 maxAnisotropy available / 2, 4, 8 ... override value ( clamp to max available )
		float maxAnisotropy = 1.0f;

		bool compareEnable = false;
		ECompareOp compareOp = ECompareOp::ALWAYS;

		bool operator==(const SamplerDesc&) const = default;
	};
};