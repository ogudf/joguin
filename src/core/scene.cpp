#include "scene.h"
#include "font.h"

static void set(float* d, V3 v, float a = 0) { d[0] = v.x; d[1] = v.y; d[2] = v.z; d[3] = a; }

Scene::RigIds Scene::uploadRig(const Rig& r) {
    RigIds g;
    g.body = gfx.createMesh(r.body);
    for (const Limb& l : r.limbs) g.limbs.push_back(gfx.createMesh(l.mesh));
    g.info = r.limbs;
    return g;
}

Scene::Scene(World& w, uint64_t seed, Gfx& gfx) : world(w), gfx(gfx) {
    Rng r(seed, 20);
    for (int i = 0; i < 24; i++) people.push_back(uploadRig(makePerson(r, false)));
    for (int sp = 0; sp < SPECIES_COUNT; sp++)
        for (int i = 0; i < 4; i++) animals.push_back(uploadRig(makeAnimal(r, sp)));
    V3 livery = hsv(r.f(), r.range(0.55f, 0.85f), r.range(0.35f, 0.75f));
    V3 trim = r.chance(0.5f) ? V3(0.93f, 0.76f, 0.3f) : hsv(r.f(), 0.55f, 0.9f);
    Rng dr(seed, 21);
    driver = uploadRig(makePerson(dr, true, hsv(dr.range(0.55f, 0.68f), dr.range(0.4f, 0.8f), dr.range(0.3f, 0.6f))));
    loco = gfx.createMesh(makeLocomotive(r, livery, trim));
    car = gfx.createMesh(makeCar(r, mixv(livery, hsv(r.f(), 0.5f, 0.8f), 0.3f), trim));
    wheels = gfx.createMesh(makeWheelSet());
    tree = gfx.createMesh(makeFallenTree(r));
    sigRed = gfx.createMesh(makeSignal(false));
    sigGreen = gfx.createMesh(makeSignal(true));
    Builder c;
    c.box({0, 0, 0}, {1, 1, 1}, {0.92f, 0.94f, 0.96f});
    cube = gfx.createMesh(c.m);
    Builder mk;
    mk.cyl({0, 0, 0}, 0.0f, 0.55f, 1.0f, 8, {2.0f, 1.6f, 0.1f});
    mk.cyl({0, 0.75f, 0}, 0.2f, 0.2f, 0.5f, 8, {2.0f, 1.6f, 0.1f});
    marker = gfx.createMesh(mk.m);
}

Scene::~Scene() {
    for (auto& c : chunks) gfx.destroyMesh(c.second);
    people.insert(people.end(), animals.begin(), animals.end());
    people.push_back(driver);
    for (RigIds& r : people) {
        gfx.destroyMesh(r.body);
        for (int m : r.limbs) gfx.destroyMesh(m);
    }
    for (int m : {loco, car, wheels, tree, sigRed, sigGreen, cube, marker}) gfx.destroyMesh(m);
}

void Scene::add(int mesh, const M4& model, bool shadow, bool noFog) {
    out.draws.push_back({mesh, {model, {noFog ? 1.f : 0.f, 0, 0, 0}}, shadow});
}

void Scene::addRig(const RigIds& r, const M4& model, float phase, float amp, float armRaise) {
    add(r.body, model);
    for (size_t i = 0; i < r.limbs.size(); i++) {
        const Limb& l = r.info[i];
        float a = std::sin(phase + l.phase) * amp;
        if (l.arm && armRaise > 0) a = -2.6f + std::sin(clock * 18 + l.phase) * 0.45f;
        add(r.limbs[i], model * M4::translate(l.pivot) * M4::rotX(a));
    }
}

// Posiciona um veículo cuja frente está em s e a traseira em s - length.
M4 Scene::onTrack(float s, float length, float y) {
    TrackPoint a = world.at(s), b = world.at(s - length);
    V3 d = normalize(a.pos - b.pos);
    return M4::translate(a.pos + V3(0, y, 0)) * M4::rotY(std::atan2(d.x, d.z)) * M4::rotX(-std::asin(d.y));
}

