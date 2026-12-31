/*
 * VKCommandBuffer.cpp
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#include "VKCommandBuffer.h"
#include "VKCommandQueue.h"
#include "../VKPhysicalDevice.h"
#include "../VKSwapChain.h"
#include "../VKTypes.h"
#include "../Ext/VKExtensionRegistry.h"
#include "../Ext/VKExtensions.h"
#include "../RenderState/VKRenderPass.h"
#include "../RenderState/VKGraphicsPSO.h"
#include "../RenderState/VKComputePSO.h"
#include "../RenderState/VKResourceHeap.h"
#include "../RenderState/VKPredicateQueryHeap.h"
#include "../Texture/VKSampler.h"
#include "../Texture/VKTexture.h"
#include "../Texture/VKImageUtils.h"
#include "../Texture/VKRenderTarget.h"
#include "../Buffer/VKBuffer.h"
#include "../Buffer/VKBufferArray.h"
#include "../../CheckedCast.h"
#include "../../../Core/Assertion.h"
#include "../../../Core/CoreUtils.h"
#include <LLGL/Utils/ForRange.h>
#include <LLGL/Constants.h>
#include <LLGL/TypeInfo.h>
#include <algorithm>
#include <cstddef>

#include <LLGL/Backend/Vulkan/NativeHandle.h>


namespace LLGL
{


// Returns the maximum for a indirect multi draw command
static std::uint32_t GetMaxDrawIndirectCount(const VKPhysicalDevice& physicalDevice)
{
    if (physicalDevice.GetFeatures().multiDrawIndirect != VK_FALSE)
        return physicalDevice.GetProperties().limits.maxDrawIndirectCount;
    else
        return 1u;
}

VKCommandBuffer::VKCommandBuffer(
    const VKPhysicalDevice&         physicalDevice,
    VkDevice                        device,
    const VKSharedCommandQueueSPtr& sharedCmdQueue,
    VKDeviceMemoryManager&          deviceMemoryMngr,
    const VKQueueFamilyIndices&     queueFamilyIndices,
    const CommandBufferDescriptor&  desc)
:
    device_                 { device                                  },
    sharedCmdQueue_         { sharedCmdQueue                          },
    commandBufferRing_      { device                                  },
    queuePresentFamily_     { queueFamilyIndices.presentFamily        },
    maxDrawIndirectCount_   { GetMaxDrawIndirectCount(physicalDevice) },
    descriptorSetPoolArray_ { device,
                              device,
                              device                                  }
{
    /* Translate creation flags */
    if ((desc.flags & CommandBufferFlags::ImmediateSubmit) != 0)
    {
        immediateSubmit_    = true;
        usageFlags_         = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    }
    else
    {
        if ((desc.flags & CommandBufferFlags::Secondary) != 0)
        {
            bufferLevel_ = VK_COMMAND_BUFFER_LEVEL_SECONDARY;
            if (desc.renderPass != nullptr)
            {
                auto* renderPassVK = LLGL_CAST(const VKRenderPass*, desc.renderPass);
                renderPass_ = renderPassVK->GetVkRenderPass();
                usageFlags_ |= VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
            }
        }
        if ((desc.flags & CommandBufferFlags::MultiSubmit) != 0)
            usageFlags_ |= VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT;
        else
            usageFlags_ |= VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    }

    /* Create native command buffer objects */
    commandBufferRing_.Create(bufferLevel_, queueFamilyIndices.graphicsFamily, desc.numNativeBuffers);
    CreateStagingBufferPools(deviceMemoryMngr, static_cast<VkDeviceSize>(desc.minStagingPoolSize));
}

/* ----- Encoding ----- */

void VKCommandBuffer::Begin()
{
    /* Use next internal VkCommandBuffer object to reduce latency */
    AcquireNextBuffer();

    /* Initialize inheritance if this is a secondary command buffer */
    VkCommandBufferInheritanceInfo inheritanceInfo;
    if (IsSecondaryCmdBuffer())
    {
        inheritanceInfo.sType                   = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
        inheritanceInfo.pNext                   = nullptr;
        inheritanceInfo.renderPass              = renderPass_;
        inheritanceInfo.subpass                 = 0;
        inheritanceInfo.framebuffer             = VK_NULL_HANDLE;
        inheritanceInfo.occlusionQueryEnable    = VK_FALSE;
        inheritanceInfo.queryFlags              = 0;
        inheritanceInfo.pipelineStatistics      = 0;
    }

    /* Begin recording of current command buffer */
    VkCommandBufferBeginInfo beginInfo;
    {
        beginInfo.sType             = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.pNext             = nullptr;
        beginInfo.flags             = usageFlags_;
        beginInfo.pInheritanceInfo  = (IsSecondaryCmdBuffer() ? &inheritanceInfo : nullptr);
    }
    VkResult result = vkBeginCommandBuffer(commandBuffer_, &beginInfo);
    VKThrowIfFailed(result, "failed to begin Vulkan command buffer");

    /* Reset record states to default values */
    ResetRecordStatesBegin();
}

