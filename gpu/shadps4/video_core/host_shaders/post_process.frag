// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#version 450

layout (location = 0) in vec2 uv;
layout (location = 0) out vec4 color;

layout (binding = 0) uniform sampler2D texSampler;

layout (push_constant) uniform settings {
    float gamma;
    bool hdr;
    bool srgb_input;
    vec4 picture; // sanctuary: x0, y0, x1, y1 of the part shown; the rest is black (cutscene bars)
    vec4 colour_adjust; // brightness, gamma, saturation, reserved (offset 32)
} pp;

const float cutoff = 0.0031308, a = 1.055, b = 0.055, d = 12.92;
vec3 gamma(vec3 rgb) {
    return mix(
        a * pow(rgb, vec3(1.0 / (2.4 + 1.0 - pp.gamma))) - b,
        d * rgb / pp.gamma,
        lessThan(rgb, vec3(cutoff))
    );
}

// Exact inverse of gamma() at unit gamma, for buffers that are sRGB encoded but must be sampled
// through a UNORM view because Vulkan has no sRGB variant of the 10-bit format.
vec3 degamma(vec3 rgb) {
    return mix(
        pow(max(rgb + b, 0.0) / a, vec3(2.4)),
        rgb / d,
        lessThan(rgb, vec3(d * cutoff))
    );
}

// Operate on the existing SDR display-referred RGB, not temporal history.
// Preserve black and white endpoints. A rational gain curve lifts midtones
// without hard-clipping highlights; a higher gamma lifts shadow detail.
vec3 adjust_colour(vec3 rgb) {
    if (all(equal(pp.colour_adjust.xyz, vec3(1.0)))) return rgb;
    rgb = clamp(rgb, 0.0, 1.0);
    const float gain = pp.colour_adjust.x;
    rgb = rgb * gain / (1.0 + (gain - 1.0) * rgb);
    rgb = pow(rgb, vec3(1.0 / pp.colour_adjust.y));
    const float luma = dot(rgb, vec3(0.2126, 0.7152, 0.0722));
    return clamp(mix(vec3(luma), rgb, pp.colour_adjust.z), 0.0, 1.0);
}

void main() {
    if (any(lessThan(uv, pp.picture.xy)) || any(greaterThan(uv, pp.picture.zw))) {
        color = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    // sanctuary: a picture larger than the window (4K on a 1080p screen) is averaged over each
    // window pixel's footprint: four bilinear taps a quarter footprint from its centre, so every
    // source texel counts up to 4 texels per pixel and axis. One tap read only the 2x2 texels
    // around the centre, which drops texels at any ratio but exactly 2:1 (aliasing, shimmer).
    // At exactly 2:1 the four taps land on texel centres: the same 2x2 average as one tap.
    const vec2 step_uv = vec2(dFdx(uv.x), dFdy(uv.y));
    vec4 color_linear;
    if (any(greaterThan(abs(step_uv) * vec2(textureSize(texSampler, 0)), vec2(1.01)))) {
        const vec2 q = 0.25 * step_uv;
        color_linear = 0.25 * (texture(texSampler, uv + vec2(-q.x, -q.y)) +
                               texture(texSampler, uv + vec2(q.x, -q.y)) +
                               texture(texSampler, uv + vec2(-q.x, q.y)) +
                               texture(texSampler, uv + vec2(q.x, q.y)));
    } else {
        color_linear = texture(texSampler, uv);
    }
    if (pp.hdr) {
        color = color_linear;
    } else {
        if (pp.srgb_input) color_linear.rgb = degamma(color_linear.rgb);
        color = vec4(adjust_colour(gamma(color_linear.rgb)), color_linear.a);
    }
}
