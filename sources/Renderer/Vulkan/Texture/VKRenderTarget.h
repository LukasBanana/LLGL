/*
 * VKRenderTarget.h
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#ifndef LLGL_VK_RENDER_TARGET_H
#define LLGL_VK_RENDER_TARGET_H


#include <LLGL/RenderTarget.h>
#include "../Vulkan.h"
#include "../VKPtr.h"
#include "../RenderState/VKRenderPass.h"
#include "VKDepthStencilBuffer.h"
#include "VKColorBuffer.h"
#include <memory>
#include <vector>


namespace LLGL
{


class VKTexture;
class VKCommandContext;
class VKPhysicalDevice;

class VKRenderTarget final : public RenderTarget
{

    public:

        #include <LLGL/Backend/RenderTarget.inl>

    public:

        VKRenderTarget(
            const VKPhysicalDevice&         physicalDevice,
            VkDevice                        device,
            VKDeviceMemoryManager&          deviceMemoryMngr,
            const RenderTargetDescriptor&   desc
        );

    public:

        // Returns true if this render target has multi-sampling enabled.
        bool HasMultiSampling() const;

        // Returns the Vulkan framebuffer object.
        inline VkFramebuffer GetVkFramebuffer() const
        {
            return framebuffer_;
        }

        // Returns the Vulkan render pass object this render target begins with by default.
        inline VkRenderPass GetVkRenderPass() const
        {
            return primaryNativeRenderPass_;
        }

        /*
        Returns a Vulkan render pass that is compatible with the specified one and has its load and store operations,
        but begins and ends in the default layouts of this render target's attachments. Creates it on first use.
        */
        VkRenderPass GetOrCreateVkRenderPass(const VKRenderPass& renderPass);

        // Returns true if this render target has a depth-stencil resolve target.
        inline bool HasDepthStencilResolveTarget() const
        {
            return hasDepthStencilResolve_;
        }

        // Returns the secondary Vulkan render pass object to resume a paused render pass.
        inline VkRenderPass GetSecondaryVkRenderPass(bool isDepthStencilReadOnly = false) const
        {
            if (isDepthStencilReadOnly && readOnlySecondaryRenderPass_.GetVkRenderPass() != VK_NULL_HANDLE)
                return readOnlySecondaryRenderPass_.GetVkRenderPass();
            else
                return secondaryRenderPass_.GetVkRenderPass();
        }

        // Returns the render target resolution as VkExtent2D.
        inline VkExtent2D GetVkExtent() const
        {
            return { resolution_.width, resolution_.height };
        }

    private:

        /*
        Returns true if this render target resolves its multi-sampled depth-stencil attachment into a
        single-sampled texture. Unlike a color resolve, this is opt-in: leaving it off is what lets the
        multi-sampled depth buffer stay in tile memory.
        */
        bool HasDepthStencilResolve(const RenderTargetDescriptor& desc) const;

        void CreateRenderPass(
            const VKPhysicalDevice&         physicalDevice,
            VkDevice                        device,
            const RenderTargetDescriptor&   desc,
            VKRenderPass&                   renderPass,
            VkAttachmentLoadOp              attachmentsLoadOp,
            bool                            isDepthStencilReadOnly = false
        );

        void CreateDefaultRenderPass(const VKPhysicalDevice& physicalDevice, VkDevice device, const RenderTargetDescriptor& desc);
        void CreateSecondaryRenderPass(const VKPhysicalDevice& physicalDevice, VkDevice device, const RenderTargetDescriptor& desc);

        /*
        Creates a render pass compatible with 'sourceRenderPass' that has its load/store operations and resolve modes,
        but this render target's attachment layouts. Vulkan ignores operations and layouts for render pass compatibility.
        */
        void CreateRenderPassCopy(VKRenderPass& outRenderPass, const VKRenderPass& sourceRenderPass);

        VkImageView CreateAttachmentImageView(
            VkDevice                    device,
            VKTexture*                  textureVK,
            Format                      format,
            const AttachmentDescriptor& attachmentDesc
        );

        VkImageView CreateColorBuffer(VKDeviceMemoryManager& deviceMemoryMngr, Format format);
        VkImageView CreateDepthStencilBuffer(VKDeviceMemoryManager& deviceMemoryMngr, Format format);

        void CreateFramebuffer(
            VkDevice                        device,
            VKDeviceMemoryManager&          deviceMemoryMngr,
            const RenderTargetDescriptor&   desc
        );

    private:

        using VKColorBufferPtr = std::unique_ptr<VKColorBuffer>;

        // Copy of a render pass that was used with this render target; see CreateRenderPassCopy().
        struct RenderPassCopy
        {
            std::uint64_t                   sourceID;   // Unique ID of the source render pass; IDs are never reused, so released render passes cannot match.
            std::unique_ptr<VKRenderPass>   renderPass;
        };

    private:

        const VKPhysicalDevice&                 physicalDevice_;
        VkDevice                                device_                     = VK_NULL_HANDLE;

        Extent2D                                resolution_;

        VKPtr<VkFramebuffer>                    framebuffer_;
        const VKRenderPass*                     renderPass_                 = nullptr;
        VKRenderPass                            defaultRenderPass_;
        VKRenderPass                            secondaryRenderPass_;
        VKRenderPass                            readOnlySecondaryRenderPass_;                       // Resumes render passes that only read the depth-stencil attachment
        VkRenderPass                            primaryNativeRenderPass_    = VK_NULL_HANDLE;       // Either from 'defaultRenderPass_' or a copy of the render pass from the descriptor

        std::vector<VkAttachmentDescription>    attachmentDescs_;                                   // Attachment descriptors with this render target's formats and layouts
        std::vector<RenderPassCopy>             renderPassCopies_;                                  // Render pass copies created on first use; never shrinks until this render target is released
        std::size_t                             lastRenderPassCopy_         = 0;                    // Index into 'renderPassCopies_' of the copy that was returned last

        std::vector<VKPtr<VkImageView>>         attachmentViews_;

        VKDepthStencilBuffer                    depthStencilBuffer_;
        VKDepthStencilBuffer                    depthStencilResolveBuffer_;                         // Internal target if the render pass resolves depth-stencil without a resolve texture
        Format                                  depthStencilFormat_         = Format::Undefined;    // Format either from internal depth-stencil buffer or attachmed texture.
        std::vector<VKColorBufferPtr>           colorBuffers_;                                      // Internal color buffers for multi-sampling

        std::uint32_t                           numColorAttachments_        = 0;
        VkSampleCountFlagBits                   sampleCountBits_            = VK_SAMPLE_COUNT_1_BIT;
        std::uint32_t                           numViews_                   = 1;                    // Number of views for multiview rendering (from the render pass), or 1.
        bool                                    hasDepthStencilResolve_     = false;

};


} // /namespace LLGL


#endif



// ================================================================================
