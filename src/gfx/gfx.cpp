#include "gfx.h"

#ifdef __EMSCRIPTEN__
// No navegador só existe o backend OpenGL (WebGL 2).
std::unique_ptr<Gfx> createGfx(const std::string&, const char* title, int w, int h, bool hidden) {
    return createGlGfx(title, w, h, hidden);
}
#else
std::unique_ptr<Gfx> createGfx(const std::string& name, const char* title, int w, int h, bool hidden) {
    if (name == "opengl" || name == "gl") return createGlGfx(title, w, h, hidden);
    if (name == "vulkan") return createGpuGfx("vulkan", title, w, h, hidden);
    if (name == "d3d12" || name == "directx") return createGpuGfx("direct3d12", title, w, h, hidden);
    if (name == "metal") return createGpuGfx("metal", title, w, h, hidden);
    if (name != "auto") return nullptr;
#if defined(_WIN32)
    const char* native = "direct3d12";
#elif defined(__APPLE__)
    const char* native = "metal";
#else
    const char* native = "vulkan";
#endif
    if (auto g = createGpuGfx(native, title, w, h, hidden)) return g;
    return createGlGfx(title, w, h, hidden);
}
#endif