void VKCommandBuffer::End()
{
    /* Make storage and stream-output writes visible to subsequently submitted command buffers */
    if (!IsSecondaryCmdBuffer())
    {
        FlushPendingStorageWriteBarrier(VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
        FlushPendingStreamOutputBarrier();
    }

    /* Finish any concurrent commands */
    FinishResetQueryCommands();

    /* End encoding of current command buffer */
    VkResult result = vkEndCommandBuffer(commandBuffer_);
    VKThrowIfFailed(result, "failed to end Vulkan command buffer");

    /* Store new record state */
    recordState_ = RecordState::ReadyForSubmit;

    /* Execute command buffer right after encoding for immediate command buffers */
    if (IsImmediateCmdBuffer())
    {
        VkResult result = SubmitToQueue(*sharedCmdQueue_);
        VKThrowIfFailed(result, "failed to submit command buffer to Vulkan graphics queue");
    }

    ResetRecordStatesEnd();
}

VkResult VKCommandBuffer::SubmitToQueue(VKSharedCommandQueue& cmdQueue)
{
    /* Validate the VkCommandBuffer can be submitted */
    LLGL_ASSERT(recordState_ == RecordState::ReadyForSubmit, "invalid record state to submit VkCommandBuffer");
    if ((usageFlags_ & VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT) != 0)
        recordState_ = RecordState::Undefined;

    /* Flush and get fence to ensure command buffer can be submitted */
    VkFence fence = commandBufferRing_.GetQueueSubmitFenceAndFlush();

    /* Wait until the swap-chain images this command buffer renders into have been acquired */
    SmallVector<VkSemaphore, 2>             waitSemaphores;
    SmallVector<VkPipelineStageFlags, 2>    waitStages;
    for (VKSwapChain* swapChain : swapChainsToSync_)
    {
        VkSemaphore imageAvailableSemaphore = swapChain->ConsumeImageAvailableSemaphore();
        if (imageAvailableSemaphore != VK_NULL_HANDLE)
        {
            waitSemaphores.push_back(imageAvailableSemaphore);
            waitStages.push_back(VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT);
        }
    }

    VkCommandBuffer cmdBuffers[2];

    VkSubmitInfo submitInfo;
    {
        submitInfo.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.pNext                = nullptr;
        submitInfo.waitSemaphoreCount   = static_cast<std::uint32_t>(waitSemaphores.size());
        submitInfo.pWaitSemaphores      = waitSemaphores.data();
        submitInfo.pWaitDstStageMask    = waitStages.data();
        if (isAnyQueryReset_)
        {
            /* Submit command buffer for resetting query pools first, then the primary command buffer, and synchronize with event signal */
            cmdBuffers[0] = commandBufferRing_.GetVkCommandBuffer(VKCommandBufferRing::CommandType_ResetQuery);
            cmdBuffers[1] = commandBuffer_;
            submitInfo.commandBufferCount   = 2;
            submitInfo.pCommandBuffers      = cmdBuffers;
        }
        else
        {
            submitInfo.commandBufferCount   = 1;
            submitInfo.pCommandBuffers      = &commandBuffer_;
        }
        submitInfo.signalSemaphoreCount = 0;
        submitInfo.pSignalSemaphores    = nullptr;
    }
    return cmdQueue.Submit(submitInfo, fence);
}

void VKCommandBuffer::Execute(CommandBuffer& secondaryCommandBuffer)
{
    auto& secondaryCommandBufferVK = LLGL_CAST(VKCommandBuffer&, secondaryCommandBuffer);
    VkCommandBuffer cmdBuffers[] = { secondaryCommandBufferVK.commandBuffer_ };
    vkCmdExecuteCommands(commandBuffer_, 1, cmdBuffers);
}

/* ----- Blitting ----- */

void VKCommandBuffer::UpdateBuffer(
    Buffer&         dstBuffer,
    std::uint64_t   dstOffset,
    const void*     data,
    std::uint64_t   dataSize)
{
    auto& dstBufferVK = LLGL_CAST(VKBuffer&, dstBuffer);

    const VkDeviceSize size     = static_cast<VkDeviceSize>(dataSize);
    const VkDeviceSize offset   = static_cast<VkDeviceSize>(dstOffset);

    constexpr VkDeviceSize k_limitForCmdUpdateBuffer = (1u << 16);

    if (IsInsideRenderPass())
    {
        PauseRenderPass();
        {
            BufferPipelineBarrier(dstBufferVK.GetVkBuffer(), offset, size, dstBufferVK.GetAccessFlags(), VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
            {
                if (size > k_limitForCmdUpdateBuffer)
                    GetStagingBufferPool().WriteStaged(commandBuffer_, dstBufferVK.GetVkBuffer(), offset, data, size);
                else
                    vkCmdUpdateBuffer(commandBuffer_, dstBufferVK.GetVkBuffer(), offset, size, data);
            }
            BufferPipelineBarrier(dstBufferVK.GetVkBuffer(), offset, size, VK_ACCESS_TRANSFER_WRITE_BIT, dstBufferVK.GetAccessFlags());
        }
        ResumeRenderPass();
    }
    else
    {
        BufferPipelineBarrier(dstBufferVK.GetVkBuffer(), offset, size, dstBufferVK.GetAccessFlags(), VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        {
            if (size > k_limitForCmdUpdateBuffer)
                GetStagingBufferPool().WriteStaged(commandBuffer_, dstBufferVK.GetVkBuffer(), offset, data, size);
            else
                vkCmdUpdateBuffer(commandBuffer_, dstBufferVK.GetVkBuffer(), offset, size, data);
        }
        BufferPipelineBarrier(dstBufferVK.GetVkBuffer(), offset, size, VK_ACCESS_TRANSFER_WRITE_BIT, dstBufferVK.GetAccessFlags());
    }
}

void VKCommandBuffer::CopyBuffer(
    Buffer&         dstBuffer,
    std::uint64_t   dstOffset,
    Buffer&         srcBuffer,
    std::uint64_t   srcOffset,
    std::uint64_t   size)
{
    auto& dstBufferVK = LLGL_CAST(VKBuffer&, dstBuffer);
    auto& srcBufferVK = LLGL_CAST(VKBuffer&, srcBuffer);

    VkBufferCopy region;
    {
        region.srcOffset    = static_cast<VkDeviceSize>(srcOffset);
        region.dstOffset    = static_cast<VkDeviceSize>(dstOffset);
        region.size         = static_cast<VkDeviceSize>(size);
    }

    const bool isInsideRenderPass = IsInsideRenderPass();
    if (isInsideRenderPass)
        PauseRenderPass();

    RecordPreTransferBarrier();
    vkCmdCopyBuffer(commandBuffer_, srcBufferVK.GetVkBuffer(), dstBufferVK.GetVkBuffer(), 1, &region);
    RecordPostTransferBarrier();

    if (isInsideRenderPass)
        ResumeRenderPass();
}

void VKCommandBuffer::CopyBufferFromTexture(
    Buffer&                 dstBuffer,
    std::uint64_t           dstOffset,
    Texture&                srcTexture,
    const TextureRegion&    srcRegion,
    std::uint32_t           rowStride,
    std::uint32_t           layerStride)
{
    auto& dstBufferVK = LLGL_CAST(VKBuffer&, dstBuffer);
    auto& srcTextureVK = LLGL_CAST(VKTexture&, srcTexture);

    VkBufferImageCopy region;
    {
        region.bufferOffset                     = dstOffset;
        region.bufferRowLength                  = rowStride;
        region.bufferImageHeight                = layerStride;
        region.imageSubresource.aspectMask      = VKImageUtils::GetInclusiveVkImageAspect(srcTextureVK.GetVkFormat());
        region.imageSubresource.mipLevel        = srcRegion.subresource.baseMipLevel;
        region.imageSubresource.baseArrayLayer  = srcRegion.subresource.baseArrayLayer;
        region.imageSubresource.layerCount      = srcRegion.subresource.numArrayLayers;
        region.imageOffset                      = VKTypes::ToVkOffset(srcRegion.offset);
        region.imageExtent                      = VKTypes::ToVkExtent(srcRegion.extent);
    }

    const TextureSubresource subresource{ srcRegion.subresource.baseArrayLayer, srcRegion.subresource.numArrayLayers, srcRegion.subresource.baseMipLevel, 1u };

    const bool isInsideRenderPass = IsInsideRenderPass();
    if (isInsideRenderPass)
        PauseRenderPass();

    //TODO: context must detect if barriers are incompatible
    context_.BufferMemoryBarrier(dstBufferVK.GetVkBuffer(), 0, VK_WHOLE_SIZE, VK_ACCESS_NONE, VK_ACCESS_TRANSFER_WRITE_BIT);
    srcTextureVK.TransitionFromDefaultLayout(context_, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, subresource, true);

    context_.CopyImageToBuffer(srcTextureVK, dstBufferVK, region);

    srcTextureVK.TransitionToDefaultLayout(context_, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, subresource, true);

    if (isInsideRenderPass)
        ResumeRenderPass();
}

void VKCommandBuffer::FillBuffer(
    Buffer&         dstBuffer,
    std::uint64_t   dstOffset,
    std::uint32_t   value,
    std::uint64_t   fillSize)
{
    auto& dstBufferVK = LLGL_CAST(VKBuffer&, dstBuffer);

    /* Determine destination buffer range and ignore <dstOffset> if the whole buffer is meant to be filled */
    VkDeviceSize offset, size;
    if (fillSize == LLGL_WHOLE_SIZE)
    {
        offset  = 0;
        size    = VK_WHOLE_SIZE;
    }
    else
    {
        offset  = static_cast<VkDeviceSize>(dstOffset);
        size    = static_cast<VkDeviceSize>(fillSize);
    }

    /* Encode fill buffer command */
    const bool isInsideRenderPass = IsInsideRenderPass();
    if (isInsideRenderPass)
        PauseRenderPass();

    RecordPreTransferBarrier();
    vkCmdFillBuffer(commandBuffer_, dstBufferVK.GetVkBuffer(), offset, size, value);
    RecordPostTransferBarrier();

    if (isInsideRenderPass)
        ResumeRenderPass();
}

void VKCommandBuffer::CopyTexture(
    Texture&                dstTexture,
    const TextureLocation&  dstLocation,
    Texture&                srcTexture,
    const TextureLocation&  srcLocation,
    const Extent3D&         extent)
{
    auto& dstTextureVK = LLGL_CAST(VKTexture&, dstTexture);
    auto& srcTextureVK = LLGL_CAST(VKTexture&, srcTexture);

    VkImageCopy region;
    {
        region.srcSubresource.aspectMask        = VKImageUtils::GetInclusiveVkImageAspect(srcTextureVK.GetVkFormat());
        region.srcSubresource.mipLevel          = srcLocation.mipLevel;
        region.srcSubresource.baseArrayLayer    = srcLocation.arrayLayer;
        region.srcSubresource.layerCount        = 1;
        region.srcOffset                        = VKTypes::ToVkOffset(srcLocation.offset);
        region.dstSubresource.aspectMask        = VKImageUtils::GetInclusiveVkImageAspect(dstTextureVK.GetVkFormat());
        region.dstSubresource.mipLevel          = dstLocation.mipLevel;
        region.dstSubresource.baseArrayLayer    = dstLocation.arrayLayer;
        region.dstSubresource.layerCount        = 1;
        region.dstOffset                        = VKTypes::ToVkOffset(dstLocation.offset);
        region.extent                           = VKTypes::ToVkExtent(extent);
    }

    if (IsInsideRenderPass())
    {
        PauseRenderPass();
        context_.CopyTexture(srcTextureVK, dstTextureVK, region);
        ResumeRenderPass();
    }
    else
        context_.CopyTexture(srcTextureVK, dstTextureVK, region);
}

void VKCommandBuffer::CopyTextureFromBuffer(
    Texture&                dstTexture,
    const TextureRegion&    dstRegion,
    Buffer&                 srcBuffer,
    std::uint64_t           srcOffset,
    std::uint32_t           rowStride,
    std::uint32_t           layerStride)
{
    auto& dstTextureVK = LLGL_CAST(VKTexture&, dstTexture);
    auto& srcBufferVK = LLGL_CAST(VKBuffer&, srcBuffer);

    VkBufferImageCopy region;
    {
        region.bufferOffset                     = srcOffset;
        region.bufferRowLength                  = rowStride;
        region.bufferImageHeight                = layerStride;
        region.imageSubresource.aspectMask      = VKImageUtils::GetInclusiveVkImageAspect(dstTextureVK.GetVkFormat());
        region.imageSubresource.mipLevel        = dstRegion.subresource.baseMipLevel;
        region.imageSubresource.baseArrayLayer  = dstRegion.subresource.baseArrayLayer;
        region.imageSubresource.layerCount      = dstRegion.subresource.numArrayLayers;
        region.imageOffset                      = VKTypes::ToVkOffset(dstRegion.offset);
        region.imageExtent                      = VKTypes::ToVkExtent(dstRegion.extent);
    }

    const TextureSubresource subresource{ dstRegion.subresource.baseArrayLayer, dstRegion.subresource.numArrayLayers, dstRegion.subresource.baseMipLevel, 1u };

    const bool isInsideRenderPass = IsInsideRenderPass();
    if (isInsideRenderPass)
        PauseRenderPass();

    //TODO: context must detect if barriers are incompatible
    context_.BufferMemoryBarrier(srcBufferVK.GetVkBuffer(), 0, VK_WHOLE_SIZE, VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_NONE);
    dstTextureVK.TransitionFromDefaultLayout(context_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, subresource, true);

    context_.CopyBufferToImage(srcBufferVK, dstTextureVK, region);

    dstTextureVK.TransitionToDefaultLayout(context_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, subresource, true);

    if (isInsideRenderPass)
        ResumeRenderPass();
}

void VKCommandBuffer::CopyTextureFromFramebuffer(
    Texture&                dstTexture,
    const TextureRegion&    dstRegion,
    const Offset2D&         srcOffset)
{
    if (boundSwapChain_ == nullptr)
        return /*No bound framebuffer*/;

    if (dstRegion.extent.depth != 1 ||
        dstRegion.offset.x < 0      ||
        dstRegion.offset.y < 0      ||
        dstRegion.offset.z < 0)
    {
        return /*Out of bounds*/;
    }

    auto& dstTextureVK = LLGL_CAST(VKTexture&, dstTexture);

    if (IsInsideRenderPass())
    {
        PauseRenderPass();
        boundSwapChain_->CopyImage(
            context_,
            dstTextureVK.GetVkImage(),
            dstTextureVK.GetVkImageLayout(),
            dstRegion,
            currentColorBuffer_,
            srcOffset,
            dstTextureVK.GetVkFormat()
        );
        ResumeRenderPass();
    }
    else
    {
        boundSwapChain_->CopyImage(
            context_,
            dstTextureVK.GetVkImage(),
            dstTextureVK.GetVkImageLayout(),
            dstRegion,
            currentColorBuffer_,
            srcOffset,
            dstTextureVK.GetVkFormat()
        );
    }
}

void VKCommandBuffer::GenerateMips(Texture& texture)
{
    auto& textureVK = LLGL_CAST(VKTexture&, texture);
    context_.GenerateMips(
        textureVK.GetVkImage(),
        textureVK.GetVkFormat(),
        textureVK.GetVkExtent(),
        TextureSubresource{ 0, textureVK.GetNumArrayLayers(), 0, textureVK.GetNumMipLevels() },
        textureVK.GetVkImageLayout()
    );
}

void VKCommandBuffer::GenerateMips(Texture& texture, const TextureSubresource& subresource)
{
    auto& textureVK = LLGL_CAST(VKTexture&, texture);

    const std::uint32_t maxNumMipLevels     = textureVK.GetNumMipLevels();
    const std::uint32_t maxNumArrayLayers   = textureVK.GetNumArrayLayers();

    if (subresource.baseMipLevel   < maxNumMipLevels   && subresource.numMipLevels   > 0 &&
        subresource.baseArrayLayer < maxNumArrayLayers && subresource.numArrayLayers > 0)
    {
        context_.GenerateMips(
            textureVK.GetVkImage(),
            textureVK.GetVkFormat(),
            textureVK.GetVkExtent(),
            subresource,
            textureVK.GetVkImageLayout()
        );
    }
}

/* ----- Viewport and Scissor ----- */

void VKCommandBuffer::SetViewport(const Viewport& viewport)
{
    /* Convert viewport to VkViewport type */
    VkViewport viewportVK;
    VKTypes::Convert(viewportVK, viewport);
    vkCmdSetViewport(commandBuffer_, 0, 1, &viewportVK);
}

void VKCommandBuffer::SetViewports(std::uint32_t numViewports, const Viewport* viewports)
{
    VkViewport viewportsVK[LLGL_MAX_NUM_VIEWPORTS_AND_SCISSORS];

    /* Convert viewport to VkViewport types */
    numViewports = std::min(numViewports, LLGL_MAX_NUM_VIEWPORTS_AND_SCISSORS);
    for_range(i, numViewports)
        VKTypes::Convert(viewportsVK[i], viewports[i]);

    vkCmdSetViewport(commandBuffer_, 0, numViewports, viewportsVK);
}

void VKCommandBuffer::SetScissor(const Scissor& scissor)
{
    if (scissorEnabled_)
    {
        /* Convert scissor to VkRect2D type */
        VkRect2D scissorVK;
        VKTypes::Convert(scissorVK, scissor);
        vkCmdSetScissor(commandBuffer_, 0, 1, &scissorVK);
    }
}

void VKCommandBuffer::SetScissors(std::uint32_t numScissors, const Scissor* scissors)
{
    if (scissorEnabled_)
    {
        /* Convert scissor to VkRect2D types */
        VkRect2D scissorsVK[LLGL_MAX_NUM_VIEWPORTS_AND_SCISSORS];

        numScissors = std::min(numScissors, LLGL_MAX_NUM_VIEWPORTS_AND_SCISSORS);
        for_range(i, numScissors)
            VKTypes::Convert(scissorsVK[i], scissors[i]);

        vkCmdSetScissor(commandBuffer_, 0, numScissors, scissorsVK);
    }
}

/* ----- Input Assembly ------ */

//private
void VKCommandBuffer::BindVertexBuffer(VKBuffer& bufferVK, VkDeviceSize offset)
{
    VkBuffer buffers[] = { bufferVK.GetVkBuffer() };
    VkDeviceSize offsets[] = { offset };

    vkCmdBindVertexBuffers(commandBuffer_, 0, 1, buffers, offsets);

    /* Store input-assembly state for slot 0 in case it's used for stream-output */
    if ((bufferVK.GetBindFlags() & BindFlags::StreamOutputBuffer) != 0)
    {
        iaState_.ia0VertexStride            = bufferVK.GetStride();
        iaState_.ia0XfbCounterBuffer        = bufferVK.GetVkBuffer();
        iaState_.ia0XfbCounterBufferOffset  = bufferVK.GetXfbCounterOffset();
    }
}

void VKCommandBuffer::SetVertexBuffer(Buffer& buffer)
{
    auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
    BindVertexBuffer(bufferVK);
}

// Vulkan does not support setting vertex stride per buffer, it is tied to the graphics PSO
void VKCommandBuffer::SetVertexBuffer(Buffer& buffer, std::uint32_t /*stride*/, std::uint64_t offset)
{
    auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
    BindVertexBuffer(bufferVK, offset);
}

void VKCommandBuffer::SetVertexBuffers(std::uint32_t numBufferViews, const VertexBufferView* bufferViews)
{
    SmallVector<VkBuffer> buffers{ numBufferViews, UninitializeTag{} };
    SmallVector<VkDeviceSize> offsets{ numBufferViews, UninitializeTag{} };

    for_range(i, numBufferViews)
    {
        Buffer* buffer = bufferViews[i].buffer;
        if (buffer == nullptr)
            return; // Invalid argument

        auto* bufferVK = LLGL_CAST(VKBuffer*, buffer);
        buffers[i] = bufferVK->GetVkBuffer();
        offsets[i] = static_cast<VkDeviceSize>(bufferViews[i].offset);
    }

    vkCmdBindVertexBuffers(commandBuffer_, 0, numBufferViews, buffers.data(), offsets.data());

    /* Store input-assembly state for slot 0 in case it's used for stream-output */
    if (numBufferViews > 0 && (bufferViews[0].buffer->GetBindFlags() & BindFlags::StreamOutputBuffer) != 0)
    {
        auto* bufferVK = LLGL_CAST(VKBuffer*, bufferViews[0].buffer);
        iaState_.ia0VertexStride            = bufferVK->GetStride();
        iaState_.ia0XfbCounterBuffer        = bufferVK->GetVkBuffer();
        iaState_.ia0XfbCounterBufferOffset  = bufferVK->GetXfbCounterOffset();
    }
}

void VKCommandBuffer::SetVertexBufferArray(BufferArray& bufferArray)
{
    auto& bufferArrayVK = LLGL_CAST(VKBufferArray&, bufferArray);
    vkCmdBindVertexBuffers(
        commandBuffer_,
        0,
        static_cast<std::uint32_t>(bufferArrayVK.GetBuffers().size()),
        bufferArrayVK.GetBuffers().data(),
        bufferArrayVK.GetOffsets().data()
    );
}

void VKCommandBuffer::SetIndexBuffer(Buffer& buffer)
{
    auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
    vkCmdBindIndexBuffer(commandBuffer_, bufferVK.GetVkBuffer(), 0, bufferVK.GetIndexType());
}

void VKCommandBuffer::SetIndexBuffer(Buffer& buffer, const Format format, std::uint64_t offset)
{
    auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
    vkCmdBindIndexBuffer(commandBuffer_, bufferVK.GetVkBuffer(), offset, VKTypes::ToVkIndexType(format));
}

/* ----- Resources ----- */

void VKCommandBuffer::SetResourceHeap(ResourceHeap& resourceHeap, std::uint32_t descriptorSet)
{
    if (boundPipelineState_ == nullptr)
        return /*No PSO bound*/;

    /* Bind resource heap to pipeline bind point and insert resource barrier into command buffer */
    auto& resourceHeapVK = LLGL_CAST(VKResourceHeap&, resourceHeap);
    if (!(descriptorSet < resourceHeapVK.GetVkDescriptorSets().size()))
        return /*Descriptor set out of bounds*/;

    boundPipelineState_->BindHeapDescriptorSet(commandBuffer_, resourceHeapVK.GetVkDescriptorSets()[descriptorSet]);

    if (boundPipelineBarrier_ != nullptr)
        resourceHeapVK.SetBarrierSlots(*boundPipelineBarrier_, descriptorSet);
}

void VKCommandBuffer::SetResource(std::uint32_t descriptor, Resource& resource)
{
    if (boundBindingTable_ == nullptr)
        return /*No PSO bound*/;

    if (!(descriptor < boundBindingTable_->dynamicBindings.size()))
        return /*Out of bounds*/;

    const VKLayoutBinding& binding = boundBindingTable_->dynamicBindings[descriptor];
    descriptorCache_->EmplaceDescriptor(resource, binding, descriptorSetWriter_);

    /* Update pipeline barrier slot */
    if (boundPipelineBarrier_ != nullptr)
    {
        if (resource.GetResourceType() == ResourceType::Buffer)
        {
            VKBuffer& bufferVK = LLGL_CAST(VKBuffer&, resource);
            boundPipelineBarrier_->SetBufferBarrier(binding.barrierSlot, bufferVK.GetVkBuffer());
        }
        else if (resource.GetResourceType() == ResourceType::Texture)
        {
            VKTexture& textureVK = LLGL_CAST(VKTexture&, resource);
            boundPipelineBarrier_->SetImageBarrier(binding.barrierSlot, textureVK.GetVkImage());
        }
    }
}

void VKCommandBuffer::ResourceBarrier(
    std::uint32_t       numBuffers,
    Buffer* const *     buffers,
    std::uint32_t       numTextures,
    Texture* const *    textures)
{
    const VkPipelineStageFlags srcStageMask = VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
    const VkPipelineStageFlags dstStageMask = VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;

    SmallVector<VkBufferMemoryBarrier, 32u>  bufferBarriers;
    SmallVector<VkImageMemoryBarrier, 32u>   imageBarriers;

    /* Prepare buffer barriers for read.write access */
    bufferBarriers.resize(numBuffers);

    for_range(i, numBuffers)
    {
        VkBufferMemoryBarrier& barrier = bufferBarriers[i];

        auto* bufferVK = LLGL_CAST(VKBuffer*, buffers[i]);

        barrier.sType                   = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        barrier.pNext                   = nullptr;
        barrier.srcAccessMask           = VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask           = VK_ACCESS_SHADER_READ_BIT;
        barrier.srcQueueFamilyIndex     = 0;
        barrier.dstQueueFamilyIndex     = 0;
        barrier.buffer                  = bufferVK->GetVkBuffer();
        barrier.offset                  = 0;
        barrier.size                    = VK_WHOLE_SIZE;
    }

    /* Prepare image barriers for texture read/write access */
    imageBarriers.resize(numTextures);

    for_range(i, numTextures)
    {
        VkImageMemoryBarrier& barrier = imageBarriers[i];

        auto* textureVK = LLGL_CAST(VKTexture*, textures[i]);

        barrier.sType                           = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.pNext                           = nullptr;
        barrier.srcAccessMask                   = VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask                   = VK_ACCESS_SHADER_READ_BIT;
        barrier.oldLayout                       = textureVK->GetVkImageLayout();
        barrier.newLayout                       = textureVK->GetVkImageLayout();
        barrier.srcQueueFamilyIndex             = 0;
        barrier.dstQueueFamilyIndex             = 0;
        barrier.image                           = textureVK->GetVkImage();
        barrier.subresourceRange.aspectMask     = VKImageUtils::GetInclusiveVkImageAspect(textureVK->GetVkFormat());
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.baseMipLevel   = 0;
        barrier.subresourceRange.levelCount     = textureVK->GetNumMipLevels();
        barrier.subresourceRange.layerCount     = textureVK->GetNumArrayLayers();
    }

    /* Encode pipeline barrier command into command buffer; barriers are not allowed inside a render pass */
    const bool isInsideRenderPass = IsInsideRenderPass();
    if (isInsideRenderPass)
        PauseRenderPass();

    vkCmdPipelineBarrier(
        commandBuffer_,
        srcStageMask,
        dstStageMask,
        0, // VkDependencyFlags
        0, // memoryBarrierCount
        nullptr, // pMemoryBarriers
        static_cast<std::uint32_t>(bufferBarriers.size()),
        bufferBarriers.data(),
        static_cast<std::uint32_t>(imageBarriers.size()),
        imageBarriers.data()
    );

    if (isInsideRenderPass)
        ResumeRenderPass();
}

/* ----- Render Passes ----- */

void VKCommandBuffer::BeginRenderPass(
    RenderTarget&       renderTarget,
    const RenderPass*   renderPass,
    std::uint32_t       numClearValues,
    const ClearValue*   clearValues,
    std::uint32_t       swapBufferIndex)
{
    LLGL_ASSERT(!IsSecondaryCmdBuffer());

    bool hasDepthStencilResolveTarget = false;
    VKRenderTarget* renderTargetVK = nullptr;

    if (LLGL::IsInstanceOf<SwapChain>(renderTarget))
    {
        /* Get Vulkan swap-chain object */
        auto& swapChainVK = LLGL_CAST(VKSwapChain&, renderTarget);

        /* Store information about framebuffer attachments */
        boundSwapChain_                 = &swapChainVK;
        currentColorBuffer_             = swapChainVK.TranslateSwapIndex(swapBufferIndex);
        if (std::find(swapChainsToSync_.begin(), swapChainsToSync_.end(), &swapChainVK) == swapChainsToSync_.end())
            swapChainsToSync_.push_back(&swapChainVK);
        renderPass_                     = swapChainVK.GetSwapChainRenderPass().GetVkRenderPass();
        secondaryRenderPass_            = swapChainVK.GetSecondaryVkRenderPass();
        framebuffer_                    = swapChainVK.GetVkFramebuffer(currentColorBuffer_);
        framebufferRenderArea_.extent   = swapChainVK.GetVkExtent();
        numColorAttachments_            = swapChainVK.GetNumColorAttachments();
        hasDepthAttachment_             = swapChainVK.HasDepthAttachment();
        hasStencilAttachment_           = swapChainVK.HasStencilAttachment();
    }
    else
    {
        /* Get Vulkan render target object and store its extent for subsequent commands */
        renderTargetVK = LLGL_CAST(VKRenderTarget*, &renderTarget);

        /* Store information about framebuffer attachments */
        renderPass_                     = renderTargetVK->GetVkRenderPass();
        secondaryRenderPass_            = renderTargetVK->GetSecondaryVkRenderPass();
        framebuffer_                    = renderTargetVK->GetVkFramebuffer();
        framebufferRenderArea_.extent   = renderTargetVK->GetVkExtent();
        numColorAttachments_            = renderTargetVK->GetNumColorAttachments();
        hasDepthAttachment_             = renderTargetVK->HasDepthAttachment();
        hasStencilAttachment_           = renderTargetVK->HasStencilAttachment();
        hasDepthStencilResolveTarget    = renderTargetVK->HasDepthStencilResolveTarget();
    }

    hasDynamicScissorRect_ = false;

    /* Uninitialized stack memory for clear values */
    VkClearValue clearValuesVK[LLGL_MAX_NUM_COLOR_ATTACHMENTS * 2 + 1];
    std::uint32_t numClearValuesVK = 0;

    /* Get native render pass object either from RenderTarget or RenderPass interface */
    if (renderPass != nullptr)
    {
        /* Get native VkRenderPass object */
        auto* renderPassVK = LLGL_CAST(const VKRenderPass*, renderPass);
        LLGL_ASSERT(
            renderPassVK->HasDepthStencilResolve() == hasDepthStencilResolveTarget,
            "render pass and render target mismatch in depth-stencil resolve attachment"
        );
        renderPass_ = (renderTargetVK != nullptr ? renderTargetVK->GetOrCreateVkRenderPass(*renderPassVK) : renderPassVK->GetVkRenderPass());
        if (renderTargetVK != nullptr && renderPassVK->IsDepthStencilReadOnly())
            secondaryRenderPass_ = renderTargetVK->GetSecondaryVkRenderPass(/*isDepthStencilReadOnly:*/ true);
        ConvertRenderPassClearValues(*renderPassVK, numClearValuesVK, clearValuesVK, numClearValues, clearValues);
    }

    /* Determine subpass contents */
    subpassContents_ =
    (
        #ifdef VK_EXT_nested_command_buffer
        HasExtension(VKExt::EXT_nested_command_buffer)
            ? VK_SUBPASS_CONTENTS_INLINE_AND_SECONDARY_COMMAND_BUFFERS_EXT
            : VK_SUBPASS_CONTENTS_INLINE
        #else
        VK_SUBPASS_CONTENTS_INLINE
        #endif
    );

    /* Record begin of render pass */
    VkRenderPassBeginInfo beginInfo;
    {
        beginInfo.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        beginInfo.pNext             = nullptr;
        beginInfo.renderPass        = renderPass_;
        beginInfo.framebuffer       = framebuffer_;
        beginInfo.renderArea        = framebufferRenderArea_;
        beginInfo.clearValueCount   = numClearValuesVK;
        beginInfo.pClearValues      = clearValuesVK;
    }

    /* Synchronize previous storage writes here, so draws inside the render pass don't have to pause it */
    FlushPendingStorageWriteBarrier(VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT);

    vkCmdBeginRenderPass(commandBuffer_, &beginInfo, subpassContents_);

    /* Store new record state */
    recordState_ = RecordState::InsideRenderPass;
}

void VKCommandBuffer::EndRenderPass()
{
    LLGL_ASSERT(renderPass_ != VK_NULL_HANDLE);

    /* Record and of render pass */
    vkCmdEndRenderPass(commandBuffer_);

    /* Reset render pass and framebuffer attributes */
    renderPass_     = VK_NULL_HANDLE;
    framebuffer_    = VK_NULL_HANDLE;

    /* Store new record state */
    recordState_ = RecordState::OutsideRenderPass;

    /* Stream-output results that were not consumed inside the render pass can be synchronized without pausing it */
    FlushPendingStreamOutputBarrier();
}

static void ToVkClearColor(VkClearColorValue& dst, const float (&src)[4])
{
    dst.float32[0] = src[0];
    dst.float32[1] = src[1];
    dst.float32[2] = src[2];
    dst.float32[3] = src[3];
}

static VkImageAspectFlags GetDepthStencilAspectMask(long flags, bool hasDepth, bool hasStencil)
{
    VkImageAspectFlags aspectMask = 0;

    if ((flags & ClearFlags::Depth) != 0 && hasDepth)
        aspectMask |= VK_IMAGE_ASPECT_DEPTH_BIT;
    if ((flags & ClearFlags::Stencil) != 0 && hasStencil)
        aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;

    return aspectMask;
}

void VKCommandBuffer::Clear(long flags, const ClearValue& clearValue)
{
    VkClearAttachment attachments[LLGL_MAX_NUM_ATTACHMENTS];

    std::uint32_t numAttachments = 0;

    /* Fill clear descriptors for color attachments */
    if ((flags & ClearFlags::Color) != 0)
    {
        VkClearColorValue clearColor;
        ToVkClearColor(clearColor, clearValue.color);

        numAttachments = std::min(numColorAttachments_, LLGL_MAX_NUM_COLOR_ATTACHMENTS);
        for_range(i, numAttachments)
        {
            VkClearAttachment& attachment = attachments[i];
            {
                attachment.aspectMask       = VK_IMAGE_ASPECT_COLOR_BIT;
                attachment.colorAttachment  = i;
                attachment.clearValue.color = clearColor;
            }
        }
    }

    /* Fill clear descriptor for depth-stencil attachment. Mask the aspect bits against what the
       bound attachment actually has — clearing the stencil aspect of a depth-only attachment
       (e.g. an XR D32_SFLOAT depth swap-chain image) is a Vulkan validation error. */
    const VkImageAspectFlags depthStencilAspectMask = GetDepthStencilAspectMask(flags, hasDepthAttachment_, hasStencilAttachment_);
    if (depthStencilAspectMask != 0)
    {
        VkClearAttachment& attachment = attachments[numAttachments++];
        {
            attachment.aspectMask                       = depthStencilAspectMask;
            attachment.colorAttachment                  = 0; // ignored
            attachment.clearValue.depthStencil.depth    = clearValue.depth;
            attachment.clearValue.depthStencil.stencil  = clearValue.stencil;
        }
    }

    /* Clear all framebuffer attachments */
    ClearFramebufferAttachments(numAttachments, attachments);
}

void VKCommandBuffer::ClearAttachments(std::uint32_t numAttachments, const AttachmentClear* attachments)
{
    /* Convert clear attachment descriptors */
    VkClearAttachment attachmentsVK[LLGL_MAX_NUM_ATTACHMENTS];

    std::uint32_t numAttachmentsVK = 0;

    for_range(i, std::min(numAttachments, LLGL_MAX_NUM_ATTACHMENTS))
    {
        VkClearAttachment& dst = attachmentsVK[numAttachmentsVK];
        const AttachmentClear& src = attachments[i];

        if ((src.flags & ClearFlags::Color) != 0)
        {
            /* Convert color clear command */
            dst.aspectMask      = VK_IMAGE_ASPECT_COLOR_BIT;
            dst.colorAttachment = src.colorAttachment;
            ToVkClearColor(dst.clearValue.color, src.clearValue.color);
            ++numAttachmentsVK;
        }
        else if (hasDepthAttachment_ || hasStencilAttachment_)
        {
            /* Convert depth-stencil clear command. Mask requested aspects against the bound
               attachment's actual aspects; vkCmdClearAttachments rejects e.g. stencil clears
               on a depth-only attachment. */
            dst.aspectMask      = 0;
            dst.colorAttachment = 0;

            if ((src.flags & ClearFlags::Depth) != 0 && hasDepthAttachment_)
            {
                dst.aspectMask                      |= VK_IMAGE_ASPECT_DEPTH_BIT;
                dst.clearValue.depthStencil.depth   = src.clearValue.depth;
            }
            if ((src.flags & ClearFlags::Stencil) != 0 && hasStencilAttachment_)
            {
                dst.aspectMask                      |= VK_IMAGE_ASPECT_STENCIL_BIT;
                dst.clearValue.depthStencil.stencil = src.clearValue.stencil;
            }

            if (dst.aspectMask != 0)
                ++numAttachmentsVK;
        }
    }

    ClearFramebufferAttachments(numAttachmentsVK, attachmentsVK);
}

/* ----- Pipeline States ----- */

void VKCommandBuffer::SetPipelineState(PipelineState& pipelineState)
{
    /* Bind native PSO */
    auto& pipelineStateVK = LLGL_CAST(VKPipelineState&, pipelineState);
    pipelineStateVK.BindPipelineAndStaticDescriptorSet(commandBuffer_);

    /* Handle special case for graphics PSOs */
    pipelineBindPoint_ = pipelineStateVK.GetBindPoint();
    if (pipelineBindPoint_ == VK_PIPELINE_BIND_POINT_GRAPHICS)
    {
        auto& graphicsPSO = LLGL_CAST(VKGraphicsPSO&, pipelineStateVK);

        /* Scissor rectangle must be updated (if scissor test is disabled) */
        scissorEnabled_ = graphicsPSO.IsScissorEnabled();
        if (!scissorEnabled_ && !hasDynamicScissorRect_ && graphicsPSO.HasDynamicScissor())
        {
            /* Set scissor to render target resolution */
            vkCmdSetScissor(commandBuffer_, 0, 1, &framebufferRenderArea_);

            /* Avoid scissor update with each graphics pipeline binding (as long as render pass does not change) */
            hasDynamicScissorRect_ = true;
        }
    }

    /* Keep reference to bound piepline layout (can be null) */
    boundPipelineState_ = &pipelineStateVK;

    if (pipelineStateVK.GetBindingTableAndDescriptorCache(boundBindingTable_, descriptorCache_))
    {
        if (descriptorCache_ != nullptr)
        {
            descriptorCache_->Reset();
            descriptorSetWriter_.Reset(descriptorCache_->GetNumDescriptors());
        }
    }
    else
        descriptorCache_ = nullptr;

    /* Bind automatic pipeline barrier */
    if (const VKPipelineLayout* pipelineLayoutVK = pipelineStateVK.GetPipelineLayout())
        boundPipelineBarrier_ = pipelineLayoutVK->GetAutoPipelineBarrier();
    else
        boundPipelineBarrier_ = nullptr;
}

void VKCommandBuffer::SetBlendFactor(const float color[4])
{
    vkCmdSetBlendConstants(commandBuffer_, color);
}

void VKCommandBuffer::SetStencilReference(std::uint32_t reference, const StencilFace stencilFace)
{
    vkCmdSetStencilReference(commandBuffer_, VKTypes::Map(stencilFace), reference);
}

void VKCommandBuffer::SetUniforms(std::uint32_t first, const void* data, std::uint16_t dataSize)
{
    if (boundPipelineState_ != nullptr)
        boundPipelineState_->PushConstants(commandBuffer_, first, static_cast<const char*>(data), dataSize);
}

/* ----- Queries ----- */

static VKQueryHeap::PoolType MapToQueryPoolType(QueryType type)
{
    switch (type)
    {
        case QueryType::SamplesPassed:                  /*pass*/
        case QueryType::AnySamplesPassed:               /*pass*/
        case QueryType::AnySamplesPassedConservative:   return VKQueryHeap::PoolType_Occlusion;
        case QueryType::TimeElapsed:                    return VKQueryHeap::PoolType_Timestamp;
        case QueryType::StreamOutPrimitivesWritten:     /*pass*/
        case QueryType::StreamOutOverflow:              return VKQueryHeap::PoolType_TransformFeedbackStreamExt;
        case QueryType::PipelineStatistics:             return VKQueryHeap::PoolType_PipelineStatistics;
    }
    LLGL_UNREACHABLE();
}

void VKCommandBuffer::BeginQuery(QueryHeap& queryHeap, std::uint32_t query)
{
    auto& queryHeapVK = LLGL_CAST(VKQueryHeap&, queryHeap);

    /* Check if there is already another query of the same type active in this command buffer */
    const VKQueryHeap::PoolType poolType = MapToQueryPoolType(queryHeapVK.GetType());
    ActiveQuery& activeQuery = activeQueries_[poolType];
    if (activeQuery.queryHeap != nullptr)
    {
        activeQuery.refCount++;
        queryHeapVK.SetAlias(query, activeQuery);
        return;
    }
    else
        queryHeapVK.ResetAlias(query);

    /* Initialize active query slot */
    LLGL_ASSERT(activeQuery.refCount == 0);
    activeQuery.queryHeap   = &queryHeapVK;
    activeQuery.queryIndex  = query;
    activeQuery.refCount    = 1;

    /* Get native query index */
    const std::uint32_t nativeQueryIndex = query * queryHeapVK.GetGroupSize();

    /* Reset query before using it again */
    CmdResetQueryPool(queryHeapVK.GetVkQueryPool(), nativeQueryIndex, queryHeapVK.GetGroupSize());

    if (queryHeapVK.GetType() == QueryType::TimeElapsed)
    {
        /* Record first timestamp */
        vkCmdWriteTimestamp(commandBuffer_, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, queryHeapVK.GetVkQueryPool(), nativeQueryIndex);
    }
    else
    {
        /* Begin query section */
        vkCmdBeginQuery(commandBuffer_, queryHeapVK.GetVkQueryPool(), nativeQueryIndex, queryHeapVK.GetControlFlags());
    }

    if (queryHeapVK.HasPredicates())
    {
        /* Mark dirty range for predicates */
        auto& predicateQueryHeapVK = LLGL_CAST(VKPredicateQueryHeap&, queryHeapVK);
        predicateQueryHeapVK.MarkDirtyRange(nativeQueryIndex, 1);
    }
}

void VKCommandBuffer::EndQuery(QueryHeap& queryHeap, std::uint32_t query)
{
    auto& queryHeapVK = LLGL_CAST(VKQueryHeap&, queryHeap);

    /* Check if input query was aliased */
    const VKQueryHeap::PoolType poolType = MapToQueryPoolType(queryHeapVK.GetType());
    ActiveQuery& activeQuery = activeQueries_[poolType];

    LLGL_ASSERT(activeQuery.refCount > 0);
    activeQuery.refCount--;
    if (activeQuery.refCount != 0)
        return;

    /* Get native query index */
    const std::uint32_t nativeQueryIndex = activeQuery.queryIndex * activeQuery.queryHeap->GetGroupSize();

    if (queryHeapVK.GetType() == QueryType::TimeElapsed)
    {
        /* Record second timestamp */
        vkCmdWriteTimestamp(commandBuffer_, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, activeQuery.queryHeap->GetVkQueryPool(), nativeQueryIndex + 1);
    }
    else
    {
        /* End query section */
        vkCmdEndQuery(commandBuffer_, activeQuery.queryHeap->GetVkQueryPool(), nativeQueryIndex);
    }

    /* Reset active query slot */
    activeQuery.queryHeap = nullptr;
}

void VKCommandBuffer::BeginRenderCondition(QueryHeap& queryHeap, std::uint32_t query, const RenderConditionMode mode)
{
    LLGL_ASSERT_VK_EXT(EXT_conditional_rendering);

    auto& queryHeapVK = LLGL_CAST(VKPredicateQueryHeap&, queryHeap);

    /* Flush dirty range before using predicate result buffer */
    if (queryHeapVK.InsideDirtyRange(query, 1))
    {
        if (IsInsideRenderPass())
        {
            PauseRenderPass();
            queryHeapVK.FlushDirtyRange(commandBuffer_);
            ResumeRenderPass();
        }
        else
            queryHeapVK.FlushDirtyRange(commandBuffer_);
    }

    /* Begin conditional rendering block */
    VkConditionalRenderingBeginInfoEXT beginInfo;
    {
        beginInfo.sType     = VK_STRUCTURE_TYPE_CONDITIONAL_RENDERING_BEGIN_INFO_EXT;
        beginInfo.pNext     = nullptr;
        beginInfo.buffer    = queryHeapVK.GetResultVkBuffer();
        beginInfo.offset    = query * sizeof(std::uint32_t);
        beginInfo.flags     = (mode >= RenderConditionMode::WaitInverted ? VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT : 0);
    }
    vkCmdBeginConditionalRenderingEXT(commandBuffer_, &beginInfo);
}

void VKCommandBuffer::EndRenderCondition()
{
    /* Ensure "VK_EXT_conditional_rendering" is supported */
    LLGL_ASSERT_VK_EXT(EXT_conditional_rendering);

    /* End conditional rendering block */
    vkCmdEndConditionalRenderingEXT(commandBuffer_);
}

/* ----- Stream Output ------ */

void VKCommandBuffer::BeginStreamOutput(std::uint32_t numBuffers, Buffer* const * buffers)
{
    LLGL_ASSERT_VK_EXT(EXT_transform_feedback);

    /* Get native Vulkan transform-feedback buffers */
    VkDeviceSize xfbOffsets[LLGL_MAX_NUM_SO_BUFFERS];
    VkDeviceSize xfbSizes[LLGL_MAX_NUM_SO_BUFFERS];

    xfbState_.numXfbBuffers = std::min<std::uint32_t>(numBuffers, LLGL_MAX_NUM_SO_BUFFERS);

    for_range(i, xfbState_.numXfbBuffers)
    {
        VKBuffer* bufferVK = LLGL_CAST(VKBuffer*, buffers[i]);
        xfbState_.xfbBuffers[i] = bufferVK->GetVkBuffer();
        xfbState_.xfbCounterOffsets[i] = bufferVK->GetXfbCounterOffset();
        xfbOffsets[i] = 0;
        xfbSizes[i] = bufferVK->GetSize();
    }

    /* Bind transform-feedback buffers and start recording stream-outpuits */
    FlushPendingStreamOutputBarrier();
    vkCmdBindTransformFeedbackBuffersEXT(commandBuffer_, 0, xfbState_.numXfbBuffers, xfbState_.xfbBuffers, xfbOffsets, xfbSizes);
    vkCmdBeginTransformFeedbackEXT(commandBuffer_, 0, 0, nullptr, nullptr);
    isStreamOutputActive_ = true;
}

void VKCommandBuffer::EndStreamOutput()
{
    LLGL_ASSERT_VK_EXT(EXT_transform_feedback);

    /* End transform-feedback and specify counter buffers here to write the final counter values */
    vkCmdEndTransformFeedbackEXT(commandBuffer_, 0, xfbState_.numXfbBuffers, xfbState_.xfbBuffers, xfbState_.xfbCounterOffsets);
    isStreamOutputActive_ = false;

    /* Defer barrier until results are consumed, since it pauses the render pass */
    hasPendingStreamOutputBarrier_ = true;
}

/* ----- Drawing ----- */

void VKCommandBuffer::Draw(std::uint32_t numVertices, std::uint32_t firstVertex)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDraw(commandBuffer_, numVertices, 1, firstVertex, 0);
}

void VKCommandBuffer::DrawIndexed(std::uint32_t numIndices, std::uint32_t firstIndex)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDrawIndexed(commandBuffer_, numIndices, 1, firstIndex, 0, 0);
}

void VKCommandBuffer::DrawIndexed(std::uint32_t numIndices, std::uint32_t firstIndex, std::int32_t vertexOffset)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDrawIndexed(commandBuffer_, numIndices, 1, firstIndex, vertexOffset, 0);
}

