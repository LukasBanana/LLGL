/*
 * VKPipelineBarrier.h
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#ifndef LLGL_VK_PIPELINE_BARRIER_H
#define LLGL_VK_PIPELINE_BARRIER_H


#include <LLGL/Container/SmallVector.h>
#include "../VKPtr.h"
#include "../Vulkan.h"
#include <memory>
#include <cstdint>


namespace LLGL
{


class Resource;

// Helper class to manage information for a Vulkan pipeline barrier command.
class VKPipelineBarrier
{

    public:

        // Returns true if this barrier is active in any stage.
        bool IsActive() const;

        // Returns the shader stages whose storage resources this barrier synchronizes.
        inline VkPipelineStageFlags GetStageMask() const
        {
            return dstStageMask_;
        }

        std::uint32_t AllocateBufferBarrier(VkPipelineStageFlags stageFlags);
        std::uint32_t AllocateImageBarrier(VkPipelineStageFlags stageFlags);

        void SetBufferBarrier(std::uint32_t index, VkBuffer buffer);
        void SetImageBarrier(std::uint32_t index, VkImage image);

    private:

        void MarkStageFlags(VkPipelineStageFlags stageFlags);

        //void InsertMemoryBarrier(VkPipelineStageFlags stageFlags, VkAccessFlags srcAccess, VkAccessFlags dstAccess);
        void InitializeBufferMemoryBarrier(VkBufferMemoryBarrier& outBarrier, VkAccessFlags srcAccess, VkAccessFlags dstAccess);
        void InitializeImageMemoryBarrier(VkImageMemoryBarrier& outBarrier, VkAccessFlags srcAccess, VkAccessFlags dstAccess);

    private:

        VkPipelineStageFlags                    srcStageMask_   = 0;
        VkPipelineStageFlags                    dstStageMask_   = 0;
      //SmallVector<VkMemoryBarrier, 1u>        memoryBarriers_;
        SmallVector<VkBufferMemoryBarrier, 1u>  bufferBarriers_;
        SmallVector<VkImageMemoryBarrier, 1u>   imageBarriers_;

};

using VKPipelineBarrierPtr = std::unique_ptr<VKPipelineBarrier>;


} // /namespace LLGL


#endif



// ================================================================================
