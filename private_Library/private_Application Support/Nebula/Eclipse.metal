
fragment float4 eclipse(float4 position [[position]],
                        texture2d<float> photo [[texture(0)]],
                        constant float3 &frame [[buffer(0)]]) {
    float t = frame.z;
    float height = min(frame.x, frame.y);
    float2 p = (position.xy - frame.xy * .5f) / height;
    float r = length(p);
    float beat = .5f - .5f * cos(t * 1.04719755f);
    float radius = .143f + .009f * beat;
    float d = r - radius;
    float pixel = 1.f / height;
    float3 night = float3(.018f, .009f, .045f);
    if (d < -max(.022f, pixel)) {
        return float4(night * (1.f + 2.f * powr(r / (radius - .022f), 5.f)), 1.f);
    }

    float3 sky = clouds(position, photo, frame).rgb * .66f;
    if (r > .43f) return float4(sky, 1.f);

    // Two currents shear the corona into filaments of different lengths.
    float a = atan2(p.y, p.x);
    float w = a + .05f * sin(7.f * a - .61f * t) + .6f * d;
    float plume = .5f + .25f * sin(11.f * w + .49f * t)
                      + .25f * sin(23.f * w - .38f * t);
    float rays = .5f + .5f * sin(113.f * w + 2.f * sin(41.f * a + t));
    float arc = .5f + .5f * cos(a - .24f * t + 1.2f);
    float flare = powr(saturate(arc), 35.f);
    float3 hue = mix(float3(.42f, .22f, 1.f), float3(1.f, .45f, .77f), arc);
    float width = .012f + (.018f + .037f * beat) * plume + .027f * flare;
    float corona = exp(-abs(d) / width) * (.43f + .52f * beat + .4f * flare);
    float fade = 1.f - smoothstep(.32f, .43f, r);
    sky += hue * corona * (.72f + .28f * rays) * fade;

    // A faint expanding wave leaves the rim once per breath.
    float age = fract(t / 6.f + .5f);
    float wave = (d - .23f * age) / (.004f + .018f * age);
    sky += hue * .13f * exp(-wave * wave) * sin(age * 3.14159f) * fade;

    float rim = exp(-abs(d) / max(pixel, .0013f + .001f * beat));
    float spark = exp(-abs(d) * 92.f) * smoothstep(-.02f, 0.f, d)
                * powr(saturate(arc), 500.f);
    float3 light = float3(1.f, .88f, 1.f) * (rim + 1.3f * spark);
    return float4(mix(night * 3.f, sky, smoothstep(-pixel, pixel, d)) + light, 1.f);
}
