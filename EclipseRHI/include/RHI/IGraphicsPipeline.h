#pragma once

#include <iostream>
#include <array>
#include <span>
#include "RHI/IDevice.h"
#include "RHI/PipelineStates.h"
#include "RHI/IShader.h"
#include "RHI/IPipeline.h"

namespace EnigmaRHI
{
	class VulkanGraphicsPipeline;

	struct GraphicsPipelineDesc
	{
		std::vector<EDynamicState> dynamicStates = { EDynamicState::VIEWPORT, EDynamicState::SCISSOR };

		std::vector<VertexBindingDesc> vertexBindings;
		std::vector<VertexAttributeDesc> vertexAttributes;

		ETopologyMode topologyMode = ETopologyMode::TRIANGLE_LIST;

		RasterizerPipelineState rasterizerState;

		MultisamplePipelineState multisampleState;

		//One for each color attachment used.
		std::vector<ColorBlendAttachmentState> blendStates;

		//Formats of the attachments this pipeline renders into
		std::vector<EImageFormat> colorFormats;
		//depthFormat : EImageFormat::UNDEFINED = no depth/stencil attachment
		//The stencil attachment format is deduced from it
		EImageFormat depthFormat = EImageFormat::UNDEFINED;

		DepthStencilPipelineState depthStencilState;

		uint32_t viewportCount = 1;
		uint32_t scissorCount = 1;

		bool primitiveRestartEnable = false;

		uint32_t patchControlPoints = 3;

		std::array<float, 4> blendConstants{ 0.f, 0.f, 0.f, 0.f };

		std::vector<PushConstantRange> pushConstants;
	};

	class IGraphicsPipeline : public IPipeline
	{
	public:

		virtual ~IGraphicsPipeline() = default;
		virtual void Create(const GraphicsPipelineDesc& gp, const Shader& shader, IDevice* device, std::span<IBindingLayout* const> layouts) = 0;

		void Create(const GraphicsPipelineDesc& gp, const Shader& shader, IDevice* device, IBindingLayout* const layout)
		{
			IBindingLayout* const layouts[] = { layout };

			Create(gp, shader, device, layouts);
		}

		virtual void Destroy(IDevice* device) = 0;
	};
}
