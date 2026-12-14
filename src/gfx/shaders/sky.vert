#ifdef VULKAN
#define VARY(n) layout(location = n)
#define VID gl_VertexIndex
#else
#define VARY(n)
#define VID gl_VertexID
#endif
VARY(0) out vec2 vUv;
void main() {
    vec2 p = vec2((VID << 1) & 2, VID & 2);
    vUv = p * 2.0 - 1.0;
    gl_Position = vec4(vUv, 0.999, 1.0);
}
