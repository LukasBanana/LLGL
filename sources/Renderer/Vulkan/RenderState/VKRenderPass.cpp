/*
 * VKRenderPass.cpp
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#include "VKRenderPass.h"
#include "../VKPhysicalDevice.h"
#include "../VKCore.h"
#include "../VKTypes.h"
#include "../Ext/VKExtensionRegistry.h"
#include "../Ext/VKExtensions.h"
#include "../../RenderPassUtils.h"
#include "../../../Core/Assertion.h"
#include <LLGL/Utils/ForRange.h>
#include <limits>
#include <atomic>


namespace LLGL
{


/*
IDs are never reused, so a render target's cached copy of a released render pass can never match a new one.
The downside is that such stale copies are only freed with the render target (see VKRenderTarget::renderPassCopies_).
A 64-bit counter cannot realistically overflow; ID 0 is reserved as invalid.
*/
static std::uint64_t GenerateUniqueRenderPassID()
{
    static std::atomic<std::uint64_t> nextID{ 1 };
    return nextID++;
}

VKRenderPass::VKRenderPass(VkDevice device) :
    renderPass_          { device, vkDestroyRenderPass  },
    uniqueID_            { GenerateUniqueRenderPassID() },
    colorResolveBitmask_ { 0                            },
    depthResolveMode_    { ResolveMode::Optimal         },
    stencilResolveMode_  { ResolveMode::Optimal         }
{
}

VKRenderPass::VKRenderPass(VkDevice device, const RenderPassDescriptor& desc) :
    VKRenderPass { device }
{
    CreateVkRenderPass(device, desc);
}

static void InitColorVkAttachmentDesc(
    VkAttachmentDescription&    dst,
    Format                      format,
    AttachmentLoadOp            loadOp,
    AttachmentStoreOp           storeOp,
    VkImageLayout               finalLayout,
    VkSampleCountFlagBits       sampleCountBits)
{
    dst.flags           = 0;
    dst.format          = VKTypes::Map(format);
    dst.samples         = sampleCountBits;
    dst.loadOp          = VKTypes::Map(loadOp);
    dst.storeOp         = VKTypes::Map(storeOp);
    dst.stencilLoadOp   = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    dst.stencilStoreOp  = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    dst.initialLayout   = (loadOp == AttachmentLoadOp::Load ? finalLayout : VK_IMAGE_LAYOUT_UNDEFINED);
    dst.finalLayout     = finalLayout;
}

static VkFormat GetDepthStencilFormat(const Format depthFormat, const Format& stencilFormat)
{
    if (depthFormat != Format::Undefined && stencilFormat != Format::Undefined)
    {
        /* Check whether depth and stencil attachments share the same format */
        if (depthFormat != stencilFormat)
            LLGL_TRAP("format mismatch between depth and stencil render pass attachments");
        return VKTypes::Map(depthFormat);
    }

    if (depthFormat != Format::Undefined)
    {
        /* Get depth-stencil format from depth attachment only */
        return VKTypes::Map(depthFormat);
    }

    if (stencilFormat != Format::Undefined)
    {
        /* Get depth-stencil format from stencil attachment only */
        return VKTypes::Map(stencilFormat);
    }

    return VK_FORMAT_UNDEFINED;
}

// Returns true if every aspect that is used only loads its content and does not store it, i.e. the attachment is only read.
static bool IsReadOnlyDepthStencilDesc(const RenderPassDescriptor& desc)
{
    auto IsAspectReadOnly = [](const AttachmentFormatDescriptor& aspect) -> bool
    {
        return (aspect.format == Format::Undefined || (aspect.loadOp == AttachmentLoadOp::Load && aspect.storeOp == AttachmentStoreOp::Undefined));
    };
    return (IsAspectReadOnly(desc.depthAttachment) && IsAspectReadOnly(desc.stencilAttachment));
}

static VkAttachmentStoreOp GetReadOnlyVkAttachmentStoreOp()
{
    #if VK_EXT_load_store_op_none
    if (HasExtension(VKExt::KHR_load_store_op_none) || HasExtension(VKExt::EXT_load_store_op_none))
        return VK_ATTACHMENT_STORE_OP_NONE;
    #endif
    // Writes back unmodified content; DONT_CARE would discard it
    return VK_ATTACHMENT_STORE_OP_STORE;
}