void Scene::addWorld(const Game& g, const Camera& cam) {
    M4 id;
    for (auto& c : chunks) add(c.second, id);

    M4 lm = onTrack(g.front, Game::LOCO, 0);
    add(loco, lm);
    for (float z : {-1.8f, -4.0f, -6.2f, -9.6f}) add(wheels, lm * M4::translate({0, 0.66f, z}) * M4::rotX(wheelAngle));
    for (int c = 0; c < g.cars; c++) {
        M4 m = onTrack(g.front - Game::LOCO - c * Game::CAR, 11, 0);
        add(car, m);
        for (float z : {-1.6f, -3.0f, -8.0f, -9.4f}) add(wheels, m * M4::translate({0, 0.66f, z}) * M4::rotX(wheelAngle));
    }

    // maquinista
    if (!g.onFoot) {
        if (cam.mode != 1) addRig(driver, lm * M4::translate({-0.75f, 1.85f, -9.0f}), 0, 0, 0);
    } else {
        V3 w = world.toWorld(g.footS, g.footD, world.walkY(g.footS, g.footD));
        addRig(driver, M4::translate(w) * M4::rotY(g.footHeading), g.footWalk * 2.6f, g.footWalk > 0 ? 0.6f : 0, g.shout);
    }

    for (const Animal& a : g.animals) {
        V3 w = world.toWorld(a.s, a.d, world.walkY(a.s, a.d));
        float amp = a.fleeing || a.charging ? 0.8f : 0.2f;
        addRig(animals[a.species * 4 + a.look], M4::translate(w) * M4::rotY(a.heading), a.walk * 3.5f, amp, 0);
    }

    // passageiros da plataforma
    if (std::fabs(world.station(g.nextStation).s - g.front) < 600)
        for (const Passenger& q : g.passengers) {
            if (q.done) continue;
            V3 w = world.toWorld(q.s, q.d, world.trackY(q.s) + (q.d > 1.9f ? 0.85f : 1.0f));
            bool moving = g.doorsOpen && q.wait <= 0;
            float heading = moving ? q.heading : world.at(q.s).heading + 1.5708f;
            addRig(people[q.look], M4::translate(w) * M4::rotY(heading), q.walk * 3, moving ? 0.6f : 0, 0);
        }

    if (g.hazard == Hazard::Tree) {
        TrackPoint t = world.at(g.hazardS);
        add(tree, M4::translate(t.pos + V3(0, 0.1f, 0)) * M4::rotY(t.heading + 0.12f));
    }
    if (g.hazard == Hazard::Signal) {
        TrackPoint t = world.at(g.hazardS);
        add(g.signalGreen ? sigGreen : sigRed, M4::translate(t.pos + t.right * 2.9f) * M4::rotY(t.heading));
    }
    if (g.hazard == Hazard::Brakes) {
        float s = g.hazardS < 0 ? g.front + g.hazardS : g.hazardS;
        add(marker, M4::translate(world.toWorld(s, -1.9f, world.trackY(s) + 5.3f + std::sin(clock * 4) * 0.25f)));
    }
}

