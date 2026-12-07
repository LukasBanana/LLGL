/*
 * VKRenderTarget.cpp
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#include "VKRenderTarget.h"
#include "VKTexture.h"
#include "../VKPhysicalDevice.h"
#include "../Command/VKCommandContext.h"
#include "../Ext/VKExtensionRegistry.h"
#include "../Memory/VKDeviceMemoryManager.h"
#include "../../CheckedCast.h"
#include "../../RenderTargetUtils.h"
#include "../../../Core/CoreUtils.h"
#include "../../../Core/Assertion.h"
#include "../VKCore.h"
#include "../VKTypes.h"
#include <vector>
#include <algorithm>
#include <LLGL/Utils/ForRange.h>


namespace LLGL
{


VKRenderTarget::VKRenderTarget(
    const VKPhysicalDevice&         physicalDevice,
    VkDevice                        device,
    VKDeviceMemoryManager&          deviceMemoryMngr,
    const RenderTargetDescriptor&   desc)
:
    physicalDevice_              { physicalDevice                             },
    device_                      { device                                     },
    resolution_                  { desc.resolution                            },
    framebuffer_                 { device, vkDestroyFramebuffer               },
    defaultRenderPass_           { device                                     },
    secondaryRenderPass_         { device                                     },
    readOnlySecondaryRenderPass_ { device                                     },
    depthStencilBuffer_          { device                                     },
    depthStencilResolveBuffer_   { device                                     },
    numColorAttachments_         { NumActiveColorAttachments(desc)            },
    sampleCountBits_             { VKTypes::ToVkSampleCountBits(desc.samples) }
{
    hasDepthStencilResolve_ = HasDepthStencilResolve(desc);

    if (desc.renderPass)
    {
        /* Get render pass from descriptor; multiview view count comes from that render pass's view mask */
        renderPass_ = LLGL_CAST(const VKRenderPass*, desc.renderPass);
        numViews_ = renderPass_->GetNumViews();
    }
    else
    {
        /*
        Create a default render pass. Its view count comes from RenderTargetDescriptor::views, so a multiview
        render target can be created without an explicit render pass; the default pass derives its per-attachment
        final layouts from each attachment texture's bind flags (e.g. color attachments end in
        COLOR_ATTACHMENT_OPTIMAL), which is what offscreen/XR images need -- unlike a swap-chain-style render pass.
        */
        numViews_ = (desc.views > 1 ? desc.views : 1);
        CreateDefaultRenderPass(physicalDevice, device, desc);
        renderPass_ = (&defaultRenderPass_);
    }
    CreateSecondaryRenderPass(physicalDevice, device, desc);
    CreateFramebuffer(device, deviceMemoryMngr, desc);

    /* Render passes from the descriptor end in swap-chain layouts, so begin with a copy that ends in this render target's layouts */
    primaryNativeRenderPass_ = GetOrCreateVkRenderPass(*renderPass_);
}

Extent2D VKRenderTarget::GetResolution() const
{
    return resolution_;
}

std::uint32_t VKRenderTarget::GetSamples() const
{
    return static_cast<std::uint32_t>(sampleCountBits_);
}

std::uint32_t VKRenderTarget::GetNumColorAttachments() const
{
    return numColorAttachments_;
}

bool VKRenderTarget::HasDepthAttachment() const
{
    return IsDepthFormat(depthStencilFormat_);
}

bool VKRenderTarget::HasStencilAttachment() const
{
    return IsStencilFormat(depthStencilFormat_);
}

const RenderPass* VKRenderTarget::GetRenderPass() const
{
    return renderPass_;
}

bool VKRenderTarget::HasMultiSampling() const
{
    return (sampleCountBits_ > VK_SAMPLE_COUNT_1_BIT);
}

VkRenderPass VKRenderTarget::GetOrCreateVkRenderPass(const VKRenderPass& renderPass)
{
    if (&renderPass == &defaultRenderPass_)
        return defaultRenderPass_.GetVkRenderPass();

    /* Find existing copy, starting with the one used last */
    const std::uint64_t sourceID = renderPass.GetUniqueID();
    if (lastRenderPassCopy_ < renderPassCopies_.size() && renderPassCopies_[lastRenderPassCopy_].sourceID == sourceID)
        return renderPassCopies_[lastRenderPassCopy_].renderPass->GetVkRenderPass();

    for_range(i, renderPassCopies_.size())
    {
        if (renderPassCopies_[i].sourceID == sourceID)
        {
            lastRenderPassCopy_ = i;
            return renderPassCopies_[i].renderPass->GetVkRenderPass();
        }
    }

    /* Create new copy of the render pass */
    std::unique_ptr<VKRenderPass> renderPassCopy = MakeUnique<VKRenderPass>(device_);
    CreateRenderPassCopy(*renderPassCopy, renderPass);
    lastRenderPassCopy_ = renderPassCopies_.size();
    renderPassCopies_.push_back(RenderPassCopy{ sourceID, std::move(renderPassCopy) });
    return renderPassCopies_.back().renderPass->GetVkRenderPass();
}


