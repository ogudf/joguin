// Interface gráfica: o jogo descreve um quadro; cada backend o desenha.
#pragma once
#include <SDL3/SDL.h>
#include <memory>
#include <string>
#include "../core/core.h"

// Blocos de constantes: só mat4 e vec4, com o mesmo layout em GLSL, HLSL e MSL.
struct FrameUniforms {
    M4 vp, lightVP;
    float sunDir[4], sun[4], sky[4], fog[4] /* a = densidade */, eye[4] /* a = chuva */,
          lampPos[4] /* a = noite */, lampDir[4];
};
struct SkyUniforms {
    float fwd[4], right[4], up[4], sunDir[4], sun[4], sky[4] /* a = noite */, horizon[4] /* a = nuvens */, misc[4] /* x = tempo */;
};
struct DrawUniforms {
    M4 model;
    float misc[4];  // x = sem neblina
};
struct DrawCmd {
    int mesh;
    DrawUniforms u;
    bool shadow;
};
struct Frame {
    int width = 1, height = 1;
    FrameUniforms frame{};
    SkyUniforms sky{};
    std::vector<DrawCmd> draws;
    std::vector<float> hud;  // x, y, r, g, b, a por vértice
};

class Gfx {
public:
    virtual ~Gfx() = default;
    virtual int createMesh(const Mesh& m) = 0;
    virtual void destroyMesh(int id) = 0;
    virtual void render(const Frame& f) = 0;                                    // desenha e apresenta
    virtual bool capture(const Frame& f, std::vector<unsigned char>& rgb) = 0;  // de cima para baixo
    virtual const char* name() const = 0;
    SDL_Window* window = nullptr;
};

// name: auto, opengl, vulkan, d3d12 ou metal. Cria também a janela.
std::unique_ptr<Gfx> createGfx(const std::string& name, const char* title, int w, int h, bool hidden);
std::unique_ptr<Gfx> createGlGfx(const char* title, int w, int h, bool hidden);
std::unique_ptr<Gfx> createGpuGfx(const char* driver, const char* title, int w, int h, bool hidden);
