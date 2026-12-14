#ifdef VULKAN
#define VARY(n) layout(location = n)
layout(set = 3, binding = 0, std140) uniform Sky {
#else
#define VARY(n)
layout(std140) uniform Sky {
#endif
    vec4 fwd, right, up, sunDir, sun, sky, horizon, misc;
} s;
VARY(0) in vec2 vUv;
layout(location = 0) out vec4 color;
float h(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float n(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(h(i), h(i + vec2(1, 0)), f.x), mix(h(i + vec2(0, 1)), h(i + vec2(1, 1)), f.x), f.y);
}
void main() {
    float night = s.sky.w, cloud = s.horizon.w;
    vec3 d = normalize(s.fwd.xyz + s.right.xyz * vUv.x + s.up.xyz * vUv.y);
    vec3 c = mix(s.horizon.xyz, s.sky.xyz, pow(clamp(d.y * 1.6, 0.0, 1.0), 0.65));
    float a = max(dot(d, s.sunDir.xyz), 0.0);
    c += s.sun.xyz * (smoothstep(0.9993, 0.9996, a) + 0.18 * pow(a, 40.0)) * (1.0 - cloud);
    if (d.y > 0.02) {
        if (night > 0.5) c += vec3(step(0.996, h(floor(d.xz / (d.y + 0.3) * 220.0)))) * (1.0 - cloud);
        vec2 q = d.xz / (d.y + 0.12) * 1.6 + s.misc.x * 0.01;
        float cl = n(q) * 0.55 + n(q * 2.3) * 0.3 + n(q * 5.1) * 0.15;
        float k = smoothstep(0.62 - cloud * 0.45, 0.85, cl) * smoothstep(0.02, 0.2, d.y);
        c = mix(c, mix(s.horizon.xyz + 0.12, vec3(0.45, 0.47, 0.52) * (1.0 - night * 0.6), cloud), k);
    }
    color = vec4(c, 1.0);
}
