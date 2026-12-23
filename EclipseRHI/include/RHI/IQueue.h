#pragma once
#include <cstdint>
#include <stdexcept>
#include "RHI/types/CommandTypes.h"

namespace EnigmaRHI
{
    class VulkanQueue;
    class ICommandBuffer;
    class ISwapChain;
    class IFence;

    class IQueue
    {
    public:
        virtual ~IQueue() = default;

        virtual ECommandQueueType GetType() const = 0;
        virtual uint32_t FamilyIndex() const = 0;

        virtual bool IsDedicated() const = 0;
        virtual void WaitIdle() const = 0;

        //Submission with swapchain synchronisation
        virtual void Submit(ICommandBuffer* cmd, ISwapChain* swapChain, IFence* fence) = 0;

        //simple submission
        virtual void Submit(ICommandBuffer* cmd, IFence* fence = nullptr) = 0;

        virtual VulkanQueue& API_Vulkan() { throw std::runtime_error("Bad API Call: object is not a VulkanQueue"); }
    };
}