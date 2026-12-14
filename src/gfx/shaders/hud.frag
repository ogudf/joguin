#ifdef VULKAN
#define VARY(n) layout(location = n)
#else
#define VARY(n)
#endif
VARY(0) in vec4 vColor;
layout(location = 0) out vec4 color;
void main() { color = vColor; }
