/*
 * DepthBufferReadOnly.hlsl
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

Texture2D<float> depthMap : register(t2);

float PSMain(float4 position : SV_Position) : SV_Target
{
    return (1.0 - depthMap.Load(int3(position.xy, 0))) * 20.0;
}
