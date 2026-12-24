#include <metal_stdlib>
using namespace metal;

vertex float4 fullscreen(uint id [[vertex_id]]) {
    constexpr float2 points[] = {{-1, -1}, {3, -1}, {-1, 3}};
    return float4(points[id], 0, 1);
}

float4 clouds(float4 position, texture2d<float> photo, float3 frame) {
    constexpr sampler linearFilter(filter::linear, address::clamp_to_edge);
    float2 uv = position.xy / frame.xy;
    float aspect = frame.x / frame.y / (16.f / 9.f);
    float2 crop = min(float2(1.f), float2(aspect, 1.f / aspect));
    uv = (uv - .5f) * crop + .5f;
    float t = frame.z;
    float2 p = uv * float2(1.778f, 1.f);
    float2 flow = sin(p.yx * 4.f + float2(.32f, -.26f) * t
                    + .8f * sin(p * 5.f - .23f * t));
    // Taper displacement at the edges to avoid stretching the border.
    float2 edge = smoothstep(float2(0.f), float2(.12f), min(uv, 1.f - uv));
    float2 shift = flow * edge * float2(.029f, .046f);
    float3 cloud = photo.sample(linearFilter, uv + shift).rgb;

    // Let wide bands of light follow the underlying cloud structure.
    float wave = sin(p.x * 4.f + p.y * 2.f - .58f * t + flow.y);
    float peak = max(cloud.r, max(cloud.g, cloud.b));
    float density = smoothstep(.43f, .89f, peak);
    float light = density * .62f + .17f + .31f * wave;

    float3 shade = float3(16, 11, 36);
    float3 base = float3(41, 22, 79);
    float3 violet = float3(84, 37, 138);
    float3 bright = float3(132, 61, 181);
    float3 accent = float3(176, 82, 172);
    float3 lit = mix(shade, base, smoothstep(.0f, .32f, light));
    lit = mix(lit, violet, smoothstep(.26f, .57f, light));
    lit = mix(lit, bright, smoothstep(.51f, .82f, light));
    lit = mix(lit, accent, smoothstep(.84f, 1.1f, light));
    lit /= 255.f;

    // Isolate pale stars from saturated nebula highlights.
    float star = smoothstep(.68f, .97f, min(cloud.r, min(cloud.g, cloud.b)));
    float2 source = (uv + shift) * float2(1.778f, 1.f);
    float pulse = sin(t * 1.7f + 20.f * sin(source.x * 39.f) + source.y * 125.f);
    return float4(mix(lit, cloud * (1.f + .22f * pulse), star), 1.f);
}

fragment float4 nebula(float4 position [[position]],
                       texture2d<float> photo [[texture(0)]],
                       constant float3 &frame [[buffer(0)]]) {
    return clouds(position, photo, frame);
}