void VKCommandBuffer::DrawInstanced(std::uint32_t numVertices, std::uint32_t firstVertex, std::uint32_t numInstances)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDraw(commandBuffer_, numVertices, numInstances, firstVertex, 0);
}

void VKCommandBuffer::DrawInstanced(std::uint32_t numVertices, std::uint32_t firstVertex, std::uint32_t numInstances, std::uint32_t firstInstance)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDraw(commandBuffer_, numVertices, numInstances, firstVertex, firstInstance);
}

void VKCommandBuffer::DrawIndexedInstanced(std::uint32_t numIndices, std::uint32_t numInstances, std::uint32_t firstIndex)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDrawIndexed(commandBuffer_, numIndices, numInstances, firstIndex, 0, 0);
}

void VKCommandBuffer::DrawIndexedInstanced(std::uint32_t numIndices, std::uint32_t numInstances, std::uint32_t firstIndex, std::int32_t vertexOffset)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDrawIndexed(commandBuffer_, numIndices, numInstances, firstIndex, vertexOffset, 0);
}

void VKCommandBuffer::DrawIndexedInstanced(std::uint32_t numIndices, std::uint32_t numInstances, std::uint32_t firstIndex, std::int32_t vertexOffset, std::uint32_t firstInstance)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDrawIndexed(commandBuffer_, numIndices, numInstances, firstIndex, vertexOffset, firstInstance);
}

