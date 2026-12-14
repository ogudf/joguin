// Backend OpenGL 3.3 (Linux e Windows) e WebGL 2 (navegador, via Emscripten).
#ifdef __EMSCRIPTEN__
#include <GLES3/gl3.h>
#else
#include <SDL3/SDL_opengl.h>
#endif
#include "gfx.h"
#include "glsl_embed.h"

#ifdef __EMSCRIPTEN__
// No navegador as funções do WebGL são ligadas diretamente.
static bool loadGl() { return true; }
#define GLSL_HEADER "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2DShadow;\n"
#define p_glCreateProgram glCreateProgram
#define p_glCreateShader glCreateShader
#define p_glShaderSource glShaderSource
#define p_glCompileShader glCompileShader
#define p_glGetShaderiv glGetShaderiv
#define p_glGetShaderInfoLog glGetShaderInfoLog
#define p_glAttachShader glAttachShader
#define p_glDeleteShader glDeleteShader
#define p_glLinkProgram glLinkProgram
#define p_glGetProgramiv glGetProgramiv
#define p_glUseProgram glUseProgram
#define p_glGenVertexArrays glGenVertexArrays
#define p_glBindVertexArray glBindVertexArray
#define p_glDeleteVertexArrays glDeleteVertexArrays
#define p_glGenBuffers glGenBuffers
#define p_glBindBuffer glBindBuffer
#define p_glBufferData glBufferData
#define p_glDeleteBuffers glDeleteBuffers
#define p_glEnableVertexAttribArray glEnableVertexAttribArray
#define p_glVertexAttribPointer glVertexAttribPointer
#define p_glGenFramebuffers glGenFramebuffers
#define p_glBindFramebuffer glBindFramebuffer
#define p_glFramebufferTexture2D glFramebufferTexture2D
#define p_glDeleteFramebuffers glDeleteFramebuffers
#define p_glGenRenderbuffers glGenRenderbuffers
#define p_glBindRenderbuffer glBindRenderbuffer
#define p_glRenderbufferStorage glRenderbufferStorage
#define p_glFramebufferRenderbuffer glFramebufferRenderbuffer
#define p_glGetUniformBlockIndex glGetUniformBlockIndex
#define p_glUniformBlockBinding glUniformBlockBinding
#define p_glBindBufferBase glBindBufferBase
#else
#define GLSL_HEADER "#version 330 core\n"

// Todas as funções são carregadas pela SDL: não é preciso ligar com libGL/opengl32.
#define GL1(X) X(glClear) X(glViewport) X(glEnable) X(glDisable) X(glDrawArrays) X(glBindTexture) X(glGenTextures) \
    X(glDeleteTextures) X(glTexImage2D) X(glTexParameteri) X(glDrawBuffer) X(glReadBuffer) X(glReadPixels) X(glPixelStorei) X(glBlendFunc)
#define GL2(X) X(PFNGLCREATEPROGRAMPROC, glCreateProgram) X(PFNGLCREATESHADERPROC, glCreateShader) X(PFNGLSHADERSOURCEPROC, glShaderSource) \
    X(PFNGLCOMPILESHADERPROC, glCompileShader) X(PFNGLGETSHADERIVPROC, glGetShaderiv) X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) \
    X(PFNGLATTACHSHADERPROC, glAttachShader) X(PFNGLDELETESHADERPROC, glDeleteShader) X(PFNGLLINKPROGRAMPROC, glLinkProgram) \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) X(PFNGLUSEPROGRAMPROC, glUseProgram) X(PFNGLDELETEPROGRAMPROC, glDeleteProgram) \
    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays) \
    X(PFNGLGENBUFFERSPROC, glGenBuffers) X(PFNGLBINDBUFFERPROC, glBindBuffer) X(PFNGLBUFFERDATAPROC, glBufferData) X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) \
    X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) \
    X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers) X(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers) X(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer) \
    X(PFNGLRENDERBUFFERSTORAGEPROC, glRenderbufferStorage) X(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer) \
    X(PFNGLGETUNIFORMBLOCKINDEXPROC, glGetUniformBlockIndex) X(PFNGLUNIFORMBLOCKBINDINGPROC, glUniformBlockBinding) X(PFNGLBINDBUFFERBASEPROC, glBindBufferBase)

