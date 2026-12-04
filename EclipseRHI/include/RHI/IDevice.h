#pragma once

#include "RHI/IBindingLayout.h"
#include "RHI/IBindingSet.h"
#include "RHI/ISurface.h"
#include "RHI/IBuffer.h"
#include "RHI/types/ImageTypes.h"
#include "RHI/IImage.h"
#include "RHI/ISampler.h"
#include "RHI/DeviceCapabilities.h"
#include "RHI/IFence.h"
#include "RHI/IQueue.h"
#include <iostream>

namespace EnigmaRHI
{
	class VulkanDevice;

	class IDevice
	{
	public:

		virtual ~IDevice() = default;
		virtual void Create(IInstance* instance, ISurface* surface) = 0;
		virtual void Destroy() = 0;

		virtual IBuffer* CreateBuffer(const BufferDesc& desc) = 0;
		virtual IBuffer* CreateBufferWithData(ICommandPool* commandPool, const BufferDesc& desc, const void* data) = 0;
		virtual void DeleteBuffer(IBuffer* buffer) = 0;
		virtual IImage* CreateImage(ImageDesc& desc) = 0;
		virtual IImage* CreateImageWithData(ICommandPool* commandPool, const ImageDesc& desc, const void* data) = 0;
		virtual void DeleteImage(IImage* image) = 0;
		virtual ISampler* CreateSampler(const SamplerDesc& desc) = 0;
		virtual void DeleteSampler(ISampler* sampler) = 0;

		virtual IFence* CreateFence(bool signaled = false) = 0;
		virtual void DeleteFence(IFence* fence) = 0;
		virtual IBindingLayout* CreateBindingLayout(const BindingLayoutDesc& desc) = 0;
		virtual void DeleteBindingLayout(IBindingLayout* layout) = 0;
		virtual IBindingSet* CreateBindingSet(IBindingLayout* layout, const BindingSetDesc& desc) = 0;
		virtual void DeleteBindingSet(IBindingSet* set) = 0;

		virtual void WaitIdle() = 0;

		//To call one time per frame, to flush deferred deletions and other per-frame operations
		virtual void NextFrame() = 0;

		virtual EImageFormat FindDepthFormat() = 0;

		static DeviceSpecifications GetCapabilities() { return capabilities; }

		virtual IQueue& GetQueue(ECommandQueueType type) = 0;

		virtual VulkanDevice& API_Vulkan() { throw std::runtime_error("Bad API Call: object is not a VulkanDevice"); }

	protected:
		
		inline static DeviceSpecifications capabilities{};
	};
}