void VKCommandBuffer::DrawIndirect(Buffer& buffer, std::uint64_t offset)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
    vkCmdDrawIndirect(commandBuffer_, bufferVK.GetVkBuffer(), offset, 1, 0);
}

void VKCommandBuffer::DrawIndirect(Buffer& buffer, std::uint64_t offset, std::uint32_t numCommands, std::uint32_t stride)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
    if (maxDrawIndirectCount_ < numCommands)
    {
        /* Encode multiple indirect draw commands if limit is exceeded */
        while (numCommands > 0)
        {
            const std::uint32_t drawCount = (numCommands % maxDrawIndirectCount_);
            vkCmdDrawIndirect(commandBuffer_, bufferVK.GetVkBuffer(), offset, drawCount, stride);
            numCommands -= drawCount;
            offset += stride;
        }
    }
    else
        vkCmdDrawIndirect(commandBuffer_, bufferVK.GetVkBuffer(), offset, numCommands, stride);
}

void VKCommandBuffer::DrawIndexedIndirect(Buffer& buffer, std::uint64_t offset)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
    vkCmdDrawIndexedIndirect(commandBuffer_, bufferVK.GetVkBuffer(), offset, 1, 0);
}

void VKCommandBuffer::DrawIndexedIndirect(Buffer& buffer, std::uint64_t offset, std::uint32_t numCommands, std::uint32_t stride)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
    if (maxDrawIndirectCount_ < numCommands)
    {
        /* Encode multiple indirect draw commands if limit is exceeded */
        while (numCommands > 0)
        {
            const std::uint32_t drawCount = (numCommands % maxDrawIndirectCount_);
            vkCmdDrawIndexedIndirect(commandBuffer_, bufferVK.GetVkBuffer(), offset, drawCount, 0);
            numCommands -= drawCount;
            offset += stride;
        }
    }
    else
        vkCmdDrawIndexedIndirect(commandBuffer_, bufferVK.GetVkBuffer(), offset, numCommands, stride);
}

