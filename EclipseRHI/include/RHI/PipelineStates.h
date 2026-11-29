#pragma once

#include "RHI/types/RasterizationTypes.h"
#include "RHI/types/BlendTypes.h"
#include "RHI/types/RenderTypes.h"
#include "RHI/types/DepthStencilTypes.h"
#include "RHI/types/PipelineDynamicState.h"
#include "RHI/types/VertexInputTypes.h"
#include <vector>
#include <cstdint>

namespace EnigmaRHI
{
	struct RasterizerPipelineState
	{
		EPolygonMode polygonMode = EPolygonMode::FILL;
		ECullMode cullMode = ECullMode::BACK;
		EFrontFaceMode frontFaceMode = EFrontFaceMode::COUNTER_CLOCKWISE;

		//Bias
		bool depthBiasEnable = false;
		float depthBiasConstantFactor = 0.0f;
		float depthBiasClamp = 0.0f;
		float depthBiasSlopeFactor = 0.0f;

		float lineWidth = 1.f;

		bool depthClampEnable = false;
		bool rasterizerDiscardEnable = false;
	};

	struct ColorBlendAttachmentState
	{
		bool blendEnable = true;

		EBlendFactor srcColorBlendFactor = EBlendFactor::SRC_ALPHA;
		EBlendFactor dstColorBlendFactor = EBlendFactor::ONE_MINUS_SRC_ALPHA;
		EBlendOp colorBlendOp = EBlendOp::ADD;
		EBlendFactor srcAlphaBlendFactor = EBlendFactor::ONE;
		EBlendFactor dstAlphaBlendFactor = EBlendFactor::ZERO;
		EBlendOp alphaBlendOp = EBlendOp::ADD;

		EColorMask colorMask = EColorMask::COLOR_ALL;
	};

	struct StencilOpState
	{
		EStencilOp failOp = EStencilOp::KEEP;
		EStencilOp passOp = EStencilOp::KEEP;
		EStencilOp depthFailOp = EStencilOp::KEEP;
		ECompareOp compareOp = ECompareOp::ALWAYS;
		uint32_t compareMask = 0xFF;
		uint32_t writeMask = 0xFF;
		uint32_t reference = 0;
	};

	struct DepthStencilPipelineState
	{
		bool depthTestEnable = true;
		bool depthWriteEnable = true;
		ECompareOp depthCompareOp = ECompareOp::LESS;
		bool depthBoundsTestEnable = false;
		bool stencilTestEnable = false;

		StencilOpState front;
		StencilOpState back;

		float minDepthBounds = 0.0f;
		float maxDepthBounds = 1.0f;
	};

	struct MultisamplePipelineState
	{
		uint32_t sampleCount = 1;
		bool sampleShadingEnable = false;
		float minSampleShading = 1.0f;
		bool alphaToCoverageEnable = false;
		bool alphaToOneEnable = false;
	};

}