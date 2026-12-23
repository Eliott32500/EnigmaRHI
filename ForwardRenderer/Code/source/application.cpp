#include "../include/application.h"
#include <thread>
#include "RHI/IGraphicsPipeline.h"
#include "RHILog.h"

void Application::Run()
{
	window = new Window();
	window->Create(WIDTH, HEIGHT, "EnigmaRHI");

	InitAPI();
	MainLoop();
	CleanUp();
}

void Application::InitAPI()
{
	renderer = new Renderer();

	uint32_t glfwExtensionCount = 0;
	const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);;

	EnigmaRHI::InstanceCreateInfo instanceInfo
	{
		.extensions = std::vector<const char*>(glfwExtensions, glfwExtensions + glfwExtensionCount),
		.applicationName = "EnigmaRHI",
		.engineName = "EnigmaEngine",
		.applicationVersion = 1,
		.engineVersion = 1,
	};

	EnigmaRHI::WindowInfo windowInfo
	{
		.nativeInstance = GetModuleHandle(nullptr),
		.nativeWindow = glfwGetWin32Window(window->GetHandle())
	};

	renderer->InitRHI(instanceInfo, windowInfo, WIDTH, HEIGHT);
	renderer->CreateRendererData();

	imgui = new ImguiImplVulkan();
	imgui->InitImGui(window, renderer->GetDevice(), renderer->GetInstance(), renderer->GetSwapChain());

	EnigmaRHI::Extent2D extent = renderer->GetSwapChainExtent();
	cam = new Camera(extent.width, extent.height);
	cam->CreateCameraDataBuffer(renderer->GetDevice());

	renderObjets.push_back(CreateObject(MODEL_PATH, TEXTURE_PATH, glm::vec3(0.f, 0.f, 0.f), 90.f, glm::vec3(1.f, 1.f, 1.f)));
	renderObjets.push_back(CreateObject(MODEL_PATH2, TEXTURE_PATH2, glm::vec3(5.f, 0.f, 1.f), 0.f, glm::vec3(0.5f, 0.5f, 0.5f)));
}


void Application::DrawFrame()
{
	renderer->BeginFrame();
	if (!renderer->AquireNextFrame())
	{
		ResizeSwapChain();
		return;
	}

	uint32_t frame = renderer->GetCurrentFrame();
	EnigmaRHI::ICommandBuffer* cmd = renderer->GetCommandPool()->GetCommandBuffer(frame);
	EnigmaRHI::Extent2D extent = renderer->GetSwapChainExtent();
	EnigmaRHI::IDevice* device = renderer->GetDevice();

	renderer->InitFrame(cmd, extent);
	imgui->NewFrame();

	cam->UpdateCameraDataBuffer(device, frame, extent, window->GetHandle());

	for (int i = 0; i < renderObjets.size(); i++)
	{
		renderObjets[i]->model->UpdateDataBuffer(device, frame, renderObjets[i]->T, renderObjets[i]->R, renderObjets[i]->S);
	}

	for (int i = 0; i < renderObjets.size(); i++)
	{
		cmd->BindBindingSet(renderer->GetPipeline(), renderObjets[i]->frameSets[frame]);
		renderObjets[i]->model->Render(cmd);
	}

	imgui->RenderDemoScene(cmd);

	EnigmaRHI::IQueue& queue = device->GetQueue(EnigmaRHI::ECommandQueueType::GRAPHICS);
	renderer->EndFrame(cmd, queue);
	if (!renderer->PresentFrame(queue))
		ResizeSwapChain();
	renderer->NextFrame();
}

void Application::ResizeSwapChain()
{
	int w = 0, h = 0;
	glfwGetFramebufferSize(window->GetHandle(), &w, &h);
    while ((w == 0 || h == 0) && !glfwWindowShouldClose(window->GetHandle())) 
	{
        glfwGetFramebufferSize(window->GetHandle(), &w, &h);
        glfwWaitEvents();
    }
    if (glfwWindowShouldClose(window->GetHandle()))
        return;

	renderer->Resize(EnigmaRHI::Extent2D{ (uint32_t)w, (uint32_t)h });
}

