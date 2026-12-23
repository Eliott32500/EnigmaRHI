#include "vulkan/include/VulkanDevice.h"
#include "vulkan/include/VulkanBuffer.h"
#include "vulkan/include/VulkanImage.h"
#include "vulkan/include/types/VulkanDeviceCapabilities.h"
#include "vulkan/include/VulkanFence.h"
#include "vulkan/include/VulkanSampler.h"
#include "vulkan/include/VulkanBindingLayout.h"
#include "vulkan/include/VulkanBindingSet.h"
#include "RHILog.h"
#include "vulkan/include/VulkanCheck.h"
#include "RHI/RHIConfig.h"
#include <set>
#include <fstream>
#include <iterator>

namespace EnigmaRHI
{
    void VulkanDevice::Create(IInstance* instance, ISurface* surface)
    {
        if (logicalDevice != VK_NULL_HANDLE)
            Destroy();

        physicalVulkanDevice.Pick(&instance->API_Vulkan(), &surface->API_Vulkan());
        CreateLogicalDevice();
        CreateAllocator(instance->API_Vulkan().GetHandle());
        CreatePipelineCache();

        capabilities.limits = Utilities::ToDeviceLimits(physicalVulkanDevice.GetLimits());
    }

    void VulkanDevice::Destroy()
    {
        if (logicalDevice == VK_NULL_HANDLE)
            return;

        FlushDeletions(true);

        for (auto& entry : samplerCache)
        {
            entry.second->Destroy(this);
            delete entry.second;
        }
        samplerCache.clear();

        if (pipelineCache != VK_NULL_HANDLE)
        {
            SavePipelineCache();
            vkDestroyPipelineCache(logicalDevice, pipelineCache, nullptr);
            pipelineCache = VK_NULL_HANDLE;
        }

        if (descriptorPool != VK_NULL_HANDLE)
        {
            vkDestroyDescriptorPool(logicalDevice, descriptorPool, nullptr);
            descriptorPool = VK_NULL_HANDLE;
        }

        if (allocator != VK_NULL_HANDLE)
        {
            vmaDestroyAllocator(allocator);
            allocator = VK_NULL_HANDLE;
        }

        vkDestroyDevice(logicalDevice, nullptr);
        logicalDevice = VK_NULL_HANDLE;
    }

    //Deffered destruction
    void VulkanDevice::Defer(std::function<void()> destroyFn)
    {
        pendingDeletions.push_back({ frameCounter, std::move(destroyFn) });
    }

    void VulkanDevice::FlushDeletions(bool all)
    {
        auto it = pendingDeletions.begin();
        while (it != pendingDeletions.end())
        {
            if (all || frameCounter - it->frame > MAX_FRAMES_IN_FLIGHT)
            {
                it->destroy();
                it = pendingDeletions.erase(it);
            }
            else
                ++it;
        }
    }

    void VulkanDevice::NextFrame()
    {
        ++frameCounter;
        FlushDeletions(false);
    }

    //Pipeline cache
    void VulkanDevice::CreatePipelineCache()
    {
        std::vector<char> data;
        if (std::ifstream file{ PIPELINE_CACHE_FILE, std::ios::binary })
            data.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());

