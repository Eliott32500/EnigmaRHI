#include "vulkan/include/VulkanBindingSet.h"
#include "vulkan/include/VulkanBindingLayout.h"
#include "vulkan/include/VulkanDevice.h"
#include "vulkan/include/VulkanBuffer.h"
#include "vulkan/include/VulkanImage.h"
#include "vulkan/include/VulkanSampler.h"
#include "RHILog.h"
#include "vulkan/include/VulkanCheck.h"

void EnigmaRHI::VulkanBindingSet::Create(IDevice* device, IBindingLayout* layout, const BindingSetDesc& desc)
{
	if (set != VK_NULL_HANDLE)
		Destroy(device);

	if (!layout)
		LOG_FATAL(ELogCategory::VULKAN, "BindingSet::Create : binding layout is null");

	//Validate every item before allocating the descriptor set
	for (const BindingSetItem& item : desc.items)
	{
		if (item.type == EBindingType::COMBINED_IMAGE_SAMPLER || item.type == EBindingType::SAMPLED_IMAGE)
		{
			if (!item.image)
				LOG_FATAL(ELogCategory::VULKAN, std::format("BindingSet::Create : slot {} is an image binding but image is null", item.slot));
		}
		else if (item.type == EBindingType::SAMPLER)
		{
			if (!item.sampler)
				LOG_FATAL(ELogCategory::VULKAN, std::format("BindingSet::Create : slot {} is a SAMPLER binding but sampler is null", item.slot));
		}
		else if (!item.buffer)
			LOG_FATAL(ELogCategory::VULKAN, std::format("BindingSet::Create : slot {} is a buffer binding but buffer is null", item.slot));
	}

	VulkanDevice& dev = device->API_Vulkan();
	VkDescriptorSetLayout vkLayout = layout->API_Vulkan().GetHandle();

	VkDescriptorSetAllocateInfo alloc
	{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = dev.GetDescriptorPool(),
		.descriptorSetCount = 1,
		.pSetLayouts = &vkLayout,
	};

	VK_CHECK(vkAllocateDescriptorSets(dev.GetHandle(), &alloc, &set), "Failed to allocate descriptor set");

	std::vector<VkDescriptorBufferInfo> bufferInfos(desc.items.size());
	std::vector<VkDescriptorImageInfo>  imageInfos(desc.items.size());
	std::vector<VkWriteDescriptorSet>   writes;

	for (size_t i = 0; i < desc.items.size(); i++)
	{
		const BindingSetItem& item = desc.items[i];

		VkWriteDescriptorSet write
		{
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = set,
			.dstBinding = item.slot,
			.descriptorCount = 1,
		};

		if (item.type == EBindingType::COMBINED_IMAGE_SAMPLER)
		{
			VulkanImage& img = item.image->API_Vulkan();
			const VkSampler vkSampler = item.sampler ? item.sampler->API_Vulkan().GetHandle() : dev.GetCachedSampler(item.image->GetDesc().sampler);
			imageInfos[i] = { vkSampler, img.GetImageView(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			write.pImageInfo = &imageInfos[i];
		}
		else if (item.type == EBindingType::SAMPLED_IMAGE)
		{
			imageInfos[i] = { VK_NULL_HANDLE, item.image->API_Vulkan().GetImageView(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			write.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
			write.pImageInfo = &imageInfos[i];
		}
		else if (item.type == EBindingType::SAMPLER)
		{
			imageInfos[i] = { item.sampler->API_Vulkan().GetHandle(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED };
			write.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
			write.pImageInfo = &imageInfos[i];
		}
		else
		{
			VulkanBuffer& buf = item.buffer->API_Vulkan();
			bufferInfos[i] = { buf.GetHandle(), item.offset, item.range ? item.range : buf.GetSize() };
			write.descriptorType = (item.type == EBindingType::STORAGE_BUFFER)
				? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			write.pBufferInfo = &bufferInfos[i];
		}

		writes.push_back(write);
	}

	vkUpdateDescriptorSets(dev.GetHandle(), static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
}

void EnigmaRHI::VulkanBindingSet::Destroy(IDevice* device)
{
	if (set == VK_NULL_HANDLE) 
		return;

	VulkanDevice& dev = device->API_Vulkan();
	vkFreeDescriptorSets(dev.GetHandle(), dev.GetDescriptorPool(), 1, &set);
	set = VK_NULL_HANDLE;
}