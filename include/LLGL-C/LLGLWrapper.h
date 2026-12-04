/*
 * LLGLWrapper.h
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

/* AUTO GENERATED CODE - DO NOT EDIT */

#ifndef LLGL_C99_LLGLWRAPPER_H
#define LLGL_C99_LLGLWRAPPER_H


#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <LLGL-C/Types.h>

#if __ANDROID__
#   include <android_native_app_glue.h>
#endif /* __ANDROID__ */


/* ----- Constants ----- */

#define LLGL_RENDERERID_UNDEFINED   ( 0x00000000 )
#define LLGL_RENDERERID_NULL        ( 0x00000001 )
#define LLGL_RENDERERID_OPENGL      ( 0x00000002 )
#define LLGL_RENDERERID_OPENGLES    ( 0x00000003 )
#define LLGL_RENDERERID_WEBGL       ( 0x00000004 )
#define LLGL_RENDERERID_WEBGPU      ( 0x00000005 )
#define LLGL_RENDERERID_DIRECT3D9   ( 0x00000006 )
#define LLGL_RENDERERID_DIRECT3D10  ( 0x00000007 )
#define LLGL_RENDERERID_DIRECT3D11  ( 0x00000008 )
#define LLGL_RENDERERID_DIRECT3D12  ( 0x00000009 )
#define LLGL_RENDERERID_VULKAN      ( 0x0000000A )
#define LLGL_RENDERERID_METAL       ( 0x0000000B )
#define LLGL_RENDERERID_RESERVED    ( 0x000000FF )


/* ----- Enumerations ----- */

typedef enum LLGLEventAction
{
    LLGLEventActionBegan,
    LLGLEventActionChanged,
    LLGLEventActionEnded,
}
LLGLEventAction;

typedef enum LLGLRenderConditionMode
{
    LLGLRenderConditionModeWait,
    LLGLRenderConditionModeNoWait,
    LLGLRenderConditionModeByRegionWait,
    LLGLRenderConditionModeByRegionNoWait,
    LLGLRenderConditionModeWaitInverted,
    LLGLRenderConditionModeNoWaitInverted,
    LLGLRenderConditionModeByRegionWaitInverted,
    LLGLRenderConditionModeByRegionNoWaitInverted,
}
LLGLRenderConditionMode;

typedef enum LLGLStencilFace
{
    LLGLStencilFaceFrontAndBack,
    LLGLStencilFaceFront,
    LLGLStencilFaceBack,
}
LLGLStencilFace;

typedef enum LLGLShadingRate
{
    LLGLShadingRateSize1x1,
    LLGLShadingRateSize1x2,
    LLGLShadingRateSize2x1,
    LLGLShadingRateSize2x2,
    LLGLShadingRateSize2x4,
    LLGLShadingRateSize4x2,
    LLGLShadingRateSize4x4,
}
LLGLShadingRate;

typedef enum LLGLShadingRateOp
{
    LLGLShadingRateOpKeep,
    LLGLShadingRateOpReplace,
    LLGLShadingRateOpMin,
    LLGLShadingRateOpMax,
    LLGLShadingRateOpSum,
}
LLGLShadingRateOp;

typedef enum LLGLFormat
{
    LLGLFormatUndefined,
    LLGLFormatA8UNorm,
    LLGLFormatR8UNorm,
    LLGLFormatR8SNorm,
    LLGLFormatR8UInt,
    LLGLFormatR8SInt,
    LLGLFormatR16UNorm,
    LLGLFormatR16SNorm,
    LLGLFormatR16UInt,
    LLGLFormatR16SInt,
    LLGLFormatR16Float,
    LLGLFormatR32UInt,
    LLGLFormatR32SInt,
    LLGLFormatR32Float,
    LLGLFormatR64Float,
    LLGLFormatRG8UNorm,
    LLGLFormatRG8SNorm,
    LLGLFormatRG8UInt,
    LLGLFormatRG8SInt,
    LLGLFormatRG16UNorm,
    LLGLFormatRG16SNorm,
    LLGLFormatRG16UInt,
    LLGLFormatRG16SInt,
    LLGLFormatRG16Float,
    LLGLFormatRG32UInt,
    LLGLFormatRG32SInt,
    LLGLFormatRG32Float,
    LLGLFormatRG64Float,
    LLGLFormatRGB8UNorm,
    LLGLFormatRGB8UNorm_sRGB,
    LLGLFormatRGB8SNorm,
    LLGLFormatRGB8UInt,
    LLGLFormatRGB8SInt,
    LLGLFormatRGB16UNorm,
    LLGLFormatRGB16SNorm,
    LLGLFormatRGB16UInt,
    LLGLFormatRGB16SInt,
    LLGLFormatRGB16Float,
    LLGLFormatRGB32UInt,
    LLGLFormatRGB32SInt,
    LLGLFormatRGB32Float,
    LLGLFormatRGB64Float,
    LLGLFormatRGBA8UNorm,
    LLGLFormatRGBA8UNorm_sRGB,
    LLGLFormatRGBA8SNorm,
    LLGLFormatRGBA8UInt,
    LLGLFormatRGBA8SInt,
    LLGLFormatRGBA16UNorm,
    LLGLFormatRGBA16SNorm,
    LLGLFormatRGBA16UInt,
    LLGLFormatRGBA16SInt,
    LLGLFormatRGBA16Float,
    LLGLFormatRGBA32UInt,
    LLGLFormatRGBA32SInt,
    LLGLFormatRGBA32Float,
    LLGLFormatRGBA64Float,
    LLGLFormatBGRA8UNorm,
    LLGLFormatBGRA8UNorm_sRGB,
    LLGLFormatBGRA8SNorm,
    LLGLFormatBGRA8UInt,
    LLGLFormatBGRA8SInt,
    LLGLFormatRGB10A2UNorm,
    LLGLFormatRGB10A2UInt,
    LLGLFormatRG11B10Float,
    LLGLFormatRGB9E5Float,
    LLGLFormatBGR5A1UNorm,
    LLGLFormatB5G6R5UNorm,
    LLGLFormatBGRA4UNorm,
    LLGLFormatD16UNorm,
    LLGLFormatD24UNormS8UInt,
    LLGLFormatD32Float,
    LLGLFormatD32FloatS8X24UInt,
    LLGLFormatBC1UNorm,
    LLGLFormatBC1UNorm_sRGB,
    LLGLFormatBC2UNorm,
    LLGLFormatBC2UNorm_sRGB,
    LLGLFormatBC3UNorm,
    LLGLFormatBC3UNorm_sRGB,
    LLGLFormatBC4UNorm,
    LLGLFormatBC4SNorm,
    LLGLFormatBC5UNorm,
    LLGLFormatBC5SNorm,
    LLGLFormatBC6HUFloat,
    LLGLFormatBC6HSFloat,
    LLGLFormatBC7UNorm,
    LLGLFormatBC7UNorm_sRGB,
    LLGLFormatASTC4x4,
    LLGLFormatASTC4x4_sRGB,
    LLGLFormatASTC5x4,
    LLGLFormatASTC5x4_sRGB,
    LLGLFormatASTC5x5,
    LLGLFormatASTC5x5_sRGB,
    LLGLFormatASTC6x5,
    LLGLFormatASTC6x5_sRGB,
    LLGLFormatASTC6x6,
    LLGLFormatASTC6x6_sRGB,
    LLGLFormatASTC8x5,
    LLGLFormatASTC8x5_sRGB,
    LLGLFormatASTC8x6,
    LLGLFormatASTC8x6_sRGB,
    LLGLFormatASTC8x8,
    LLGLFormatASTC8x8_sRGB,
    LLGLFormatASTC10x5,
    LLGLFormatASTC10x5_sRGB,
    LLGLFormatASTC10x6,
    LLGLFormatASTC10x6_sRGB,
    LLGLFormatASTC10x8,
    LLGLFormatASTC10x8_sRGB,
    LLGLFormatASTC10x10,
    LLGLFormatASTC10x10_sRGB,
    LLGLFormatASTC12x10,
    LLGLFormatASTC12x10_sRGB,
    LLGLFormatASTC12x12,
    LLGLFormatASTC12x12_sRGB,
    LLGLFormatETC1UNorm,
    LLGLFormatETC2UNorm,
    LLGLFormatETC2UNorm_sRGB,
}
LLGLFormat;

typedef enum LLGLImageFormat
{
    LLGLImageFormatAlpha,
    LLGLImageFormatR,
    LLGLImageFormatRG,
    LLGLImageFormatRGB,
    LLGLImageFormatBGR,
    LLGLImageFormatRGBA,
    LLGLImageFormatBGRA,
    LLGLImageFormatARGB,
    LLGLImageFormatABGR,
    LLGLImageFormatDepth,
    LLGLImageFormatDepthStencil,
    LLGLImageFormatStencil,
    LLGLImageFormatCompressed,
}
LLGLImageFormat;

typedef enum LLGLDataType
{
    LLGLDataTypeUndefined,
    LLGLDataTypeInt8,
    LLGLDataTypeUInt8,
    LLGLDataTypeInt16,
    LLGLDataTypeUInt16,
    LLGLDataTypeInt32,
    LLGLDataTypeUInt32,
    LLGLDataTypeFloat16,
    LLGLDataTypeFloat32,
    LLGLDataTypeFloat64,
}
LLGLDataType;

typedef enum LLGLReportType
{
    LLGLReportTypeDefault = 0,
    LLGLReportTypeError,
}
LLGLReportType;

