#include "models.h"

void Builder::tri(V3 a, V3 b, V3 c, V3 col) {
    a = xf.point(a); b = xf.point(b); c = xf.point(c);
    V3 n = normalize(cross(b - a, c - a));
    m.push_back({a, n, col});
    m.push_back({b, n, col});
    m.push_back({c, n, col});
}

void Builder::box(V3 c, V3 s, V3 col) {
    V3 h = s * 0.5f;
    V3 p[8];
    for (int i = 0; i < 8; i++)
        p[i] = c + V3(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z);
    quad(p[0], p[2], p[3], p[1], col);  // -z
    quad(p[4], p[5], p[7], p[6], col);  // +z
    quad(p[0], p[4], p[6], p[2], col);  // -x
    quad(p[1], p[3], p[7], p[5], col);  // +x
    quad(p[2], p[6], p[7], p[3], col);  // +y
    quad(p[0], p[1], p[5], p[4], col);  // -y
}

void Builder::cyl(V3 c, float r0, float r1, float len, int seg, V3 col, int axis) {
    auto at = [&](float a, float r, float h) {
        float u = std::cos(a) * r, v = std::sin(a) * r;
        if (axis == 0) return c + V3(h, u, v);
        if (axis == 1) return c + V3(v, h, u);
        return c + V3(u, v, h);
    };
    V3 bottom = at(0, 0, -len / 2), top = at(0, 0, len / 2);
    for (int i = 0; i < seg; i++) {
        float a = i * 6.2831853f / seg, b = (i + 1) * 6.2831853f / seg;
        V3 p0 = at(a, r0, -len / 2), p1 = at(b, r0, -len / 2), p2 = at(b, r1, len / 2), p3 = at(a, r1, len / 2);
        tri(p0, p1, p2, col);
        if (r1 > 0.001f) { tri(p0, p2, p3, col); tri(top, p3, p2, col); }
        tri(bottom, p1, p0, col);
    }
}

void Builder::ball(V3 c, V3 rad, V3 col, int seg) {
    auto at = [&](int i, int j) {
        float th = i * 3.14159265f / seg, ph = j * 6.2831853f / seg;
        return c + V3(std::sin(th) * std::sin(ph) * rad.x, std::cos(th) * rad.y, std::sin(th) * std::cos(ph) * rad.z);
    };
    for (int i = 0; i < seg; i++)
        for (int j = 0; j < seg; j++) {
            if (i > 0) tri(at(i, j), at(i + 1, j), at(i, j + 1), col);
            if (i < seg - 1) tri(at(i, j + 1), at(i + 1, j), at(i + 1, j + 1), col);
        }
}

void Builder::add(const Mesh& other, const M4& t) {
    M4 full = xf * t;
    for (const Vertex& v : other) m.push_back({full.point(v.p), normalize(full.dir(v.n)), v.c});
}

