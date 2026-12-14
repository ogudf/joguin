// MSL (Metal), compilado em tempo de execução pelo sistema.
#pragma once
static const char* MSL_SceneVS = R"SH(#include <metal_stdlib>
using namespace metal;
struct Frame { float4x4 vp, lightVP; float4 sunDir, sun, sky, fog, eye, lampPos, lampDir; };
struct Draw { float4x4 model; float4 misc; };
struct V { float3 pos [[attribute(0)]]; float3 normal [[attribute(1)]]; float3 color [[attribute(2)]]; };
struct IO { float4 pos [[position]]; float3 wpos; float3 normal; float3 color; float4 light; float nofog; };
vertex IO main0(V v [[stage_in]], constant Frame& f [[buffer(0)]], constant Draw& d [[buffer(1)]]) {
    IO o; float4 w = d.model * float4(v.pos, 1.0);
    o.wpos = w.xyz; o.normal = float3x3(d.model[0].xyz, d.model[1].xyz, d.model[2].xyz) * v.normal; o.color = v.color;
    o.light = f.lightVP * w; o.nofog = d.misc.x; o.pos = f.vp * w;
    return o;
})SH";

static const char* MSL_SceneFS = R"SH(#include <metal_stdlib>
using namespace metal;
struct Frame { float4x4 vp, lightVP; float4 sunDir, sun, sky, fog, eye, lampPos, lampDir; };
struct IO { float4 pos [[position]]; float3 wpos; float3 normal; float3 color; float4 light; float nofog; };
#define F(x) f.x
#define MIX mix
#define SHADOW(uv, z) shadowMap.sample_compare(shadowSampler, uv, z, level(0))
fragment float4 main0(IO i [[stage_in]], bool front [[front_facing]], constant Frame& f [[buffer(0)]], depth2d<float> shadowMap [[texture(0)]], sampler shadowSampler [[sampler(0)]]) {
    float3 n = normalize(i.normal);
    if (!front) n = -n;
    float diff = max(dot(n, F(sunDir).xyz), 0.0);
    float3 p = i.light.xyz / i.light.w;
    p = float3(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5, p.z);
    float shade = 1.0;
    if (p.x > 0.0 && p.x < 1.0 && p.y > 0.0 && p.y < 1.0 && p.z < 1.0) {
        float bias = 0.0008 + 0.002 * (1.0 - diff);
        float t = 1.0 / 2048.0;
        shade = 0.0;
        for (int a = -1; a <= 1; a++)
            for (int b = -1; b <= 1; b++)
                shade += SHADOW(p.xy + float2(a, b) * t, p.z - bias);
        shade /= 9.0;
    }
    float3 amb = MIX(float3(0.3, 0.27, 0.24), F(sky).xyz * 0.35 + 0.3, n.y * 0.5 + 0.5);
    float3 lit = i.color * (amb + F(sun).xyz * diff * shade * 0.72);
    float3 L = i.wpos - F(lampPos).xyz;
    float dist = length(L);
    float cone = smoothstep(0.90, 0.98, dot(L / dist, F(lampDir).xyz));
    lit += i.color * float3(1.0, 0.93, 0.7) * cone * F(lampPos).w * 1.5 / (1.0 + dist * dist * 0.0004);
    lit *= 1.0 - 0.15 * F(eye).w;
    if (max(i.color.r, max(i.color.g, i.color.b)) > 1.2) lit = i.color;
    float d = length(i.wpos - F(eye).xyz) * F(fog).w * (1.0 - i.nofog);
    return float4(MIX(lit, F(fog).xyz, clamp(1.0 - exp(-d * d), 0.0, 1.0)), 1.0);
})SH";

static const char* MSL_ShadowVS = R"SH(#include <metal_stdlib>
using namespace metal;
struct Frame { float4x4 vp, lightVP; float4 sunDir, sun, sky, fog, eye, lampPos, lampDir; };
struct Draw { float4x4 model; float4 misc; };
struct V { float3 pos [[attribute(0)]]; float3 normal [[attribute(1)]]; float3 color [[attribute(2)]]; };
struct O { float4 pos [[position]]; };
vertex O main0(V v [[stage_in]], constant Frame& f [[buffer(0)]], constant Draw& d [[buffer(1)]]) { O o; o.pos = f.lightVP * d.model * float4(v.pos, 1.0); return o; })SH";

static const char* MSL_ShadowFS = R"SH(#include <metal_stdlib>
using namespace metal;
fragment void main0() {})SH";

static const char* MSL_SkyVS = R"SH(#include <metal_stdlib>
using namespace metal;
struct IO { float4 pos [[position]]; float2 uv; };
vertex IO main0(uint id [[vertex_id]]) {
    IO o; float2 p = float2((id << 1) & 2, id & 2);
    o.uv = p * 2.0 - 1.0; o.pos = float4(o.uv, 0.999, 1.0);
    return o;
})SH";

static const char* MSL_SkyFS = R"SH(#include <metal_stdlib>
using namespace metal;
struct Sky { float4 fwd, right, up, sunDir, sun, sky, horizon, misc; };
struct IO { float4 pos [[position]]; float2 uv; };
float hsh(float2 p) { return fract(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
float nz(float2 p) {
    float2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hsh(i), hsh(i + float2(1, 0)), f.x), mix(hsh(i + float2(0, 1)), hsh(i + float2(1, 1)), f.x), f.y);
}
#define S(x) s.x
#define MIX mix
fragment float4 main0(IO i [[stage_in]], constant Sky& s [[buffer(0)]]) {
    float night = S(sky).w, cloud = S(horizon).w;
    float3 d = normalize(S(fwd).xyz + S(right).xyz * i.uv.x + S(up).xyz * i.uv.y);
    float3 c = MIX(S(horizon).xyz, S(sky).xyz, pow(clamp(d.y * 1.6, 0.0, 1.0), 0.65));
    float a = max(dot(d, S(sunDir).xyz), 0.0);
    c += S(sun).xyz * (smoothstep(0.9993, 0.9996, a) + 0.18 * pow(a, 40.0)) * (1.0 - cloud);
    if (d.y > 0.02) {
        if (night > 0.5) c += step(0.996, hsh(floor(d.xz / (d.y + 0.3) * 220.0))) * (1.0 - cloud);
        float2 q = d.xz / (d.y + 0.12) * 1.6 + S(misc).x * 0.01;
        float cl = nz(q) * 0.55 + nz(q * 2.3) * 0.3 + nz(q * 5.1) * 0.15;
        float k = smoothstep(0.62 - cloud * 0.45, 0.85, cl) * smoothstep(0.02, 0.2, d.y);
        c = MIX(c, MIX(S(horizon).xyz + 0.12, float3(0.45, 0.47, 0.52) * (1.0 - night * 0.6), cloud), k);
    }
    return float4(c, 1.0);
})SH";

static const char* MSL_HudVS = R"SH(#include <metal_stdlib>
using namespace metal;
struct IO { float4 pos [[position]]; float4 color; };
struct V { float2 pos [[attribute(0)]]; float4 color [[attribute(1)]]; };
vertex IO main0(V v [[stage_in]], constant float4& size [[buffer(0)]]) {
    IO o; o.color = v.color; o.pos = float4(v.pos.x / size.x * 2.0 - 1.0, 1.0 - v.pos.y / size.y * 2.0, 0.0, 1.0);
    return o;
})SH";

static const char* MSL_HudFS = R"SH(#include <metal_stdlib>
using namespace metal;
struct IO { float4 pos [[position]]; float4 color; };
fragment float4 main0(IO i [[stage_in]]) { return i.color; })SH";