static void InitDepthStencilVkAttachmentDesc(
    VkAttachmentDescription&            dst,
    const AttachmentFormatDescriptor&   srcDepth,
    const AttachmentFormatDescriptor&   srcStencil,
    VkSampleCountFlagBits               sampleCountBits,
    bool                                readOnly = false)
{
    dst.flags   = 0;
    dst.format  = GetDepthStencilFormat(srcDepth.format, srcStencil.format);
    dst.samples = sampleCountBits;

    if (readOnly)
    {
        // Also preserve an unused aspect, since DONT_CARE is a write access
        dst.loadOp          = VK_ATTACHMENT_LOAD_OP_LOAD;
        dst.storeOp         = GetReadOnlyVkAttachmentStoreOp();
        dst.stencilLoadOp   = VK_ATTACHMENT_LOAD_OP_LOAD;
        dst.stencilStoreOp  = GetReadOnlyVkAttachmentStoreOp();
    }
    else
    {
        dst.loadOp          = VKTypes::Map(srcDepth.loadOp);
        dst.storeOp         = VKTypes::Map(srcDepth.storeOp);
        dst.stencilLoadOp   = VKTypes::Map(srcStencil.loadOp);
        dst.stencilStoreOp  = VKTypes::Map(srcStencil.storeOp);
    }

    // Depth/stencil attachments never transition to PRESENT_SRC_KHR — that layout is for color
    // images being presented via VK_KHR_swapchain. Using it here also requires VK_KHR_swapchain to
    // be enabled on the device, and is incompatible with the depth-stencil-attachment usage flag
    // even when the extension is enabled.
    const bool loadingExistingContent = (srcDepth.loadOp == AttachmentLoadOp::Load || srcStencil.loadOp == AttachmentLoadOp::Load);
    dst.initialLayout   = (loadingExistingContent ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED);
    dst.finalLayout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
}

void VKRenderPass::CreateVkRenderPass(VkDevice device, const RenderPassDescriptor& desc)
{
    /* Get number of attachments */
    const std::uint32_t numColorAttachments = NumEnabledColorAttachments(desc);
    std::uint32_t       numAttachments      = numColorAttachments;

    constexpr std::uint32_t maxNumClearValues = static_cast<std::uint32_t>(std::numeric_limits<decltype(numClearValues_)>::max());
    LLGL_ASSERT(numAttachments <= maxNumClearValues, "too many attachments for Vulkan render pass");

    /* Check for depth-stencil attachment */
    const bool hasDepthStencil = (desc.depthAttachment.format != Format::Undefined || desc.stencilAttachment.format != Format::Undefined);
    if (hasDepthStencil)
        ++numAttachments;

    /* Initialize attachment descriptors */
    const VkSampleCountFlagBits sampleCountBits = VKTypes::ToVkSampleCountBits(desc.samples);
    VkAttachmentDescription attachmentDescs[LLGL_MAX_NUM_ATTACHMENTS + LLGL_MAX_NUM_COLOR_ATTACHMENTS + 1];

    if (sampleCountBits > VK_SAMPLE_COUNT_1_BIT)
    {
        /* Initialize color attachment Vulkan descriptors */
        for_range(i, numColorAttachments)
        {
            InitColorVkAttachmentDesc(
                attachmentDescs[i],
                desc.colorAttachments[i].format,
                desc.colorAttachments[i].loadOp,
                desc.colorAttachments[i].storeOp,
                VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                sampleCountBits
            );
        }

        /* Initialize resolve attachment Vulkan descriptors */
        for_range(i, numColorAttachments)
        {
            InitColorVkAttachmentDesc(
                attachmentDescs[numAttachments + i],
                desc.colorAttachments[i].format,
                AttachmentLoadOp::Undefined, // Don't load since resolve will be overridden everytime
                desc.colorAttachments[i].storeOp,
                VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                VK_SAMPLE_COUNT_1_BIT
            );
        }
    }
    else
    {
        /* Initialize color attachment Vulkan descriptors */
        for_range(i, numColorAttachments)
        {
            InitColorVkAttachmentDesc(
                attachmentDescs[i],
                desc.colorAttachments[i].format,
                desc.colorAttachments[i].loadOp,
                desc.colorAttachments[i].storeOp,
                VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                sampleCountBits
            );
        }
    }

    const bool isDepthStencilReadOnly = (hasDepthStencil && IsReadOnlyDepthStencilDesc(desc));
    if (hasDepthStencil)
    {
        /* Initialize depth-stencil attachment Vulkan descriptor */
        InitDepthStencilVkAttachmentDesc(
            attachmentDescs[numColorAttachments],
            desc.depthAttachment,
            desc.stencilAttachment,
            sampleCountBits,
            isDepthStencilReadOnly
        );
    }

    const bool hasDepthStencilResolve =
    (
        sampleCountBits > VK_SAMPLE_COUNT_1_BIT &&
        hasDepthStencil &&
        (desc.depthAttachment.resolveMode != ResolveMode::Disabled || desc.stencilAttachment.resolveMode != ResolveMode::Disabled)
    );
    if (hasDepthStencilResolve)
    {
        AttachmentFormatDescriptor resolveDepthDesc = desc.depthAttachment;
        AttachmentFormatDescriptor resolveStencilDesc = desc.stencilAttachment;
        resolveDepthDesc.loadOp = AttachmentLoadOp::Undefined;
        resolveStencilDesc.loadOp = AttachmentLoadOp::Undefined;
        InitDepthStencilVkAttachmentDesc(
            attachmentDescs[numAttachments + numColorAttachments],
            resolveDepthDesc,
            resolveStencilDesc,
            VK_SAMPLE_COUNT_1_BIT
        );
    }

    /* Create render pass with native attachment descriptors */
    ResolveMode colorResolveModes[LLGL_MAX_NUM_COLOR_ATTACHMENTS];
    for_range(i, numColorAttachments)
        colorResolveModes[i] = desc.colorAttachments[i].resolveMode;

    CreateVkRenderPassWithDescriptors(
        device,
        numAttachments,
        numColorAttachments,
        attachmentDescs,
        sampleCountBits,
        desc.views,
        hasDepthStencilResolve,
        colorResolveModes,
        desc.depthAttachment.resolveMode,
        desc.stencilAttachment.resolveMode,
        isDepthStencilReadOnly
    );
}