namespace {
#define DECL1(n) decltype(&::n) p_##n;
#define DECL2(t, n) t p_##n;
GL1(DECL1)
GL2(DECL2)
}
#define glClear p_glClear
#define glViewport p_glViewport
#define glEnable p_glEnable
#define glDisable p_glDisable
#define glDrawArrays p_glDrawArrays
#define glBindTexture p_glBindTexture
#define glGenTextures p_glGenTextures
#define glDeleteTextures p_glDeleteTextures
#define glTexImage2D p_glTexImage2D
#define glTexParameteri p_glTexParameteri
#define glDrawBuffer p_glDrawBuffer
#define glReadBuffer p_glReadBuffer
#define glReadPixels p_glReadPixels
#define glPixelStorei p_glPixelStorei
#define glBlendFunc p_glBlendFunc

static bool loadGl() {
    bool ok = true;
#define LOAD1(n) p_##n = (decltype(p_##n))SDL_GL_GetProcAddress(#n); ok = ok && p_##n;
#define LOAD2(t, n) p_##n = (t)SDL_GL_GetProcAddress(#n); ok = ok && p_##n;
    GL1(LOAD1)
    GL2(LOAD2)
    return ok;
}
#endif

namespace {

const int SHADOW = 2048;

unsigned compile(const char* vs, const char* fs) {
    unsigned p = p_glCreateProgram();
    const char* body[2] = {vs, fs};
    for (int i = 0; i < 2; i++) {
        unsigned s = p_glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        const char* src[2] = {GLSL_HEADER, body[i]};
        p_glShaderSource(s, 2, src, nullptr);
        p_glCompileShader(s);
        int ok;
        p_glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[2048];
            p_glGetShaderInfoLog(s, sizeof log, nullptr, log);
            std::fprintf(stderr, "shader GLSL: %s\n", log);
            std::exit(1);
        }
        p_glAttachShader(p, s);
        p_glDeleteShader(s);
    }
    p_glLinkProgram(p);
    int ok;
    p_glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { std::fprintf(stderr, "falha ao ligar shader\n"); std::exit(1); }
    const char* blocks[] = {"Frame", "Draw", "Sky", "Hud"};
    for (unsigned b = 0; b < 4; b++) {
        unsigned i = p_glGetUniformBlockIndex(p, blocks[b]);
        if (i != GL_INVALID_INDEX) p_glUniformBlockBinding(p, i, b);
    }
    return p;
}

struct GlGfx : Gfx {
    struct Buf { unsigned vao = 0, vbo = 0; int count = 0; };
    SDL_GLContext ctx = nullptr;
    unsigned prog, shadowProg, skyProg, hudProg, shadowFbo, shadowTex, hudVao, hudVbo, skyVao, ubo[4];
    std::vector<Buf> meshes;
    std::vector<int> freeIds;

