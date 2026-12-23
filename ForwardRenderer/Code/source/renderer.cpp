#include "renderer.h"
#include "Vertex.h"
#include "RHILog.h"
#include "ImguiImplVulkan.h"

void Renderer::InitRHI(EnigmaRHI::InstanceCreateInfo instanceInfo, EnigmaRHI::WindowInfo windowInfo, const uint32_t WIDTH, const uint32_t HEIGHT)
{
	rhi = EnigmaRHI::IRenderInterface::CreateRenderInterface(EnigmaRHI::ERenderAPI::Vulkan);
	instance = rhi->InstantiateInstance();
	device = rhi->InstantiateDevice();
	swapChain = rhi->InstantiateSwapChain();
	surface = rhi->InstantiateSurface();

	instance->Create(instanceInfo);
	surface->Create(instance, windowInfo);
	device->Create(instance, surface);
	swapChain->Create(device, surface, EnigmaRHI::Extent2D{ WIDTH, HEIGHT });
}

void Renderer::CreateRendererData()
{
	commandPool = rhi->InstantiateCommandPool();
	pipeline = rhi->InstantiateGraphicsPipeline();
	vertShader = rhi->InstantiateShaderModule();
	fragShader = rhi->InstantiateShaderModule();

	commandPool->Create(device);
	EnigmaRHI::BindingLayoutDesc layoutDesc;
	layoutDesc.items =
	{
		{ 0,  EnigmaRHI::EBindingType::UNIFORM_BUFFER,           EnigmaRHI::EShaderType::VERTEX },
		{ 1,  EnigmaRHI::EBindingType::UNIFORM_BUFFER,           EnigmaRHI::EShaderType::VERTEX },
		{ 2,  EnigmaRHI::EBindingType::COMBINED_IMAGE_SAMPLER,   EnigmaRHI::EShaderType::FRAGMENT },
	};
	bindingLayout = device->CreateBindingLayout(layoutDesc);

	vertShader->Create(device, "Assets/Shaders/vert.spv");
	fragShader->Create(device, "Assets/Shaders/frag.spv");

	EnigmaRHI::VertexBindingDesc vBinding
	{
		.binding = 0,
		.stride = sizeof(Vertex),
		.inputRate = EnigmaRHI::EVertexInputRate::PER_VERTEX
	};

	std::vector<EnigmaRHI::VertexAttributeDesc> vAttributes;

	vAttributes.push_back(EnigmaRHI::VertexAttributeDesc{ .location = 0, .binding = 0, .format = EnigmaRHI::EVertexFormat::FLOAT3, .offset = offsetof(Vertex, pos) });
	vAttributes.push_back(EnigmaRHI::VertexAttributeDesc{ .location = 1, .binding = 0, .format = EnigmaRHI::EVertexFormat::FLOAT3, .offset = offsetof(Vertex, color) });
	vAttributes.push_back(EnigmaRHI::VertexAttributeDesc{ .location = 2, .binding = 0, .format = EnigmaRHI::EVertexFormat::FLOAT2, .offset = offsetof(Vertex, texCoord) });

	EnigmaRHI::GraphicsPipelineDesc gp
	{
		.vertexBindings = {vBinding},
		.vertexAttributes = vAttributes,
		.blendStates = {EnigmaRHI::ColorBlendAttachmentState{}},
		.colorFormats = { swapChain->GetSwapChainImageFormat() },
		.depthFormat = device->FindDepthFormat(),
	};

	EnigmaRHI::Shader shader
	{
		.vertShader = vertShader,
		.fragShader = fragShader,
	};

	pipeline->Create(gp, shader, device, bindingLayout);

	for (int i = 0; i < frameFences.size(); i++)
	{
		frameFences[i] = device->CreateFence(true);
	}

	CreateDepthImage();
}

void Renderer::CreateDepthImage()
{
	if (depthImage)
	{
		device->DeleteImage(depthImage);
		depthImage = nullptr;
	}

	EnigmaRHI::ImageDesc depthDesc
	{
		.type = EnigmaRHI::EImageType::TYPE_2D,
		.viewType = EnigmaRHI::EImageViewType::VIEW_2D,
		.format = device->FindDepthFormat(),
		.usage = EnigmaRHI::EImageUsage::DEPTH_STENCIL_ATTACHMENT,
		.extent = swapChain->GetSwapChainExtent(),
		.mipLevels = 1,
	};
	depthImage = device->CreateImage(depthDesc);
}

