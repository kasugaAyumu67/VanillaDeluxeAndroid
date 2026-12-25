// The shaders of the background scenes (scenery.h). A pack's looks (tools/models/scene_looks.py) are put where LOOK stands: they
// read pictures into V0.. and set color and opacity.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once

namespace render
{
inline const char* const kSceneryVertex = R"(#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 aColor;
layout(location = 3) in vec2 uv0;
layout(location = 4) in vec2 uv1;
layout(location = 5) in vec2 uv2;
layout(location = 6) in float joint;
uniform mat4 view;              // from the scene to the picture
uniform vec4 place[24];         // the shape's joints, rows
uniform vec3 eye;
out vec3 vNormal;
out vec4 vColor;
out vec2 vUv0, vUv1, vUv2;
out float vFar;
void main()
{
    vec4 p = vec4(position, 1.0);
    int j = int(joint + 0.5) * 3;
    p = vec4(dot(place[j], p), dot(place[j + 1], p), dot(place[j + 2], p), 1.0);
    vNormal = vec3(dot(place[j].xyz, normal), dot(place[j + 1].xyz, normal), dot(place[j + 2].xyz, normal));
    vColor = aColor;
    vUv0 = uv0;
    vUv1 = uv1;
    vUv2 = uv2;
    vFar = eye.z - p.z;
    gl_Position = view * p;
}
)";

inline const char* const kSceneryFragment = R"(#version 330 core
in vec3 vNormal;
in vec4 vColor;
in vec2 vUv0, vUv1, vUv2;
in float vFar;
out vec4 result;
uniform sampler2D picture[6];
uniform vec4 moves[12];         // the texture matrices, two rows each
uniform vec4 bends[4];          // how much what a picture says bends another one's coordinates: two of 2 x 3, columns, then both last ones
uniform vec4 mat0, tev0, tev1, tev2, k0, k1, k3;
uniform float ref;              // pixels below are left out (below 0: none)
uniform vec4 fogColor;          // (its last: whether there is one)
uniform vec2 fogReach;          // where it starts, 1 / how long it is
#define C vColor
#define P0(at) texture(picture[0], at)
#define P1(at) texture(picture[1], at)
#define P2(at) texture(picture[2], at)
#define P3(at) texture(picture[3], at)
#define P4(at) texture(picture[4], at)
#define P5(at) texture(picture[5], at)
#define uv(k, n) moved(vUv##k, n)
#define ind0 0
#define ind1 1
#define bend(by, which, on) bent(by, which, textureSize(picture[on], 0))
#define sat(x) clamp(x, 0.0, 1.0)
vec2 moved(vec2 at, int n) { return vec2(dot(moves[2 * n].xyz, vec3(at, 1.0)), dot(moves[2 * n + 1].xyz, vec3(at, 1.0))); }
vec2 bent(vec4 by, int which, ivec2 size)
{
    vec2 d = by.ar - 0.5;
    vec4 m = bends[2 * which];
    return (d.x * m.xy + d.y * m.zw + d.y * bends[2 * which + 1].xy) * 255.0 / vec2(size);
}
void main()
{
    vec2 sphere = normalize(vNormal).xy * vec2(0.5, -0.5) + 0.5;
    vec4 V0, V1, V2, V3, V4, V5;
    vec3 rgb;
    float a;
    LOOK
    if (ref >= 0.0)
    {
        a = sat((a - ref) / max(fwidth(a), 0.0001) + 0.5);      // (a soft edge: how much of the pixel it covers)
        if (a <= 0.0) discard;
    }
    rgb = mix(rgb, fogColor.rgb, sat((vFar - fogReach.x) * fogReach.y) * fogColor.a);
    result = vec4(rgb, a);
}
)";
}