const Frame& Scene::build(const Game& g, const Camera& cam, float dt, int width, int height, const Menu* menu) {
    W = out.width = width; H = out.height = height;
    out.draws.clear();
    out.hud.clear();
    clock += dt;
    wheelAngle = std::fmod(wheelAngle + g.speed * dt / 0.5f, 6.2831853f);
    const Theme& th = world.theme;

    // carrega o cenário ao redor do trem
    float focus = g.onFoot ? g.footS : g.front;
    int lo = (int)std::floor((std::min(focus, g.tail()) - 200) / World::CHUNK);
    int hi = (int)std::floor((std::max(focus, g.front) + 1100) / World::CHUNK);
    for (auto it = chunks.begin(); it != chunks.end();) {
        if (it->first < lo || it->first > hi) {
            gfx.destroyMesh(it->second);
            it = chunks.erase(it);
        } else ++it;
    }
    int budget = chunks.empty() ? 1000 : 2;
    for (int i = lo; i <= hi && budget > 0; i++)
        if (!chunks.count(i)) { chunks[i] = gfx.createMesh(world.buildChunk(i)); budget--; }

    // câmera
    V3 eye, look;
    float fov = 1.05f;
    if (g.onFoot) {
        float y = world.trackY(g.footS);
        y = std::max(world.walkY(g.footS, g.footD), y - 12.0f);
        V3 base = world.toWorld(g.footS, g.footD, y);
        float a = world.at(g.footS).heading - cam.footYaw;
        V3 f(std::sin(a), 0, std::cos(a));
        eye = base - f * (7.5f * cam.zoom) + V3(0, 5.4f * cam.zoom + cam.pitch * 6, 0);
        look = base + f * 4 + V3(0, 0.9f, 0);
    } else if (cam.mode == 1) {
        M4 lm = onTrack(g.front, Game::LOCO, 0);
        eye = lm.point({-2.5f, 4.5f, -7.6f});
        float a = world.at(g.front).heading - cam.yaw;
        look = eye + V3(std::sin(a) * 20, -2.2f - cam.pitch * 14 + world.slope(g.front) * 20, std::cos(a) * 20);
        fov = 1.2f;
    } else if (g.doorsOpen && cam.mode == 0) {
        // na parada, mostra a plataforma e o embarque
        float y = world.trackY(g.front);
        eye = world.toWorld(g.front + 3, 5.0f + cam.pitch * 4, y + 4.1f * cam.zoom);
        look = world.toWorld(g.front - 24, 2.8f - cam.yaw * 8, y + 1.3f);
    } else {
        TrackPoint t = world.at(g.front - 7);
        float dist = (cam.mode == 2 ? 70.0f : 25.0f) * cam.zoom;
        float a = t.heading - cam.yaw + (cam.mode == 2 ? 1.25f : 0.42f);
        float el = clampf((cam.mode == 2 ? 0.45f : 0.33f) + cam.pitch, 0.03f, 1.45f);
        look = t.pos + t.fwd * 9 + V3(0, 2.0f, 0);
        eye = look - V3(std::sin(a) * std::cos(el), -std::sin(el), std::cos(a) * std::cos(el)) * dist;
    }
    {  // a câmera nunca entra no paredão nem no chão
        float ref = g.onFoot ? g.footS : g.front - 7;
        TrackPoint t = world.at(ref);
        V3 rel = eye - t.pos;
        float es = ref + dot(rel, t.fwd), ed = dot(rel, t.right);
        eye.y = std::max(eye.y, world.walkY(es, ed) + 1.6f);
    }
    fov += std::fabs(g.speed) * 0.004f;  // sensação de velocidade
    if (g.shake > 0)
        eye = eye + V3(std::sin(clock * 47), std::sin(clock * 61), std::sin(clock * 53)) * (g.shake * 0.25f);

    float gloom = std::max(g.rain * 0.55f, g.fog * 0.35f);
    V3 sun = th.sun * (1 - gloom);
    V3 horizon = mixv(th.horizon, V3(0.55f, 0.58f, 0.63f) * th.dayLight, std::max(g.rain, g.fog) * 0.85f);
    V3 sky = mixv(th.sky, V3(0.36f, 0.4f, 0.47f) * th.dayLight, gloom * 1.4f);

    V3 fwd = normalize(look - eye), right = normalize(cross(fwd, {0, 1, 0})), up = cross(right, fwd);
    float asp = (float)W / H, tf = std::tan(fov / 2);
    SkyUniforms& k = out.sky;
    set(k.fwd, fwd); set(k.right, right * (tf * asp)); set(k.up, up * tf);
    set(k.sunDir, th.sunDir); set(k.sun, th.sun);
    set(k.sky, sky, th.dayLight < 0.5f ? 1.f : 0.f);
    set(k.horizon, horizon, std::max(g.rain, g.fog));
    set(k.misc, {clock, 0, 0});

    V3 center = eye + fwd * 35;
    M4 lm = onTrack(g.front, Game::LOCO, 0);
    FrameUniforms& f = out.frame;
    f.vp = M4::perspective(fov, asp, 0.3f, 2000) * M4::lookAt(eye, look, {0, 1, 0});
    f.lightVP = M4::ortho(-75, 75, -75, 75, 1, 420) * M4::lookAt(center + th.sunDir * 200, center, {0, 1, 0});
    set(f.sunDir, th.sunDir); set(f.sun, sun); set(f.sky, sky);
    set(f.fog, horizon, 0.0013f + g.rain * 0.0016f + g.fog * 0.0065f);
    set(f.eye, eye, g.rain);
    set(f.lampPos, lm.point({0, 3.3f, 0}), th.dayLight < 0.8f ? (0.85f - th.dayLight) * 2 : 0);
    set(f.lampDir, normalize(lm.dir({0, -0.06f, 1})));

    addWorld(g, cam);

    // fumaça da chaminé
    puffTimer -= dt;
    if (puffTimer <= 0 && g.state != State::GameOver) {
        puffTimer = 0.22f / (1 + std::fabs(g.speed) * 0.12f);
        puffs.push_back({lm.point({0, 4.6f, -1.9f}), {std::sin(clock * 9) * 0.4f, 2.4f, std::cos(clock * 7) * 0.4f}, 0});
    }
    for (Puff& q : puffs) {
        q.age += dt;
        q.p = q.p + q.v * dt;
        q.v = q.v * (1 - dt * 0.4f);
        float s = (0.3f + q.age * 0.5f) * std::max(0.0f, 1 - q.age / 3.0f) * 1.2f;
        if (cam.mode != 1 || g.onFoot)
            add(cube, M4::translate(q.p) * M4::rotY(q.age * 2) * M4::rotZ(q.age * 1.3f) * M4::scale({s, s, s}), false);
    }
    puffs.erase(std::remove_if(puffs.begin(), puffs.end(), [](const Puff& q) { return q.age > 3; }), puffs.end());

    // chuva
    for (int i = 0, n = (int)(700 * g.rain); i < n; i++) {
        float x = hash2(5, i, 0) * 40 - 20, z = hash2(5, i, 1) * 40 - 20;
        float y = std::fmod(hash2(5, i, 2) * 18 - clock * 22, 18.0f) + 18 - 8;
        add(cube, M4::translate(eye + fwd * 16 + V3(x, y - 2, z)) * M4::scale({0.015f, 0.55f, 0.015f}), false, true);
    }
    drawHud(g);
    if (touch.show && !(menu && menu->open)) drawTouch(g);
    if (menu && menu->open) drawMenu(*menu);
    return out;
}