void VKCommandBuffer::DrawStreamOutput()
{
    LLGL_ASSERT_VK_EXT(EXT_transform_feedback);
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDrawIndirectByteCountEXT(commandBuffer_, 1, 0, iaState_.ia0XfbCounterBuffer, iaState_.ia0XfbCounterBufferOffset, 0, iaState_.ia0VertexStride);
}

/* ----- Compute ----- */

void VKCommandBuffer::Dispatch(std::uint32_t numWorkGroupsX, std::uint32_t numWorkGroupsY, std::uint32_t numWorkGroupsZ)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    vkCmdDispatch(commandBuffer_, numWorkGroupsX, numWorkGroupsY, numWorkGroupsZ);
}

void VKCommandBuffer::DispatchIndirect(Buffer& buffer, std::uint64_t offset)
{
    FlushDescriptorCache();
    SubmitAutoPipelineBarrier();
    auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
    vkCmdDispatchIndirect(commandBuffer_, bufferVK.GetVkBuffer(), offset);
}

/* ----- Debugging ----- */

void VKCommandBuffer::PushDebugGroup(const char* name)
{
    #if VK_EXT_debug_utils
    if (HasExtension(VKExt::EXT_debug_utils))
    {
        VkDebugUtilsLabelEXT debugUtilsLabel;
        {
            debugUtilsLabel.sType       = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
            debugUtilsLabel.pNext       = nullptr;
            debugUtilsLabel.pLabelName  = name;
            debugUtilsLabel.color[0]    = 0.0f;
            debugUtilsLabel.color[1]    = 0.0f;
            debugUtilsLabel.color[2]    = 0.0f;
            debugUtilsLabel.color[3]    = 0.0f;
        }
        vkCmdBeginDebugUtilsLabelEXT(commandBuffer_, &debugUtilsLabel);
    }
    else
    #endif // /VK_EXT_debug_utils
    if (HasExtension(VKExt::EXT_debug_marker))
    {
        VkDebugMarkerMarkerInfoEXT markerInfo;
        {
            markerInfo.sType        = VK_STRUCTURE_TYPE_DEBUG_MARKER_MARKER_INFO_EXT;
            markerInfo.pNext        = nullptr;
            markerInfo.pMarkerName  = name;
            markerInfo.color[0]     = 0.0f;
            markerInfo.color[1]     = 0.0f;
            markerInfo.color[2]     = 0.0f;
            markerInfo.color[3]     = 0.0f;
        }
        vkCmdDebugMarkerBeginEXT(commandBuffer_, &markerInfo);
    }
}