typedef enum LLGLKey
{
    LLGLKeyLButton,
    LLGLKeyRButton,
    LLGLKeyCancel,
    LLGLKeyMButton,
    LLGLKeyXButton1,
    LLGLKeyXButton2,
    LLGLKeyBack,
    LLGLKeyTab,
    LLGLKeyClear,
    LLGLKeyReturn,
    LLGLKeyShift,
    LLGLKeyControl,
    LLGLKeyMenu,
    LLGLKeyPause,
    LLGLKeyCapital,
    LLGLKeyEscape,
    LLGLKeySpace,
    LLGLKeyPageUp,
    LLGLKeyPageDown,
    LLGLKeyEnd,
    LLGLKeyHome,
    LLGLKeyLeft,
    LLGLKeyUp,
    LLGLKeyRight,
    LLGLKeyDown,
    LLGLKeySelect,
    LLGLKeyPrint,
    LLGLKeyExe,
    LLGLKeySnapshot,
    LLGLKeyInsert,
    LLGLKeyDelete,
    LLGLKeyHelp,
    LLGLKeyD0,
    LLGLKeyD1,
    LLGLKeyD2,
    LLGLKeyD3,
    LLGLKeyD4,
    LLGLKeyD5,
    LLGLKeyD6,
    LLGLKeyD7,
    LLGLKeyD8,
    LLGLKeyD9,
    LLGLKeyA,
    LLGLKeyB,
    LLGLKeyC,
    LLGLKeyD,
    LLGLKeyE,
    LLGLKeyF,
    LLGLKeyG,
    LLGLKeyH,
    LLGLKeyI,
    LLGLKeyJ,
    LLGLKeyK,
    LLGLKeyL,
    LLGLKeyM,
    LLGLKeyN,
    LLGLKeyO,
    LLGLKeyP,
    LLGLKeyQ,
    LLGLKeyR,
    LLGLKeyS,
    LLGLKeyT,
    LLGLKeyU,
    LLGLKeyV,
    LLGLKeyW,
    LLGLKeyX,
    LLGLKeyY,
    LLGLKeyZ,
    LLGLKeyLWin,
    LLGLKeyRWin,
    LLGLKeyApps,
    LLGLKeySleep,
    LLGLKeyKeypad0,
    LLGLKeyKeypad1,
    LLGLKeyKeypad2,
    LLGLKeyKeypad3,
    LLGLKeyKeypad4,
    LLGLKeyKeypad5,
    LLGLKeyKeypad6,
    LLGLKeyKeypad7,
    LLGLKeyKeypad8,
    LLGLKeyKeypad9,
    LLGLKeyKeypadMultiply,
    LLGLKeyKeypadPlus,
    LLGLKeyKeypadSeparator,
    LLGLKeyKeypadMinus,
    LLGLKeyKeypadDecimal,
    LLGLKeyKeypadDivide,
    LLGLKeyF1,
    LLGLKeyF2,
    LLGLKeyF3,
    LLGLKeyF4,
    LLGLKeyF5,
    LLGLKeyF6,
    LLGLKeyF7,
    LLGLKeyF8,
    LLGLKeyF9,
    LLGLKeyF10,
    LLGLKeyF11,
    LLGLKeyF12,
    LLGLKeyF13,
    LLGLKeyF14,
    LLGLKeyF15,
    LLGLKeyF16,
    LLGLKeyF17,
    LLGLKeyF18,
    LLGLKeyF19,
    LLGLKeyF20,
    LLGLKeyF21,
    LLGLKeyF22,
    LLGLKeyF23,
    LLGLKeyF24,
    LLGLKeyNumLock,
    LLGLKeyScrollLock,
    LLGLKeyLShift,
    LLGLKeyRShift,
    LLGLKeyLControl,
    LLGLKeyRControl,
    LLGLKeyLMenu,
    LLGLKeyRMenu,
    LLGLKeyBrowserBack,
    LLGLKeyBrowserForward,
    LLGLKeyBrowserRefresh,
    LLGLKeyBrowserStop,
    LLGLKeyBrowserSearch,
    LLGLKeyBrowserFavorites,
    LLGLKeyBrowserFavorits   = LLGLKeyBrowserFavorites,
    LLGLKeyBrowserHome,
    LLGLKeyVolumeMute,
    LLGLKeyVolumeDown,
    LLGLKeyVolumeUp,
    LLGLKeyMediaNextTrack,
    LLGLKeyMediaPrevTrack,
    LLGLKeyMediaStop,
    LLGLKeyMediaPlayPause,
    LLGLKeyLaunchMail,
    LLGLKeyLaunchMediaSelect,
    LLGLKeyLaunchApp1,
    LLGLKeyLaunchApp2,
    LLGLKeyPlus,
    LLGLKeyComma,
    LLGLKeyMinus,
    LLGLKeyPeriod,
    LLGLKeyExponent,
    LLGLKeyAttn,
    LLGLKeyCrSel,
    LLGLKeyExSel,
    LLGLKeyErEOF,
    LLGLKeyPlay,
    LLGLKeyZoom,
    LLGLKeyNoName,
    LLGLKeyPA1,
    LLGLKeyOEMClear,
    LLGLKeyAny,
}
LLGLKey;

typedef enum LLGLUniformType
{
    LLGLUniformTypeUndefined,
    LLGLUniformTypeFloat1,
    LLGLUniformTypeFloat2,
    LLGLUniformTypeFloat3,
    LLGLUniformTypeFloat4,
    LLGLUniformTypeDouble1,
    LLGLUniformTypeDouble2,
    LLGLUniformTypeDouble3,
    LLGLUniformTypeDouble4,
    LLGLUniformTypeInt1,
    LLGLUniformTypeInt2,
    LLGLUniformTypeInt3,
    LLGLUniformTypeInt4,
    LLGLUniformTypeUInt1,
    LLGLUniformTypeUInt2,
    LLGLUniformTypeUInt3,
    LLGLUniformTypeUInt4,
    LLGLUniformTypeBool1,
    LLGLUniformTypeBool2,
    LLGLUniformTypeBool3,
    LLGLUniformTypeBool4,
    LLGLUniformTypeFloat2x2,
    LLGLUniformTypeFloat2x3,
    LLGLUniformTypeFloat2x4,
    LLGLUniformTypeFloat3x2,
    LLGLUniformTypeFloat3x3,
    LLGLUniformTypeFloat3x4,
    LLGLUniformTypeFloat4x2,
    LLGLUniformTypeFloat4x3,
    LLGLUniformTypeFloat4x4,
    LLGLUniformTypeDouble2x2,
    LLGLUniformTypeDouble2x3,
    LLGLUniformTypeDouble2x4,
    LLGLUniformTypeDouble3x2,
    LLGLUniformTypeDouble3x3,
    LLGLUniformTypeDouble3x4,
    LLGLUniformTypeDouble4x2,
    LLGLUniformTypeDouble4x3,
    LLGLUniformTypeDouble4x4,
    LLGLUniformTypeSampler,
    LLGLUniformTypeImage,
    LLGLUniformTypeAtomicCounter,
}
LLGLUniformType;

typedef enum LLGLPrimitiveTopology
{
    LLGLPrimitiveTopologyPointList,
    LLGLPrimitiveTopologyLineList,
    LLGLPrimitiveTopologyLineStrip,
    LLGLPrimitiveTopologyLineListAdjacency,
    LLGLPrimitiveTopologyLineStripAdjacency,
    LLGLPrimitiveTopologyTriangleList,
    LLGLPrimitiveTopologyTriangleStrip,
    LLGLPrimitiveTopologyTriangleListAdjacency,
    LLGLPrimitiveTopologyTriangleStripAdjacency,
    LLGLPrimitiveTopologyPatches1,
    LLGLPrimitiveTopologyPatches2,
    LLGLPrimitiveTopologyPatches3,
    LLGLPrimitiveTopologyPatches4,
    LLGLPrimitiveTopologyPatches5,
    LLGLPrimitiveTopologyPatches6,
    LLGLPrimitiveTopologyPatches7,
    LLGLPrimitiveTopologyPatches8,
    LLGLPrimitiveTopologyPatches9,
    LLGLPrimitiveTopologyPatches10,
    LLGLPrimitiveTopologyPatches11,
    LLGLPrimitiveTopologyPatches12,
    LLGLPrimitiveTopologyPatches13,
    LLGLPrimitiveTopologyPatches14,
    LLGLPrimitiveTopologyPatches15,
    LLGLPrimitiveTopologyPatches16,
    LLGLPrimitiveTopologyPatches17,
    LLGLPrimitiveTopologyPatches18,
    LLGLPrimitiveTopologyPatches19,
    LLGLPrimitiveTopologyPatches20,
    LLGLPrimitiveTopologyPatches21,
    LLGLPrimitiveTopologyPatches22,
    LLGLPrimitiveTopologyPatches23,
    LLGLPrimitiveTopologyPatches24,
    LLGLPrimitiveTopologyPatches25,
    LLGLPrimitiveTopologyPatches26,
    LLGLPrimitiveTopologyPatches27,
    LLGLPrimitiveTopologyPatches28,
    LLGLPrimitiveTopologyPatches29,
    LLGLPrimitiveTopologyPatches30,
    LLGLPrimitiveTopologyPatches31,
    LLGLPrimitiveTopologyPatches32,
}
LLGLPrimitiveTopology;

typedef enum LLGLCompareOp
{
    LLGLCompareOpNeverPass,
    LLGLCompareOpLess,
    LLGLCompareOpEqual,
    LLGLCompareOpLessEqual,
    LLGLCompareOpGreater,
    LLGLCompareOpNotEqual,
    LLGLCompareOpGreaterEqual,
    LLGLCompareOpAlwaysPass,
}
LLGLCompareOp;

typedef enum LLGLStencilOp
{
    LLGLStencilOpKeep,
    LLGLStencilOpZero,
    LLGLStencilOpReplace,
    LLGLStencilOpIncClamp,
    LLGLStencilOpDecClamp,
    LLGLStencilOpInvert,
    LLGLStencilOpIncWrap,
    LLGLStencilOpDecWrap,
}
LLGLStencilOp;