/*
 * ======= Private: =======
 */

/*
The layout an attachment is in before and after the render pass. For a texture this is its default layout,
which every other command and descriptor relies on; anonymous attachments only ever serve as attachments.
*/
static VkImageLayout GetFinalLayoutForAttachment(bool isDepthStencilFormat, long bindFlags, VkFormat format)
{
    if (bindFlags != 0)
        return VKTexture::GetDefaultVkImageLayout(bindFlags, format);
    else
        return (isDepthStencilFormat ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
}

/* Bind flags of the texture backing an attachment; 0 for an anonymous attachment, which cannot be sampled. */
static long GetAttachmentBindFlags(const AttachmentDescriptor& attachmentDesc)
{
    return (attachmentDesc.texture != nullptr ? attachmentDesc.texture->GetBindFlags() : 0);
}

static void InitVkAttachmentDesc(
    VkAttachmentDescription&    outDesc,
    VkFormat                    format,
    long                        bindFlags,
    VkSampleCountFlagBits       sampleCountBits,
    VkAttachmentLoadOp          loadOp)
{
    outDesc.flags               = 0;
    outDesc.format              = format;
    outDesc.samples             = sampleCountBits;
    outDesc.loadOp              = loadOp;
    outDesc.storeOp             = VK_ATTACHMENT_STORE_OP_STORE;
    if (VKTypes::IsVkFormatStencil(format))
    {
        outDesc.stencilLoadOp   = loadOp;
        outDesc.stencilStoreOp  = VK_ATTACHMENT_STORE_OP_STORE;
    }
    else
    {
        outDesc.stencilLoadOp   = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        outDesc.stencilStoreOp  = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }
    const VkImageLayout finalLayout = GetFinalLayoutForAttachment(VKTypes::IsVkFormatDepthStencil(format), bindFlags, format);
    outDesc.initialLayout       = (loadOp == VK_ATTACHMENT_LOAD_OP_LOAD ? finalLayout : VK_IMAGE_LAYOUT_UNDEFINED);
    outDesc.finalLayout         = finalLayout;
}

static VkFormat GetDepthStencilVkFormat(const Format format)
{
    if (IsDepthOrStencilFormat(format))
        return VKTypes::Map(format);
    else if (IsColorFormat(format))
        LLGL_TRAP("invalid color attachment to render target that has no texture");
    else
        LLGL_TRAP("unknown attachment type to render target that has no texture");
}

bool VKRenderTarget::HasDepthStencilResolve(const RenderTargetDescriptor& desc) const
{
    return
    (
        HasMultiSampling()                                      &&
        IsAttachmentEnabled(desc.depthStencilAttachment)        &&
        (
            desc.depthStencilResolveAttachment.texture != nullptr ||
            (desc.renderPass != nullptr && LLGL_CAST(const VKRenderPass*, desc.renderPass)->HasDepthStencilResolve())
        )
    );
}

void VKRenderTarget::CreateRenderPass(
    const VKPhysicalDevice&         physicalDevice,
    VkDevice                        device,
    const RenderTargetDescriptor&   desc,
    VKRenderPass&                   renderPass,
    VkAttachmentLoadOp              attachmentsLoadOp,
    bool                            isDepthStencilReadOnly)
{
    /* Uninitialized stack memory for attachment descriptors (one extra slot for the depth-stencil resolve target) */
    VkAttachmentDescription attachmentDescs[LLGL_MAX_NUM_ATTACHMENTS * 2];

    /* Initialize attachment descriptors */
    const bool          hasDepthStencil         = IsAttachmentEnabled(desc.depthStencilAttachment);
    const std::uint32_t numTargetAttachments    = (hasDepthStencil ? numColorAttachments_ + 1 : numColorAttachments_);

    for_range(i, numColorAttachments_)
    {
        /* Write Vulkan descriptor for color attachment */
        const AttachmentDescriptor& colorAttachment = desc.colorAttachments[i];
        VkFormat format = VKTypes::Map(GetAttachmentFormat(colorAttachment));
        InitVkAttachmentDesc(attachmentDescs[i], format, GetAttachmentBindFlags(colorAttachment), sampleCountBits_, attachmentsLoadOp);
    }

    if (hasDepthStencil)
    {
        /* Write Vulkan descriptor for depth-stencil attachment */
        const AttachmentDescriptor& depthStencilAttachment = desc.depthStencilAttachment;
        VkFormat format = GetDepthStencilVkFormat(GetAttachmentFormat(depthStencilAttachment));
        InitVkAttachmentDesc(attachmentDescs[numColorAttachments_], format, GetAttachmentBindFlags(depthStencilAttachment), sampleCountBits_, attachmentsLoadOp);
    }

    /* Initialize attachment descriptors for multi-sampled color attachments */
    if (HasMultiSampling())
    {
        /* Take color attachment format descriptors for multi-sampled attachments */
        for_range(i, numColorAttachments_)
        {
            const AttachmentDescriptor& resolveAttachment = desc.resolveAttachments[i];
            if (resolveAttachment.texture != nullptr)
            {
                VkFormat format = VKTypes::Map(GetAttachmentFormat(resolveAttachment));
                InitVkAttachmentDesc(attachmentDescs[numTargetAttachments + i], format, GetAttachmentBindFlags(resolveAttachment), VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_DONT_CARE);

                /*
                The multi-sampled color attachment is resolved into the attachment above, so its own contents are
                never read after the pass and storing them is pure bandwidth - on a tile-based GPU this is what
                lets the multi-sample surface stay on chip and never reach main memory.

                Only for the DONT_CARE variant: the secondary render pass loads its attachments to resume a
                paused pass, and discarding the contents it is about to reload would lose them.
                */
                if (attachmentsLoadOp != VK_ATTACHMENT_LOAD_OP_LOAD)
                    attachmentDescs[i].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            }
            else
            {
                /* Default initialize descriptor to disable this resolve attachment */
                InitVkAttachmentDesc(attachmentDescs[numTargetAttachments + i], VK_FORMAT_UNDEFINED, /*bindFlags:*/ 0, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_DONT_CARE);
            }
        }
    }

    /* Initialize attachment descriptor for the multi-sampled depth-stencil attachment's resolve target */
    const bool hasDepthStencilResolve = HasDepthStencilResolve(desc);
    if (hasDepthStencilResolve)
    {
        if (renderPass_ != nullptr)
            renderPass_->ValidateDepthStencilResolveModes(physicalDevice.GetProperties(), GetAttachmentFormat(desc.depthStencilAttachment));

        /* Without a resolve texture, the internal resolve target takes the format of the multi-sampled depth-stencil attachment */
        const bool hasResolveTexture = (desc.depthStencilResolveAttachment.texture != nullptr);
        const AttachmentDescriptor& depthStencilResolveAttachment = (hasResolveTexture ? desc.depthStencilResolveAttachment : desc.depthStencilAttachment);
        VkFormat format = GetDepthStencilVkFormat(GetAttachmentFormat(depthStencilResolveAttachment));
        const long bindFlags = (hasResolveTexture ? GetAttachmentBindFlags(depthStencilResolveAttachment) : 0);

        InitVkAttachmentDesc(attachmentDescs[numTargetAttachments + numColorAttachments_], format, bindFlags, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_DONT_CARE);

        if (desc.depthStencilAttachment.texture == nullptr)
        {
            /* Same reasoning as the color resolve above: the multi-sampled depth is resolved into the attachment and
               never read after the pass (if `depthStencilAttachment.texture` is null),
               so it need not be written out -- again only for the DONT_CARE variant, since
               the secondary pass reloads what it would be discarding. */
            if (attachmentsLoadOp != VK_ATTACHMENT_LOAD_OP_LOAD)
            {
                attachmentDescs[numColorAttachments_].storeOp        = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                attachmentDescs[numColorAttachments_].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            }
        }
    }

    /* Create native Vulkan render pass with attachment descriptors (multiview view count must match the framebuffer image views) */
    ResolveMode colorResolveModes[LLGL_MAX_NUM_COLOR_ATTACHMENTS];
    for_range(i, numColorAttachments_)
        colorResolveModes[i] = (renderPass_ != nullptr ? renderPass_->GetColorResolveMode(i) : ResolveMode::Optimal);

    const ResolveMode depthResolveMode = (renderPass_ != nullptr ? renderPass_->GetDepthResolveMode() : ResolveMode::Optimal);
    const ResolveMode stencilResolveMode = (renderPass_ != nullptr ? renderPass_->GetStencilResolveMode() : ResolveMode::Optimal);

    renderPass.CreateVkRenderPassWithDescriptors(
        device, numTargetAttachments, numColorAttachments_, attachmentDescs, sampleCountBits_, numViews_, hasDepthStencilResolve,
        colorResolveModes, depthResolveMode, stencilResolveMode, isDepthStencilReadOnly
    );

    /* Formats and layouts are the same for all render passes of this render target; only load and store operations differ */
    attachmentDescs_ = renderPass.GetAttachmentDescs();
}

void VKRenderTarget::CreateRenderPassCopy(VKRenderPass& outRenderPass, const VKRenderPass& sourceRenderPass)
{
    const std::vector<VkAttachmentDescription>& srcAttachmentDescs = sourceRenderPass.GetAttachmentDescs();
    LLGL_ASSERT(
        srcAttachmentDescs.size() == attachmentDescs_.size(),
        "render pass and render target mismatch in number of attachments (%zu and %zu)",
        srcAttachmentDescs.size(), attachmentDescs_.size()
    );

    /* Take load and store operations from the source render pass and layouts from this render target */
    std::vector<VkAttachmentDescription> attachmentDescs = attachmentDescs_;
    for_range(i, attachmentDescs.size())
    {
        VkAttachmentDescription& dst = attachmentDescs[i];
        const VkAttachmentDescription& src = srcAttachmentDescs[i];

        dst.loadOp  = src.loadOp;
        dst.storeOp = src.storeOp;
        if (VKTypes::IsVkFormatStencil(dst.format))
        {
            dst.stencilLoadOp   = src.stencilLoadOp;
            dst.stencilStoreOp  = src.stencilStoreOp;
        }

        const bool isLoadingContent = (dst.loadOp == VK_ATTACHMENT_LOAD_OP_LOAD || dst.stencilLoadOp == VK_ATTACHMENT_LOAD_OP_LOAD);
        dst.initialLayout = (isLoadingContent ? dst.finalLayout : VK_IMAGE_LAYOUT_UNDEFINED);
    }

    if (hasDepthStencilResolve_)
        sourceRenderPass.ValidateDepthStencilResolveModes(physicalDevice_.GetProperties(), depthStencilFormat_);

    ResolveMode colorResolveModes[LLGL_MAX_NUM_COLOR_ATTACHMENTS];
    for_range(i, numColorAttachments_)
        colorResolveModes[i] = sourceRenderPass.GetColorResolveMode(i);

    const std::uint32_t numTargetAttachments = (depthStencilFormat_ != Format::Undefined ? numColorAttachments_ + 1 : numColorAttachments_);

    outRenderPass.CreateVkRenderPassWithDescriptors(
        device_, numTargetAttachments, numColorAttachments_, attachmentDescs.data(), sampleCountBits_, numViews_, hasDepthStencilResolve_,
        colorResolveModes, sourceRenderPass.GetDepthResolveMode(), sourceRenderPass.GetStencilResolveMode(), sourceRenderPass.IsDepthStencilReadOnly()
    );
}

void VKRenderTarget::CreateDefaultRenderPass(const VKPhysicalDevice& physicalDevice, VkDevice device, const RenderTargetDescriptor& desc)
{
    CreateRenderPass(physicalDevice, device, desc, defaultRenderPass_, VK_ATTACHMENT_LOAD_OP_DONT_CARE);
}

void VKRenderTarget::CreateSecondaryRenderPass(const VKPhysicalDevice& physicalDevice, VkDevice device, const RenderTargetDescriptor& desc)
{
    CreateRenderPass(physicalDevice, device, desc, secondaryRenderPass_, VK_ATTACHMENT_LOAD_OP_LOAD);
    if (IsAttachmentEnabled(desc.depthStencilAttachment))
        CreateRenderPass(physicalDevice, device, desc, readOnlySecondaryRenderPass_, VK_ATTACHMENT_LOAD_OP_LOAD, /*isDepthStencilReadOnly:*/ true);
}

VkImageView VKRenderTarget::CreateAttachmentImageView(
    VkDevice                    device,
    VKTexture*                  textureVK,
    Format                      format,
    const AttachmentDescriptor& attachmentDesc)
{
    /* Validate texture resolution to render target (to validate correlation between attachments) */
    ValidateMipResolution(*textureVK, attachmentDesc.mipLevel);

    /*
    For multiview rendering, the attachment view spans 'numViews_' consecutive array layers starting at the
    attachment's base layer; the render pass view mask then routes each view to one layer. This requires the
    attachment texture to be an array texture (so its image view type is 2D_ARRAY) with enough layers.
    For non-multiview rendering (numViews_ == 1) this is a single-layer view, identical to before.
    */
    const std::uint32_t numLayers = numViews_;
    if (numLayers > 1)
    {
        LLGL_ASSERT(
            attachmentDesc.arrayLayer + numLayers <= textureVK->GetNumArrayLayers(),
            "multiview render target requires an array texture with at least %u layers, but attachment provides %u",
            attachmentDesc.arrayLayer + numLayers, textureVK->GetNumArrayLayers()
        );
    }

    /* Create new image view for MIP-level and array layer range specified in attachment descriptor */
    VKPtr<VkImageView> imageView{ device, vkDestroyImageView };
    {
        textureVK->CreateImageView(device, TextureSubresource{ attachmentDesc.arrayLayer, numLayers, attachmentDesc.mipLevel, 1u }, format, imageView);
    }
    attachmentViews_.push_back(std::move(imageView));

    return attachmentViews_.back().Get();
}

VkImageView VKRenderTarget::CreateColorBuffer(VKDeviceMemoryManager& deviceMemoryMngr, Format format)
{
    /* Create new color buffer with sampling information */
    auto colorBuffer = MakeUnique<VKColorBuffer>(deviceMemoryMngr.GetVkDevice());
    {
        colorBuffer->Create(deviceMemoryMngr, GetResolution(), VKTypes::Map(format), sampleCountBits_);
    }
    colorBuffers_.push_back(std::move(colorBuffer));

    return colorBuffers_.back()->GetVkImageView();
}

VkImageView VKRenderTarget::CreateDepthStencilBuffer(VKDeviceMemoryManager& deviceMemoryMngr, Format format)
{
    /* Create depth-stencil buffer */
    depthStencilBuffer_.Create(deviceMemoryMngr, GetResolution(), GetDepthStencilVkFormat(format), sampleCountBits_);

    /* Add depth-stencil image view to attachments */
    return depthStencilBuffer_.GetVkImageView();
}

void VKRenderTarget::CreateFramebuffer(
    VkDevice                        device,
    VKDeviceMemoryManager&          deviceMemoryMngr,
    const RenderTargetDescriptor&   desc)
{
    /* Create image view for each attachment */
    const bool          hasDepthStencil         = IsAttachmentEnabled(desc.depthStencilAttachment);
    const bool          hasDepthStencilResolve  = HasDepthStencilResolve(desc);
    const std::uint32_t numTargetAttachments    = (hasDepthStencil ? numColorAttachments_ + 1 : numColorAttachments_);
    const std::uint32_t numResolveAttachments   = NumActiveResolveAttachments(desc) + (hasDepthStencilResolve ? 1u : 0u);

    attachmentViews_.reserve(numTargetAttachments + numResolveAttachments);

    VkImageView attachmentImageViews[LLGL_MAX_NUM_COLOR_ATTACHMENTS * 2 + 2];

    for_range(i, numColorAttachments_)
    {
        const AttachmentDescriptor& colorAttachment = desc.colorAttachments[i];
        if (Texture* texture = colorAttachment.texture)
        {
            /* Use attachment texture for color buffer view */
            auto* textureVK = LLGL_CAST(VKTexture*, texture);
            const Format colorFormat = GetAttachmentFormat(colorAttachment);
            attachmentImageViews[i] = CreateAttachmentImageView(device, textureVK, colorFormat, colorAttachment);
        }
        else
        {
            /* Internal (anonymous) color buffers are single-layer and cannot be used for multiview rendering */
            LLGL_ASSERT(numViews_ == 1, "multiview render target requires a texture for each color attachment");
            attachmentImageViews[i] = CreateColorBuffer(deviceMemoryMngr, colorAttachment.format);
        }
    }

    /* Create depth-stencil attachment */
    if (hasDepthStencil)
    {
        const AttachmentDescriptor& depthStencilAttachment = desc.depthStencilAttachment;
        depthStencilFormat_ = GetAttachmentFormat(depthStencilAttachment);
        if (Texture* texture = depthStencilAttachment.texture)
        {
            /* Use attachment texture for depth-stencil view */
            auto* textureVK = LLGL_CAST(VKTexture*, texture);
            attachmentImageViews[numColorAttachments_] = CreateAttachmentImageView(device, textureVK, depthStencilFormat_, depthStencilAttachment);
        }
        else
        {
            /* Internal (anonymous) depth-stencil buffers are single-layer and cannot be used for multiview rendering */
            LLGL_ASSERT(numViews_ == 1, "multiview render target requires a texture for the depth-stencil attachment");
            attachmentImageViews[numColorAttachments_] = CreateDepthStencilBuffer(deviceMemoryMngr, depthStencilFormat_);
        }
    }

    /* Create resolve color buffer views */
    std::uint32_t attachmentCount = numTargetAttachments;

    if (HasMultiSampling())
    {
        for_range(i, numColorAttachments_)
        {
            const AttachmentDescriptor& resolveAttachment = desc.resolveAttachments[i];
            if (Texture* texture = resolveAttachment.texture)
            {
                /* Use attachment texture for color buffer view */
                auto* textureVK = LLGL_CAST(VKTexture*, texture);
                const Format colorFormat = GetAttachmentFormat(resolveAttachment);
                attachmentImageViews[attachmentCount++] = CreateAttachmentImageView(device, textureVK, colorFormat, resolveAttachment);
            }
        }
    }

    /* Create the depth-stencil resolve view; must come last, matching the attachment order in CreateRenderPass */
    if (hasDepthStencilResolve)
    {
        const AttachmentDescriptor& depthStencilResolveAttachment = desc.depthStencilResolveAttachment;
        if (depthStencilResolveAttachment.texture != nullptr)
        {
            auto* textureVK = LLGL_CAST(VKTexture*, depthStencilResolveAttachment.texture);
            const Format resolveFormat = GetAttachmentFormat(depthStencilResolveAttachment);
            attachmentImageViews[attachmentCount++] = CreateAttachmentImageView(device, textureVK, resolveFormat, depthStencilResolveAttachment);
        }
        else
        {
            LLGL_ASSERT(numViews_ == 1, "multiview render target requires a texture for the depth-stencil resolve attachment");
            const VkFormat resolveFormat = GetDepthStencilVkFormat(depthStencilFormat_);
            depthStencilResolveBuffer_.Create(deviceMemoryMngr, GetResolution(), resolveFormat, VK_SAMPLE_COUNT_1_BIT);
            attachmentImageViews[attachmentCount++] = depthStencilResolveBuffer_.GetVkImageView();
        }
    }

    #if VK_KHR_imageless_framebuffer

    /* Create meta-data for render-targets with no attachments */
    VkFramebufferAttachmentsCreateInfoKHR attachmentsCreateInfo = {};
    if (HasExtension(VKExt::KHR_imageless_framebuffer))
    {
        attachmentsCreateInfo.sType                     = VK_STRUCTURE_TYPE_FRAMEBUFFER_ATTACHMENTS_CREATE_INFO_KHR;
        attachmentsCreateInfo.pNext                     = nullptr;
        attachmentsCreateInfo.attachmentImageInfoCount  = 0;
        attachmentsCreateInfo.pAttachmentImageInfos     = nullptr;
    }

    #endif // /VK_KHR_imageless_framebuffer

    /* Create framebuffer object */
    const Extent2D resolution = GetResolution();
    VkFramebufferCreateInfo createInfo;
    {
        createInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;

        if (attachmentCount == 0)
        {
            #if VK_KHR_imageless_framebuffer
            if (HasExtension(VKExt::KHR_imageless_framebuffer))
            {
                createInfo.pNext = &attachmentsCreateInfo;
                createInfo.flags = VK_FRAMEBUFFER_CREATE_IMAGELESS_BIT;
            }
            else
            #endif // /VK_KHR_imageless_framebuffer
            {
                //TODO: create dummy image
                LLGL_TRAP_FEATURE_NOT_SUPPORTED("VK_KHR_imageless_framebuffer");
            }
        }
        else
        {
            createInfo.pNext = nullptr;
            createInfo.flags = 0;
        }

        createInfo.renderPass       = renderPass_->GetVkRenderPass();
        createInfo.attachmentCount  = attachmentCount;
        createInfo.pAttachments     = attachmentImageViews;
        createInfo.width            = resolution.width;
        createInfo.height           = resolution.height;
        createInfo.layers           = 1;
    }
    VkResult result = vkCreateFramebuffer(device, &createInfo, nullptr, framebuffer_.ReleaseAndGetAddressOf());
    VKThrowIfFailed(result, "failed to create Vulkan framebuffer");
}


} // /namespace LLGL



// ================================================================================