        VkPipelineCacheCreateInfo info
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,
            .initialDataSize = data.size(),
            .pInitialData = data.empty() ? nullptr : data.data(),
        };

        VK_CHECK(vkCreatePipelineCache(logicalDevice, &info, nullptr, &pipelineCache), "Failed to create pipeline cache");
    }

    void VulkanDevice::SavePipelineCache()
    {
        size_t size = 0;
        if (vkGetPipelineCacheData(logicalDevice, pipelineCache, &size, nullptr) != VK_SUCCESS || size == 0)
            return;

        std::vector<char> data(size);
        if (vkGetPipelineCacheData(logicalDevice, pipelineCache, &size, data.data()) != VK_SUCCESS)
            return;

        if (std::ofstream file{ PIPELINE_CACHE_FILE, std::ios::binary | std::ios::trunc })
            file.write(data.data(), static_cast<std::streamsize>(size));
    }

    void VulkanDevice::CreateAllocator(VkInstance instance)
    {
        VmaVulkanFunctions functions{};
        functions.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
        functions.vkGetDeviceProcAddr = vkGetDeviceProcAddr;

        VmaAllocatorCreateInfo info{};
        info.physicalDevice = physicalVulkanDevice.GetHandle();
        info.device = logicalDevice;
        info.instance = instance;
        info.vulkanApiVersion = VK_API_VERSION_1_3;
        info.pVulkanFunctions = &functions;

        VK_CHECK(vmaCreateAllocator(&info, &allocator), "Failed to create VMA allocator");
    }

    void VulkanDevice::CreateLogicalDevice()
    {
        const QueueFamilyIndices& indices = physicalVulkanDevice.Queues();

        std::set<uint32_t> uniqueFamilies = { indices.graphicsFamily.value(), indices.presentFamily.value() };
        if (indices.computeFamily)  uniqueFamilies.insert(indices.computeFamily.value());
        if (indices.transferFamily) uniqueFamilies.insert(indices.transferFamily.value());
        std::vector<VkDeviceQueueCreateInfo> queueInfos;
        float priority = 1.0f;
        for (uint32_t family : uniqueFamilies)
        {
            VkDeviceQueueCreateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            info.queueFamilyIndex = family;
            info.queueCount = 1;
            info.pQueuePriorities = &priority;
            queueInfos.push_back(info);
        }

        VkPhysicalDeviceFeatures supported{};
        vkGetPhysicalDeviceFeatures(physicalVulkanDevice.GetHandle(), &supported);

        DeviceFeatures required = GetRequiredFeatures();
        required.fillModeNonSolid = supported.fillModeNonSolid == VK_TRUE;
        required.wideLines = supported.wideLines == VK_TRUE;
        required.depthBounds = supported.depthBounds == VK_TRUE;
        required.sampleRateShading = supported.sampleRateShading == VK_TRUE;
        required.geometryShader = supported.geometryShader == VK_TRUE;
        required.tessellationShader = supported.tessellationShader == VK_TRUE;
        required.independentBlend = supported.independentBlend == VK_TRUE;
        required.depthClamp = supported.depthClamp == VK_TRUE;

        VkPhysicalDeviceFeatures enabledFeatures{};
        enabledFeatures.samplerAnisotropy = required.samplerAnisotropy ? VK_TRUE : VK_FALSE;
        enabledFeatures.fillModeNonSolid = required.fillModeNonSolid ? VK_TRUE : VK_FALSE;
        enabledFeatures.wideLines = required.wideLines ? VK_TRUE : VK_FALSE;
        enabledFeatures.depthBounds = required.depthBounds ? VK_TRUE : VK_FALSE;
        enabledFeatures.sampleRateShading = required.sampleRateShading ? VK_TRUE : VK_FALSE;
        enabledFeatures.geometryShader = required.geometryShader ? VK_TRUE : VK_FALSE;
        enabledFeatures.tessellationShader = required.tessellationShader ? VK_TRUE : VK_FALSE;
        enabledFeatures.independentBlend = required.independentBlend ? VK_TRUE : VK_FALSE;
        enabledFeatures.depthClamp = required.depthClamp ? VK_TRUE : VK_FALSE;

        VkPhysicalDeviceMeshShaderFeaturesEXT fMesh
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT,
            .taskShader = required.taskShader ? VK_TRUE : VK_FALSE,
            .meshShader = required.meshShader ? VK_TRUE : VK_FALSE,
        };

        VkPhysicalDeviceVulkan13Features f13
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
            .pNext = &fMesh,
            .synchronization2 = required.synchronization2 ? VK_TRUE : VK_FALSE,
            .dynamicRendering = required.dynamicRendering ? VK_TRUE : VK_FALSE,
            .maintenance4 = required.maintenance4 ? VK_TRUE : VK_FALSE,
        };

        VkPhysicalDeviceVulkan12Features f12
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
            .pNext = &f13,
            .timelineSemaphore = required.timelineSemaphore ? VK_TRUE : VK_FALSE,
        };

        VkPhysicalDeviceFeatures2 features2
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &f12,
            .features = enabledFeatures,
        };

        VkDeviceCreateInfo createInfo{
            .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .pNext = &features2,
            .queueCreateInfoCount = static_cast<uint32_t>(queueInfos.size()),
            .pQueueCreateInfos = queueInfos.data(),
            .enabledExtensionCount = static_cast<uint32_t>(physicalVulkanDevice.requiredDeviceExtensions.size()),
            .ppEnabledExtensionNames = physicalVulkanDevice.requiredDeviceExtensions.data(),
            .pEnabledFeatures = nullptr,
        };

        VK_CHECK(vkCreateDevice(physicalVulkanDevice.GetHandle(), &createInfo, nullptr, &logicalDevice), "Failed to create logical device");

        capabilities.features = required;   // = ce qui est reellement active sur le device

        volkLoadDevice(logicalDevice);

        CreateDescriptorPool();

        graphicsQueue.Init(GetHandle(), indices.graphicsFamily.value(), ECommandQueueType::GRAPHICS);
        presentQueue.Init(GetHandle(), indices.presentFamily.value(), ECommandQueueType::GRAPHICS);

        hasDedicatedCompute = indices.computeFamily.has_value();
        if (hasDedicatedCompute)
            computeQueue.Init(GetHandle(), indices.computeFamily.value(), ECommandQueueType::COMPUTE, 0, true);

        hasDedicatedTransfer = indices.transferFamily.has_value();
        if (hasDedicatedTransfer)
            transferQueue.Init(GetHandle(), indices.transferFamily.value(), ECommandQueueType::TRANSFER, 0, true);

        LOG_INFO(ELogCategory::VULKAN, std::format("Queues : graphics family {}, compute {}, transfer {}",
            indices.graphicsFamily.value(),
            hasDedicatedCompute ? std::format("{} (dedicated)", indices.computeFamily.value()) : std::string("shared with graphics"),
            hasDedicatedTransfer ? std::format("{} (dedicated)", indices.transferFamily.value()) : std::string("shared with graphics")));
    }

    IBuffer* VulkanDevice::CreateBuffer(const BufferDesc& desc)
    {
        IBuffer* buffer = new VulkanBuffer();
        buffer->Create(this, desc);
        return buffer;
    }

    IBuffer* VulkanDevice::CreateBufferWithData(ICommandPool* commandPool, const BufferDesc& desc, const void* data)
    {
        if (!data)
            LOG_FATAL(ELogCategory::VULKAN, "CreateBufferWithData : data is null");

        BufferDesc stagingDesc{ .size = desc.size, .usage = EBufferUsage::TRANSFER_SRC, .access = EMemoryAccess::CPU_TO_GPU };
        IBuffer* staging = CreateBuffer(stagingDesc);
        staging->Write(this, data, desc.size);

        BufferDesc dstDesc = desc;
        dstDesc.usage = desc.usage | EBufferUsage::TRANSFER_DST;
        dstDesc.access = EMemoryAccess::GPU_ONLY;
        IBuffer* dst = CreateBuffer(dstDesc);

        staging->API_Vulkan().CopyTo(this, &commandPool->API_Vulkan(), dst->API_Vulkan(), desc.size);

        staging->Destroy(this);
        delete staging;
        return dst;
    }

    void VulkanDevice::DeleteBuffer(IBuffer* buffer)
    {
        Defer([this, buffer] { buffer->Destroy(this); delete buffer; });
    }

    IImage* VulkanDevice::CreateImage(ImageDesc& imageDesc)
    {
        IImage* image = new VulkanImage();
        image->Create(this, imageDesc);
        return image;
    }

    IImage* VulkanDevice::CreateImageWithData(ICommandPool* commandPool, const ImageDesc& desc, const void* data)
    {
        if (!data)
            LOG_FATAL(ELogCategory::VULKAN, "CreateImageWithData : data is null");

        ImageDesc d = desc;
        d.usage |= EImageUsage::SAMPLED | EImageUsage::TRANSFER_DST;

        if (d.mipLevels > 1)
        {
            //Mipmaps are generated with vkCmdBlitImage : if the format cannot be blitted/filtered -> keep a single level
            VkFormatProperties props;
            vkGetPhysicalDeviceFormatProperties(physicalVulkanDevice.GetHandle(), Utilities::ToVulkanFormat(d.format), &props);

            constexpr VkFormatFeatureFlags needed = VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT
                | VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT;

            if ((props.optimalTilingFeatures & needed) != needed)
            {
                LOG_WARNING(ELogCategory::VULKAN, "Image format does not support linear blitting : mipmaps disabled for this image");
                d.mipLevels = 1;
            }
            else
                d.usage |= EImageUsage::TRANSFER_SRC;
        }

        VulkanImage* image = new VulkanImage();
        image->Create(this, d);
        image->UploadData(this, &commandPool->API_Vulkan(), d, data);
        return image;
    }

    void VulkanDevice::DeleteImage(IImage* image)
    {
        Defer([this, image] { image->Destroy(this); delete image; });
    }

    VkSampler VulkanDevice::GetCachedSampler(const SamplerDesc& desc)
    {
        for (auto& entry : samplerCache)
        {
            if (entry.first == desc)
                return entry.second->API_Vulkan().GetHandle();
        }

        ISampler* sampler = new VulkanSampler();
        sampler->Create(this, desc);
        samplerCache.emplace_back(desc, sampler);
        return sampler->API_Vulkan().GetHandle();
    }

    ISampler* VulkanDevice::CreateSampler(const SamplerDesc& desc)
    {
        ISampler* sampler = new VulkanSampler();
        sampler->Create(this, desc);
        return sampler;
    }

    void VulkanDevice::DeleteSampler(ISampler* sampler)
    {
        Defer([this, sampler] { sampler->Destroy(this); delete sampler; });
    }

    IFence* VulkanDevice::CreateFence(bool signaled)
    {
        IFence* fence = new VulkanFence();
        fence->Create(this, signaled);
        return fence;
    }

    void VulkanDevice::DeleteFence(IFence* fence)
    {
        fence->Destroy(this);
        delete fence;
    }

    void VulkanDevice::CreateDescriptorPool()
    {
        VkDescriptorPoolSize sizes[] = {
            { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         1024 },
            { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,          256 },
            { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1024 },
            { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,           1024 },
            { VK_DESCRIPTOR_TYPE_SAMPLER,                  256 },
        };

        VkDescriptorPoolCreateInfo info
        {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
            .maxSets = 1024,
            .poolSizeCount = static_cast<uint32_t>(std::size(sizes)),
            .pPoolSizes = sizes,
        };

        VK_CHECK(vkCreateDescriptorPool(logicalDevice, &info, nullptr, &descriptorPool), "Failed to create descriptor pool");
    }

    IBindingLayout* VulkanDevice::CreateBindingLayout(const BindingLayoutDesc& desc)
    {
        IBindingLayout* l = new VulkanBindingLayout();
        l->Create(this, desc);
        return l;
    }
    void VulkanDevice::DeleteBindingLayout(IBindingLayout* l) { l->Destroy(this); delete l; }

    IBindingSet* VulkanDevice::CreateBindingSet(IBindingLayout* layout, const BindingSetDesc& desc)
    {
        IBindingSet* s = new VulkanBindingSet();
        s->Create(this, layout, desc);
        return s;
    }

    void VulkanDevice::DeleteBindingSet(IBindingSet* s)
    {
        Defer([this, s] { s->Destroy(this); delete s; });
    }

    VulkanQueue& VulkanDevice::GetVulkanQueue(ECommandQueueType type)
    {
        switch (type)
        {
        case ECommandQueueType::COMPUTE:
            return hasDedicatedCompute ? computeQueue : graphicsQueue;
        case ECommandQueueType::TRANSFER:
            return hasDedicatedTransfer ? transferQueue : graphicsQueue;
        case ECommandQueueType::GRAPHICS:
        default:
            return graphicsQueue;
        }
    }

    IQueue& VulkanDevice::GetQueue(ECommandQueueType type)
    {
        return GetVulkanQueue(type);
    }

    void VulkanDevice::WaitIdle()
    {
        VK_CHECK(vkDeviceWaitIdle(logicalDevice), "vkDeviceWaitIdle failed");
    }
}