#if VK_KHR_create_renderpass2 && VK_KHR_depth_stencil_resolve

static VkAttachmentDescription2KHR ToVkAttachmentDescription2(const VkAttachmentDescription& src)
{
    VkAttachmentDescription2KHR dst = {};
    {
        dst.sType           = VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2_KHR;
        dst.pNext           = nullptr;
        dst.flags           = src.flags;
        dst.format          = src.format;
        dst.samples         = src.samples;
        dst.loadOp          = src.loadOp;
        dst.storeOp         = src.storeOp;
        dst.stencilLoadOp   = src.stencilLoadOp;
        dst.stencilStoreOp  = src.stencilStoreOp;
        dst.initialLayout   = src.initialLayout;
        dst.finalLayout     = src.finalLayout;
    }
    return dst;
}

static VkAttachmentReference2KHR ToVkAttachmentReference2(const VkAttachmentReference& src)
{
    VkAttachmentReference2KHR dst = {};
    {
        dst.sType       = VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2_KHR;
        dst.pNext       = nullptr;
        dst.attachment  = src.attachment;
        dst.layout      = src.layout;
        dst.aspectMask  = 0; // Only read for input attachments, of which there are none
    }
    return dst;
}

/*
Creates the render pass through VK_KHR_create_renderpass2, which is the only entry point that accepts a
depth-stencil resolve description (it chains into VkSubpassDescription2, not VkSubpassDescription).
Mirrors the version-1 path in CreateVkRenderPassWithDescriptors one-for-one, except that multiview moves from
a chained VkRenderPassMultiviewCreateInfo to VkSubpassDescription2::viewMask.
*/
static VkResult CreateVkRenderPass2WithDepthStencilResolve(
    VkDevice                        device,
    const VkAttachmentDescription*  attachmentDescs,
    std::uint32_t                   numAttachments,
    const VkAttachmentReference*    colorAttachmentsRefs,
    std::uint32_t                   numColorAttachments,
    const VkAttachmentReference*    resolveAttachmentsRefs,
    const VkAttachmentReference&    depthStencilAttachmentRef,
    const VkAttachmentReference&    depthStencilResolveAttachmentRef,
    const VkSubpassDependency*      subpassDeps,
    std::uint32_t                   numSubpassDeps,
    std::uint32_t                   viewMask,
    ResolveMode                     depthResolveMode,
    ResolveMode                     stencilResolveMode,
    VkRenderPass*                   outRenderPass)
{
    /* Convert the version-1 descriptors and references this class builds into their version-2 counterparts */
    VkAttachmentDescription2KHR attachmentDescs2[LLGL_MAX_NUM_ATTACHMENTS + LLGL_MAX_NUM_COLOR_ATTACHMENTS + 1];
    for_range(i, numAttachments)
        attachmentDescs2[i] = ToVkAttachmentDescription2(attachmentDescs[i]);

    VkAttachmentReference2KHR colorAttachmentsRefs2[LLGL_MAX_NUM_COLOR_ATTACHMENTS];
    VkAttachmentReference2KHR resolveAttachmentsRefs2[LLGL_MAX_NUM_COLOR_ATTACHMENTS];
    for_range(i, numColorAttachments)
    {
        colorAttachmentsRefs2[i] = ToVkAttachmentReference2(colorAttachmentsRefs[i]);
        if (resolveAttachmentsRefs != nullptr)
            resolveAttachmentsRefs2[i] = ToVkAttachmentReference2(resolveAttachmentsRefs[i]);
    }

    const VkAttachmentReference2KHR depthStencilAttachmentRef2          = ToVkAttachmentReference2(depthStencilAttachmentRef);
    const VkAttachmentReference2KHR depthStencilResolveAttachmentRef2   = ToVkAttachmentReference2(depthStencilResolveAttachmentRef);

    /*
    Resolving one aspect but not the other requires VkPhysicalDeviceDepthStencilResolveProperties::independentResolveNone,
    whereas identical modes are always permitted; This is validated in ValidateDepthStencilResolveModes().
    */
    VkSubpassDescriptionDepthStencilResolveKHR depthStencilResolve = {};
    {
        depthStencilResolve.sType                           = VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_DEPTH_STENCIL_RESOLVE_KHR;
        depthStencilResolve.pNext                           = nullptr;
        depthStencilResolve.depthResolveMode                = VKTypes::ToVkRenderMode(depthResolveMode);
        depthStencilResolve.stencilResolveMode              = VKTypes::ToVkRenderMode(stencilResolveMode);
        depthStencilResolve.pDepthStencilResolveAttachment  = (&depthStencilResolveAttachmentRef2);
    }

    VkSubpassDescription2KHR subpassDesc2 = {};
    {
        subpassDesc2.sType                      = VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2_KHR;
        subpassDesc2.pNext                      = (&depthStencilResolve);
        subpassDesc2.flags                      = 0;
        subpassDesc2.pipelineBindPoint          = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpassDesc2.viewMask                   = viewMask;
        subpassDesc2.inputAttachmentCount       = 0;
        subpassDesc2.pInputAttachments          = nullptr;
        subpassDesc2.colorAttachmentCount       = numColorAttachments;
        subpassDesc2.pColorAttachments          = colorAttachmentsRefs2;
        subpassDesc2.pResolveAttachments        = (resolveAttachmentsRefs != nullptr && numColorAttachments > 0 ? resolveAttachmentsRefs2 : nullptr);
        subpassDesc2.pDepthStencilAttachment    = (&depthStencilAttachmentRef2);
        subpassDesc2.preserveAttachmentCount    = 0;
        subpassDesc2.pPreserveAttachments       = nullptr;
    }

    VkSubpassDependency2KHR subpassDeps2[2] = {};
    LLGL_ASSERT(numSubpassDeps <= 2);
    for_range(i, numSubpassDeps)
    {
        VkSubpassDependency2KHR& subpassDep2 = subpassDeps2[i];
        subpassDep2.sType           = VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2_KHR;
        subpassDep2.pNext           = nullptr;
        subpassDep2.srcSubpass      = subpassDeps[i].srcSubpass;
        subpassDep2.dstSubpass      = subpassDeps[i].dstSubpass;
        subpassDep2.srcStageMask    = subpassDeps[i].srcStageMask;
        subpassDep2.dstStageMask    = subpassDeps[i].dstStageMask;
        subpassDep2.srcAccessMask   = subpassDeps[i].srcAccessMask;
        subpassDep2.dstAccessMask   = subpassDeps[i].dstAccessMask;
        subpassDep2.dependencyFlags = subpassDeps[i].dependencyFlags;
        subpassDep2.viewOffset      = 0; // All views depend on the same source view; matches the version-1 path
    }

    VkRenderPassCreateInfo2KHR createInfo2 = {};
    {
        createInfo2.sType                   = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2_KHR;
        createInfo2.pNext                   = nullptr;
        createInfo2.flags                   = 0;
        createInfo2.attachmentCount         = numAttachments;
        createInfo2.pAttachments            = attachmentDescs2;
        createInfo2.subpassCount            = 1;
        createInfo2.pSubpasses              = (&subpassDesc2);
        createInfo2.dependencyCount         = numSubpassDeps;
        createInfo2.pDependencies           = subpassDeps2;
        createInfo2.correlatedViewMaskCount = (viewMask != 0 ? 1u : 0u);
        createInfo2.pCorrelatedViewMasks    = (viewMask != 0 ? (&viewMask) : nullptr);
    }
    return vkCreateRenderPass2KHR(device, &createInfo2, nullptr, outRenderPass);
}