typedef enum LLGLBlendOp
{
    LLGLBlendOpZero,
    LLGLBlendOpOne,
    LLGLBlendOpSrcColor,
    LLGLBlendOpInvSrcColor,
    LLGLBlendOpSrcAlpha,
    LLGLBlendOpInvSrcAlpha,
    LLGLBlendOpDstColor,
    LLGLBlendOpInvDstColor,
    LLGLBlendOpDstAlpha,
    LLGLBlendOpInvDstAlpha,
    LLGLBlendOpSrcAlphaSaturate,
    LLGLBlendOpBlendFactor,
    LLGLBlendOpInvBlendFactor,
    LLGLBlendOpSrc1Color,
    LLGLBlendOpInvSrc1Color,
    LLGLBlendOpSrc1Alpha,
    LLGLBlendOpInvSrc1Alpha,
}
LLGLBlendOp;

typedef enum LLGLBlendArithmetic
{
    LLGLBlendArithmeticAdd,
    LLGLBlendArithmeticSubtract,
    LLGLBlendArithmeticRevSubtract,
    LLGLBlendArithmeticMin,
    LLGLBlendArithmeticMax,
}
LLGLBlendArithmetic;

typedef enum LLGLPolygonMode
{
    LLGLPolygonModeFill,
    LLGLPolygonModeWireframe,
    LLGLPolygonModePoints,
}
LLGLPolygonMode;

typedef enum LLGLCullMode
{
    LLGLCullModeDisabled,
    LLGLCullModeFront,
    LLGLCullModeBack,
}
LLGLCullMode;

typedef enum LLGLLogicOp
{
    LLGLLogicOpDisabled,
    LLGLLogicOpClear,
    LLGLLogicOpSet,
    LLGLLogicOpCopy,
    LLGLLogicOpCopyInverted,
    LLGLLogicOpNoOp,
    LLGLLogicOpInvert,
    LLGLLogicOpAND,
    LLGLLogicOpANDReverse,
    LLGLLogicOpANDInverted,
    LLGLLogicOpNAND,
    LLGLLogicOpOR,
    LLGLLogicOpORReverse,
    LLGLLogicOpORInverted,
    LLGLLogicOpNOR,
    LLGLLogicOpXOR,
    LLGLLogicOpEquiv,
}
LLGLLogicOp;

typedef enum LLGLTessellationPartition
{
    LLGLTessellationPartitionUndefined,
    LLGLTessellationPartitionInteger,
    LLGLTessellationPartitionPow2,
    LLGLTessellationPartitionFractionalOdd,
    LLGLTessellationPartitionFractionalEven,
}
LLGLTessellationPartition;

typedef enum LLGLQueryType
{
    LLGLQueryTypeSamplesPassed,
    LLGLQueryTypeAnySamplesPassed,
    LLGLQueryTypeAnySamplesPassedConservative,
    LLGLQueryTypeTimeElapsed,
    LLGLQueryTypeStreamOutPrimitivesWritten,
    LLGLQueryTypeStreamOutOverflow,
    LLGLQueryTypePipelineStatistics,
}
LLGLQueryType;

typedef enum LLGLErrorType
{
    LLGLErrorTypeInvalidArgument,
    LLGLErrorTypeInvalidState,
    LLGLErrorTypeUnsupportedFeature,
    LLGLErrorTypeUndefinedBehavior,
}
LLGLErrorType;

typedef enum LLGLWarningType
{
    LLGLWarningTypeImproperArgument,
    LLGLWarningTypeImproperState,
    LLGLWarningTypePointlessOperation,
    LLGLWarningTypeVaryingBehavior,
    LLGLWarningTypeDeprecatedFeature,
}
LLGLWarningType;

typedef enum LLGLAttachmentLoadOp
{
    LLGLAttachmentLoadOpUndefined,
    LLGLAttachmentLoadOpLoad,
    LLGLAttachmentLoadOpClear,
}
LLGLAttachmentLoadOp;

typedef enum LLGLAttachmentStoreOp
{
    LLGLAttachmentStoreOpUndefined,
    LLGLAttachmentStoreOpStore,
}
LLGLAttachmentStoreOp;

typedef enum LLGLResolveMode
{
    LLGLResolveModeDisabled,
    LLGLResolveModeMin,
    LLGLResolveModeMax,
    LLGLResolveModeAverage,
    LLGLResolveModeOptimal,
}
LLGLResolveMode;

typedef enum LLGLShadingLanguage
{
    LLGLShadingLanguageGLSL           = (0x10000),
    LLGLShadingLanguageGLSL_110       = (0x10000|110),
    LLGLShadingLanguageGLSL_120       = (0x10000|120),
    LLGLShadingLanguageGLSL_130       = (0x10000|130),
    LLGLShadingLanguageGLSL_140       = (0x10000|140),
    LLGLShadingLanguageGLSL_150       = (0x10000|150),
    LLGLShadingLanguageGLSL_330       = (0x10000|330),
    LLGLShadingLanguageGLSL_400       = (0x10000|400),
    LLGLShadingLanguageGLSL_410       = (0x10000|410),
    LLGLShadingLanguageGLSL_420       = (0x10000|420),
    LLGLShadingLanguageGLSL_430       = (0x10000|430),
    LLGLShadingLanguageGLSL_440       = (0x10000|440),
    LLGLShadingLanguageGLSL_450       = (0x10000|450),
    LLGLShadingLanguageGLSL_460       = (0x10000|460),
    LLGLShadingLanguageESSL           = (0x20000),
    LLGLShadingLanguageESSL_100       = (0x20000|100),
    LLGLShadingLanguageESSL_300       = (0x20000|300),
    LLGLShadingLanguageESSL_310       = (0x20000|310),
    LLGLShadingLanguageESSL_320       = (0x20000|320),
    LLGLShadingLanguageHLSL           = (0x30000),
    LLGLShadingLanguageHLSL_2_0       = (0x30000|200),
    LLGLShadingLanguageHLSL_2_0a      = (0x30000|201),
    LLGLShadingLanguageHLSL_2_0b      = (0x30000|202),
    LLGLShadingLanguageHLSL_3_0       = (0x30000|300),
    LLGLShadingLanguageHLSL_4_0       = (0x30000|400),
    LLGLShadingLanguageHLSL_4_1       = (0x30000|410),
    LLGLShadingLanguageHLSL_5_0       = (0x30000|500),
    LLGLShadingLanguageHLSL_5_1       = (0x30000|510),
    LLGLShadingLanguageHLSL_6_0       = (0x30000|600),
    LLGLShadingLanguageHLSL_6_1       = (0x30000|610),
    LLGLShadingLanguageHLSL_6_2       = (0x30000|620),
    LLGLShadingLanguageHLSL_6_3       = (0x30000|630),
    LLGLShadingLanguageHLSL_6_4       = (0x30000|640),
    LLGLShadingLanguageHLSL_6_5       = (0x30000|650),
    LLGLShadingLanguageHLSL_6_6       = (0x30000|660),
    LLGLShadingLanguageHLSL_6_7       = (0x30000|670),
    LLGLShadingLanguageHLSL_6_8       = (0x30000|680),
    LLGLShadingLanguageHLSL_6_9       = (0x30000|690),
    LLGLShadingLanguageMetal          = (0x40000),
    LLGLShadingLanguageMetal_1_0      = (0x40000|100),
    LLGLShadingLanguageMetal_1_1      = (0x40000|110),
    LLGLShadingLanguageMetal_1_2      = (0x40000|120),
    LLGLShadingLanguageMetal_2_0      = (0x40000|200),
    LLGLShadingLanguageMetal_2_1      = (0x40000|210),
    LLGLShadingLanguageMetal_2_2      = (0x40000|220),
    LLGLShadingLanguageMetal_2_3      = (0x40000|230),
    LLGLShadingLanguageMetal_2_4      = (0x40000|240),
    LLGLShadingLanguageMetal_3_0      = (0x40000|300),
    LLGLShadingLanguageSPIRV          = (0x50000),
    LLGLShadingLanguageSPIRV_100      = (0x50000|100),
    LLGLShadingLanguageDXIL           = (0x60000),
    LLGLShadingLanguageDXIL_1_0       = (0x60000|100),
    LLGLShadingLanguageDXIL_1_1       = (0x60000|110),
    LLGLShadingLanguageDXIL_1_2       = (0x60000|120),
    LLGLShadingLanguageDXIL_1_3       = (0x60000|130),
    LLGLShadingLanguageDXIL_1_4       = (0x60000|140),
    LLGLShadingLanguageDXIL_1_5       = (0x60000|150),
    LLGLShadingLanguageDXIL_1_6       = (0x60000|160),
    LLGLShadingLanguageDXIL_1_7       = (0x60000|170),
    LLGLShadingLanguageDXIL_1_8       = (0x60000|180),
    LLGLShadingLanguageDXIL_1_9       = (0x60000|190),
    LLGLShadingLanguageVersionBitmask = 0x0000FFFF,
}
LLGLShadingLanguage;

typedef enum LLGLScreenOrigin
{
    LLGLScreenOriginLowerLeft,
    LLGLScreenOriginUpperLeft,
}
LLGLScreenOrigin;

typedef enum LLGLClippingRange
{
    LLGLClippingRangeMinusOneToOne,
    LLGLClippingRangeZeroToOne,
}
LLGLClippingRange;

typedef enum LLGLCPUAccess
{
    LLGLCPUAccessReadOnly,
    LLGLCPUAccessWriteOnly,
    LLGLCPUAccessWriteDiscard,
    LLGLCPUAccessReadWrite,
}
LLGLCPUAccess;

typedef enum LLGLResourceType
{
    LLGLResourceTypeUndefined,
    LLGLResourceTypeBuffer,
    LLGLResourceTypeTexture,
    LLGLResourceTypeSampler,
}
LLGLResourceType;

typedef enum LLGLSamplerAddressMode
{
    LLGLSamplerAddressModeRepeat,
    LLGLSamplerAddressModeMirror,
    LLGLSamplerAddressModeClamp,
    LLGLSamplerAddressModeBorder,
    LLGLSamplerAddressModeMirrorOnce,
}
LLGLSamplerAddressMode;

