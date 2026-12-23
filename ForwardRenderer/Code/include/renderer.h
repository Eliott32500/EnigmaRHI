#pragma once

#include "RHI/IRenderInterface.h"
#include "RHI/IDevice.h"
#include "RHI/RHIConfig.h"

class Renderer
{
public:

	void InitRHI(EnigmaRHI::InstanceCreateInfo instanceInfo, EnigmaRHI::WindowInfo windowInfo, const uint32_t WIDTH, const uint32_t HEIGHT);
	void CreateRendererData();
	void DestroyRenderer();
	void BeginFrame();
	bool AquireNextFrame();
	void InitFrame(EnigmaRHI::ICommandBuffer* cmd, EnigmaRHI::Extent2D extent);
	void EndFrame(EnigmaRHI::ICommandBuffer* cmd, EnigmaRHI::IQueue& queue);
	bool PresentFrame(EnigmaRHI::IQueue& queue);
	void NextFrame();

	void Resize(EnigmaRHI::Extent2D extent);

	EnigmaRHI::IGraphicsPipeline* GetPipeline() const { return pipeline; }
	EnigmaRHI::ICommandPool* GetCommandPool() const { return commandPool; }
	EnigmaRHI::Extent2D GetSwapChainExtent() const { return swapChain->GetSwapChainExtent(); }
	EnigmaRHI::IDevice* GetDevice() const { return device; };
	EnigmaRHI::IInstance* GetInstance() const { return instance; }
	EnigmaRHI::ISwapChain* GetSwapChain() const { return swapChain; }
	EnigmaRHI::IBindingLayout* GetBindingLayout() const { return bindingLayout; }
	uint32_t GetCurrentFrame() const { return frame; }

private:

	void CreateDepthImage();
	
	// RHI Objects
	EnigmaRHI::IRenderInterface* rhi = nullptr;
	EnigmaRHI::IInstance* instance = nullptr;
	EnigmaRHI::IDevice* device = nullptr;
	EnigmaRHI::ISwapChain* swapChain = nullptr;
	EnigmaRHI::ISurface* surface = nullptr;

	// Frame Objects
	EnigmaRHI::IImage* depthImage = nullptr;
	EnigmaRHI::ICommandPool* commandPool = nullptr;
	EnigmaRHI::IBindingLayout* bindingLayout = nullptr;
	EnigmaRHI::IDescriptor* descriptor = nullptr;
	EnigmaRHI::IGraphicsPipeline* pipeline = nullptr;
	EnigmaRHI::IShaderModule* vertShader = nullptr;
	EnigmaRHI::IShaderModule* fragShader = nullptr;

	std::array<EnigmaRHI::IFence*, EnigmaRHI::MAX_FRAMES_IN_FLIGHT> frameFences;

	uint32_t frame = 0;
};