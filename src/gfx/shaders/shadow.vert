#ifdef VULKAN
layout(set = 1, binding = 0, std140) uniform Frame {
#else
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
void main() { gl_Position = f.lightVP * d.model * vec4(aPos, 1.0); }
