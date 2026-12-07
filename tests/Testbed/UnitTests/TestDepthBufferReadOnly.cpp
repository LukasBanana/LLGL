/*
 * TestDepthBufferReadOnly.cpp
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#include "Testbed.h"
#include <LLGL/Utils/Parse.h>
#include <Gauss/ProjectionMatrix4.h>
#include <Gauss/Translate.h>
#include <Gauss/Rotate.h>
#include <Gauss/Scale.h>


/*
Renders a cube into a depth buffer, then binds that depth buffer as read-only attachment (load, no store)
while also sampling it in the fragment shader. The second pass draws a rectangle behind the cube with
CompareOp::Greater, so only fragments covered by the cube pass the depth test and copy the sampled depth
into an R32Float color target. Both the depth test mask and the sampled values are compared against the
depth buffer, which must also survive the read-only pass unchanged.
*/
DEF_TEST( DepthBufferReadOnly )
{
    if (shaders[VSSolid] == nullptr)
    {
        Log::Errorf("Missing shaders for backend\n");
        return TestResult::FailedErrors;
    }

    Shader* psDepthRead = nullptr;
    if (IsShadingLanguageSupported(ShadingLanguage::HLSL))
        psDepthRead = LoadShaderFromFile("DepthBufferReadOnly.hlsl", ShaderType::Fragment, "PSMain", "ps_5_0");
    else if (IsShadingLanguageSupported(ShadingLanguage::GLSL))
        psDepthRead = LoadShaderFromFile("DepthBufferReadOnly.330core.frag", ShaderType::Fragment);
    else if (IsShadingLanguageSupported(ShadingLanguage::Metal))
        psDepthRead = LoadShaderFromFile("DepthBufferReadOnly.metal", ShaderType::Fragment, "PSMain", "1.1");
    else if (IsShadingLanguageSupported(ShadingLanguage::SPIRV))
        psDepthRead = LoadShaderFromFile("DepthBufferReadOnly.450core.frag.spv", ShaderType::Fragment);

    if (psDepthRead == nullptr)
    {
        Log::Errorf("Missing shaders for backend\n");
        return TestResult::FailedErrors;
    }

    const Extent3D extent{ opt.resolution.width, opt.resolution.height, 1 };

    // Depth buffer that is written in the first pass and sampled in the second
    TextureDescriptor depthTexDesc;
    {
        depthTexDesc.format     = Format::D32Float;
        depthTexDesc.extent     = extent;
        depthTexDesc.bindFlags  = BindFlags::DepthStencilAttachment | BindFlags::Sampled;
        depthTexDesc.mipLevels  = 1;
    }
    CREATE_TEXTURE(depthTex, depthTexDesc, "depthReadOnly.depthTex", nullptr);

    // Color target that receives the sampled depth values
    TextureDescriptor colorTexDesc;
    {
        colorTexDesc.format     = Format::R32Float;
        colorTexDesc.extent     = extent;
        colorTexDesc.bindFlags  = BindFlags::ColorAttachment | BindFlags::CopySrc;
        colorTexDesc.mipLevels  = 1;
    }
    CREATE_TEXTURE(colorTex, colorTexDesc, "depthReadOnly.colorTex", nullptr);

    // First pass: depth-only render target that writes the depth buffer
    RenderTargetDescriptor writeTargetDesc;
    {
        writeTargetDesc.resolution              = opt.resolution;
        writeTargetDesc.depthStencilAttachment  = depthTex;
    }
    CREATE_RENDER_TARGET(writeTarget, writeTargetDesc, "depthReadOnly.writeTarget");

    // Second pass: depth is loaded but not stored, which makes the attachment read-only
    RenderPassDescriptor readPassDesc;
    {
        readPassDesc.colorAttachments[0].format     = Format::R32Float;
        readPassDesc.colorAttachments[0].loadOp     = AttachmentLoadOp::Undefined;
        readPassDesc.colorAttachments[0].storeOp    = AttachmentStoreOp::Store;
        readPassDesc.depthAttachment.format         = Format::D32Float;
        readPassDesc.depthAttachment.loadOp         = AttachmentLoadOp::Load;
        readPassDesc.depthAttachment.storeOp        = AttachmentStoreOp::Undefined;
    }
    RenderPass* readPass = renderer->CreateRenderPass(readPassDesc);

    RenderTargetDescriptor readTargetDesc;
    {
        readTargetDesc.renderPass               = readPass;
        readTargetDesc.resolution               = opt.resolution;
        readTargetDesc.colorAttachments[0]      = colorTex;
        readTargetDesc.depthStencilAttachment   = depthTex;
    }
    CREATE_RENDER_TARGET(readTarget, readTargetDesc, "depthReadOnly.readTarget");

    // PSO for the first pass: depth-only rasterization as in TestDepthBuffer
    GraphicsPipelineDescriptor writePSODesc;
    {
        writePSODesc.pipelineLayout             = layouts[PipelineSolid];
        writePSODesc.renderPass                 = writeTarget->GetRenderPass();
        writePSODesc.inputVertexAttribs         = vertexFormats[VertFmtStd].attributes;
        writePSODesc.vertexShader               = shaders[VSSolid];
        writePSODesc.depth.testEnabled          = true;
        writePSODesc.depth.writeEnabled         = true;
        writePSODesc.rasterizer.cullMode        = CullMode::Back;
        writePSODesc.blend.targets[0].colorMask = 0;
    }
    CREATE_GRAPHICS_PSO(writePSO, writePSODesc, "depthReadOnly.writePSO");

    // PSO for the second pass: depth test against the read-only depth buffer, which is also sampled
    PipelineLayout* readLayout = renderer->CreatePipelineLayout(Parse("cbuffer(Scene@1):vert:frag,texture(depthMap@2):frag"));

    GraphicsPipelineDescriptor readPSODesc;
    {
        readPSODesc.pipelineLayout          = readLayout;
        readPSODesc.renderPass              = readPass;
        readPSODesc.inputVertexAttribs      = vertexFormats[VertFmtStd].attributes;
        readPSODesc.vertexShader            = shaders[VSSolid];
        readPSODesc.fragmentShader          = psDepthRead;
        readPSODesc.depth.testEnabled       = true;
        readPSODesc.depth.writeEnabled      = false;
        readPSODesc.depth.compareOp         = CompareOp::Greater;
        readPSODesc.rasterizer.cullMode     = CullMode::Disabled;
    }
    CREATE_GRAPHICS_PSO(readPSO, readPSODesc, "depthReadOnly.readPSO");

    // Same view and cube as in TestDepthBuffer
    Gs::Matrix4f vMatrix;
    vMatrix.LoadIdentity();
    Gs::Translate(vMatrix, Gs::Vector3f{ 0, 0, -3 });
    vMatrix.MakeInverse();

    sceneConstants = SceneConstants{};
    sceneConstants.vpMatrix = projection * vMatrix;
    sceneConstants.wMatrix.LoadIdentity();
    Gs::Translate(sceneConstants.wMatrix, Gs::Vector3f{ 0, 0, 2 });
    Gs::RotateFree(sceneConstants.wMatrix, Gs::Vector3f{ 0, 1, 0 }, Gs::Deg2Rad(20.0f));

    // Rectangle behind the cube that covers the entire view
    SceneConstants rectConstants;
    rectConstants.vpMatrix = projection * vMatrix;
    rectConstants.wMatrix.LoadIdentity();
    Gs::Translate(rectConstants.wMatrix, Gs::Vector3f{ 0, 0, 4 });
    Gs::Scale(rectConstants.wMatrix, Gs::Vector3f{ 10, 10, 1 });

    BufferDescriptor rectCbufferDesc;
    {
        rectCbufferDesc.size        = sizeof(rectConstants);
        rectCbufferDesc.bindFlags   = BindFlags::ConstantBuffer;
    }
    CREATE_BUFFER(rectCbuffer, rectCbufferDesc, "depthReadOnly.rectCbuffer", &rectConstants);

    BEGIN();
    {
        cmdBuffer->UpdateBuffer(*sceneCbuffer, 0, &sceneConstants, sizeof(sceneConstants));

        // Write depth buffer
        cmdBuffer->BeginRenderPass(*writeTarget);
        {
            cmdBuffer->Clear(ClearFlags::Depth);
            cmdBuffer->SetPipelineState(*writePSO);
            cmdBuffer->SetViewport(opt.resolution);
            cmdBuffer->SetVertexBuffer(*meshBuffer);
            cmdBuffer->SetIndexBuffer(*meshBuffer, Format::R32UInt, models[ModelCube].indexBufferOffset);
            cmdBuffer->SetResource(0, *sceneCbuffer);
            cmdBuffer->DrawIndexed(models[ModelCube].numIndices, 0);
        }
        cmdBuffer->EndRenderPass();

        // Depth test against and sample from the same depth buffer
        cmdBuffer->BeginRenderPass(*readTarget);
        {
            cmdBuffer->Clear(ClearFlags::Color, ClearValue{ 0.0f, 0.0f, 0.0f, 0.0f });
            cmdBuffer->SetPipelineState(*readPSO);
            cmdBuffer->SetViewport(opt.resolution);
            cmdBuffer->SetVertexBuffer(*meshBuffer);
            cmdBuffer->SetIndexBuffer(*meshBuffer, Format::R32UInt, models[ModelRect].indexBufferOffset);
            cmdBuffer->SetResource(0, *rectCbuffer);
            cmdBuffer->SetResource(1, *depthTex);
            cmdBuffer->DrawIndexed(models[ModelRect].numIndices, 0);
        }
        cmdBuffer->EndRenderPass();
    }
    END();

    // Read back depth buffer and sampled depth values
    const std::size_t numTexels = static_cast<std::size_t>(extent.width) * extent.height;

    std::vector<float> depthValues(numTexels, -1.0f);
    {
        MutableImageView dstImageView;
        dstImageView.format     = ImageFormat::Depth;
        dstImageView.dataType   = DataType::Float32;
        dstImageView.data       = depthValues.data();
        dstImageView.dataSize   = depthValues.size() * sizeof(float);
        renderer->ReadTexture(*depthTex, TextureRegion{ Offset3D{}, extent }, dstImageView);
    }

    std::vector<float> sampledValues(numTexels, -1.0f);
    {
        MutableImageView dstImageView;
        dstImageView.format     = ImageFormat::R;
        dstImageView.dataType   = DataType::Float32;
        dstImageView.data       = sampledValues.data();
        dstImageView.dataSize   = sampledValues.size() * sizeof(float);
        renderer->ReadTexture(*colorTex, TextureRegion{ Offset3D{}, extent }, dstImageView);
    }

    const char* depthImageName = "DepthBufferReadOnly_Depth";
    SaveDepthImage(depthValues, opt.resolution, depthImageName, 1.0f, 10.0f);
    const DiffResult diffDepth = DiffImages(depthImageName);

    std::vector<ColorRGBub> sampledColors(numTexels);
    for_range(i, numTexels)
        sampledColors[i] = ColorRGBub{ static_cast<std::uint8_t>(std::max(0.0f, std::min(sampledValues[i], 1.0f)) * 255.0f) };

    const char* depthBufferReadOnlyName = "DepthBufferReadOnly_Color";
    SaveColorImage(sampledColors, opt.resolution, depthBufferReadOnlyName);
    const DiffResult diffColor = DiffImages(depthBufferReadOnlyName);

    // Clear resources
    renderer->Release(*readPSO);
    renderer->Release(*writePSO);
    renderer->Release(*readLayout);
    renderer->Release(*readTarget);
    renderer->Release(*writeTarget);
    renderer->Release(*readPass);
    renderer->Release(*rectCbuffer);
    renderer->Release(*colorTex);
    renderer->Release(*depthTex);
    renderer->Release(*psDepthRead);

    // Depth buffer must be unchanged by the read-only pass; expected value is the same as in TestDepthBuffer
    constexpr float expectedDepthValue = 0.975574434f;

    const std::size_t centerIndex = (extent.height/2) * extent.width + (extent.width/2);
    const float centerDepthValue = depthValues[centerIndex];

    if (std::abs(centerDepthValue - expectedDepthValue) > epsilon)
    {
        Log::Errorf(
            Log::ColorFlags::StdError,
            "Mismatch between depth buffer value at center (%f) and expected value (%f) after read-only pass\n",
            centerDepthValue, expectedDepthValue
        );
        return TestResult::FailedMismatch;
    }

    const TestResult depthResult = diffDepth.Evaluate("read-only depth buffer");
    if (depthResult != TestResult::Passed)
        return depthResult;

    return diffColor.Evaluate("sampled depth color target");
}