typedef enum LLGLSamplerFilter
{
    LLGLSamplerFilterNearest,
    LLGLSamplerFilterLinear,
}
LLGLSamplerFilter;

typedef enum LLGLShaderType
{
    LLGLShaderTypeUndefined,
    LLGLShaderTypeVertex,
    LLGLShaderTypeTessControl,
    LLGLShaderTypeTessEvaluation,
    LLGLShaderTypeGeometry,
    LLGLShaderTypeFragment,
    LLGLShaderTypeCompute,
    LLGLShaderTypeTask,
    LLGLShaderTypeMesh,
    LLGLShaderTypeAmplification  = LLGLShaderTypeTask,
}
LLGLShaderType;

typedef enum LLGLShaderSourceType
{
    LLGLShaderSourceTypeCodeString,
    LLGLShaderSourceTypeCodeFile,
    LLGLShaderSourceTypeBinaryBuffer,
    LLGLShaderSourceTypeBinaryFile,
}
LLGLShaderSourceType;

typedef enum LLGLStorageBufferType
{
    LLGLStorageBufferTypeUndefined,
    LLGLStorageBufferTypeTypedBuffer,
    LLGLStorageBufferTypeStructuredBuffer,
    LLGLStorageBufferTypeByteAddressBuffer,
    LLGLStorageBufferTypeRWTypedBuffer,
    LLGLStorageBufferTypeRWStructuredBuffer,
    LLGLStorageBufferTypeRWByteAddressBuffer,
    LLGLStorageBufferTypeAppendStructuredBuffer,
    LLGLStorageBufferTypeConsumeStructuredBuffer,
}
LLGLStorageBufferType;

typedef enum LLGLSystemValue
{
    LLGLSystemValueUndefined,
    LLGLSystemValueClipDistance,
    LLGLSystemValueColor,
    LLGLSystemValueCullDistance,
    LLGLSystemValueDepth,
    LLGLSystemValueDepthGreater,
    LLGLSystemValueDepthLess,
    LLGLSystemValueFrontFacing,
    LLGLSystemValueInstanceID,
    LLGLSystemValuePosition,
    LLGLSystemValuePrimitiveID,
    LLGLSystemValueRenderTargetIndex,
    LLGLSystemValueSampleMask,
    LLGLSystemValueSampleID,
    LLGLSystemValueStencil,
    LLGLSystemValueVertexID,
    LLGLSystemValueViewIndex,
    LLGLSystemValueViewportIndex,
}
LLGLSystemValue;

typedef enum LLGLTextureType
{
    LLGLTextureTypeTexture1D,
    LLGLTextureTypeTexture2D,
    LLGLTextureTypeTexture3D,
    LLGLTextureTypeTextureCube,
    LLGLTextureTypeTexture1DArray,
    LLGLTextureTypeTexture2DArray,
    LLGLTextureTypeTextureCubeArray,
    LLGLTextureTypeTexture2DMS,
    LLGLTextureTypeTexture2DMSArray,
}
LLGLTextureType;

typedef enum LLGLTextureSwizzle
{
    LLGLTextureSwizzleZero,
    LLGLTextureSwizzleOne,
    LLGLTextureSwizzleRed,
    LLGLTextureSwizzleGreen,
    LLGLTextureSwizzleBlue,
    LLGLTextureSwizzleAlpha,
}
LLGLTextureSwizzle;

typedef enum LLGLVersionStatus
{
    LLGLVersionStatusUndefined,
    LLGLVersionStatusAlpha,
    LLGLVersionStatusBeta,
    LLGLVersionStatusStable,
}
LLGLVersionStatus;


/* ----- Flags ----- */

typedef enum LLGLCanvasFlags
{
    LLGLCanvasBorderless = (1 << 0),
}
LLGLCanvasFlags;

typedef enum LLGLCommandBufferFlags
{
    LLGLCommandBufferSecondary       = (1 << 0),
    LLGLCommandBufferMultiSubmit     = (1 << 1),
    LLGLCommandBufferImmediateSubmit = (1 << 2),
}
LLGLCommandBufferFlags;

typedef enum LLGLClearFlags
{
    LLGLClearColor        = (1 << 0),
    LLGLClearDepth        = (1 << 1),
    LLGLClearStencil      = (1 << 2),
    LLGLClearColorDepth   = (LLGLClearColor | LLGLClearDepth),
    LLGLClearDepthStencil = (LLGLClearDepth | LLGLClearStencil),
    LLGLClearAll          = (LLGLClearColor | LLGLClearDepth | LLGLClearStencil),
}
LLGLClearFlags;

typedef enum LLGLFormatFlags
{
    LLGLFormatHasDepth             = (1 << 0),
    LLGLFormatHasStencil           = (1 << 1),
    LLGLFormatIsColorSpace_sRGB    = (1 << 2),
    LLGLFormatIsCompressed         = (1 << 3),
    LLGLFormatIsNormalized         = (1 << 4),
    LLGLFormatIsInteger            = (1 << 5),
    LLGLFormatIsUnsigned           = (1 << 6),
    LLGLFormatIsPacked             = (1 << 7),
    LLGLFormatSupportsRenderTarget = (1 << 8),
    LLGLFormatSupportsMips         = (1 << 9),
    LLGLFormatSupportsGenerateMips = (1 << 10),
    LLGLFormatSupportsTexture1D    = (1 << 11),
    LLGLFormatSupportsTexture2D    = (1 << 12),
    LLGLFormatSupportsTexture3D    = (1 << 13),
    LLGLFormatSupportsTextureCube  = (1 << 14),
    LLGLFormatSupportsVertex       = (1 << 15),
    LLGLFormatIsUnsignedInteger    = (LLGLFormatIsUnsigned | LLGLFormatIsInteger),
    LLGLFormatHasDepthStencil      = (LLGLFormatHasDepth | LLGLFormatHasStencil),
}
LLGLFormatFlags;

typedef enum LLGLStdOutFlags
{
    LLGLStdOutColored = (1 << 0),
}
LLGLStdOutFlags;

typedef enum LLGLColorFlags
{
    LLGLColorDefault       = (1 << 0),
    LLGLColorRed           = (1 << 1),
    LLGLColorGreen         = (1 << 2),
    LLGLColorBlue          = (1 << 3),
    LLGLColorBright        = (1 << 4),
    LLGLColorBold          = (1 << 5),
    LLGLColorUnderline     = (1 << 6),
    LLGLColorFullRGB       = (1 << 7),
    LLGLColorYellow        = (LLGLColorRed | LLGLColorGreen),
    LLGLColorPink          = (LLGLColorRed | LLGLColorBlue),
    LLGLColorCyan          = (LLGLColorGreen | LLGLColorBlue),
    LLGLColorGray          = (LLGLColorRed | LLGLColorGreen | LLGLColorBlue),
    LLGLColorBrightRed     = (LLGLColorBright | LLGLColorRed),
    LLGLColorBrightGreen   = (LLGLColorBright | LLGLColorGreen),
    LLGLColorBrightBlue    = (LLGLColorBright | LLGLColorBlue),
    LLGLColorBrightYellow  = (LLGLColorBright | LLGLColorYellow),
    LLGLColorBrightPink    = (LLGLColorBright | LLGLColorPink),
    LLGLColorBrightCyan    = (LLGLColorBright | LLGLColorCyan),
    LLGLColorWhite         = (LLGLColorBright | LLGLColorGray),
    LLGLColorStdError      = (LLGLColorBold | LLGLColorRed),
    LLGLColorStdWarning    = (LLGLColorBold | LLGLColorBrightYellow),
    LLGLColorStdAnnotation = (LLGLColorBold | LLGLColorBrightPink),
}
LLGLColorFlags;

typedef enum LLGLBarrierFlags
{
    LLGLBarrierStorageBuffer  = (1 << 0),
    LLGLBarrierStorageTexture = (1 << 1),
    LLGLBarrierStorage        = (LLGLBarrierStorageBuffer | LLGLBarrierStorageTexture),
}
LLGLBarrierFlags;

typedef enum LLGLColorMaskFlags
{
    LLGLColorMaskZero = 0,
    LLGLColorMaskR    = (1 << 0),
    LLGLColorMaskG    = (1 << 1),
    LLGLColorMaskB    = (1 << 2),
    LLGLColorMaskA    = (1 << 3),
    LLGLColorMaskAll  = (LLGLColorMaskR | LLGLColorMaskG | LLGLColorMaskB | LLGLColorMaskA),
}
LLGLColorMaskFlags;

typedef enum LLGLRenderSystemFlags
{
    LLGLRenderSystemDebugDevice       = (1 << 0),
    LLGLRenderSystemPreferNVIDIA      = (1 << 1),
    LLGLRenderSystemPreferAMD         = (1 << 2),
    LLGLRenderSystemPreferIntel       = (1 << 3),
    LLGLRenderSystemSoftwareDevice    = (1 << 4),
    LLGLRenderSystemDebugBreakOnError = (1 << 5),
}
LLGLRenderSystemFlags;

typedef enum LLGLBindFlags
{
    LLGLBindVertexBuffer           = (1 << 0),
    LLGLBindIndexBuffer            = (1 << 1),
    LLGLBindConstantBuffer         = (1 << 2),
    LLGLBindStreamOutputBuffer     = (1 << 3),
    LLGLBindIndirectBuffer         = (1 << 4),
    LLGLBindSampled                = (1 << 5),
    LLGLBindStorage                = (1 << 6),
    LLGLBindColorAttachment        = (1 << 7),
    LLGLBindDepthStencilAttachment = (1 << 8),
    LLGLBindCombinedSampler        = (1 << 9),
    LLGLBindCopySrc                = (1 << 10),
    LLGLBindCopyDst                = (1 << 11),
    LLGLBindTexelBuffer            = (1 << 12),
}
LLGLBindFlags;

typedef enum LLGLCPUAccessFlags
{
    LLGLCPUAccessRead  = (1 << 0),
    LLGLCPUAccessWrite = (1 << 1),
}
LLGLCPUAccessFlags;

