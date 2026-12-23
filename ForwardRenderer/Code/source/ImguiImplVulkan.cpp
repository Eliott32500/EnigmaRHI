#include "ImguiImplVulkan.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"
#include "vulkan/include/VulkanDevice.h"
#include "vulkan/include/VulkanCommandBuffer.h"
#include "vulkan/include/VulkanSwapChain.h"
#include "vulkan/include/types/VulkanImageTypes.h"

void ImguiImplVulkan::InitImGui(Window* window, EnigmaRHI::IDevice* device, EnigmaRHI::IInstance* instance, EnigmaRHI::ISwapChain* swapchain)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForVulkan(window->GetHandle(), true);

    auto& vkDevice = device->API_Vulkan();

    auto& graphicsQueue =
        device->GetQueue(EnigmaRHI::ECommandQueueType::GRAPHICS);

    ImGui_ImplVulkan_InitInfo initInfo{};

    initInfo.ApiVersion = VK_API_VERSION_1_3;

    initInfo.Instance = instance->API_Vulkan().GetHandle();
    initInfo.PhysicalDevice = vkDevice.GetPhysicalDevice().GetHandle();
    initInfo.Device = vkDevice.GetHandle();

    initInfo.QueueFamily = graphicsQueue.FamilyIndex();
    initInfo.Queue = graphicsQueue.API_Vulkan().GetHandle();

    // Descriptor pool
    initInfo.DescriptorPoolSize = 1000;

    // Swapchain
    initInfo.MinImageCount = swapchain->API_Vulkan().GetMinImageCount();
    initInfo.ImageCount = swapchain->API_Vulkan().GetImageCount();

    // Dynamic Rendering
    initInfo.UseDynamicRendering = true;

    initInfo.PipelineInfoMain.MSAASamples =
        VK_SAMPLE_COUNT_1_BIT;

    initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

    const VkFormat colorFormat = EnigmaRHI::Utilities::ToVulkanFormat(swapchain->GetSwapChainImageFormat());

    initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;

    initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &colorFormat;

    const EnigmaRHI::EImageFormat rhiDepthFormat = device->FindDepthFormat();
    const VkFormat depthFormat = EnigmaRHI::Utilities::ToVulkanFormat(rhiDepthFormat);

    initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.depthAttachmentFormat = depthFormat;

    if (EnigmaRHI::Utilities::HasStencilComponent(rhiDepthFormat))
        initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.stencilAttachmentFormat = depthFormat;

    ImGui_ImplVulkan_Init(&initInfo);
}

void ImguiImplVulkan::NewFrame()
{
	ImGui_ImplVulkan_NewFrame();
	ImGui_ImplGlfw_NewFrame();

	ImGui::NewFrame();
}

void ImguiImplVulkan::RenderDemoScene(EnigmaRHI::ICommandBuffer* cmd)
{
	ImGui::ShowDemoWindow();

	ImGui::Render();

	ImGui_ImplVulkan_RenderDrawData(
		ImGui::GetDrawData(),
		cmd->API_Vulkan().GetHandle()
	);
}

void ImguiImplVulkan::Destroy()
{
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();

    ImGui::DestroyContext();
}