void Renderer::DestroyRenderer()
{
	for (auto* fence : frameFences)
		device->DeleteFence(fence);

	device->DeleteBindingLayout(bindingLayout);

	device->DeleteImage(depthImage);

	pipeline->Destroy(device);
	swapChain->Destroy(device);
	commandPool->Destroy(device);
	fragShader->Destroy(device);
	vertShader->Destroy(device);
	device->Destroy();
	surface->Destroy(instance);
	instance->Destroy();

	rhi->DeleteSwapChain(swapChain);
	rhi->DeleteShaderModule(fragShader);
	rhi->DeleteShaderModule(vertShader);
	rhi->DeletePipeline(pipeline);

	rhi->DeleteCommandPool(commandPool);
	rhi->DeleteDevice(device);
	rhi->DeleteSurface(surface);
	rhi->DeleteInstance(instance);

	delete rhi;
}

void Renderer::BeginFrame()
{

	if (!frameFences[frame]->Wait(device))
		LOG_FATAL(ELogCategory::VULKAN, "Failed to wait for fence!");
}

bool Renderer::AquireNextFrame()
{
	if (swapChain->Acquire(device, frame) == EnigmaRHI::EAcquireResult::OUT_OF_DATE)
		return false;

	frameFences[frame]->Reset(device);
	return true;
}

void Renderer::InitFrame(EnigmaRHI::ICommandBuffer* cmd, EnigmaRHI::Extent2D extent)
{
	cmd->Begin();

	EnigmaRHI::Viewport viewport
	{
		.x = 0.0f,
		.y = 0.0f,
		.width = (float)extent.width,
		.height = (float)extent.height,
		.minDepth = 0.0f,
		.maxDepth = 1.0f,
	};

	EnigmaRHI::Rect2D scissor
	{
		.offset = { 0, 0 },
		.extent = extent,
	};

	EnigmaRHI::RenderingAttachment attachement
	{
		.image = swapChain->GetCurrentImage(),
		.clearColor = {0, 0, 0, 0},
	};

	EnigmaRHI::RenderingAttachment depthAttachment
	{
		.image = depthImage,
		.imageLayout = EnigmaRHI::EImageLayout::DEPTH_ATTACHMENT_OPTIMAL,
		.loadOp = EnigmaRHI::ELoadOp::CLEAR,
		.storeOp = EnigmaRHI::EStoreOp::DONT_CARE,
		.clearDepth = 1.0f,
	};

	EnigmaRHI::RenderingInfo info
	{
		.renderArea = {.offset = {0, 0}, .extent = extent},
		.colorAttachments = {attachement},
		.depthAttachment = &depthAttachment,
	};

	cmd->TransitionImage(swapChain->GetCurrentImage(), EnigmaRHI::EImageLayout::COLOR_ATTACHMENT_OPTIMAL);
	cmd->TransitionImage(depthImage, EnigmaRHI::EImageLayout::DEPTH_STENCIL_ATTACHMENT_OPTIMAL);

	cmd->BeginRendering(info);
	cmd->BindPipeline(pipeline);
	cmd->SetViewport(viewport);
	cmd->SetScissor(scissor);
}

void Renderer::Resize(EnigmaRHI::Extent2D extent)
{
	swapChain->Resize(device, surface, extent);
	CreateDepthImage();
}

void Renderer::EndFrame(EnigmaRHI::ICommandBuffer* cmd, EnigmaRHI::IQueue& queue)
{
	cmd->EndRendering();

	cmd->TransitionImage(swapChain->GetCurrentImage(), EnigmaRHI::EImageLayout::PRESENT_SRC);

	cmd->End();

	queue.Submit(cmd, swapChain, frameFences[frame]);
}

bool Renderer::PresentFrame(EnigmaRHI::IQueue& queue)
{
	return swapChain->Present(device, &queue) == EnigmaRHI::EPresentResult::SUCCESS;
}

void Renderer::NextFrame()
{
	frame = (frame + 1) % EnigmaRHI::MAX_FRAMES_IN_FLIGHT;
	device->NextFrame();
}
