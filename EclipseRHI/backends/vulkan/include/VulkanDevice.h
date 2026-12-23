#pragma once
#include "VulkanPhysicalDevice.h"
#include "RHI/IDevice.h"
#include "VulkanInstance.h"
#include "VulkanSurface.h"
#include "types/VulkanImageTypes.h"
#include "VulkanQueue.h"
#include "volk.h"
#include "vk_mem_alloc.h"
#include <functional>
#include <vector>
#include <utility>

namespace EnigmaRHI
{
    class VulkanDevice : public IDevice
    {
    public:
        VulkanDevice() = default;

        void Create(IInstance* instance, ISurface* surface) override;
        void Destroy() override;
        void WaitIdle() override;
        void NextFrame() override;

        IBuffer* CreateBuffer(const BufferDesc& desc) override;
        IBuffer* CreateBufferWithData(ICommandPool* commandPool, const BufferDesc& desc, const void* data);
        void DeleteBuffer(IBuffer* buffer) override;
        IImage* CreateImage(ImageDesc& desc) override;
        IImage* CreateImageWithData(ICommandPool* commandPool, const ImageDesc& desc, const void* data) override;
        void DeleteImage(IImage* image) override;
        ISampler* CreateSampler(const SamplerDesc& desc) override;
        void DeleteSampler(ISampler* sampler) override;
        IFence* CreateFence(bool signaled = false) override;
        void DeleteFence(IFence* fence) override;
        IBindingLayout* CreateBindingLayout(const BindingLayoutDesc& desc) override;
        void DeleteBindingLayout(IBindingLayout* layout) override;
        IBindingSet* CreateBindingSet(IBindingLayout* layout, const BindingSetDesc& desc) override;
        void DeleteBindingSet(IBindingSet* set) override;
        VkDescriptorPool GetDescriptorPool() const { return descriptorPool; }
        VmaAllocator GetAllocator() const { return allocator; }

        VkSampler GetCachedSampler(const SamplerDesc& desc);
        VkPipelineCache GetPipelineCache() const { return pipelineCache; }

        EImageFormat FindDepthFormat() override { return physicalVulkanDevice.FindDepthFormat(); }

        IQueue& GetQueue(ECommandQueueType type) override;

        VulkanDevice& API_Vulkan() override { return *this; }

        // Vulkan access
        VkDevice GetHandle() const { return logicalDevice; }
        const VulkanPhysicalDevice& GetPhysicalDevice() const { return physicalVulkanDevice; }
        VulkanQueue& GetGraphicsQueue() { return graphicsQueue; }
        VulkanQueue& GetVulkanQueue(ECommandQueueType type);
        VulkanQueue& GetPresentQueue() { return presentQueue; }

    private:

        void CreateDescriptorPool();
        void CreateAllocator(VkInstance instance);
        void CreatePipelineCache();
        void SavePipelineCache();
        void FlushDeletions(bool all);
        void Defer(std::function<void()> destroyFn);
        void CreateLogicalDevice();

        VkDevice logicalDevice = VK_NULL_HANDLE;
        VulkanPhysicalDevice physicalVulkanDevice;
        VulkanQueue graphicsQueue;
        VulkanQueue presentQueue;
        VulkanQueue computeQueue;
        VulkanQueue transferQueue;
        bool hasDedicatedCompute = false;
        bool hasDedicatedTransfer = false;
        VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
        VmaAllocator allocator = VK_NULL_HANDLE;
        VkPipelineCache pipelineCache = VK_NULL_HANDLE;
        std::vector<std::pair<SamplerDesc, ISampler*>> samplerCache;

        struct PendingDeletion { uint64_t frame; std::function<void()> destroy; };
        std::vector<PendingDeletion> pendingDeletions;
        uint64_t frameCounter = 0;
    };
}