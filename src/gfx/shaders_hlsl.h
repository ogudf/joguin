// HLSL (Direct3D 12), compilado em tempo de execução pelo d3dcompiler_47.
#pragma once
static const char* HLSL_SceneVS = R"SH(cbuffer Frame : register(b0, space1) { float4x4 vp, lightVP; float4 sunDir, sun, sky, fog, eye, lampPos, lampDir; };
cbuffer Draw : register(b1, space1) { float4x4 model; float4 misc; };
struct V { float3 pos : TEXCOORD0; float3 normal : TEXCOORD1; float3 color : TEXCOORD2; };
struct IO { float4 pos : SV_Position; float3 wpos : TEXCOORD0; float3 normal : TEXCOORD1; float3 color : TEXCOORD2; float4 light : TEXCOORD3; float nofog : TEXCOORD4; };
IO main(V v) {
    IO o; float4 w = mul(model, float4(v.pos, 1.0));
    o.wpos = w.xyz; o.normal = mul((float3x3)model, v.normal); o.color = v.color;
    o.light = mul(lightVP, w); o.nofog = misc.x; o.pos = mul(vp, w);
    return o;
})SH";

static const char* HLSL_SceneFS = R"SH(cbuffer Frame : register(b0, space3) { float4x4 vp, lightVP; float4 sunDir, sun, sky, fog, eye, lampPos, lampDir; };
Texture2D<float> shadowMap : register(t0, space2);
SamplerComparisonState shadowSampler : register(s0, space2);
struct IO { float4 pos : SV_Position; float3 wpos : TEXCOORD0; float3 normal : TEXCOORD1; float3 color : TEXCOORD2; float4 light : TEXCOORD3; float nofog : TEXCOORD4; };
#define F(x) x
#define MIX lerp
#define SHADOW(uv, z) shadowMap.SampleCmpLevelZero(shadowSampler, uv, z)
float4 main(IO i, bool front : SV_IsFrontFace) : SV_Target0 {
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

static const char* HLSL_ShadowVS = R"SH(cbuffer Frame : register(b0, space1) { float4x4 vp, lightVP; float4 sunDir, sun, sky, fog, eye, lampPos, lampDir; };
cbuffer Draw : register(b1, space1) { float4x4 model; float4 misc; };
struct V { float3 pos : TEXCOORD0; float3 normal : TEXCOORD1; float3 color : TEXCOORD2; };
float4 main(V v) : SV_Position { return mul(lightVP, mul(model, float4(v.pos, 1.0))); })SH";

static const char* HLSL_ShadowFS = R"SH(void main() {})SH";

static const char* HLSL_SkyVS = R"SH(struct IO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
IO main(uint id : SV_VertexID) {
    IO o; float2 p = float2((id << 1) & 2, id & 2);
    o.uv = p * 2.0 - 1.0; o.pos = float4(o.uv, 0.999, 1.0);
    return o;
})SH";

static const char* HLSL_SkyFS = R"SH(cbuffer Sky : register(b0, space3) { float4 fwd, right, up, sunDir, sun, sky, horizon, misc; };
struct IO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
float hsh(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
float nz(float2 p) {
    float2 i = floor(p), f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(hsh(i), hsh(i + float2(1, 0)), f.x), lerp(hsh(i + float2(0, 1)), hsh(i + float2(1, 1)), f.x), f.y);
}
#define S(x) x
#define MIX lerp
float4 main(IO i) : SV_Target0 {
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

static const char* HLSL_HudVS = R"SH(cbuffer Hud : register(b0, space1) { float4 size; };
struct IO { float4 pos : SV_Position; float4 color : TEXCOORD0; };
IO main(float2 pos : TEXCOORD0, float4 color : TEXCOORD1) {
    IO o; o.color = color; o.pos = float4(pos.x / size.x * 2.0 - 1.0, 1.0 - pos.y / size.y * 2.0, 0.0, 1.0);
    return o;
})SH";

static const char* HLSL_HudFS = R"SH(struct IO { float4 pos : SV_Position; float4 color : TEXCOORD0; };
float4 main(IO i) : SV_Target0 { return i.color; })SH";

