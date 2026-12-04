/*
 * VKTexture.h
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#ifndef LLGL_VK_TEXTURE_H
#define LLGL_VK_TEXTURE_H


#include <LLGL/Texture.h>
#include "VKDeviceImage.h"
#include "../Vulkan.h"
#include "../VKPtr.h"
#include <cstdint>


namespace LLGL
{


class VKDeviceMemoryRegion;
class VKDeviceMemoryManager;
class VKCommandContext;

// Predefined texture swizzles to emulate certain texture format
enum class VKSwizzleFormat
{
    RGBA,   // VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_G, VK_COMPONENT_SWIZZLE_B, VK_COMPONENT_SWIZZLE_A (Identity mapping)
    Alpha,  // VK_COMPONENT_SWIZZLE_ZERO, VK_COMPONENT_SWIZZLE_ZERO, VK_COMPONENT_SWIZZLE_ZERO, VK_COMPONENT_SWIZZLE_R
};

// Wraps an externally-owned VkImage (e.g. from an XR runtime
// or another swap-chain implementation). The VkImage is not destroyed by this object.
// The caller is responsible for ensuring the image outlives this texture.
struct VKExternalImageInfo
{
    TextureType             type;
    long                    bindFlags;
    VkImage                 image;
    VkFormat                format;
    VkExtent3D              extent;
    std::uint32_t           numMipLevels;
    std::uint32_t           numArrayLayers;
    VkSampleCountFlagBits   sampleCountBits;
    VkImageUsageFlags       usageFlags;
    VkImageLayout           initialLayout;
};


class VKTexture final : public Texture
{

    public:

        #include <LLGL/Backend/Texture.inl>

    public:

        VKTexture(
            VkDevice                    device,
            VKDeviceMemoryManager&      deviceMemoryMngr,
            const TextureDescriptor&    desc
        );

        // For OpenXR and other external image sources. The image is not owned by this object and will not be destroyed.
        VKTexture(VkDevice device, const VKExternalImageInfo& params);

    public:

        void SetDebugName(const char* name) override;

    public:

        // Creates an additional texture view of the specified texture range for use as a framebuffer attachment.
        // Depth-stencil formats include all aspects of the format.
        void CreateImageView(
            VkDevice                    device,
            const TextureSubresource&   subresource,
            Format                      format,
            VKPtr<VkImageView>&         outImageView
        );

        // Creates an additional texture view with the specified view descriptor.
        void CreateImageView(
            VkDevice                        device,
            const TextureViewDescriptor&    textureViewDesc,
            VKPtr<VkImageView>&             outImageView
        );

        // Creates the primary image view that is stored within this texture object.
        // If this texture was not created with a valid image view usage flag,
        // this function call has no effect and GetVkImageView() returns a null handle.
        void CreateInternalImageView(VkDevice device);

        // Transitions this image to the specified new layout and returns the old layout.
        VkImageLayout TransitionImageLayout(
            VKCommandContext&           context,
            VkImageLayout               newLayout,
            bool                        flushBarrier = false
        );

        // Transitions the subresources of this image to the specified new layout and returns the old layout.
        VkImageLayout TransitionImageLayout(
            VKCommandContext&           context,
            VkImageLayout               newLayout,
            const TextureSubresource&   subresource,
            bool                        flushBarrier = false
        );

        // Returns the Vulkan image object.
        inline VkImage GetVkImage() const
        {
            return image_.GetVkImage();
        }

        // Returns the native VkImageLayout state of this image.
        inline VkImageLayout GetVkImageLayout() const
        {
            return image_.GetVkImageLayout();
        }

        // Returns the internal Vulkan image view object (created with 'CreateInternalImageView').
        inline VkImageView GetVkImageView() const
        {
            return imageView_;
        }

        // Returns the VkFormat with whereby the VkImage object was created.
        inline VkFormat GetVkFormat() const
        {
            return format_;
        }

        // Returns the VkExtent3D with whereby the VkImage object was created (does not include the array layer count).
        inline const VkExtent3D& GetVkExtent() const
        {
            return extent_;
        }

        // Returns the number of MIP level with whereby the VkImage object was created.
        inline std::uint32_t GetNumMipLevels() const
        {
            return numMipLevels_;
        }

        // Returns the number of array layers.
        inline std::uint32_t GetNumArrayLayers() const
        {
            return numArrayLayers_;
        }

        // Returns the sample count as Vulkan bit mask.
        inline VkSampleCountFlagBits GetSampleCountBits() const
        {
            return sampleCountBits_;
        }

        // Returns the native Vulkan image usage flags.
        inline VkImageUsageFlags GetUsageFlags() const
        {
            return usageFlags_;
        }

        // Returns the region of the hardware device memory.
        inline VKDeviceMemoryRegion* GetMemoryRegion() const
        {
            return image_.GetMemoryRegion();
        }

        // Overrides the image layout. This is not called a setter to indicate that this should only be called
        // by classes that need to override this value, such as VKRenderTarget.
        inline void OverrideVkImageLayout(VkImageLayout layout)
        {
            image_.OverrideVkImageLayout(layout);
        }

    private:

        void CreateImage(VkDevice device, const TextureDescriptor& desc);

    private:

        VkDevice                device_             = VK_NULL_HANDLE;
        VKDeviceImage           image_;
        VKPtr<VkImageView>      imageView_;

        VkFormat                format_             = VK_FORMAT_UNDEFINED;
        VkExtent3D              extent_;
        std::uint32_t           numMipLevels_       = 0;
        std::uint32_t           numArrayLayers_     = 0;
        VkSampleCountFlagBits   sampleCountBits_    = VK_SAMPLE_COUNT_1_BIT;
        VkImageUsageFlags       usageFlags_         = 0;
        const VKSwizzleFormat   swizzleFormat_      = VKSwizzleFormat::RGBA;

};


} // /namespace LLGL


#endif



// ================================================================================