void Scene::rect(float x, float y, float w, float h, float r, float g, float b, float a) {
    float px[6] = {x, x + w, x + w, x, x + w, x}, py[6] = {y, y, y + h, y, y + h, y + h};
    for (int i = 0; i < 6; i++) out.hud.insert(out.hud.end(), {px[i], py[i], r, g, b, a});
}

// Decodifica UTF-8 (acentos do português) em letra base + sinal.
static void decode(const std::string& s, size_t& i, char& base, int& accent) {
    unsigned char c = s[i++];
    base = (char)c;
    accent = 0;
    if (c == 0xC2 && i < s.size()) {  // ¿ e ¡ são ? e ! de cabeça para baixo
        base = (unsigned char)s[i++] == 0xBF ? '?' : '!';
        accent = 6;
        return;
    }
    if (c != 0xC3 || i >= s.size()) return;
    unsigned char d = s[i++];
    bool upper = d < 0xA0;
    switch (upper ? d + 0x20 : d) {
        case 0xA0: base = 'a'; accent = 2; break;
        case 0xA1: base = 'a'; accent = 1; break;
        case 0xA2: base = 'a'; accent = 3; break;
        case 0xA3: base = 'a'; accent = 4; break;
        case 0xA7: base = 'c'; accent = 5; break;
        case 0xA9: base = 'e'; accent = 1; break;
        case 0xAA: base = 'e'; accent = 3; break;
        case 0xAD: base = 'i'; accent = 1; break;
        case 0xB1: base = 'n'; accent = 4; break;
        case 0xB3: base = 'o'; accent = 1; break;
        case 0xB4: base = 'o'; accent = 3; break;
        case 0xB5: base = 'o'; accent = 4; break;
        case 0xBA: base = 'u'; accent = 1; break;
        default: base = '?';
    }
    if (upper) base = (char)std::toupper(base);
}