Rig makePerson(Rng& r, bool driver, V3 uniform) {
    static const V3 skins[] = {{0.98f, 0.82f, 0.68f}, {0.91f, 0.70f, 0.52f}, {0.76f, 0.54f, 0.36f},
                               {0.55f, 0.36f, 0.23f}, {0.36f, 0.23f, 0.15f}};
    V3 skin = skins[r.irange(0, 4)];
    V3 shirt = driver ? uniform : hsv(r.f(), r.range(0.35f, 0.85f), r.range(0.45f, 0.95f));
    V3 pants = driver ? uniform * 0.55f : hsv(r.f(), r.range(0.1f, 0.6f), r.range(0.2f, 0.55f));
    V3 hair = hsv(r.range(0.02f, 0.13f), r.range(0.2f, 0.8f), r.range(0.08f, 0.75f));
    float h = r.range(0.9f, 1.12f), w = r.range(0.85f, 1.25f);
    bool skirt = !driver && r.chance(0.3f);
    Rig rig;

    Builder b;
    b.box({0, 1.12f * h, 0}, {0.46f * w, 0.62f * h, 0.27f * w}, shirt);
    if (skirt) b.cyl({0, 0.72f * h, 0}, 0.34f * w, 0.22f * w, 0.36f * h, 8, pants);
    float headY = 1.66f * h, hr = r.range(0.17f, 0.22f);
    b.ball({0, headY, 0}, {hr, hr * r.range(1.0f, 1.25f), hr}, skin);
    for (int side = -1; side <= 1; side += 2)
        b.box({side * hr * 0.4f, headY + 0.03f, hr * 0.92f}, {0.04f, 0.04f, 0.03f}, {0.05f, 0.05f, 0.08f});
    b.box({0, headY - 0.03f, hr * 0.98f}, {0.05f, 0.08f, 0.07f}, skin * 0.9f);
    if (r.chance(driver ? 0.6f : 0.15f)) b.box({0, headY - 0.09f, hr * 0.9f}, {0.18f, 0.045f, 0.06f}, hair);  // bigode
    b.ball({0, headY + hr * 0.45f, -hr * 0.18f}, {hr * 1.07f, hr * 0.85f, hr * 1.07f}, hair);
    if (!driver && r.chance(0.3f)) b.ball({0, headY - 0.1f, -hr * 0.8f}, {hr * 0.85f, hr * 1.3f, hr * 0.5f}, hair);
    if (driver) {  // quepe de maquinista
        b.cyl({0, headY + hr * 1.12f, 0}, hr * 1.05f, hr * 1.2f, 0.13f, 10, uniform * 0.7f);
        b.box({0, headY + hr * 0.9f, hr * 1.05f}, {hr * 1.6f, 0.035f, 0.16f}, {0.08f, 0.08f, 0.1f});
        b.box({0, headY + hr * 1.15f, hr * 1.15f}, {0.07f, 0.06f, 0.02f}, {1.0f, 0.8f, 0.2f});
        for (int i = 0; i < 3; i++) b.box({0, (1.28f - i * 0.14f) * h, 0.14f * w}, {0.045f, 0.045f, 0.02f}, {1.0f, 0.8f, 0.2f});
    } else if (r.chance(0.35f)) {
        V3 hat = hsv(r.f(), 0.6f, 0.7f);
        b.cyl({0, headY + hr * 0.95f, 0}, hr * 1.6f, hr * 1.6f, 0.035f, 10, hat);
        b.cyl({0, headY + hr * 1.2f, 0}, hr, hr * 0.8f, r.range(0.1f, 0.28f), 8, hat);
    }
    if (!driver && r.chance(0.4f)) b.box({0.34f * w, 0.7f * h, 0}, {0.16f, 0.26f, 0.34f}, hsv(r.f(), 0.5f, 0.45f));  // mala
    rig.body = b.m;

    for (int side = -1; side <= 1; side += 2) {
        Builder leg;
        leg.box({0, -0.4f * h, 0}, {0.17f * w, 0.8f * h, 0.19f}, skirt ? skin : pants);
        leg.box({0, -0.8f * h + 0.05f, 0.05f}, {0.18f * w, 0.1f, 0.3f}, {0.12f, 0.09f, 0.07f});
        rig.limbs.push_back({leg.m, {side * 0.12f * w, 0.82f * h, 0}, side > 0 ? 0.f : 3.14159f, false});
        Builder arm;
        arm.box({0, -0.24f, 0}, {0.12f, 0.5f * h, 0.13f}, shirt);
        arm.ball({0, -0.55f * h, 0}, {0.07f, 0.08f, 0.07f}, skin, 6);
        rig.limbs.push_back({arm.m, {side * (0.23f * w + 0.07f), 1.38f * h, 0}, side > 0 ? 3.14159f : 0.f, true});
    }
    return rig;
}

