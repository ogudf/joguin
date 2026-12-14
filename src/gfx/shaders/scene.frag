#ifdef VULKAN
#define VARY(n) layout(location = n)
layout(set = 3, binding = 0, std140) uniform Frame {
#else
#define VARY(n)
layout(std140) uniform Frame {
#endif
    mat4 vp; mat4 lightVP;
    vec4 sunDir, sun, sky, fog, eye, lampPos, lampDir;
} f;
#ifdef VULKAN
layout(set = 2, binding = 0) uniform sampler2DShadow uShadow;
#else
uniform sampler2DShadow uShadow;
#endif
VARY(0) in vec3 vPos;
VARY(1) in vec3 vNormal;
VARY(2) in vec3 vColor;
VARY(3) in vec4 vLight;
VARY(4) in float vNoFog;
layout(location = 0) out vec4 color;
void main() {
    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing) n = -n;
    float diff = max(dot(n, f.sunDir.xyz), 0.0);
    vec3 p = vLight.xyz / vLight.w;
#ifdef VULKAN
    p = vec3(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5, p.z);
#else
    p = p * 0.5 + 0.5;
#endif
    float shade = 1.0;
    if (p.x > 0.0 && p.x < 1.0 && p.y > 0.0 && p.y < 1.0 && p.z < 1.0) {
        float bias = 0.0008 + 0.002 * (1.0 - diff);
        float t = 1.0 / 2048.0;
        shade = 0.0;
        for (int i = -1; i <= 1; i++)
            for (int j = -1; j <= 1; j++)
                shade += texture(uShadow, vec3(p.xy + vec2(i, j) * t, p.z - bias));
        shade /= 9.0;
    }
    vec3 amb = mix(vec3(0.3, 0.27, 0.24), f.sky.xyz * 0.35 + 0.3, n.y * 0.5 + 0.5);
    vec3 lit = vColor * (amb + f.sun.xyz * diff * shade * 0.72);
    vec3 L = vPos - f.lampPos.xyz;
    float dist = length(L);
    float cone = smoothstep(0.90, 0.98, dot(L / dist, f.lampDir.xyz));
    lit += vColor * vec3(1.0, 0.93, 0.7) * cone * f.lampPos.w * 1.5 / (1.0 + dist * dist * 0.0004);
    lit *= 1.0 - 0.15 * f.eye.w;
    if (max(vColor.r, max(vColor.g, vColor.b)) > 1.2) lit = vColor;
    float d = length(vPos - f.eye.xyz) * f.fog.w * (1.0 - vNoFog);
    color = vec4(mix(lit, f.fog.xyz, clamp(1.0 - exp(-d * d), 0.0, 1.0)), 1.0);
}
