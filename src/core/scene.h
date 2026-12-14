// Cena: transforma o estado do jogo em um quadro (câmera, objetos e painel).
#pragma once
#include <map>
#include "touch.h"
#include "../gfx/gfx.h"

struct Camera {
    int mode = 0;               // 0 externa, 1 cabine, 2 panorâmica
    float yaw = 0, pitch = 0;   // órbita com o mouse
    float zoom = 1;
    float footYaw = 0;          // a pé, relativo à direção da linha
};

struct Menu {
    bool open = false, help = false;
    int sel = 0;
    static constexpr int COUNT = 6;  // continuar, comandos, reiniciar, novo mapa, idioma, sair
    static float itemY(int i) { return 0.29f + i * 0.09f; }  // também usado pelo mouse
};

class Scene {
public:
    Scene(World& w, uint64_t seed, Gfx& gfx);
    ~Scene();
    Scene(const Scene&) = delete;
    TouchView touch;
    const Frame& build(const Game& g, const Camera& cam, float dt, int width, int height, const Menu* menu = nullptr);

private:
    struct RigIds { int body; std::vector<int> limbs; std::vector<Limb> info; };
    World& world;
    Gfx& gfx;
    Frame out;
    std::map<int, int> chunks;
    std::vector<RigIds> people, animals;
    RigIds driver;
    int loco, car, wheels, tree, sigRed, sigGreen, cube, marker;
    struct Puff { V3 p, v; float age; };
    std::vector<Puff> puffs;
    float puffTimer = 0, clock = 0, wheelAngle = 0;
    int W = 1, H = 1;

    RigIds uploadRig(const Rig& r);
    void add(int mesh, const M4& model, bool shadow = true, bool noFog = false);
    void addRig(const RigIds& r, const M4& model, float phase, float amp, float armRaise);
    void addWorld(const Game& g, const Camera& cam);
    M4 onTrack(float s, float length, float y);
    void rect(float x, float y, float w, float h, float r, float g, float b, float a);
    void text(float x, float y, float size, const std::string& s, V3 color);
    float textWidth(const std::string& s, float size);
    void centered(float y, float size, const std::string& s, V3 color);
    void drawHud(const Game& g);
    void drawMenu(const Menu& m);
    void circle(float cx, float cy, float r, V3 color, float alpha);
    void drawTouch(const Game& g);
};
