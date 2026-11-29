#pragma once
#include "RHI/IBuffer.h"
#include "RHI/ICommandBuffer.h"
#include "RHI/ICommandPool.h"
#include "RHI/IDevice.h"
#include "RHI/IImage.h"
#include "RHI/IInstance.h"
#include "RHI/IGraphicsPipeline.h"
#include "RHI/IComputePipeline.h"
#include "RHI/IShaderModule.h"
#include "RHI/ISurface.h"
#include "RHI/ISwapChain.h"


namespace EnigmaRHI
{
	class VulkanRenderInterface;

	enum ERenderAPI
	{
		Vulkan,
		DirectX,
		Metal,
	};

	class IRenderInterface
	{
	public:

		virtual ~IRenderInterface() = default;

		static IRenderInterface* CreateRenderInterface(ERenderAPI api);

		virtual ICommandBuffer* InstantiateCommandBuffer() = 0;
		virtual void DeleteCommandBuffer(ICommandBuffer* commandBuffer) { delete commandBuffer; }

		virtual ICommandPool* InstantiateCommandPool() = 0;
		virtual void DeleteCommandPool(ICommandPool* commandPool) { delete commandPool; }

		virtual IDevice* InstantiateDevice() = 0;
		virtual void DeleteDevice(IDevice* device) { delete device; }

		virtual IInstance* InstantiateInstance() = 0;
		virtual void DeleteInstance(IInstance* instance) { delete instance; }

		virtual IGraphicsPipeline* InstantiateGraphicsPipeline() = 0;
		virtual void DeletePipeline(IGraphicsPipeline* pipeline) { delete pipeline; }

		virtual IComputePipeline* InstantiateComputePipeline() = 0;
		virtual void DeleteComputePipeline(IComputePipeline* pipeline) { delete pipeline; }

		virtual IShaderModule* InstantiateShaderModule() = 0;
		virtual void DeleteShaderModule(IShaderModule* shaderModule) { delete shaderModule; }

		virtual ISurface* InstantiateSurface() = 0;
		virtual void DeleteSurface(ISurface* surface) { delete surface; }

		virtual ISwapChain* InstantiateSwapChain() = 0;
		virtual void DeleteSwapChain(ISwapChain* swapChain) { delete swapChain; }
	};
}