Rig makeAnimal(Rng& r, int sp) {
    V3 base, spot;
    float len = 1.6f, hei = 0.8f, wid = 0.7f, legL = 0.7f, neck = 0.3f;
    switch (sp) {
        case COW:  base = hsv(0.08f, r.range(0.0f, 0.3f), r.range(0.85f, 0.98f)); spot = hsv(r.range(0.02f, 0.09f), r.range(0.2f, 0.7f), r.range(0.1f, 0.45f)); break;
        case BULL: base = hsv(r.range(0.0f, 0.07f), r.range(0.4f, 0.8f), r.range(0.12f, 0.35f)); spot = base * 0.7f; wid = 0.8f; hei = 0.9f; break;
        case SHEEP: base = V3(1, 1, 1) * r.range(0.75f, 0.96f); spot = V3(1, 1, 1) * r.range(0.12f, 0.3f); len = 1.1f; hei = 0.7f; legL = 0.45f; wid = 0.65f; break;
        case HORSE: base = hsv(r.range(0.03f, 0.1f), r.range(0.1f, 0.8f), r.range(0.2f, 0.8f)); spot = base * 0.4f; legL = 1.05f; neck = 0.75f; wid = 0.55f; break;
        case PIG:  base = hsv(r.range(-0.01f, 0.05f), r.range(0.25f, 0.5f), r.range(0.7f, 0.98f)); spot = base * 0.75f; len = 1.1f; hei = 0.65f; legL = 0.3f; neck = 0.05f; break;
        default:   base = hsv(r.range(0.05f, 0.09f), r.range(0.5f, 0.7f), r.range(0.45f, 0.65f)); spot = {0.95f, 0.92f, 0.85f}; len = 1.25f; hei = 0.6f; wid = 0.45f; legL = 0.9f; neck = 0.55f; break;
    }
    float k = r.range(0.85f, 1.15f);
    len *= k; hei *= k; wid *= k; legL *= k; neck *= k;
    Rig rig;
    Builder b;
    float cy = legL + hei * 0.45f;
    if (sp == SHEEP) {
        b.ball({0, cy, 0}, {wid * 0.6f, hei * 0.6f, len * 0.55f}, base);
        for (int i = 0; i < 14; i++)
            b.ball({r.range(-0.3f, 0.3f) * wid, cy + r.range(0.1f, 0.4f) * hei, r.range(-0.42f, 0.42f) * len},
                   V3(1, 1, 1) * r.range(0.15f, 0.24f), base * r.range(0.93f, 1.04f), 6);
    } else {
        b.ball({0, cy, 0}, {wid * 0.58f, hei * 0.55f, len * 0.58f}, base);
        int spots = sp == COW ? r.irange(4, 9) : sp == PIG ? r.irange(0, 3) : sp == DEER ? 8 : r.irange(0, 2);
        for (int i = 0; i < spots; i++) {
            float a = r.range(-1.6f, 1.6f), z = r.range(-0.35f, 0.35f) * len;
            float rad = sp == DEER ? 0.06f : r.range(0.12f, 0.28f);
            float fall = std::sqrt(1 - std::pow(z / (len * 0.58f), 2.0f));
            b.ball({std::sin(a) * wid * 0.53f * fall, cy + std::cos(a) * hei * 0.5f * fall, z}, {rad, rad * 0.8f, rad}, spot, 6);
        }
    }
    V3 head = {0, cy + hei * 0.2f + neck, len * 0.62f + neck * 0.3f};
    V3 headCol = sp == SHEEP ? spot : base;
    if (neck > 0.2f)
        for (int i = 0; i < 4; i++)
            b.ball(mixv({0, cy + hei * 0.1f, len * 0.4f}, head, i / 4.0f), {0.19f, 0.22f, 0.2f}, sp == SHEEP ? base : headCol, 6);
    b.ball(head, {0.22f, 0.24f, 0.28f}, headCol);
    V3 muzzle = head + V3(0, -0.09f, 0.25f);
    b.ball(muzzle, {0.14f, 0.13f, 0.17f}, sp == COW || sp == BULL ? V3(0.9f, 0.65f, 0.6f) : headCol * 0.85f, 6);
    for (int side = -1; side <= 1; side += 2) {
        b.box(head + V3(side * 0.17f, 0.07f, 0.17f), {0.05f, 0.06f, 0.05f}, sp == BULL ? V3(0.9f, 0.1f, 0.05f) : V3(0.03f, 0.03f, 0.03f));
        b.box(head + V3(side * 0.25f, 0.15f, -0.06f), {0.18f, 0.09f, 0.05f}, headCol * 0.8f);
        if (sp == BULL || sp == COW)
            b.cyl(head + V3(side * 0.18f, 0.3f, 0), 0.055f, 0.0f, sp == BULL ? 0.42f : 0.2f, 6, {0.92f, 0.88f, 0.72f});
        if (sp == DEER)
            for (int i = 0; i < 3; i++)
                b.box(head + V3(side * (0.12f + i * 0.09f), 0.34f + i * 0.13f, -0.04f), {0.04f, 0.26f, 0.04f}, {0.5f, 0.35f, 0.2f});
    }
    if (sp == HORSE)
        for (int i = 0; i < 6; i++)
            b.box(mixv({0, cy + hei * 0.45f, len * 0.35f}, head + V3(0, 0.2f, -0.1f), i / 5.0f), {0.07f, 0.24f, 0.16f}, spot);
    b.box({0, cy + hei * 0.05f, -len * 0.62f}, {0.08f, sp == PIG || sp == DEER ? 0.14f : hei * 0.75f, 0.09f}, sp == HORSE ? spot : headCol * 0.7f);
    rig.body = b.m;
    for (int i = 0; i < 4; i++) {
        Builder leg;
        V3 col = sp == SHEEP ? spot : base * 0.9f;
        leg.cyl({0, -legL * 0.55f, 0}, 0.075f, 0.11f, legL * 1.05f, 6, col);
        leg.box({0, -legL - 0.02f, 0.02f}, {0.17f, 0.12f, 0.19f}, {0.15f, 0.1f, 0.08f});
        float sx = i & 1 ? 1.f : -1.f, sz = i & 2 ? 1.f : -1.f;
        rig.limbs.push_back({leg.m, {sx * wid * 0.33f, legL + 0.08f, sz * len * 0.36f}, (i == 0 || i == 3) ? 0.f : 3.14159f, false});
    }
    return rig;
}

