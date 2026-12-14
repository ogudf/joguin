// Modelos procedurais construídos a partir de primitivas.
#pragma once
#include "core.h"

struct Builder {
    Mesh m;
    M4 xf;
    void tri(V3 a, V3 b, V3 c, V3 col);
    void quad(V3 a, V3 b, V3 c, V3 d, V3 col) { tri(a, b, c, col); tri(a, c, d, col); }
    void box(V3 center, V3 size, V3 col);
    // Tronco de cone ao longo de um eixo (0=x, 1=y, 2=z).
    void cyl(V3 center, float r0, float r1, float len, int seg, V3 col, int axis = 1);
    void ball(V3 center, V3 radius, V3 col, int seg = 8);
    void add(const Mesh& other, const M4& t);
};

// Modelo articulado: corpo fixo + membros que balançam em torno de um pivô.
struct Limb { Mesh mesh; V3 pivot; float phase; bool arm; };
struct Rig {
    Mesh body;
    std::vector<Limb> limbs;
};

enum Species { COW, BULL, SHEEP, HORSE, PIG, DEER, SPECIES_COUNT };

Rig makePerson(Rng& r, bool driver, V3 uniform = V3());
Rig makeAnimal(Rng& r, int species);
Mesh makeLocomotive(Rng& r, V3 livery, V3 trim);
Mesh makeCar(Rng& r, V3 livery, V3 trim);
Mesh makeWheelSet();
Mesh makeTree(Rng& r, V3 leaf, bool pine);
Mesh makeHouse(Rng& r);
Mesh makeRock(Rng& r, V3 col);
Mesh makeFallenTree(Rng& r);
Mesh makeSignal(bool green);
std::string makePersonName(Rng& r);
std::string makePlaceName(Rng& r);
