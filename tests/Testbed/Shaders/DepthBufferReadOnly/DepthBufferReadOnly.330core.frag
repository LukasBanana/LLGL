/*
 * DepthBufferReadOnly.330core.frag
 *
 * Copyright (c) 2015 Lukas Hermanns. All rights reserved.
 * Licensed under the terms of the BSD 3-Clause license (see LICENSE.txt).
 */

#version 330 core

uniform sampler2D depthMap;

out float outDepth;

void main()
{
    outDepth = (1.0 - texelFetch(depthMap, ivec2(gl_FragCoord.xy), 0).r)*20.0;
}