Mesh makeLocomotive(Rng& r, V3 livery, V3 trim) {
    Builder b;
    V3 dark(0.1f, 0.1f, 0.12f), glass(0.55f, 0.75f, 0.9f), gold(0.95f, 0.75f, 0.25f);
    float boiler = r.range(1.0f, 1.2f);
    // A locomotiva ocupa z de -12 (engate) a 0 (para-choque).
    b.box({0, 1.0f, -6}, {2.6f, 0.45f, 11.6f}, dark);
    b.cyl({0, 2.25f, -4.2f}, boiler, boiler, 6.4f, 14, livery, 2);
    b.cyl({0, 2.25f, -0.9f}, boiler * 1.03f, boiler * 1.03f, 0.5f, 14, dark, 2);
    b.cyl({0, 2.25f, -0.6f}, boiler * 0.45f, boiler * 0.3f, 0.2f, 12, gold, 2);
    int bands = r.irange(2, 5);
    for (int i = 0; i < bands; i++)
        b.cyl({0, 2.25f, -1.8f - i * 5.0f / bands}, boiler * 1.04f, boiler * 1.04f, 0.14f, 14, trim, 2);
    float ch = r.range(0.8f, 1.5f);
    b.cyl({0, 2.25f + boiler + ch / 2 - 0.15f, -1.9f}, 0.28f, r.range(0.3f, 0.55f), ch, 10, dark);
    b.ball({0, 2.25f + boiler, -4.0f}, {0.45f, 0.5f, 0.55f}, gold);
    if (r.chance(0.6f)) b.ball({0, 2.25f + boiler, -5.6f}, {0.35f, 0.42f, 0.4f}, trim);
    // cabine
    b.box({0, 2.0f, -9.6f}, {2.8f, 1.5f, 3.8f}, livery);
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            b.box({sx * 1.32f, 3.35f, -9.6f + sz * 1.82f}, {0.18f, 1.3f, 0.18f}, livery);
    for (int sx = -1; sx <= 1; sx += 2) {
        b.box({sx * 1.38f, 2.9f, -9.6f}, {0.08f, 0.1f, 3.6f}, gold);
        b.box({sx * 1.42f, 2.6f, -9.6f}, {0.06f, 0.14f, 3.8f}, trim);
        b.box({sx * 0.75f, 3.45f, -7.72f}, {0.8f, 0.6f, 0.06f}, glass);
    }
    b.box({0, 3.3f, -11.45f}, {2.5f, 1.3f, 0.1f}, livery);
    b.box({0, 4.15f, -9.6f}, {3.1f, 0.25f, 4.4f}, trim);
    b.box({0, 4.33f, -9.6f}, {2.2f, 0.16f, 3.8f}, trim * 0.85f);
    // farol e limpa-trilhos
    b.box({0, 3.15f + boiler - 1.0f, -0.75f}, {0.42f, 0.42f, 0.4f}, dark);
    b.box({0, 3.15f + boiler - 1.0f, -0.53f}, {0.3f, 0.3f, 0.05f}, {1.0f, 0.97f, 0.7f});
    b.box({0, 1.0f, -0.15f}, {2.7f, 0.35f, 0.3f}, trim);
    for (int i = -5; i <= 5; i++)
        b.box({i * 0.23f, 0.55f, -0.1f - std::abs(i) * 0.08f}, {0.09f, 0.7f, 0.12f}, trim);
    return b.m;
}