void VKCommandBuffer::PopDebugGroup()
{
    #if VK_EXT_debug_utils
    if (HasExtension(VKExt::EXT_debug_utils))
        vkCmdEndDebugUtilsLabelEXT(commandBuffer_);
    else
    #endif
    if (HasExtension(VKExt::EXT_debug_marker))
        vkCmdDebugMarkerEndEXT(commandBuffer_);
}

/* ----- Extensions ----- */

void VKCommandBuffer::DoNativeCommand(const void* nativeCommand, std::size_t nativeCommandSize)
{
    // dummy
}

bool VKCommandBuffer::GetNativeHandle(void* nativeHandle, std::size_t nativeHandleSize)
{
    if (nativeHandle != nullptr && nativeHandleSize == sizeof(Vulkan::CommandBufferNativeHandle))
    {
        auto* nativeHandleVK = static_cast<Vulkan::CommandBufferNativeHandle*>(nativeHandle);
        nativeHandleVK->commandBuffer = commandBuffer_;
        return true;
    }
    return false;
}

/* ----- Variable Rate Shading (VRS) ----- */

void VKCommandBuffer::SetShadingRate(ShadingRate shadingRate)
{
    #if VK_KHR_fragment_shading_rate
    if (HasExtension(VKExt::KHR_fragment_shading_rate))
    {
        const VkExtent2D fragmentSize = VKTypes::ToVkExtent(GetShadingRateSize(shadingRate));
        const VkFragmentShadingRateCombinerOpKHR combinerOps[2] =
        {
            VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR,
            VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR,
        };
        vkCmdSetFragmentShadingRateKHR(commandBuffer_, &fragmentSize, combinerOps);
    }
    #endif
}

