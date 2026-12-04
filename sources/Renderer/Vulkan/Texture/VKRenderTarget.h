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

        // Transitions the image layouts for all texture attachments that are specified in this render-target's render-pass.
        void OverrideImageLayoutsForRenderPass();

        // Returns the Vulkan framebuffer object.
        inline VkFramebuffer GetVkFramebuffer() const
        {
            return framebuffer_;
        }

        // Returns the Vulkan render pass object.
        inline VkRenderPass GetVkRenderPass() const
        {
            return renderPass_->GetVkRenderPass();
        }

        // Returns true if this render target has a depth-stencil resolve target.
        inline bool HasDepthStencilResolveTarget() const
        {
            return hasDepthStencilResolve_;
        }

        // Returns the secondary Vulkan render pass object.
        inline VkRenderPass GetSecondaryVkRenderPass() const
        {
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
            VkAttachmentLoadOp              attachmentsLoadOp
        );

        void CreateDefaultRenderPass(const VKPhysicalDevice& physicalDevice, VkDevice device, const RenderTargetDescriptor& desc);
        void CreateSecondaryRenderPass(const VKPhysicalDevice& physicalDevice, VkDevice device, const RenderTargetDescriptor& desc);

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

        struct AttachmentView
        {
            inline AttachmentView(VkDevice device) :
                imageView { device, vkDestroyImageView }
            {
            }

            inline AttachmentView(AttachmentView&& rhs) noexcept :
                texture   { rhs.texture              },
                layout    { rhs.layout               },
                imageView { std::move(rhs.imageView) }
            {
            }

            inline AttachmentView(VKTexture* texture, VkImageLayout layout, VKPtr<VkImageView>&& imageView) :
                texture   { texture              },
                layout    { layout               },
                imageView { std::move(imageView) }
            {
            }

            AttachmentView(const AttachmentView&) = delete;
            AttachmentView& operator = (const AttachmentView&) = delete;

            VKTexture*          texture     = nullptr;
            VkImageLayout       layout      = VK_IMAGE_LAYOUT_UNDEFINED;
            VKPtr<VkImageView>  imageView;
        };

    private:

        using VKColorBufferPtr = std::unique_ptr<VKColorBuffer>;

        Extent2D                        resolution_;

        VKPtr<VkFramebuffer>            framebuffer_;
        const VKRenderPass*             renderPass_             = nullptr;
        VKRenderPass                    defaultRenderPass_;
        VKRenderPass                    secondaryRenderPass_;

        std::vector<AttachmentView>     attachmentViews_;

        VKDepthStencilBuffer            depthStencilBuffer_;
        VKDepthStencilBuffer            depthStencilResolveBuffer_;                     // Internal depth-stencil resolve target if the render pass resolves depth-stencil without a resolve texture
        Format                          depthStencilFormat_     = Format::Undefined;    // Format either from internal depth-stencil buffer or attachmed texture.
        std::vector<VKColorBufferPtr>   colorBuffers_;                                  // Internal color buffers for multi-sampling

        std::uint32_t                   numColorAttachments_    = 0;
        VkSampleCountFlagBits           sampleCountBits_        = VK_SAMPLE_COUNT_1_BIT;
        std::uint32_t                   numViews_               = 1;    // Number of views for multiview rendering (from the render pass), or 1.
        bool                            hasDepthStencilResolve_ = false;

};


} // /namespace LLGL


#endif



// ================================================================================