    void init() {
        prog = compile(GLSL_scene_vert, GLSL_scene_frag);
        shadowProg = compile(GLSL_shadow_vert, GLSL_shadow_frag);
        skyProg = compile(GLSL_sky_vert, GLSL_sky_frag);
        hudProg = compile(GLSL_hud_vert, GLSL_hud_frag);
        p_glGenBuffers(4, ubo);
        glGenTextures(1, &shadowTex);
        glBindTexture(GL_TEXTURE_2D, shadowTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, SHADOW, SHADOW, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        p_glGenFramebuffers(1, &shadowFbo);
        p_glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
        p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowTex, 0);
#ifdef __EMSCRIPTEN__
        const GLenum none = GL_NONE;
        glDrawBuffers(1, &none);
#else
        glDrawBuffer(GL_NONE);
#endif
        glReadBuffer(GL_NONE);
        p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
        p_glGenVertexArrays(1, &skyVao);
        p_glGenVertexArrays(1, &hudVao);
        p_glGenBuffers(1, &hudVbo);
        p_glBindVertexArray(hudVao);
        p_glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
        p_glEnableVertexAttribArray(0);
        p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 24, (void*)0);
        p_glEnableVertexAttribArray(1);
        p_glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 24, (void*)8);
    }

    ~GlGfx() override {
        if (ctx) SDL_GL_DestroyContext(ctx);
        if (window) SDL_DestroyWindow(window);
    }

    const char* name() const override { return "OpenGL"; }

    int createMesh(const Mesh& m) override {
        Buf g;
        p_glGenVertexArrays(1, &g.vao);
        p_glGenBuffers(1, &g.vbo);
        p_glBindVertexArray(g.vao);
        p_glBindBuffer(GL_ARRAY_BUFFER, g.vbo);
        p_glBufferData(GL_ARRAY_BUFFER, m.size() * sizeof(Vertex), m.data(), GL_STATIC_DRAW);
        for (int i = 0; i < 3; i++) {
            p_glEnableVertexAttribArray(i);
            p_glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(i * sizeof(V3)));
        }
        g.count = (int)m.size();
        if (freeIds.empty()) { meshes.push_back(g); return (int)meshes.size() - 1; }
        int id = freeIds.back();
        freeIds.pop_back();
        meshes[id] = g;
        return id;
    }

    void destroyMesh(int id) override {
        p_glDeleteBuffers(1, &meshes[id].vbo);
        p_glDeleteVertexArrays(1, &meshes[id].vao);
        meshes[id] = Buf();
        freeIds.push_back(id);
    }

    void uniform(int slot, const void* data, size_t size) {
        p_glBindBuffer(GL_UNIFORM_BUFFER, ubo[slot]);
        p_glBufferData(GL_UNIFORM_BUFFER, size, data, GL_STREAM_DRAW);
        p_glBindBufferBase(GL_UNIFORM_BUFFER, slot, ubo[slot]);
    }

    void draws(const Frame& f, bool shadow) {
        for (const DrawCmd& d : f.draws) {
            if (shadow && !d.shadow) continue;
            uniform(1, &d.u, sizeof d.u);
            p_glBindVertexArray(meshes[d.mesh].vao);
            glDrawArrays(GL_TRIANGLES, 0, meshes[d.mesh].count);
        }
    }

    void frame(const Frame& f, unsigned target) {
        uniform(0, &f.frame, sizeof f.frame);
        p_glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
        glViewport(0, 0, SHADOW, SHADOW);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        glClear(GL_DEPTH_BUFFER_BIT);
        p_glUseProgram(shadowProg);
        draws(f, true);

        p_glBindFramebuffer(GL_FRAMEBUFFER, target);
        glViewport(0, 0, f.width, f.height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        p_glUseProgram(skyProg);
        uniform(2, &f.sky, sizeof f.sky);
        p_glBindVertexArray(skyVao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glEnable(GL_DEPTH_TEST);
        p_glUseProgram(prog);
        glBindTexture(GL_TEXTURE_2D, shadowTex);
        draws(f, false);

        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        p_glUseProgram(hudProg);
        float size[4] = {(float)f.width, (float)f.height, 0, 0};
        uniform(3, size, sizeof size);
        p_glBindVertexArray(hudVao);
        p_glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
        p_glBufferData(GL_ARRAY_BUFFER, f.hud.size() * sizeof(float), f.hud.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, (int)(f.hud.size() / 6));
    }

    void render(const Frame& f) override {
        frame(f, 0);
        SDL_GL_SwapWindow(window);
    }

    bool capture(const Frame& f, std::vector<unsigned char>& rgb) override {
        unsigned fbo, rb[2];
        p_glGenFramebuffers(1, &fbo);
        p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        p_glGenRenderbuffers(2, rb);
        for (int i = 0; i < 2; i++) {
            p_glBindRenderbuffer(GL_RENDERBUFFER, rb[i]);
            p_glRenderbufferStorage(GL_RENDERBUFFER, i ? GL_DEPTH_COMPONENT24 : GL_RGBA8, f.width, f.height);
            p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, i ? GL_DEPTH_ATTACHMENT : GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb[i]);
        }
        frame(f, fbo);
        std::vector<unsigned char> px(f.width * f.height * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, f.width, f.height, GL_RGB, GL_UNSIGNED_BYTE, px.data());
        rgb.resize(px.size());
        for (int y = 0; y < f.height; y++)
            std::copy_n(&px[(f.height - 1 - y) * f.width * 3], f.width * 3, &rgb[y * f.width * 3]);
        p_glDeleteFramebuffers(1, &fbo);
        return true;
    }
};

}  // namespace

std::unique_ptr<Gfx> createGlGfx(const char* title, int w, int h, bool hidden) {
#ifdef __EMSCRIPTEN__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);  // OpenGL ES 3 = WebGL 2
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | (hidden ? SDL_WINDOW_HIDDEN : 0);
    auto g = std::make_unique<GlGfx>();
    for (int samples : {4, 0}) {  // tenta com antisserrilhamento e depois sem
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples ? 1 : 0);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
        g->window = SDL_CreateWindow(title, w, h, flags);
        g->ctx = g->window ? SDL_GL_CreateContext(g->window) : nullptr;
        if (g->ctx) break;
        if (g->window) SDL_DestroyWindow(g->window);
        g->window = nullptr;
    }
    if (!g->ctx || !loadGl()) return nullptr;
#ifndef __EMSCRIPTEN__
    SDL_GL_SetSwapInterval(1);  // no navegador quem dita o ritmo é o requestAnimationFrame
#endif
    g->init();
    return g;
}