RenderObject* Application::CreateObject(const char* modelPath, const char* texturePath, glm::vec3 translate, float rotate, glm::vec3 scale)
{
	RenderObject* obj = new RenderObject();

	TextureLoadOptions opts;
	opts.colorSpace = ETextureColorSpace::SRGB;   // Linear pour normal/roughness/metallic...

	TextureData tex = LoadTexture(texturePath, opts);

	if (!tex.IsValid())
		return obj;

	EnigmaRHI::SamplerDesc sampler
	{
		.minFilter = EnigmaRHI::EFilter::LINEAR,
		.magFilter = EnigmaRHI::EFilter::LINEAR,
		.mipMapMode = EnigmaRHI::EMipmapMode::LINEAR,
		.wrapU = EnigmaRHI::EWrappingMode::CLAMP_TO_BORDER,
		.wrapV = EnigmaRHI::EWrappingMode::CLAMP_TO_BORDER,
		.wrapW = EnigmaRHI::EWrappingMode::CLAMP_TO_BORDER,
		.borderColor = EnigmaRHI::EBorderColor::OPAQUE_INT_BLACK,
		.maxAnisotropy = 1.0f,
		.compareEnable = false,
		.compareOp = EnigmaRHI::ECompareOp::ALWAYS,
	};

	EnigmaRHI::ImageDesc imageDesc
	{
		.type = EnigmaRHI::EImageType::TYPE_2D,
		.viewType = EnigmaRHI::EImageViewType::VIEW_2D,
		.format = tex.format,
		.usage = EnigmaRHI::EImageUsage::SAMPLED | EnigmaRHI::EImageUsage::TRANSFER_DST | EnigmaRHI::EImageUsage::TRANSFER_SRC,
		.sampler = sampler,
		.extent = {tex.width, tex.height, 1},
		.mipLevels = tex.mipLevels,
	};

	obj->texture = renderer->GetDevice()->CreateImageWithData(renderer->GetCommandPool(), imageDesc, tex.pixels);

	obj->model = new Model();
	obj->model->LoadModel(modelPath);
	obj->model->Create(renderer->GetDevice(), renderer->GetCommandPool());

	for (size_t i = 0; i < EnigmaRHI::MAX_FRAMES_IN_FLIGHT; i++)
	{
		EnigmaRHI::BindingSetDesc setDesc;

		setDesc.items =
		{
			EnigmaRHI::BindingSetItem::UniformBuffer(0, cam->GetCameraDataBuffers()[i]),
			EnigmaRHI::BindingSetItem::UniformBuffer(1, obj->model->GetModelBuffers()[i]),
			EnigmaRHI::BindingSetItem::Texture(2, obj->texture),
		};

		obj->frameSets[i] = renderer->GetDevice()->CreateBindingSet(renderer->GetBindingLayout(), setDesc);
	}

	obj->T = glm::translate(glm::mat4(1.0f), translate);
	obj->R = glm::rotate(glm::mat4(1.0f), glm::radians(rotate), glm::vec3(0.0f, 0.0f, 1.0f));
	obj->S = glm::scale(glm::mat4(1.0f), scale);

	return obj;
}

void Application::MainLoop()
{
	while (!glfwWindowShouldClose(window->GetHandle()))
	{
		glfwPollEvents();
		DrawFrame();
	}

	renderer->GetDevice()->WaitIdle();
}


void Application::CleanUp()
{
	for (RenderObject* o : renderObjets)
	{
		for (auto b : o->frameSets)
		{
			renderer->GetDevice()->DeleteBindingSet(b);
		}

		renderer->GetDevice()->DeleteImage(o->texture);
		o->model->Destroy(renderer->GetDevice());
		delete o->model;
	}


	cam->Destroy(renderer->GetDevice());
	delete cam;

	imgui->Destroy();
	delete imgui;
	imgui = nullptr;

	renderer->DestroyRenderer();

	window->Destroy();
	delete window;
}