#if VK_KHR_fragment_shading_rate
static VkFragmentShadingRateCombinerOpKHR ToVkShadingRateOp(ShadingRateOp shadingRateOp)
{
    switch (shadingRateOp)
    {
        case ShadingRateOp::Keep:       return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR;
        case ShadingRateOp::Replace:    return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR;
        case ShadingRateOp::Min:        return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_MIN_KHR;
        case ShadingRateOp::Max:        return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_MAX_KHR;
        case ShadingRateOp::Sum:        return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_MUL_KHR;
    }
    LLGL_TRAP_VK_MAP(ShadingRateOp, shadingRateOp, VkFragmentShadingRateCombinerOpKHR);
}
#endif

void VKCommandBuffer::SetShadingRate(ShadingRate shadingRate, ShadingRateOp combinerOpX, ShadingRateOp combinerOpY)
{
    #if VK_KHR_fragment_shading_rate
    if (HasExtension(VKExt::KHR_fragment_shading_rate))
    {
        const VkExtent2D fragmentSize = VKTypes::ToVkExtent(GetShadingRateSize(shadingRate));
        const VkFragmentShadingRateCombinerOpKHR combinerOps[2] =
        {
            ToVkShadingRateOp(combinerOpX),
            ToVkShadingRateOp(combinerOpY),
        };
        vkCmdSetFragmentShadingRateKHR(commandBuffer_, &fragmentSize, combinerOps);
    }
    #endif
}

/* ----- Mesh pipeline ----- */

void VKCommandBuffer::DrawMesh(
    std::uint32_t   numWorkGroupsX,
    std::uint32_t   numWorkGroupsY,
    std::uint32_t   numWorkGroupsZ)
{
    #if VK_EXT_mesh_shader
    if (HasExtension(VKExt::EXT_mesh_shader))
    {
        FlushDescriptorCache();
        SubmitAutoPipelineBarrier();
        vkCmdDrawMeshTasksEXT(commandBuffer_, numWorkGroupsX, numWorkGroupsY, numWorkGroupsZ);
    }
    #endif // /VK_EXT_mesh_shader
}

void VKCommandBuffer::DrawMeshIndirect(
    LLGL::Buffer&   buffer,
    std::uint64_t   offset,
    std::uint32_t   numCommands,
    std::uint32_t   stride)
{
    #if VK_EXT_mesh_shader
    if (HasExtension(VKExt::EXT_mesh_shader))
    {
        FlushDescriptorCache();
        SubmitAutoPipelineBarrier();
        auto& bufferVK = LLGL_CAST(VKBuffer&, buffer);
        vkCmdDrawMeshTasksIndirectEXT(commandBuffer_, bufferVK.GetVkBuffer(), static_cast<VkDeviceSize>(offset), numCommands, stride);
    }
    #endif // /VK_EXT_mesh_shader
}

void VKCommandBuffer::DrawMeshIndirect(
    LLGL::Buffer&   argumentsBuffer,
    std::uint64_t   argumentsOffset,
    LLGL::Buffer&   countBuffer,
    std::uint64_t   countOffset,
    std::uint32_t   maxNumCommands,
    std::uint32_t   stride)
{
    #if VK_EXT_mesh_shader
    if (HasExtension(VKExt::EXT_mesh_shader))
    {
        FlushDescriptorCache();
        SubmitAutoPipelineBarrier();
        auto& argumentsBufferVK = LLGL_CAST(VKBuffer&, argumentsBuffer);
        auto& countBufferVK = LLGL_CAST(VKBuffer&, countBuffer);
        vkCmdDrawMeshTasksIndirectCountEXT(
            commandBuffer_,
            argumentsBufferVK.GetVkBuffer(),
            static_cast<VkDeviceSize>(argumentsOffset),
            countBufferVK.GetVkBuffer(),
            static_cast<VkDeviceSize>(countOffset),
            maxNumCommands,
            stride
        );
    }
    #endif // /VK_EXT_mesh_shader
}


/*
 * ======= Private: =======
 */

void VKCommandBuffer::CreateStagingBufferPools(VKDeviceMemoryManager& deviceMemoryMngr, VkDeviceSize minStagingPoolSize)
{
    /* Create command allocators and descriptor heap pools */
    constexpr VkDeviceSize minStagingChunkSize = 256;
    minStagingPoolSize = std::max(minStagingChunkSize, minStagingPoolSize);

    for_range(i, commandBufferRing_.GetCount())
        stagingBufferPools_[i].InitializeDevice(&deviceMemoryMngr, minStagingPoolSize);
}

void VKCommandBuffer::ClearFramebufferAttachments(std::uint32_t numAttachments, const VkClearAttachment* attachments)
{
    if (numAttachments > 0)
    {
        /* Clear framebuffer attachments at the entire image region */
        VkClearRect clearRect;
        {
            clearRect.rect              = framebufferRenderArea_;
            clearRect.baseArrayLayer    = 0;
            clearRect.layerCount        = 1;
        }
        vkCmdClearAttachments(commandBuffer_, numAttachments, attachments, 1, &clearRect);
    }
}

static void ToVkClearDepthStencil(VkClearDepthStencilValue& dst, float srcDepth, std::uint32_t srcStencil)
{
    dst.depth   = srcDepth;
    dst.stencil = srcStencil;
}

void VKCommandBuffer::ConvertRenderPassClearValues(
    const VKRenderPass& renderPass,
    std::uint32_t&      dstClearValuesCount,
    VkClearValue*       dstClearValues,
    std::uint32_t       srcClearValuesCount,
    const ClearValue*   srcClearValues)
{
    /* Fill array of clear values */
    dstClearValuesCount     = renderPass.GetNumClearValues();

    std::uint64_t   clearValuesMask     = renderPass.GetClearValuesMask();
    std::uint8_t    depthStencilIndex   = renderPass.GetDepthStencilIndex();

    const VkClearColorValue         defaultClearColor           = { { 0.0f, 0.0f, 0.0f, 0.0f } };
    const VkClearDepthStencilValue  defaultClearDepthStencil    = { 1.0f, 0 };

    std::uint32_t srcIndex = 0;

    for_range(i, dstClearValuesCount)
    {
        /* Check if current attachment index requires a clear value */
        if (((clearValuesMask >> i) & 0x1ull) != 0)
        {
            /* Select destination Vulkan clear value */
            VkClearValue& dst = dstClearValues[i];

            if (srcIndex < srcClearValuesCount)
            {
                /* Set specified clear parameter */
                const ClearValue& src = srcClearValues[srcIndex++];
                if (i == depthStencilIndex)
                    ToVkClearDepthStencil(dst.depthStencil, src.depth, src.stencil);
                else
                    ToVkClearColor(dst.color, src.color);
            }
            else
            {
                /* Set default clear parameters */
                if (i == depthStencilIndex)
                    dst.depthStencil = defaultClearDepthStencil;
                else
                    dst.color = defaultClearColor;
            }
        }
    }
}

void VKCommandBuffer::PauseRenderPass()
{
    vkCmdEndRenderPass(commandBuffer_);
}

void VKCommandBuffer::ResumeRenderPass()
{
    /* Record begin of render pass */
    VkRenderPassBeginInfo beginInfo;
    {
        beginInfo.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        beginInfo.pNext             = nullptr;
        beginInfo.renderPass        = secondaryRenderPass_;
        beginInfo.framebuffer       = framebuffer_;
        beginInfo.renderArea        = framebufferRenderArea_;
        beginInfo.clearValueCount   = 0;
        beginInfo.pClearValues      = nullptr;
    }
    vkCmdBeginRenderPass(commandBuffer_, &beginInfo, subpassContents_);
}

bool VKCommandBuffer::IsInsideRenderPass() const
{
    return (recordState_ == RecordState::InsideRenderPass);
}