float Scene::textWidth(const std::string& s, float size) {
    int n = 0;
    for (size_t i = 0; i < s.size(); n++) { char b; int a; decode(s, i, b, a); }
    return n * 6 * size;
}

void Scene::text(float x, float y, float size, const std::string& s, V3 col) {
    for (int pass = 0; pass < 2; pass++) {
        float cx = x + (pass ? 0 : size * 0.8f), oy = y + (pass ? 0 : size * 0.8f);
        V3 c = pass ? col : V3(0, 0, 0);
        float alpha = pass ? 1.0f : 0.75f;
        auto px = [&](int gx, int gy) { rect(cx + gx * size, oy + gy * size, size, size, c.x, c.y, c.z, alpha); };
        for (size_t i = 0; i < s.size();) {
            char ch; int acc;
            decode(s, i, ch, acc);
            if (ch < 32 || ch > 126) ch = '?';
            for (int gx = 0; gx < 5; gx++)
                for (int gy = 0; gy < 7; gy++)
                    if (FONT5X7[ch - 32][gx] >> (acc == 6 ? 6 - gy : gy) & 1) {
                        if (ch == 'i' && acc && gy == 0) continue;
                        px(gx, gy);
                    }
            int top = std::isupper((unsigned char)ch) ? -2 : 0;
            if (acc == 1) { px(3, top); px(2, top + 1); }
            if (acc == 2) { px(1, top); px(2, top + 1); }
            if (acc == 3) { px(2, top); px(1, top + 1); px(3, top + 1); }
            if (acc == 4) { px(1, top + 1); px(2, top); px(3, top + 1); px(4, top); }
            if (acc == 5) { px(2, 7); px(1, 8); }
            cx += 6 * size;
        }
    }
}

void Scene::centered(float y, float size, const std::string& s, V3 col) {
    float w = textWidth(s, size);
    if (w > W - 20) { size *= (W - 20) / w; w = W - 20; }
    text((W - w) / 2, y, size, s, col);
}

