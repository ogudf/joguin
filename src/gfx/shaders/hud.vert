#ifdef VULKAN
#define VARY(n) layout(location = n)
layout(set = 1, binding = 0, std140) uniform Hud {
#else
#define VARY(n)
layout(std140) uniform Hud {
#endif
    vec4 size;
} u;
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aColor;
VARY(0) out vec4 vColor;
void main() {
    vColor = aColor;
    gl_Position = vec4(aPos.x / u.size.x * 2.0 - 1.0, 1.0 - aPos.y / u.size.y * 2.0, 0.0, 1.0);
}
