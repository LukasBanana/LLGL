/*
 * DepthBufferReadOnly.metal
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#include <metal_stdlib>

using namespace metal;

struct FragmentIn
{
    float4 position [[position]];
};

fragment float PSMain(
    FragmentIn      inp      [[stage_in]],
    depth2d<float>  depthMap [[texture(2)]])
{
    return (1.0 - depthMap.read(uint2(inp.position.xy))) * 20.0;
}