typedef enum LLGLMiscFlags
{
    LLGLMiscDynamicUsage  = (1 << 0),
    LLGLMiscFixedSamples  = (1 << 1),
    LLGLMiscGenerateMips  = (1 << 2),
    LLGLMiscNoInitialData = (1 << 3),
    LLGLMiscAppend        = (1 << 4),
    LLGLMiscCounter       = (1 << 5),
}
LLGLMiscFlags;

typedef enum LLGLShaderCompileFlags
{
    LLGLShaderCompileDebug                  = (1 << 0),
    LLGLShaderCompileNoOptimization         = (1 << 1),
    LLGLShaderCompileOptimizationLevel1     = (1 << 2),
    LLGLShaderCompileOptimizationLevel2     = (1 << 3),
    LLGLShaderCompileOptimizationLevel3     = (1 << 4),
    LLGLShaderCompileWarningsAreErrors      = (1 << 5),
    LLGLShaderCompilePatchClippingOrigin    = (1 << 6),
    LLGLShaderCompileSeparateShader         = (1 << 7),
    LLGLShaderCompileDefaultLibrary         = (1 << 8),
    LLGLShaderCompileCaseInsensitiveAttribs = (1 << 9),
}
LLGLShaderCompileFlags;

typedef enum LLGLStageFlags
{
    LLGLStageVertexStage         = (1 << 0),
    LLGLStageTessControlStage    = (1 << 1),
    LLGLStageTessEvaluationStage = (1 << 2),
    LLGLStageGeometryStage       = (1 << 3),
    LLGLStageFragmentStage       = (1 << 4),
    LLGLStageComputeStage        = (1 << 5),
    LLGLStageTaskStage           = (1 << 6),
    LLGLStageMeshStage           = (1 << 7),
    LLGLStageAllTessStages       = (LLGLStageTessControlStage | LLGLStageTessEvaluationStage),
    LLGLStageAllGraphicsStages   = (LLGLStageVertexStage | LLGLStageAllTessStages | LLGLStageGeometryStage | LLGLStageFragmentStage),
    LLGLStageAllStages           = (LLGLStageAllGraphicsStages | LLGLStageComputeStage),
    LLGLStageAmplificationStage  = LLGLStageTaskStage,
}
LLGLStageFlags;

typedef enum LLGLResizeBuffersFlags
{
    LLGLResizeBuffersAdaptSurface     = (1 << 0),
    LLGLResizeBuffersFullscreenMode   = (1 << 1),
    LLGLResizeBuffersWindowedMode     = (1 << 2),
    LLGLResizeBuffersStrictResolution = (1 << 3),
}
LLGLResizeBuffersFlags;

typedef enum LLGLWindowFlags
{
    LLGLWindowVisible              = (1 << 0),
    LLGLWindowBorderless           = (1 << 1),
    LLGLWindowResizable            = (1 << 2),
    LLGLWindowCentered             = (1 << 3),
    LLGLWindowAcceptDropFiles      = (1 << 4),
    LLGLWindowDisableClearOnResize = (1 << 5),
    LLGLWindowDisableSizeScaling   = (1 << 6),
}
LLGLWindowFlags;


/* ----- Structures ----- */

typedef struct LLGLVertexBufferView
{
    LLGLBuffer buffer; /* = LLGL_NULL_OBJECT */
    uint32_t   stride; /* = 0 */
    uint64_t   offset; /* = 0 */
}
LLGLVertexBufferView;

typedef struct LLGLCanvasDescriptor
{
    const char* title;
    long        flags; /* = 0 */
}
LLGLCanvasDescriptor;

typedef struct LLGLClearValue
{
    float    color[4]; /* = {0.0f,0.0f,0.0f,0.0f} */
    float    depth;    /* = 1.0f */
    uint32_t stencil;  /* = 0 */
}
LLGLClearValue;

typedef struct LLGLCommandBufferDescriptor
{
    const char*    debugName;          /* = NULL */
    long           flags;              /* = 0 */
    uint32_t       numNativeBuffers;   /* = 0 */
    uint64_t       minStagingPoolSize; /* = (0xFFFF+1) */
    LLGLRenderPass renderPass;         /* = LLGL_NULL_OBJECT */
}
LLGLCommandBufferDescriptor;

typedef struct LLGLDrawIndirectArguments
{
    uint32_t numVertices;
    uint32_t numInstances;
    uint32_t firstVertex;
    uint32_t firstInstance;
}
LLGLDrawIndirectArguments;

typedef struct LLGLDrawIndexedIndirectArguments
{
    uint32_t numIndices;
    uint32_t numInstances;
    uint32_t firstIndex;
    int32_t  vertexOffset;
    uint32_t firstInstance;
}
LLGLDrawIndexedIndirectArguments;

typedef struct LLGLDrawPatchIndirectArguments
{
    uint32_t numPatches;
    uint32_t numInstances;
    uint32_t firstPatch;
    uint32_t firstInstance;
}
LLGLDrawPatchIndirectArguments;

typedef struct LLGLDispatchIndirectArguments
{
    uint32_t numThreadGroups[3];
}
LLGLDispatchIndirectArguments;

typedef struct LLGLDrawMeshIndirectArguments
{
    uint32_t numThreadGroups[3];
}
LLGLDrawMeshIndirectArguments;

typedef struct LLGLColorCodes
{
    long textFlags;       /* = 0 */
    long backgroundFlags; /* = 0 */
}
LLGLColorCodes;

typedef struct LLGLBindingSlot
{
    uint32_t index; /* = 0 */
    uint32_t set;   /* = 0 */
}
LLGLBindingSlot;

typedef struct LLGLViewport
{
    float x;        /* = 0.0f */
    float y;        /* = 0.0f */
    float width;    /* = 0.0f */
    float height;   /* = 0.0f */
    float minDepth; /* = 0.0f */
    float maxDepth; /* = 1.0f */
}
LLGLViewport;

typedef struct LLGLScissor
{
    int32_t x;      /* = 0 */
    int32_t y;      /* = 0 */
    int32_t width;  /* = 0 */
    int32_t height; /* = 0 */
}
LLGLScissor;

typedef struct LLGLDepthBiasDescriptor
{
    float constantFactor; /* = 0.0f */
    float slopeFactor;    /* = 0.0f */
    float clamp;          /* = 0.0f */
}
LLGLDepthBiasDescriptor;

typedef struct LLGLComputePipelineDescriptor
{
    const char*        debugName;      /* = NULL */
    LLGLPipelineLayout pipelineLayout; /* = LLGL_NULL_OBJECT */
    LLGLShader         computeShader;  /* = LLGL_NULL_OBJECT */
}
LLGLComputePipelineDescriptor;

typedef struct LLGLQueryPipelineStatistics
{
    uint64_t inputAssemblyVertices;           /* = 0 */
    uint64_t inputAssemblyPrimitives;         /* = 0 */
    uint64_t vertexShaderInvocations;         /* = 0 */
    uint64_t geometryShaderInvocations;       /* = 0 */
    uint64_t geometryShaderPrimitives;        /* = 0 */
    uint64_t clippingInvocations;             /* = 0 */
    uint64_t clippingPrimitives;              /* = 0 */
    uint64_t fragmentShaderInvocations;       /* = 0 */
    uint64_t tessControlShaderInvocations;    /* = 0 */
    uint64_t tessEvaluationShaderInvocations; /* = 0 */
    uint64_t computeShaderInvocations;        /* = 0 */
}
LLGLQueryPipelineStatistics;

typedef struct LLGLProfileTimeRecord
{
    const char* annotation;
    uint64_t    cpuTicksStart; /* = 0 */
    uint64_t    cpuTicksEnd;   /* = 0 */
    uint64_t    elapsedTime;   /* = 0 */
}
LLGLProfileTimeRecord;

typedef struct LLGLProfileCommandQueueRecord
{
    uint32_t bufferWrites;             /* = 0 */
    uint32_t bufferReads;              /* = 0 */
    uint32_t bufferMappings;           /* = 0 */
    uint32_t textureWrites;            /* = 0 */
    uint32_t textureReads;             /* = 0 */
    uint32_t commandBufferSubmissions; /* = 0 */
    uint32_t commandBufferSubmittions; /* Identifier `commandBufferSubmittions` is deprecated since 0.05b; Use `commandBufferSubmissions` instead! */
    uint32_t fenceSubmissions;         /* = 0 */
}
LLGLProfileCommandQueueRecord;

typedef struct LLGLProfileCommandBufferRecord
{
    uint32_t encodings;                /* = 0 */
    uint32_t mipMapsGenerations;       /* = 0 */
    uint32_t vertexBufferBindings;     /* = 0 */
    uint32_t indexBufferBindings;      /* = 0 */
    uint32_t constantBufferBindings;   /* = 0 */
    uint32_t sampledBufferBindings;    /* = 0 */
    uint32_t storageBufferBindings;    /* = 0 */
    uint32_t sampledTextureBindings;   /* = 0 */
    uint32_t storageTextureBindings;   /* = 0 */
    uint32_t samplerBindings;          /* = 0 */
    uint32_t resourceHeapBindings;     /* = 0 */
    uint32_t graphicsPipelineBindings; /* = 0 */
    uint32_t computePipelineBindings;  /* = 0 */
    uint32_t meshPipelineBindings;     /* = 0 */
    uint32_t attachmentClears;         /* = 0 */
    uint32_t bufferUpdates;            /* = 0 */
    uint32_t bufferCopies;             /* = 0 */
    uint32_t bufferFills;              /* = 0 */
    uint32_t textureCopies;            /* = 0 */
    uint32_t renderPassSections;       /* = 0 */
    uint32_t streamOutputSections;     /* = 0 */
    uint32_t querySections;            /* = 0 */
    uint32_t renderConditionSections;  /* = 0 */
    uint32_t drawCommands;             /* = 0 */
    uint32_t dispatchCommands;         /* = 0 */
    uint32_t meshCommands;             /* = 0 */
}
LLGLProfileCommandBufferRecord;