Mesh makeCar(Rng& r, V3 livery, V3 trim) {
    Builder b;
    V3 dark(0.1f, 0.1f, 0.12f), glass(0.55f, 0.75f, 0.9f);
    // z de -11 a 0
    b.box({0, 1.0f, -5.5f}, {2.6f, 0.35f, 11}, dark);
    b.box({0, 1.75f, -5.5f}, {2.85f, 1.2f, 10.8f}, livery);
    b.box({0, 3.65f, -5.5f}, {2.85f, 0.5f, 10.8f}, livery);
    int win = r.irange(5, 8);
    for (int sx = -1; sx <= 1; sx += 2) {
        b.box({sx * 1.3f, 2.9f, -5.5f}, {0.08f, 1.1f, 10.6f}, glass * 0.8f);
        for (int i = 0; i <= win; i++)
            b.box({sx * 1.38f, 2.9f, -0.4f - i * 10.2f / win}, {0.12f, 1.15f, 0.34f}, livery);
        b.box({sx * 1.45f, 2.3f, -5.5f}, {0.04f, 0.16f, 10.8f}, trim);
        b.box({sx * 1.45f, 1.75f, -1.5f}, {0.05f, 1.2f, 0.9f}, trim * 0.7f);  // porta
        b.box({sx * 1.45f, 1.75f, -9.5f}, {0.05f, 1.2f, 0.9f}, trim * 0.7f);
    }
    b.cyl({0, 3.9f, -5.5f}, 0.75f, 0.75f, 10.9f, 10, trim * 0.9f, 2);
    b.box({0, 1.0f, 0.5f}, {0.25f, 0.2f, 1.0f}, dark);  // engate
    return b.m;
}

Mesh makeWheelSet() {
    Builder b;
    V3 dark(0.16f, 0.15f, 0.15f), rim(0.6f, 0.6f, 0.62f);
    for (int sx = -1; sx <= 1; sx += 2) {
        b.cyl({sx * 0.8f, 0, 0}, 0.5f, 0.5f, 0.18f, 14, dark, 0);
        b.cyl({sx * 0.92f, 0, 0}, 0.13f, 0.13f, 0.1f, 8, rim, 0);
        b.box({sx * 0.91f, 0, 0}, {0.03f, 0.82f, 0.08f}, rim * 0.7f);
        b.box({sx * 0.91f, 0, 0}, {0.03f, 0.08f, 0.82f}, rim * 0.7f);
    }
    b.cyl({0, 0, 0}, 0.08f, 0.08f, 1.6f, 6, dark, 0);
    return b.m;
}

Mesh makeTree(Rng& r, V3 leaf, bool pine) {
    Builder b;
    V3 wood = hsv(0.07f, r.range(0.4f, 0.7f), r.range(0.22f, 0.4f));
    float h = r.range(1.6f, 3.2f);
    b.cyl({0, h / 2, 0}, 0.28f, 0.17f, h + 0.3f, 5, wood);
    if (pine) {
        int tiers = r.irange(2, 4);
        for (int i = 0; i < tiers; i++)
            b.cyl({0, h + 0.3f + i * 1.0f, 0}, 1.8f - i * 1.1f / tiers, 0.0f, 2.0f, 7, leaf * (0.8f + 0.07f * i));
    } else {
        int n = r.irange(1, 4);
        for (int i = 0; i < n; i++)
            b.ball({r.range(-0.7f, 0.7f), h + r.range(0.4f, 1.5f), r.range(-0.7f, 0.7f)},
                   V3(1, r.range(0.8f, 1.2f), 1) * r.range(0.9f, 1.6f), leaf * r.range(0.85f, 1.1f), 6);
    }
    return b.m;
}

Mesh makeHouse(Rng& r) {
    Builder b;
    V3 wall = hsv(r.f(), r.range(0.1f, 0.5f), r.range(0.75f, 0.97f));
    V3 roof = hsv(r.range(-0.03f, 0.08f), r.range(0.5f, 0.8f), r.range(0.35f, 0.7f));
    float w = r.range(4, 8), d = r.range(4, 9), h = r.range(2.6f, 4.8f), rh = r.range(1.2f, 2.8f);
    b.box({0, h / 2 - 0.5f, 0}, {w, h + 1.0f, d}, wall);
    float x = w / 2 + 0.3f, z = d / 2 + 0.3f;
    b.quad({-x, h, -z}, {-x, h, z}, {0, h + rh, z}, {0, h + rh, -z}, roof);
    b.quad({x, h, z}, {x, h, -z}, {0, h + rh, -z}, {0, h + rh, z}, roof);
    b.tri({-x, h, z}, {x, h, z}, {0, h + rh, z}, wall * 0.9f);
    b.tri({x, h, -z}, {-x, h, -z}, {0, h + rh, -z}, wall * 0.9f);
    b.box({0, 1.0f, d / 2 + 0.02f}, {1.0f, 2.0f, 0.08f}, roof * 0.6f);
    V3 glass(0.95f, 0.9f, 0.55f);
    for (int sx = -1; sx <= 1; sx += 2) {
        b.box({sx * w * 0.3f, h * 0.55f, d / 2 + 0.02f}, {0.9f, 0.9f, 0.08f}, glass);
        b.box({sx * (w / 2 + 0.02f), h * 0.55f, 0}, {0.08f, 0.9f, 1.2f}, glass);
    }
    b.box({w * 0.25f, h + rh * 0.8f, -d * 0.2f}, {0.6f, 1.4f, 0.6f}, roof * 0.7f);
    return b.m;
}

