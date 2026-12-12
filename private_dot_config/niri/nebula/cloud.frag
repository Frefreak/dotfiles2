#version 330 core
uniform sampler2D photo;
uniform float t;
in vec2 uv;
out vec4 color;

void main() {
    vec2 p = uv * vec2(1.778, 1.);
    vec2 flow = sin(p.yx * 4. + vec2(.32, -.26) * t
                    + .8 * sin(p * 5. - .23 * t));
    // Taper displacement at the edges to avoid stretching the border.
    vec2 edge = smoothstep(vec2(0.), vec2(.12), min(uv, 1. - uv));
    vec2 shift = flow * edge * vec2(.029, .046);
    vec3 cloud = texture(photo, uv + shift).rgb;

    // Let wide bands of light follow the underlying cloud structure.
    float wave = sin(p.x * 4. + p.y * 2. - .58 * t + flow.y);
    float peak = max(cloud.r, max(cloud.g, cloud.b));
    float density = smoothstep(.43, .89, peak);
    float light = density * .62 + .17 + .31 * wave;

    vec3 shade = vec3(16, 11, 36);
    vec3 base = vec3(41, 22, 79);
    vec3 violet = vec3(84, 37, 138);
    vec3 bright = vec3(132, 61, 181);
    vec3 accent = vec3(176, 82, 172);
    vec3 lit = mix(shade, base, smoothstep(.0, .32, light));
    lit = mix(lit, violet, smoothstep(.26, .57, light));
    lit = mix(lit, bright, smoothstep(.51, .82, light));
    lit = mix(lit, accent, smoothstep(.84, 1.1, light));
    lit /= 255.;

    // Isolate pale stars from saturated nebula highlights.
    float star = smoothstep(.68, .97, min(cloud.r, min(cloud.g, cloud.b)));
    vec2 source = (uv + shift) * vec2(1.778, 1.);
    float pulse = sin(t * 1.7 + 20. * sin(source.x * 39.) + source.y * 125.);
    color = vec4(mix(lit, cloud * (1. + .22 * pulse), star), 1.);
}