void VKCommandBuffer::BufferPipelineBarrier(
    VkBuffer                buffer,
    VkDeviceSize            offset,
    VkDeviceSize            size,
    VkAccessFlags           srcAccessMask,
    VkAccessFlags           dstAccessMask,
    VkPipelineStageFlags    srcStageMask,
    VkPipelineStageFlags    dstStageMask)
{
    VkBufferMemoryBarrier barrier;
    {
        barrier.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        barrier.pNext               = nullptr;
        barrier.srcAccessMask       = srcAccessMask;
        barrier.dstAccessMask       = dstAccessMask;
        barrier.srcQueueFamilyIndex = 0;
        barrier.dstQueueFamilyIndex = 0;
        barrier.buffer              = buffer;
        barrier.offset              = offset;
        barrier.size                = size;
    }
    vkCmdPipelineBarrier(commandBuffer_, srcStageMask, dstStageMask, 0, 0, nullptr, 1, &barrier, 0, nullptr);
}

void VKCommandBuffer::FlushDescriptorCache()
{
    if (descriptorCache_ != nullptr && descriptorCache_->IsInvalidated())
    {
        VkDescriptorSet descriptorSet = descriptorCache_->FlushDescriptorSet(*descriptorSetPool_, descriptorSetWriter_);
        boundPipelineState_->BindDynamicDescriptorSet(commandBuffer_, descriptorSet);
    }
}

void VKCommandBuffer::SubmitAutoPipelineBarrier()
{
    FlushPendingStreamOutputBarrier();

    if (boundPipelineBarrier_ != nullptr && boundPipelineBarrier_->IsActive())
    {
        /* Synchronize storage writes of previous commands, then mark this command as writing storage resources */
        const VkPipelineStageFlags stageMask = boundPipelineBarrier_->GetStageMask();
        FlushPendingStorageWriteBarrier(stageMask);
        pendingStorageWriteStages_ |= stageMask;
    }
}

void VKCommandBuffer::SubmitMemoryBarrier(
    VkAccessFlags           srcAccessMask,
    VkAccessFlags           dstAccessMask,
    VkPipelineStageFlags    srcStageMask,
    VkPipelineStageFlags    dstStageMask)
{
    const bool isInsideRenderPass = IsInsideRenderPass();
    if (isInsideRenderPass)
        PauseRenderPass();

    RecordMemoryBarrier(srcAccessMask, dstAccessMask, srcStageMask, dstStageMask);

    if (isInsideRenderPass)
        ResumeRenderPass();
}

void VKCommandBuffer::RecordMemoryBarrier(
    VkAccessFlags           srcAccessMask,
    VkAccessFlags           dstAccessMask,
    VkPipelineStageFlags    srcStageMask,
    VkPipelineStageFlags    dstStageMask)
{
    VkMemoryBarrier barrier;
    {
        barrier.sType           = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        barrier.pNext           = nullptr;
        barrier.srcAccessMask   = srcAccessMask;
        barrier.dstAccessMask   = dstAccessMask;
    }
    vkCmdPipelineBarrier(commandBuffer_, srcStageMask, dstStageMask, 0, 1, &barrier, 0, nullptr, 0, nullptr);
}

void VKCommandBuffer::RecordPreTransferBarrier()
{
    /* Previous commands may have written or still read the transfer source and destination, e.g. atomic counters or indirect arguments */
    RecordMemoryBarrier(
        VK_ACCESS_MEMORY_WRITE_BIT,
        VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT
    );
}

void VKCommandBuffer::RecordPostTransferBarrier()
{
    /* Transfer results can be consumed by any subsequent command, including indirect arguments and other transfers */
    RecordMemoryBarrier(
        VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
    );
}

bool VKCommandBuffer::CanSubmitBarrier() const
{
    /* Render pass cannot be paused while transform-feedback is active */
    return !isStreamOutputActive_;
}

void VKCommandBuffer::FlushPendingStorageWriteBarrier(VkPipelineStageFlags dstStageMask)
{
    if (pendingStorageWriteStages_ != 0 && CanSubmitBarrier())
    {
        /* Storage buffers can also be consumed as indirect arguments, index buffers, or vertex buffers, e.g. by GPU-driven culling */
        SubmitMemoryBarrier(
            VK_ACCESS_SHADER_WRITE_BIT,
            VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_INDEX_READ_BIT | VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT,
            pendingStorageWriteStages_,
            dstStageMask | VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_VERTEX_INPUT_BIT
        );
        pendingStorageWriteStages_ = 0;
    }
}

void VKCommandBuffer::FlushPendingStreamOutputBarrier()
{
    if (hasPendingStreamOutputBarrier_ && CanSubmitBarrier())
    {
        /* Stream-output results are read as vertex input and as vertex count, and overwritten by the next stream output */
        SubmitMemoryBarrier(
            VK_ACCESS_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT,
            VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT | VK_ACCESS_TRANSFORM_FEEDBACK_WRITE_BIT_EXT,
            VK_PIPELINE_STAGE_TRANSFORM_FEEDBACK_BIT_EXT | VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
            VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_VERTEX_INPUT_BIT | VK_PIPELINE_STAGE_TRANSFORM_FEEDBACK_BIT_EXT
        );
        hasPendingStreamOutputBarrier_ = false;
    }
}

void VKCommandBuffer::AcquireNextBuffer()
{
    commandBuffer_ = commandBufferRing_.AcquireNextBuffer();

    /* Make next command buffer current and reset pools and context */
    descriptorSetPool_ = &(descriptorSetPoolArray_[commandBufferRing_.GetIndex()]);
    descriptorSetPool_->Reset();
    context_.Reset(commandBuffer_);

    stagingBufferPools_[commandBufferRing_.GetIndex()].Reset();
}

void VKCommandBuffer::ResetRecordStatesBegin()
{
    recordState_                            = RecordState::OutsideRenderPass;
    framebufferRenderArea_.offset.x         = 0;
    framebufferRenderArea_.offset.y         = 0;
    framebufferRenderArea_.extent.width     = static_cast<std::uint32_t>(INT32_MAX); // Must avoid int32 overflow
    framebufferRenderArea_.extent.height    = static_cast<std::uint32_t>(INT32_MAX); // Must avoid int32 overflow
    hasDynamicScissorRect_                  = false;
    isAnyQueryReset_                        = false;
    pendingStorageWriteStages_              = 0;
    hasPendingStreamOutputBarrier_          = false;
    isStreamOutputActive_                   = false;
    swapChainsToSync_.clear();
}

void VKCommandBuffer::ResetRecordStatesEnd()
{
    boundSwapChain_         = nullptr;
    boundBindingTable_      = nullptr;
    boundPipelineState_     = nullptr;
    boundPipelineBarrier_   = nullptr;
    descriptorCache_        = nullptr;
}

void VKCommandBuffer::CmdResetQueryPool(VkQueryPool queryPool, std::uint32_t firstQuery, std::uint32_t queryCount)
{
    const std::uint32_t cmdBufferIndex = commandBufferRing_.GetIndex();

    /* If this is the first query to reset, start recording commands for the reset-query command buffer */
    VkCommandBuffer cmdBuffer = commandBufferRing_.GetVkCommandBuffer(VKCommandBufferRing::CommandType_ResetQuery);

    if (!isAnyQueryReset_)
    {
        isAnyQueryReset_ = true;

        /* Create event if not done yet */
        if (!resetQueryEvents_[cmdBufferIndex])
        {
            resetQueryEvents_[cmdBufferIndex] = VKPtr<VkEvent>{ device_, vkDestroyEvent };
            VkEventCreateInfo createInfo;
            {
                createInfo.sType = VK_STRUCTURE_TYPE_EVENT_CREATE_INFO;
                createInfo.pNext = nullptr;
                createInfo.flags = VK_EVENT_CREATE_DEVICE_ONLY_BIT;
            }
            VkResult result = vkCreateEvent(device_, &createInfo, nullptr, resetQueryEvents_[cmdBufferIndex].GetAddressOf());
            VKThrowIfCreateFailed(result, "VkEvent", "for concurrent reset-query command buffer");
        }

        /* Encode command to wait for the event that the concurrent command buffer for query resets has finished */
        VkEvent event = resetQueryEvents_[cmdBufferIndex].Get();
        vkCmdWaitEvents(commandBuffer_, 1, &event, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT, 0, nullptr, 0, nullptr, 0, nullptr);

        /* Begin concurrent command buffer to reset query pools before the primary command buffer starts using them */
        VkCommandBufferBeginInfo beginInfo;
        {
            beginInfo.sType             = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            beginInfo.pNext             = nullptr;
            beginInfo.flags             = (usageFlags_ & VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
            beginInfo.pInheritanceInfo  = nullptr;
        }
        VkResult result = vkBeginCommandBuffer(cmdBuffer, &beginInfo);
        VKThrowIfFailed(result, "failed to begin Vulkan command buffer to reset query pools");
    }

    /* Encode next query reset command */
    vkCmdResetQueryPool(cmdBuffer, queryPool, firstQuery, queryCount);
}

void VKCommandBuffer::FinishResetQueryCommands()
{
    if (isAnyQueryReset_)
    {
        /* Encode reset event command at the end of the primary command buffer */
        VkEvent event = resetQueryEvents_[commandBufferRing_.GetIndex()].Get();
        vkCmdResetEvent(commandBuffer_, event, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);

        /* Encode event in the concurrent command buffer to signal that resetting query pools has finished */
        VkCommandBuffer cmdBuffer = commandBufferRing_.GetVkCommandBuffer(VKCommandBufferRing::CommandType_ResetQuery);
        vkCmdSetEvent(cmdBuffer, event, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT);

        /* Finish encoding concurrent command buffer */
        vkEndCommandBuffer(cmdBuffer);
    }
}


} // /namespace LLGL



// ================================================================================