Mesh makeRock(Rng& r, V3 col) {
    Builder b;
    b.ball({0, 0.1f, 0}, {r.range(0.4f, 1.6f), r.range(0.3f, 1.1f), r.range(0.4f, 1.6f)}, col * r.range(0.8f, 1.15f), 5);
    return b.m;
}

Mesh makeFallenTree(Rng& r) {
    Builder b;
    V3 wood = hsv(0.07f, 0.6f, r.range(0.25f, 0.4f));
    b.cyl({0, 0.55f, 0}, 0.45f, 0.32f, 7.5f, 9, wood, 0);
    b.cyl({-3.76f, 0.55f, 0}, 0.4f, 0.4f, 0.05f, 9, {0.8f, 0.65f, 0.42f}, 0);
    for (int i = 0; i < 9; i++)
        b.ball({r.range(1.5f, 4.2f), r.range(0.4f, 1.5f), r.range(-1.0f, 1.0f)}, V3(1, 0.8f, 1) * r.range(0.35f, 0.75f),
               hsv(r.range(0.2f, 0.34f), 0.6f, r.range(0.35f, 0.55f)), 6);
    return b.m;
}

Mesh makeSignal(bool green) {
    Builder b;
    V3 dark(0.12f, 0.12f, 0.13f);
    b.cyl({0, 2.6f, 0}, 0.12f, 0.1f, 5.2f, 8, dark);
    b.box({0, 5.4f, 0}, {0.7f, 1.5f, 0.45f}, dark);
    V3 red = green ? V3(0.25f, 0.03f, 0.03f) : V3(3.0f, 0.1f, 0.05f);
    V3 grn = green ? V3(0.1f, 3.0f, 0.3f) : V3(0.03f, 0.2f, 0.05f);
    b.ball({0, 5.75f, -0.24f}, {0.25f, 0.25f, 0.1f}, red);
    b.ball({0, 5.05f, -0.24f}, {0.25f, 0.25f, 0.1f}, grn);
    return b.m;
}

static std::string syllables(Rng& r, int n) {
    static const char* c[] = {"b", "c", "d", "f", "g", "j", "l", "m", "n", "p", "r", "s", "t", "v", "br", "tr", "pr"};
    static const char* v[] = {"a", "a", "e", "i", "o", "o", "u"};
    std::string s;
    for (int i = 0; i < n; i++) {
        s += c[r.irange(0, i ? 13 : 16)];
        s += v[r.irange(0, 6)];
        if (i + 1 < n && r.chance(0.2f)) s += r.chance(0.5f) ? "r" : "n";
    }
    s[0] = (char)std::toupper(s[0]);
    return s;
}

std::string makePersonName(Rng& r) {
    std::string a = syllables(r, r.irange(2, 3));
    static const char* suf[] = {"", "s", "es", "ira", "eiro", "inho"};
    return a + " " + syllables(r, 2) + suf[r.irange(0, 5)];
}

std::string makePlaceName(Rng& r) {
    static const char* pre[] = {"Vila ", "Porto ", "Santa ", "Nova ", "Alto ", "", "", "", "Serra de ", "Campo "};
    static const char* suf[] = {"", "", "polis", "lândia", "ópolis", "ba", "tinga", "guaçu", "mirim", " do Sul", " Velho"};
    std::string a = pre[r.irange(0, 9)], b = syllables(r, r.irange(2, 3)), c = suf[r.irange(0, 10)];
    if (!c.empty() && c[0] != ' ' && b.size() > 2 && std::string("aeiou").find(b.back()) != std::string::npos &&
        (c[0] == 'p' || (unsigned char)c[0] >= 0x80))
        { if ((unsigned char)c[0] >= 0x80) b.pop_back(); }
    return a + b + c;
}