typedef struct LLGLRendererInfo
{
    const char*        rendererName;
    const char*        deviceName;
    const char*        vendorName;
    const char*        shadingLanguageName;
    size_t             numExtensionNames;   /* = 0 */
    const char* const* extensionNames;      /* = NULL */
    size_t             numPipelineCacheID;  /* = 0 */
    const char*        pipelineCacheID;     /* = NULL */
}
LLGLRendererInfo;

typedef struct LLGLRenderingFeatures
{
    bool hasRenderTargets;             /* = false */
    bool has3DTextures;                /* = false */
    bool hasCubeTextures;              /* = false */
    bool hasArrayTextures;             /* = false */
    bool hasCubeArrayTextures;         /* = false */
    bool hasMultiSampleTextures;       /* = false */
    bool hasMultiSampleArrayTextures;  /* = false */
    bool hasTextureViews;              /* = false */
    bool hasTextureViewSwizzle;        /* = false */
    bool hasTextureViewFormatSwizzle;  /* = false */
    bool hasBufferViews;               /* = false */
    bool hasConstantBuffers;           /* = false */
    bool hasStorageBuffers;            /* = false */
    bool hasGeometryShaders;           /* = false */
    bool hasTessellationShaders;       /* = false */
    bool hasTessellatorStage;          /* = false */
    bool hasComputeShaders;            /* = false */
    bool hasMeshShaders;               /* = false */
    bool hasInstancing;                /* = false */
    bool hasOffsetInstancing;          /* = false */
    bool hasIndirectDrawing;           /* = false */
    bool hasViewportArrays;            /* = false */
    bool hasMultiview;                 /* = false */
    bool hasDepthStencilResolve;       /* = false */
    bool hasConservativeRasterization; /* = false */
    bool hasStreamOutputs;             /* = false */
    bool hasLogicOp;                   /* = false */
    bool hasPipelineCaching;           /* = false */
    bool hasPipelineStatistics;        /* = false */
    bool hasRenderCondition;           /* = false */
    bool hasVariableRateShading;       /* = false */
}
LLGLRenderingFeatures;

typedef struct LLGLRenderingLimits
{
    float    lineWidthRange[2];                /* = {1.0f,1.0f} */
    uint32_t maxTextureArrayLayers;            /* = 0 */
    uint32_t maxColorAttachments;              /* = 0 */
    uint32_t maxPatchVertices;                 /* = 0 */
    uint32_t max1DTextureSize;                 /* = 0 */
    uint32_t max2DTextureSize;                 /* = 0 */
    uint32_t max3DTextureSize;                 /* = 0 */
    uint32_t maxCubeTextureSize;               /* = 0 */
    uint32_t maxAnisotropy;                    /* = 0 */
    uint32_t maxComputeShaderWorkGroups[3];    /* = {0,0,0} */
    uint32_t maxComputeShaderWorkGroupSize[3]; /* = {0,0,0} */
    uint32_t maxViewports;                     /* = 0 */
    uint32_t maxViewportSize[2];               /* = {0,0} */
    uint32_t maxViews;                         /* = 0 */
    uint64_t maxBufferSize;                    /* = 0 */
    uint64_t maxConstantBufferSize;            /* = 0 */
    uint32_t maxVertexBufferInputs;            /* = 0 */
    uint32_t maxStreamOutputs;                 /* = 0 */
    uint32_t maxTessFactor;                    /* = 0 */
    uint64_t minConstantBufferAlignment;       /* = 0 */
    uint64_t minSampledBufferAlignment;        /* = 0 */
    uint64_t minStorageBufferAlignment;        /* = 0 */
    uint32_t maxColorBufferSamples;            /* = 0 */
    uint32_t maxDepthBufferSamples;            /* = 0 */
    uint32_t maxStencilBufferSamples;          /* = 0 */
    uint32_t maxNoAttachmentSamples;           /* = 0 */
    long     storageResourceStageFlags;        /* = 0 */
}
LLGLRenderingLimits;

typedef struct LLGLResourceHeapDescriptor
{
    const char*        debugName;        /* = NULL */
    LLGLPipelineLayout pipelineLayout;   /* = LLGL_NULL_OBJECT */
    uint32_t           numResourceViews; /* = 0 */
}
LLGLResourceHeapDescriptor;

typedef struct LLGLShaderMacro
{
    const char* name;       /* = NULL */
    const char* definition; /* = NULL */
}
LLGLShaderMacro;

typedef struct LLGLTextureSubresource
{
    uint32_t baseArrayLayer; /* = 0 */
    uint32_t numArrayLayers; /* = 1 */
    uint32_t baseMipLevel;   /* = 0 */
    uint32_t numMipLevels;   /* = 1 */
}
LLGLTextureSubresource;

typedef struct LLGLSubresourceFootprint
{
    uint64_t size;         /* = 0 */
    uint32_t rowAlignment; /* = 0 */
    uint32_t rowSize;      /* = 0 */
    uint32_t rowStride;    /* = 0 */
    uint32_t layerSize;    /* = 0 */
    uint32_t layerStride;  /* = 0 */
}
LLGLSubresourceFootprint;

typedef struct LLGLExtent2D
{
    uint32_t width;  /* = 0 */
    uint32_t height; /* = 0 */
}
LLGLExtent2D;

typedef struct LLGLExtent3D
{
    uint32_t width;  /* = 0 */
    uint32_t height; /* = 0 */
    uint32_t depth;  /* = 0 */
}
LLGLExtent3D;

typedef struct LLGLOffset2D
{
    int32_t x; /* = 0 */
    int32_t y; /* = 0 */
}
LLGLOffset2D;

typedef struct LLGLOffset3D
{
    int32_t x; /* = 0 */
    int32_t y; /* = 0 */
    int32_t z; /* = 0 */
}
LLGLOffset3D;

typedef struct LLGLBufferViewDescriptor
{
    LLGLFormat format; /* = LLGLFormatUndefined */
    uint64_t   offset; /* = 0 */
    uint64_t   size;   /* = LLGL_WHOLE_SIZE */
}
LLGLBufferViewDescriptor;

typedef struct LLGLAttachmentClear
{
    long           flags;           /* = 0 */
    uint32_t       colorAttachment; /* = 0 */
    LLGLClearValue clearValue;
}
LLGLAttachmentClear;

typedef struct LLGLDisplayMode
{
    LLGLExtent2D resolution;
    uint32_t     refreshRate; /* = 0 */
}
LLGLDisplayMode;

typedef struct LLGLFormatAttributes
{
    uint16_t        bitSize;
    uint8_t         blockWidth;
    uint8_t         blockHeight;
    uint8_t         components;
    LLGLImageFormat format;
    LLGLDataType    dataType;
    long            flags;
}
LLGLFormatAttributes;

typedef struct LLGLFragmentAttribute
{
    const char*     name;
    LLGLFormat      format;      /* = LLGLFormatRGBA32Float */
    uint32_t        location;    /* = 0 */
    LLGLSystemValue systemValue; /* = LLGLSystemValueUndefined */
}
LLGLFragmentAttribute;

typedef struct LLGLMutableImageView
{
    LLGLImageFormat format;   /* = LLGLImageFormatRGBA */
    LLGLDataType    dataType; /* = LLGLDataTypeUInt8 */
    void*           data;     /* = NULL */
    size_t          dataSize; /* = 0 */
}
LLGLMutableImageView;

typedef struct LLGLImageView
{
    LLGLImageFormat format;      /* = LLGLImageFormatRGBA */
    LLGLDataType    dataType;    /* = LLGLDataTypeUInt8 */
    const void*     data;        /* = NULL */
    size_t          dataSize;    /* = 0 */
    uint32_t        rowStride;   /* = 0 */
    uint32_t        layerStride; /* = 0 */
}
LLGLImageView;

typedef struct LLGLBindingDescriptor
{
    const char*      name;
    LLGLResourceType type;       /* = LLGLResourceTypeUndefined */
    long             bindFlags;  /* = 0 */
    long             stageFlags; /* = 0 */
    LLGLBindingSlot  slot;
    uint32_t         arraySize;  /* = 0 */
}
LLGLBindingDescriptor;

typedef struct LLGLUniformDescriptor
{
    const char*     name;
    LLGLUniformType type;      /* = LLGLUniformTypeUndefined */
    uint32_t        arraySize; /* = 0 */
}
LLGLUniformDescriptor;

typedef struct LLGLCombinedTextureSamplerDescriptor
{
    const char*     name;
    const char*     textureName;
    const char*     samplerName;
    LLGLBindingSlot slot;
}
LLGLCombinedTextureSamplerDescriptor;

typedef struct LLGLDepthDescriptor
{
    bool          testEnabled;  /* = false */
    bool          writeEnabled; /* = false */
    LLGLCompareOp compareOp;    /* = LLGLCompareOpLess */
}
LLGLDepthDescriptor;

typedef struct LLGLStencilFaceDescriptor
{
    LLGLStencilOp stencilFailOp; /* = LLGLStencilOpKeep */
    LLGLStencilOp depthFailOp;   /* = LLGLStencilOpKeep */
    LLGLStencilOp depthPassOp;   /* = LLGLStencilOpKeep */
    LLGLCompareOp compareOp;     /* = LLGLCompareOpLess */
    uint32_t      readMask;      /* = ~0u */
    uint32_t      writeMask;     /* = ~0u */
    uint32_t      reference;     /* = 0u */
}
LLGLStencilFaceDescriptor;

typedef struct LLGLRasterizerDescriptor
{
    LLGLPolygonMode         polygonMode;               /* = LLGLPolygonModeFill */
    LLGLCullMode            cullMode;                  /* = LLGLCullModeDisabled */
    LLGLDepthBiasDescriptor depthBias;
    float                   lineWidth;                 /* = 1.0f */
    bool                    frontCCW;                  /* = false */
    bool                    discardEnabled;            /* = false */
    bool                    depthClampEnabled;         /* = false */
    bool                    scissorTestEnabled;        /* = false */
    bool                    multiSampleEnabled;        /* = false */
    bool                    antiAliasedLineEnabled;    /* = false */
    bool                    conservativeRasterization; /* = false */
    bool                    shadingRateEnabled;        /* = false */
}
LLGLRasterizerDescriptor;

