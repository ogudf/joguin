#ifdef VULKAN
#define VARY(n) layout(location = n)
layout(set = 1, binding = 0, std140) uniform Frame {
#else
#define VARY(n)
layout(std140) uniform Frame {
#endif
    mat4 vp; mat4 lightVP;
    vec4 sunDir, sun, sky, fog, eye, lampPos, lampDir;
} f;
#ifdef VULKAN
layout(set = 1, binding = 1, std140) uniform Draw {
#else
layout(std140) uniform Draw {
#endif
    mat4 model; vec4 misc;
} d;
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;
VARY(0) out vec3 vPos;
VARY(1) out vec3 vNormal;
VARY(2) out vec3 vColor;
VARY(3) out vec4 vLight;
VARY(4) out float vNoFog;
void main() {
    vec4 w = d.model * vec4(aPos, 1.0);
    vPos = w.xyz;
    vNormal = mat3(d.model) * aNormal;
    vColor = aColor;
    vLight = f.lightVP * w;
    vNoFog = d.misc.x;
    gl_Position = f.vp * w;
}