void Scene::drawHud(const Game& g) {
    float u = std::max(1.0f, H / 360.0f);  // unidade: 1 px numa tela de 360 linhas
    V3 white(1, 1, 1), yellow(1, 0.85f, 0.3f), red(1, 0.35f, 0.3f), green(0.45f, 1, 0.55f), gray(0.75f, 0.78f, 0.82f);
    const Theme& th = world.theme;
    float s = u * 1.0f;

    if (g.state == State::Title) {
        rect(0, 0, (float)W, (float)H, 0, 0, 0.05f, 0.45f);
        centered(H * 0.07f, u * 5, tr(S_TITLE), yellow);
        char buf[96];
        std::snprintf(buf, sizeof buf, "seed %016llx", (unsigned long long)world.seed);
        centered(H * 0.20f, s, buf, gray);
        centered(H * 0.25f, s * 1.5f, trf(S_DRIVER, g.driverName.c_str()), white);
        centered(H * 0.31f, s, trf(S_REGION, tr(S_BIOME0 + th.biome), tr(S_PERIOD0 + th.period)), gray);
        centered(H * 0.36f, s, trf(S_TRAIN, (int)(g.maxSpeed * 3.6f), (int)(g.power * 100), (int)(g.brakeForce * 100)), gray);
        for (int i = 0; i < 4; i++) {
            bool on = i == g.difficulty;
            std::string name = std::to_string(i + 1) + "  " + tr(S_DIFF0 + i);
            centered(H * (0.45f + i * 0.065f), s * 1.7f, on ? "> " + name + " <" : name, on ? (i == 3 ? red : green) : gray);
        }
        centered(H * 0.73f, s, tr(S_ABOUT0 + g.difficulty), white);
        centered(H * 0.80f, s, tr(S_PICK), gray);
        centered(H * 0.87f, s * 2, tr(S_START), green);
    } else {
        // vidas
        rect(8 * u, 8 * u, 150 * u, 92 * u, 0, 0, 0, 0.45f);
        for (int i = 0; i < Game::MAX_LIVES; i++) {
            static const char* heart[6] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."};
            V3 c = i < g.lives ? V3(0.95f, 0.15f, 0.2f) : V3(0.28f, 0.28f, 0.3f);
            for (int y = 0; y < 6; y++)
                for (int x = 0; x < 7; x++)
                    if (heart[y][x] == '#') rect((15 + i * 19 + x * 2.2f) * u, (14 + y * 2.2f) * u, 2.2f * u, 2.2f * u, c.x, c.y, c.z, 1);
        }
        text(15 * u, 33 * u, s, trf(S_H_SCORE, g.score), white);
        text(15 * u, 45 * u, s, trf(S_H_STATIONS, g.served), white);
        text(15 * u, 57 * u, s, trf(S_H_ONBOARD, g.onboard), white);
        text(15 * u, 71 * u, s, tr(S_DIFF0 + g.difficulty), g.difficulty == 3 ? red : green);
        text(15 * u, 84 * u, s, tr(S_TERRAIN0 + world.regionAt(g.front)), gray);

        // próxima estação
        const Station& st = world.station(g.nextStation);
        float to = std::max(0.0f, st.s - g.front);
        std::string dist = to > 1000 ? std::to_string((int)(to / 100) / 10) + "." + std::to_string((int)(to / 100) % 10) + " km"
                                     : std::to_string((int)to) + " m";
        float pw = std::max(150 * u, textWidth(st.name, s) + 16 * u);
        rect(W - pw - 8 * u, 8 * u, pw, 56 * u, 0, 0, 0, 0.45f);
        text(W - pw, 14 * u, s, st.name, yellow);
        text(W - pw, 27 * u, s, trf(S_H_IN, dist.c_str()), white);
        text(W - pw, 40 * u, s, tr(S_H_MOOD), gray);
        rect(W - pw, 51 * u, pw - 16 * u, 6 * u, 0.2f, 0.2f, 0.2f, 1);
        float k = g.satisfaction / 100;
        rect(W - pw, 51 * u, (pw - 16 * u) * k, 6 * u, 1 - k, k, 0.2f, 1);

        // velocímetro
        float by = H - 70 * u;
        rect(8 * u, by, 150 * u, 62 * u, 0, 0, 0, 0.45f);
        int kmh = (int)std::lround(std::fabs(g.speed) * 3.6f);
        int lim = (int)std::lround(world.speedLimit(g.front) * 3.6f);
        V3 sc = kmh > lim * 1.15f ? red : kmh > lim ? yellow : white;
        text(15 * u, by + 7 * u, u * 3, std::to_string(kmh), sc);
        text(72 * u, by + 17 * u, s, "km/h", gray);
        text(112 * u, by + 7 * u, s, tr(S_H_MAX), gray);
        text(112 * u, by + 17 * u, s, std::to_string(lim), red);
        int ahead = (int)std::lround(world.speedLimit(g.front + 450) * 3.6f);
        if (ahead < lim) text(15 * u, by - 12 * u, s, trf(S_H_CURVE, ahead), yellow);
        for (int i = -3; i <= 5; i++) {
            bool on = i == 0 ? g.notch == 0 : i > 0 ? g.notch >= i : g.notch <= i;
            V3 c = i > 0 ? green : i < 0 ? red : white;
            float a = on ? 1.0f : 0.18f;
            rect((15 + (i + 3) * 15) * u, by + 34 * u, 12 * u, 9 * u, c.x, c.y, c.z, a);
        }
        text(15 * u, by + 49 * u, s, tr(g.emergency ? S_H_EMERGENCY : g.reverseGear ? S_H_REVERSE : S_H_LEVER),
             g.emergency ? red : gray);
        if (std::fabs(g.speed) > 1 && !g.onFoot && g.diff().aids)
            text(166 * u, H - 20 * u, s, trf(S_H_BRAKING, (int)g.brakingDistance()), gray);

        // alertas
        float y = 12 * u;
        std::string alert;
        std::string meters = g.diff().aids ? ": " + std::to_string((int)(g.hazardS - g.front)) + " m" : "";
        if (g.hazard == Hazard::Animals) alert = tr(S_H_ANIMALS) + meters;
        if (g.hazard == Hazard::Tree) alert = tr(S_H_TREE) + meters;
        if (g.hazard == Hazard::Signal && !g.signalGreen) alert = tr(S_H_SIGNAL) + meters;
        if (g.hazard == Hazard::Brakes) alert = tr(S_H_BRAKEFAIL);
        if (!alert.empty()) { centered(y, s * 1.5f, alert, red); y += 18 * u; }
        if (g.sick) { centered(y, s, trf(S_H_SICK, (int)g.sickTimer), red); y += 13 * u; }
        if (g.overspeed > 0.3f) { centered(y, s * 1.5f, tr(S_H_SLOW), red); y += 18 * u; }
        if (g.messageTime > 0 && g.state == State::Playing) centered(y + 4 * u, s, g.message, white);

        if (g.question.active) {
            const Question& q = g.question;
            float qw = std::min((float)W - 20, std::max(textWidth(q.text, s), 240 * u) + 20 * u);
            float qx = (W - qw) / 2, qy = H - 135 * u;
            rect(qx, qy, qw, 52 * u, 0.05f, 0.08f, 0.2f, 0.82f);
            centered(qy + 8 * u, s, q.text, yellow);
            std::string o;
            for (int i = 0; i < 3; i++) o += "[" + std::to_string(i + 1) + "] " + q.options[i] + "    ";
            centered(qy + 25 * u, s, o, white);
            rect(qx + 8 * u, qy + 42 * u, (qw - 16 * u) * q.time / q.total, 4 * u, 1, 0.85f, 0.3f, 1);
        }
        std::string p = const_cast<Game&>(g).prompt();
        if (!p.empty() && g.state == State::Playing) centered(H - 75 * u, s, p, green);

        if (g.hurtFlash > 0) rect(0, 0, (float)W, (float)H, 0.9f, 0.05f, 0.05f, g.hurtFlash * 0.45f);
        if (g.state == State::GameOver) {
            rect(0, 0, (float)W, (float)H, 0, 0, 0, 0.65f);
            centered(H * 0.25f, u * 5, tr(S_OVER), red);
            centered(H * 0.43f, s, g.message, white);
            centered(H * 0.53f, s * 1.5f, trf(S_OVER_LIVES, g.driverName.c_str()), gray);
            centered(H * 0.62f, s * 1.5f, trf(S_OVER_SCORE, g.score, g.served), yellow);
            centered(H * 0.76f, s, tr(S_OVER_KEYS), green);
        }
        if (g.state == State::Victory) {
            rect(0, 0, (float)W, (float)H, 0, 0, 0, 0.55f);
            centered(H * 0.25f, u * 4, tr(S_WIN), green);
            centered(H * 0.45f, s * 1.5f, trf(S_WIN_SCORE, g.score, g.delivered), yellow);
            centered(H * 0.55f, s * 1.5f, trf(S_WIN_LIVES, g.lives), white);
            centered(H * 0.72f, s, tr(S_WIN_KEYS), green);
        }
    }

}