typedef struct LLGLBlendTargetDescriptor
{
    bool                blendEnabled;    /* = false */
    uint8_t             colorMask;       /* = LLGLColorMaskAll */
    LLGLBlendOp         srcColor;        /* = LLGLBlendOpSrcAlpha */
    LLGLBlendOp         dstColor;        /* = LLGLBlendOpInvSrcAlpha */
    LLGLBlendArithmetic colorArithmetic; /* = LLGLBlendArithmeticAdd */
    LLGLBlendOp         srcAlpha;        /* = LLGLBlendOpSrcAlpha */
    LLGLBlendOp         dstAlpha;        /* = LLGLBlendOpInvSrcAlpha */
    LLGLBlendArithmetic alphaArithmetic; /* = LLGLBlendArithmeticAdd */
}
LLGLBlendTargetDescriptor;

typedef struct LLGLTessellationDescriptor
{
    LLGLTessellationPartition partition;        /* = LLGLTessellationPartitionUndefined */
    uint32_t                  maxTessFactor;    /* = 64 */
    bool                      outputWindingCCW; /* = false */
}
LLGLTessellationDescriptor;

typedef struct LLGLQueryHeapDescriptor
{
    const char*   debugName;       /* = NULL */
    LLGLQueryType type;            /* = LLGLQueryTypeSamplesPassed */
    uint32_t      numQueries;      /* = 1 */
    bool          renderCondition; /* = false */
}
LLGLQueryHeapDescriptor;

typedef struct LLGLFrameProfile
{
    LLGLProfileCommandQueueRecord  commandQueueRecord;
    LLGLProfileCommandBufferRecord commandBufferRecord;
    size_t                         numTimeRecords;      /* = 0 */
    const LLGLProfileTimeRecord*   timeRecords;         /* = NULL */
}
LLGLFrameProfile;

typedef struct LLGLAttachmentFormatDescriptor
{
    LLGLFormat            format;      /* = LLGLFormatUndefined */
    LLGLAttachmentLoadOp  loadOp;      /* = LLGLAttachmentLoadOpUndefined */
    LLGLAttachmentStoreOp storeOp;     /* = LLGLAttachmentStoreOpUndefined */
    LLGLResolveMode       resolveMode; /* = LLGLResolveModeOptimal */
}
LLGLAttachmentFormatDescriptor;

typedef struct LLGLRenderSystemDescriptor
{
    const char*           moduleName;
    long                  flags;               /* = 0 */
    void*                 profiler;            /* = NULL */
    LLGLRenderingDebugger debugger;            /* = LLGL_NULL_OBJECT */
    const void*           rendererConfig;      /* = NULL */
    size_t                rendererConfigSize;  /* = 0 */
    const void*           nativeHandle;        /* = NULL */
    size_t                nativeHandleSize;    /* = 0 */
    void*                 platformContext;     /* = NULL */
    size_t                platformContextSize; /* = 0 */
#if __ANDROID__
    struct android_app*   androidApp;          /* Identifier `androidApp` is deprecated since 0.05b; Use `platformContext` instead! */
#endif /* __ANDROID__ */
}
LLGLRenderSystemDescriptor;

typedef struct LLGLRenderingCapabilities
{
    LLGLScreenOrigin           screenOrigin;                    /* = LLGLScreenOriginUpperLeft */
    LLGLClippingRange          clippingRange;                   /* = LLGLClippingRangeZeroToOne */
    size_t                     numShadingLanguages;             /* = 0 */
    const LLGLShadingLanguage* shadingLanguages;                /* = NULL */
    size_t                     numTextureFormats;               /* = 0 */
    const LLGLFormat*          textureFormats;                  /* = NULL */
    size_t                     numVertexFormats;                /* = 0 */
    const LLGLFormat*          vertexFormats;                   /* = NULL */
    size_t                     numSwapChainColorFormats;        /* = 0 */
    const LLGLFormat*          swapChainColorFormats;           /* = NULL */
    size_t                     numSwapChainDepthStencilFormats; /* = 0 */
    const LLGLFormat*          swapChainDepthStencilFormats;    /* = NULL */
    LLGLRenderingFeatures      features;
    LLGLRenderingLimits        limits;
}
LLGLRenderingCapabilities;

typedef struct LLGLAttachmentDescriptor
{
    LLGLFormat  format;     /* = LLGLFormatUndefined */
    LLGLTexture texture;    /* = LLGL_NULL_OBJECT */
    uint32_t    mipLevel;   /* = 0 */
    uint32_t    arrayLayer; /* = 0 */
}
LLGLAttachmentDescriptor;

typedef struct LLGLSamplerDescriptor
{
    const char*            debugName;      /* = NULL */
    LLGLSamplerAddressMode addressModeU;   /* = LLGLSamplerAddressModeRepeat */
    LLGLSamplerAddressMode addressModeV;   /* = LLGLSamplerAddressModeRepeat */
    LLGLSamplerAddressMode addressModeW;   /* = LLGLSamplerAddressModeRepeat */
    LLGLSamplerFilter      minFilter;      /* = LLGLSamplerFilterLinear */
    LLGLSamplerFilter      magFilter;      /* = LLGLSamplerFilterLinear */
    LLGLSamplerFilter      mipMapFilter;   /* = LLGLSamplerFilterLinear */
    bool                   mipMapEnabled;  /* = true */
    float                  mipMapLODBias;  /* = 0.0f */
    float                  minLOD;         /* = 0.0f */
    float                  maxLOD;         /* = 1000.0f */
    uint32_t               maxAnisotropy;  /* = 1 */
    bool                   compareEnabled; /* = false */
    LLGLCompareOp          compareOp;      /* = LLGLCompareOpLess */
    float                  borderColor[4]; /* = {0.0f,0.0f,0.0f,0.0f} */
}
LLGLSamplerDescriptor;

typedef struct LLGLComputeShaderAttributes
{
    LLGLExtent3D workGroupSize; /* = {1,1,1} */
}
LLGLComputeShaderAttributes;

typedef struct LLGLSwapChainDescriptor
{
    const char*  debugName;          /* = NULL */
    LLGLExtent2D resolution;
    LLGLFormat   colorFormat;        /* = LLGLFormatUndefined */
    LLGLFormat   depthStencilFormat; /* = LLGLFormatUndefined */
    int          colorBits;          /* = 32 */
    int          depthBits;          /* = 24 */
    int          stencilBits;        /* = 8 */
    uint32_t     samples;            /* = 1 */
    uint32_t     swapBuffers;        /* = 2 */
    bool         fullscreen;         /* = false */
    bool         resizable;          /* = false */
}
LLGLSwapChainDescriptor;

typedef struct LLGLTextureSwizzleRGBA
{
    LLGLTextureSwizzle r : 8; /* = LLGLTextureSwizzleRed */
    LLGLTextureSwizzle g : 8; /* = LLGLTextureSwizzleGreen */
    LLGLTextureSwizzle b : 8; /* = LLGLTextureSwizzleBlue */
    LLGLTextureSwizzle a : 8; /* = LLGLTextureSwizzleAlpha */
}
LLGLTextureSwizzleRGBA;

typedef struct LLGLTextureLocation
{
    LLGLOffset3D offset;
    uint32_t     arrayLayer; /* = 0 */
    uint32_t     mipLevel;   /* = 0 */
}
LLGLTextureLocation;

typedef struct LLGLTextureRegion
{
    LLGLTextureSubresource subresource;
    LLGLOffset3D           offset;
    LLGLExtent3D           extent;
}
LLGLTextureRegion;

typedef struct LLGLTextureDescriptor
{
    const char*     debugName;      /* = NULL */
    LLGLTextureType type;           /* = LLGLTextureTypeTexture2D */
    long            bindFlags;      /* = (LLGLBindSampled | LLGLBindColorAttachment) */
    long            cpuAccessFlags; /* = (LLGLCPUAccessRead | LLGLCPUAccessWrite) */
    long            miscFlags;      /* = (LLGLMiscFixedSamples | LLGLMiscGenerateMips) */
    LLGLFormat      format;         /* = LLGLFormatRGBA8UNorm */
    LLGLExtent3D    extent;         /* = {1,1,1} */
    uint32_t        arrayLayers;    /* = 1 */
    uint32_t        mipLevels;      /* = 0 */
    uint32_t        samples;        /* = 1 */
    LLGLClearValue  clearValue;
}
LLGLTextureDescriptor;

typedef struct LLGLVersionInfo
{
    uint16_t          major;      /* = 0 */
    uint8_t           minor;      /* = 0 */
    LLGLVersionStatus status : 8; /* = LLGLVersionStatusUndefined */
    uint32_t          revision;   /* = 0 */
}
LLGLVersionInfo;

typedef struct LLGLVertexAttribute
{
    const char*     name;
    LLGLFormat      format;          /* = LLGLFormatRGBA32Float */
    uint32_t        location;        /* = 0 */
    uint32_t        semanticIndex;   /* = 0 */
    LLGLSystemValue systemValue;     /* = LLGLSystemValueUndefined */
    uint32_t        slot;            /* = 0 */
    uint32_t        offset;          /* = 0 */
    uint32_t        stride;          /* = 0 */
    uint32_t        instanceDivisor; /* = 0 */
}
LLGLVertexAttribute;

typedef struct LLGLWindowDescriptor
{
    const char*  title;
    LLGLOffset2D position;
    LLGLExtent2D size;
    long         flags;             /* = 0 */
    const void*  windowContext;     /* = NULL */
    size_t       windowContextSize; /* = 0 */
}
LLGLWindowDescriptor;

