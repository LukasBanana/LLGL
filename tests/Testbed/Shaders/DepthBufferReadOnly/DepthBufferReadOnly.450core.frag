/*
 * DepthBufferReadOnly.450core.frag
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#version 450 core

#extension GL_EXT_samplerless_texture_functions : require

layout(binding = 2) uniform texture2D depthMap;

layout(location = 0) out float outDepth;

void main()
{
    outDepth = (1.0 - texelFetch(depthMap, ivec2(gl_FragCoord.xy), 0).r)*20.0;
}