void Scene::circle(float cx, float cy, float r, V3 c, float alpha) {
    float step = std::max(2.0f, r / 12);
    for (float y = -r; y < r; y += step) {
        float mid = y + step / 2, half = std::sqrt(std::max(0.0f, r * r - mid * mid));
        rect(cx - half, cy + y, half * 2, step, c.x, c.y, c.z, alpha);
    }
}

void Scene::drawTouch(const Game& g) {
    float u = touchUnit(H);
    for (const TouchButton& b : touchButtons(g, W, H)) {
        circle(b.x, b.y, b.r, {0.05f, 0.08f, 0.15f}, 0.55f);
        float size = b.r / 9;
        text(b.x - textWidth(b.label, size) / 2 + size / 2, b.y - 3.5f * size, size, b.label, {1, 1, 1});
    }
    if (g.state == State::Playing && g.onFoot) {
        TouchStick s = touchStick(H);
        circle(s.x, s.y, s.r, {0.05f, 0.08f, 0.15f}, 0.4f);
        circle(s.x + touch.stickX * s.r, s.y + touch.stickY * s.r, 18 * u, {0.85f, 0.9f, 1}, 0.7f);
    }
}

void Scene::drawMenu(const Menu& m) {
    float u = std::max(1.0f, H / 360.0f);
    V3 yellow(1, 0.85f, 0.3f), green(0.45f, 1, 0.55f);
    rect(0, 0, (float)W, (float)H, 0.02f, 0.03f, 0.09f, 0.9f);
    if (m.help) {
        centered(H * 0.08f, u * 3, tr(S_C_TITLE), yellow);
        const std::pair<std::string, int> rows[] = {
            {tr(S_K_THROTTLE), S_C_POWER}, {tr(S_K_SPACE), S_C_EMERG}, {"H", S_C_HORN}, {"F", S_C_DOORS}, {"R", S_C_REV},
            {"E", S_C_EXIT}, {"1 2 3", S_C_ANSWER}, {tr(S_K_WALK), S_C_WALK}, {tr(S_K_ACT), S_C_ACT},
            {tr(S_K_CAM), S_C_CAM}, {"M", S_C_SOUND}, {"ESC / P", S_C_MENU}};
        for (int i = 0; i < 12; i++) {
            text(W * 0.5f - 200 * u, H * 0.22f + i * 15 * u, u, rows[i].first, yellow);
            text(W * 0.5f - 85 * u, H * 0.22f + i * 15 * u, u, tr(rows[i].second), {1, 1, 1});
        }
        centered(H * 0.84f, u, tr(S_C_PAD), {0.75f, 0.78f, 0.82f});
        centered(H * 0.9f, u, tr(S_C_BACK), green);
        return;
    }
    centered(H * 0.12f, u * 4, tr(S_PAUSED), yellow);
    const std::string items[Menu::COUNT] = {tr(S_M_RESUME), tr(S_M_HELP), tr(S_M_RESTART), tr(S_M_NEW),
                                            trf(S_M_LANG, tr(S_LANG_NAME)), tr(S_M_QUIT)};
    for (int i = 0; i < Menu::COUNT; i++) {
        bool on = i == m.sel;
        if (on) rect(W * 0.5f - 140 * u, H * Menu::itemY(i) - 5 * u, 280 * u, 24 * u, 0.2f, 0.5f, 0.3f, 0.8f);
        centered(H * Menu::itemY(i), u * 2, items[i], on ? V3(1, 1, 1) : V3(0.65f, 0.68f, 0.74f));
    }
    centered(H * 0.9f, u, tr(S_M_KEYS), {0.75f, 0.78f, 0.82f});
}