typedef struct LLGLBufferDescriptor
{
    const char*                debugName;        /* = NULL */
    uint64_t                   size;             /* = 0 */
    uint32_t                   stride;           /* = 0 */
    LLGLFormat                 format;           /* = LLGLFormatUndefined */
    long                       bindFlags;        /* = 0 */
    long                       cpuAccessFlags;   /* = 0 */
    long                       miscFlags;        /* = 0 */
    size_t                     numVertexAttribs; /* = 0 */
    const LLGLVertexAttribute* vertexAttribs;    /* BufferDescriptor.vertexAttribs is deprecated since 0.05b; Use GraphicsPipelineDescriptor.inputVertexAttribs instead! */
}
LLGLBufferDescriptor;

typedef struct LLGLStaticSamplerDescriptor
{
    const char*           name;
    long                  stageFlags; /* = 0 */
    LLGLBindingSlot       slot;
    LLGLSamplerDescriptor sampler;
}
LLGLStaticSamplerDescriptor;

typedef struct LLGLStencilDescriptor
{
    bool                      testEnabled;      /* = false */
    bool                      referenceDynamic; /* = false */
    LLGLStencilFaceDescriptor front;
    LLGLStencilFaceDescriptor back;
}
LLGLStencilDescriptor;

typedef struct LLGLBlendDescriptor
{
    bool                      alphaToCoverageEnabled;  /* = false */
    bool                      independentBlendEnabled; /* = false */
    bool                      blendFactorDynamic;      /* = false */
    uint32_t                  sampleMask;              /* = ~0u */
    LLGLLogicOp               logicOp;                 /* = LLGLLogicOpDisabled */
    float                     blendFactor[4];          /* = {0.0f,0.0f,0.0f,0.0f} */
    LLGLBlendTargetDescriptor targets[8];
}
LLGLBlendDescriptor;

typedef struct LLGLRenderPassDescriptor
{
    const char*                    debugName;           /* = NULL */
    LLGLAttachmentFormatDescriptor colorAttachments[8];
    LLGLAttachmentFormatDescriptor depthAttachment;     /* = LLGLResolveModeDisabled */
    LLGLAttachmentFormatDescriptor stencilAttachment;   /* = LLGLResolveModeDisabled */
    uint32_t                       samples;             /* = 1 */
    uint32_t                       views;               /* = 1 */
}
LLGLRenderPassDescriptor;

typedef struct LLGLRenderTargetDescriptor
{
    const char*              debugName;                     /* = NULL */
    LLGLRenderPass           renderPass;                    /* = LLGL_NULL_OBJECT */
    LLGLExtent2D             resolution;
    uint32_t                 samples;                       /* = 1 */
    uint32_t                 views;                         /* = 1 */
    LLGLAttachmentDescriptor colorAttachments[8];
    LLGLAttachmentDescriptor resolveAttachments[8];
    LLGLAttachmentDescriptor depthStencilAttachment;
    LLGLAttachmentDescriptor depthStencilResolveAttachment;
}
LLGLRenderTargetDescriptor;

typedef struct LLGLVertexShaderAttributes
{
    size_t                     numInputAttribs;  /* = 0 */
    const LLGLVertexAttribute* inputAttribs;     /* = NULL */
    size_t                     numOutputAttribs; /* = 0 */
    const LLGLVertexAttribute* outputAttribs;    /* = NULL */
}
LLGLVertexShaderAttributes;

typedef struct LLGLFragmentShaderAttributes
{
    size_t                       numOutputAttribs; /* = 0 */
    const LLGLFragmentAttribute* outputAttribs;    /* = NULL */
}
LLGLFragmentShaderAttributes;

typedef struct LLGLShaderResourceReflection
{
    LLGLBindingDescriptor binding;
    uint32_t              constantBufferSize; /* = 0 */
    LLGLStorageBufferType storageBufferType;  /* = LLGLStorageBufferTypeUndefined */
}
LLGLShaderResourceReflection;

typedef struct LLGLTextureViewDescriptor
{
    LLGLTextureType        type;        /* = LLGLTextureTypeTexture2D */
    LLGLFormat             format;      /* = LLGLFormatRGBA8UNorm */
    LLGLTextureSubresource subresource;
    LLGLTextureSwizzleRGBA swizzle;
}
LLGLTextureViewDescriptor;

typedef struct LLGLPipelineLayoutDescriptor
{
    const char*                                 debugName;                  /* = NULL */
    size_t                                      numHeapBindings;            /* = 0 */
    const LLGLBindingDescriptor*                heapBindings;               /* = NULL */
    size_t                                      numBindings;                /* = 0 */
    const LLGLBindingDescriptor*                bindings;                   /* = NULL */
    size_t                                      numStaticSamplers;          /* = 0 */
    const LLGLStaticSamplerDescriptor*          staticSamplers;             /* = NULL */
    size_t                                      numUniforms;                /* = 0 */
    const LLGLUniformDescriptor*                uniforms;                   /* = NULL */
    size_t                                      numCombinedTextureSamplers; /* = 0 */
    const LLGLCombinedTextureSamplerDescriptor* combinedTextureSamplers;    /* = NULL */
    long                                        barrierFlags;               /* = 0 */
}
LLGLPipelineLayoutDescriptor;

typedef struct LLGLGraphicsPipelineDescriptor
{
    const char*                debugName;              /* = NULL */
    LLGLPipelineLayout         pipelineLayout;         /* = LLGL_NULL_OBJECT */
    LLGLRenderPass             renderPass;             /* = LLGL_NULL_OBJECT */
    size_t                     numInputVertexAttribs;  /* = 0 */
    const LLGLVertexAttribute* inputVertexAttribs;     /* = NULL */
    size_t                     numOutputVertexAttribs; /* = 0 */
    const LLGLVertexAttribute* outputVertexAttribs;    /* = NULL */
    LLGLShader                 vertexShader;           /* = LLGL_NULL_OBJECT */
    LLGLShader                 tessControlShader;      /* = LLGL_NULL_OBJECT */
    LLGLShader                 tessEvaluationShader;   /* = LLGL_NULL_OBJECT */
    LLGLShader                 geometryShader;         /* = LLGL_NULL_OBJECT */
    LLGLShader                 fragmentShader;         /* = LLGL_NULL_OBJECT */
    LLGLFormat                 indexFormat;            /* = LLGLFormatUndefined */
    LLGLPrimitiveTopology      primitiveTopology;      /* = LLGLPrimitiveTopologyTriangleList */
    size_t                     numViewports;           /* = 0 */
    const LLGLViewport*        viewports;              /* = NULL */
    size_t                     numScissors;            /* = 0 */
    const LLGLScissor*         scissors;               /* = NULL */
    LLGLDepthDescriptor        depth;
    LLGLStencilDescriptor      stencil;
    LLGLRasterizerDescriptor   rasterizer;
    LLGLBlendDescriptor        blend;
    LLGLTessellationDescriptor tessellation;
}
LLGLGraphicsPipelineDescriptor;

typedef struct LLGLMeshPipelineDescriptor
{
    const char*              debugName;           /* = NULL */
    LLGLPipelineLayout       pipelineLayout;      /* = LLGL_NULL_OBJECT */
    LLGLRenderPass           renderPass;          /* = LLGL_NULL_OBJECT */
    LLGLShader               taskShader;          /* = LLGL_NULL_OBJECT */
    LLGLShader               amplificationShader; /* Identifier `amplificationShader` is deprecated since 0.05b; Use `taskShader` instead! */
    LLGLShader               meshShader;          /* = LLGL_NULL_OBJECT */
    LLGLShader               fragmentShader;      /* = LLGL_NULL_OBJECT */
    size_t                   numViewports;        /* = 0 */
    const LLGLViewport*      viewports;           /* = NULL */
    size_t                   numScissors;         /* = 0 */
    const LLGLScissor*       scissors;            /* = NULL */
    LLGLDepthDescriptor      depth;
    LLGLStencilDescriptor    stencil;
    LLGLRasterizerDescriptor rasterizer;
    LLGLBlendDescriptor      blend;
}
LLGLMeshPipelineDescriptor;

typedef struct LLGLResourceViewDescriptor
{
    LLGLResource              resource;     /* = LLGL_NULL_OBJECT */
    LLGLTextureViewDescriptor textureView;
    LLGLBufferViewDescriptor  bufferView;
    uint32_t                  initialCount; /* = 0 */
}
LLGLResourceViewDescriptor;

typedef struct LLGLShaderDescriptor
{
    const char*                  debugName;      /* = NULL */
    LLGLShaderType               type;           /* = LLGLShaderTypeUndefined */
    const char*                  source;         /* = NULL */
    size_t                       sourceSize;     /* = 0 */
    LLGLShaderSourceType         sourceType;     /* = LLGLShaderSourceTypeCodeFile */
    const char*                  entryPoint;     /* = NULL */
    const char*                  profile;        /* = NULL */
    const LLGLShaderMacro*       defines;        /* = NULL */
    long                         flags;          /* = 0 */
    LLGLIncludeHandler           includeHandler; /* = LLGL_NULL_OBJECT */
    LLGLVertexShaderAttributes   vertex;         /* LLGLShaderDescriptor.vertex is deprecated since 0.05b; Use the `inputVertexAttribs` and `outputVertexAttribs` fields in LLGLGraphicsPipelineDescriptor instead */
    LLGLFragmentShaderAttributes fragment;
    LLGLComputeShaderAttributes  compute;
}
LLGLShaderDescriptor;

typedef struct LLGLShaderReflection
{
    size_t                              numResources; /* = 0 */
    const LLGLShaderResourceReflection* resources;    /* = NULL */
    size_t                              numUniforms;  /* = 0 */
    const LLGLUniformDescriptor*        uniforms;     /* = NULL */
    LLGLVertexShaderAttributes          vertex;
    LLGLFragmentShaderAttributes        fragment;
    LLGLComputeShaderAttributes         compute;
}
LLGLShaderReflection;


#endif /* LLGL_C99_LLGLWRAPPER_H */



/* ================================================================================ */