#endif // /VK_KHR_create_renderpass2 && VK_KHR_depth_stencil_resolve

void VKRenderPass::CreateVkRenderPassWithDescriptors(
    VkDevice                        device,
    std::uint32_t                   numAttachments,
    std::uint32_t                   numColorAttachments,
    const VkAttachmentDescription*  attachmentDescs,
    VkSampleCountFlagBits           sampleCountBits,
    std::uint32_t                   numViews,
    bool                            hasDepthStencilResolve,
    const ResolveMode*              colorResolveModes,
    ResolveMode                     depthResolveMode,
    ResolveMode                     stencilResolveMode,
    bool                            isDepthStencilReadOnly)
{
    LLGL_ASSERT(numAttachments <= LLGL_MAX_NUM_ATTACHMENTS);
    LLGL_ASSERT(numColorAttachments <= LLGL_MAX_NUM_COLOR_ATTACHMENTS);

    /* Uninitialized stack memory for descriptor containers */
    VkAttachmentReference colorAttachmentsRefs[LLGL_MAX_NUM_COLOR_ATTACHMENTS];
    VkAttachmentReference resolveAttachmentsRefs[LLGL_MAX_NUM_COLOR_ATTACHMENTS];
    VkAttachmentReference depthStencilAttachmentRef;
    VkAttachmentReference depthStencilResolveAttachmentRef;

    SmallVector<VkAttachmentDescription, LLGL_MAX_NUM_ATTACHMENTS * 2> sanitizedAttachmentDescs;

    /* Store sample count bits and number of color attachments (required for default blend states in VKGraphicsPipeline) */
    sampleCountBits_        = sampleCountBits;
    numColorAttachments_    = static_cast<std::uint8_t>(numColorAttachments);
    numViews_               = (numViews > 1 ? numViews : 1);
    depthResolveMode_       = depthResolveMode;
    stencilResolveMode_     = stencilResolveMode;
    hasDepthStencilResolve_ = hasDepthStencilResolve;

    /* Build bitmask for clear values: least significant bit (LSB) is used for the first attachment */
    clearValuesMask_ = 0;

    for_range(i, numAttachments)
    {
        if (attachmentDescs[i].loadOp        == VK_ATTACHMENT_LOAD_OP_CLEAR ||
            attachmentDescs[i].stencilLoadOp == VK_ATTACHMENT_LOAD_OP_CLEAR)
        {
            clearValuesMask_ |= (0x1ull << i);
            numClearValues_ = std::max(numClearValues_, static_cast<std::uint8_t>(i + 1));
        }
        sanitizedAttachmentDescs.push_back(attachmentDescs[i]);
    }

    /* Initialize attachment reference */
    for_range(i, numColorAttachments)
    {
        colorAttachmentsRefs[i].attachment  = i;
        colorAttachmentsRefs[i].layout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    }

    const bool hasDepthStencil = (numColorAttachments < numAttachments);
    isDepthStencilReadOnly_ = (hasDepthStencil && isDepthStencilReadOnly);
    if (hasDepthStencil)
    {
        depthStencilIndex_ = static_cast<std::uint8_t>(numColorAttachments);
        depthStencilAttachmentRef.attachment    = depthStencilIndex_;
        depthStencilAttachmentRef.layout        = (isDepthStencilReadOnly ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    }

    const bool hasMultiSampling = (sampleCountBits > VK_SAMPLE_COUNT_1_BIT);
    std::uint32_t resolveAttachmentIndex = numAttachments;

    /* Reset bitmask for encoded color attachment resolve modes */
    colorResolveBitmask_ = 0;

    if (hasMultiSampling)
    {
        for_range(i, numColorAttachments)
        {
            /* Encode color resolve mode into bitmask as color attachments only support Average (maps to 0x1) or None (maps to 0x0) modes */
            const ResolveMode resolveMode = (colorResolveModes != nullptr ? colorResolveModes[i] : ResolveMode::Optimal);
            if (resolveMode == ResolveMode::Average || resolveMode == ResolveMode::Optimal)
                colorResolveBitmask_ |= (0x1u << i);

            if (attachmentDescs[numAttachments + i].format == VK_FORMAT_UNDEFINED)
            {
                resolveAttachmentsRefs[i].attachment    = VK_ATTACHMENT_UNUSED;
                resolveAttachmentsRefs[i].layout        = VK_IMAGE_LAYOUT_UNDEFINED;
            }
            else if (resolveMode == ResolveMode::Disabled)
            {
                resolveAttachmentsRefs[i].attachment    = VK_ATTACHMENT_UNUSED;
                resolveAttachmentsRefs[i].layout        = VK_IMAGE_LAYOUT_UNDEFINED;
                ++resolveAttachmentIndex;
                sanitizedAttachmentDescs.push_back(attachmentDescs[numAttachments + i]);
            }
            else
            {
                if (resolveMode == ResolveMode::Min || resolveMode == ResolveMode::Max)
                    LLGL_TRAP_FEATURE_NOT_SUPPORTED("Vulkan render passes do not support Min/Max color resolve modes");
                if (resolveMode == ResolveMode::Average && IsIntegerFormat(VKTypes::Unmap(attachmentDescs[i].format)))
                    LLGL_TRAP_FEATURE_NOT_SUPPORTED("Vulkan color resolve Average mode is not supported for integer formats");
                resolveAttachmentsRefs[i].attachment    = resolveAttachmentIndex++;
                resolveAttachmentsRefs[i].layout        = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                sanitizedAttachmentDescs.push_back(attachmentDescs[numAttachments + i]);
            }
        }
    }

    /*
    A multi-sampled depth-stencil attachment cannot be resolved through the sub-pass' resolve list, which is
    color-only. It needs VkSubpassDescriptionDepthStencilResolve, and that only chains into a version-2 sub-pass
    description -- hence the separate creation path below.
    */
    const bool hasDepthStencilResolveAttachment = (hasDepthStencilResolve && hasMultiSampling && hasDepthStencil);
    if (hasDepthStencilResolveAttachment)
    {
        depthStencilResolveAttachmentRef.attachment = resolveAttachmentIndex++;
        depthStencilResolveAttachmentRef.layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        sanitizedAttachmentDescs.push_back(attachmentDescs[numAttachments + numColorAttachments]);
    }

    /* Keep input descriptors so render targets can create compatible copies with their own attachment layouts */
    const std::uint32_t numInputAttachmentDescs =
    (
        numAttachments +
        (hasMultiSampling ? numColorAttachments : 0u) +
        (hasDepthStencilResolveAttachment ? 1u : 0u)
    );
    attachmentDescs_.assign(attachmentDescs, attachmentDescs + numInputAttachmentDescs);

    /* A resolve mode for an aspect the format does not have is ignored, so it does not count as resolving */
    const Format depthStencilFormat = (hasDepthStencil ? VKTypes::Unmap(attachmentDescs[numColorAttachments].format) : Format::Undefined);
    const bool resolvesDepthStencil =
    (
        hasDepthStencilResolveAttachment &&
        (
            (IsDepthFormat(depthStencilFormat)   && GetDepthResolveMode()   != ResolveMode::Disabled) ||
            (IsStencilFormat(depthStencilFormat) && GetStencilResolveMode() != ResolveMode::Disabled)
        )
    );

    /* Initialize sub-pass descriptor */
    VkSubpassDescription subpassDesc;
    {
        subpassDesc.flags                   = 0;
        subpassDesc.pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpassDesc.inputAttachmentCount    = 0;
        subpassDesc.pInputAttachments       = nullptr;
        subpassDesc.colorAttachmentCount    = numColorAttachments;
        subpassDesc.pColorAttachments       = colorAttachmentsRefs;
        subpassDesc.pResolveAttachments     = (hasMultiSampling && numColorAttachments > 0 ? resolveAttachmentsRefs : nullptr);
        subpassDesc.pDepthStencilAttachment = (hasDepthStencil ? &depthStencilAttachmentRef : nullptr);
        subpassDesc.preserveAttachmentCount = 0;
        subpassDesc.pPreserveAttachments    = nullptr;
    }

    /*
    Initialize sub-pass dependencies so render targets can be written after previous reads/writes and sampled by subsequent commands,
    since textures bound via SetResource() do not get any implicit render-target-to-sampled barrier otherwise.
    */
    VkSubpassDependency subpassDeps[2];
    {
        /* Wait for previous commands that read or wrote the attachments (incl. swap-chain image acquisition at color output stage) */
        subpassDeps[0].srcSubpass       = VK_SUBPASS_EXTERNAL;
        subpassDeps[0].dstSubpass       = 0;
        subpassDeps[0].srcStageMask     = VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
        subpassDeps[0].dstStageMask     = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        subpassDeps[0].srcAccessMask    = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;
        subpassDeps[0].dstAccessMask    = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        subpassDeps[0].dependencyFlags  = 0;

        /* Make attachment writes visible to subsequent shader and transfer reads */
        subpassDeps[1].srcSubpass       = 0;
        subpassDeps[1].dstSubpass       = VK_SUBPASS_EXTERNAL;
        subpassDeps[1].srcStageMask     = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        subpassDeps[1].dstStageMask     = VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
        subpassDeps[1].srcAccessMask    = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        subpassDeps[1].dstAccessMask    = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT;
        subpassDeps[1].dependencyFlags  = 0;
    }

    /*
    For multiview (single-pass layered) rendering, broadcast the single subpass to 'numViews_' views via a
    view mask. The correlation mask hints that all views are rendered from correlated geometry, which lets
    drivers optimize. This requires VK_KHR_multiview (core in Vulkan 1.1).
    */
    const std::uint32_t viewMask = (numViews_ > 1 ? ((1u << numViews_) - 1u) : 0u);
    if (numViews_ > 1 && !HasExtension(VKExt::KHR_multiview))
        LLGL_TRAP_FEATURE_NOT_SUPPORTED("A Vulkan render pass with multiple views was requested but the multiview extension is not supported");

    /*
    Take the version-2 entry point when the depth-stencil attachment is resolved; it is the only one that accepts
    the resolve description. Everything else keeps using the version-1 entry point, so the widely-travelled path
    is untouched. Note the two versions express multiview differently: version 1 chains
    VkRenderPassMultiviewCreateInfo, version 2 carries the view mask on the sub-pass description itself.
    */
    if (resolvesDepthStencil)
    {
        #if VK_KHR_create_renderpass2 && VK_KHR_depth_stencil_resolve
        if (HasExtension(VKExt::KHR_create_renderpass2) && HasExtension(VKExt::KHR_depth_stencil_resolve))
        {
            VkResult result = CreateVkRenderPass2WithDepthStencilResolve(
                device,
                sanitizedAttachmentDescs.data(),
                static_cast<std::uint32_t>(sanitizedAttachmentDescs.size()),
                colorAttachmentsRefs,
                numColorAttachments,
                (numColorAttachments > 0 ? resolveAttachmentsRefs : nullptr),
                depthStencilAttachmentRef,
                depthStencilResolveAttachmentRef,
                subpassDeps,
                2,
                viewMask,
                depthResolveMode,
                stencilResolveMode,
                renderPass_.ReleaseAndGetAddressOf()
            );
            VKThrowIfFailed(result, "failed to create Vulkan render pass with depth-stencil resolve");
            return;
        }
        #endif // /VK_KHR_create_renderpass2 && VK_KHR_depth_stencil_resolve
        LLGL_TRAP_FEATURE_NOT_SUPPORTED("VK_KHR_depth_stencil_resolve");
    }

    const void* createInfoNext = nullptr;
    #if VK_KHR_multiview
    VkRenderPassMultiviewCreateInfoKHR multiviewCreateInfo = {};
    if (numViews_ > 1)
    {
        multiviewCreateInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_MULTIVIEW_CREATE_INFO_KHR;
        multiviewCreateInfo.pNext = nullptr;
        multiviewCreateInfo.subpassCount = 1;
        multiviewCreateInfo.pViewMasks = (&viewMask);
        multiviewCreateInfo.dependencyCount = 0;
        multiviewCreateInfo.pViewOffsets = nullptr;
        multiviewCreateInfo.correlationMaskCount = 1;
        multiviewCreateInfo.pCorrelationMasks = (&viewMask);
        createInfoNext = (&multiviewCreateInfo);
    }
    #endif // /VK_KHR_multiview

    /* Create swap-chain render pass */
    VkRenderPassCreateInfo createInfo;
    {
        createInfo.sType            = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        createInfo.pNext            = createInfoNext;
        createInfo.flags            = 0;
        createInfo.attachmentCount  = static_cast<std::uint32_t>(sanitizedAttachmentDescs.size());
        createInfo.pAttachments     = sanitizedAttachmentDescs.data();
        createInfo.subpassCount     = 1;
        createInfo.pSubpasses       = (&subpassDesc);
        createInfo.dependencyCount  = 2;
        createInfo.pDependencies    = subpassDeps;
    }
    VkResult result = vkCreateRenderPass(device, &createInfo, nullptr, renderPass_.ReleaseAndGetAddressOf());
    VKThrowIfFailed(result, "failed to create Vulkan render pass");
}

void VKRenderPass::ValidateDepthStencilResolveModes(const VKPhysicalDevicePropertiesExt& physicalDeviceProperties, Format format) const
{
    const bool hasDepth   = IsDepthFormat(format);
    const bool hasStencil = IsStencilFormat(format);

    #if VK_KHR_depth_stencil_resolve

    const VkResolveModeFlagBitsKHR depthMode = VKTypes::ToVkRenderMode(GetDepthResolveMode());
    const VkResolveModeFlagBitsKHR stencilMode = VKTypes::ToVkRenderMode(GetStencilResolveMode());

    if (hasDepth && GetDepthResolveMode() != ResolveMode::Disabled && GetDepthResolveMode() != ResolveMode::Optimal &&
        (physicalDeviceProperties.depthStencilResolve.supportedDepthResolveModes & depthMode) == 0)
    {
        LLGL_TRAP_FEATURE_NOT_SUPPORTED("requested Vulkan depth resolve mode is not supported by this device");
    }
    if (hasStencil && GetStencilResolveMode() != ResolveMode::Disabled && GetStencilResolveMode() != ResolveMode::Optimal &&
        (physicalDeviceProperties.depthStencilResolve.supportedStencilResolveModes & stencilMode) == 0)
    {
        LLGL_TRAP_FEATURE_NOT_SUPPORTED("requested Vulkan stencil resolve mode is not supported by this device");
    }

    if (hasDepth && hasStencil && depthMode != stencilMode)
    {
        if (depthMode == VK_RESOLVE_MODE_NONE_KHR || stencilMode == VK_RESOLVE_MODE_NONE_KHR)
        {
            if (physicalDeviceProperties.depthStencilResolve.independentResolveNone == VK_FALSE)
                LLGL_TRAP_FEATURE_NOT_SUPPORTED("independent Vulkan depth/stencil resolve with a None mode is not supported by this device");
        }
        else if (physicalDeviceProperties.depthStencilResolve.independentResolve == VK_FALSE)
            LLGL_TRAP_FEATURE_NOT_SUPPORTED("independent Vulkan depth/stencil resolve modes are not supported by this device");
    }

    #else // VK_KHR_depth_stencil_resolve

    if ((hasDepth   && GetDepthResolveMode  () != ResolveMode::Disabled && GetDepthResolveMode  () != ResolveMode::Optimal) ||
        (hasStencil && GetStencilResolveMode() != ResolveMode::Disabled && GetStencilResolveMode() != ResolveMode::Optimal))
    {
        LLGL_TRAP_FEATURE_NOT_SUPPORTED("Vulkan depth/stencil resolve modes other than Optimal require VK_KHR_depth_stencil_resolve");
    }

    #endif // /VK_KHR_depth_stencil_resolve
}


} // /namespace LLGL



// ================================================================================
