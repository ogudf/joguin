#include "world.h"

World::World(uint64_t seed) : seed(seed), stationRng(seed, 3) {
    Rng r(seed, 1);
    Theme& t = theme;
    curveAmp = r.range(0.45f, 1.3f); curveLen = r.range(340, 620);
    hillAmp = r.range(3, 13); hillLen = r.range(430, 700);
    int biome = r.irange(0, 5);
    float hue = r.range(-0.03f, 0.03f);
    if (biome == 0) {  // campos verdes
        t.biome = 0;
        t.grassA = hsv(0.28f + hue, 0.6f, 0.55f); t.grassB = hsv(0.21f + hue, 0.6f, 0.68f);
        t.leafA = hsv(0.33f + hue, 0.65f, 0.42f); t.treeDensity = 0.55f; t.pineRatio = 0.25f; t.amp = r.range(30, 60);
    } else if (biome == 1) {  // serra de pinheiros
        t.biome = 1;
        t.grassA = hsv(0.30f + hue, 0.45f, 0.42f); t.grassB = hsv(0.24f + hue, 0.4f, 0.52f);
        t.leafA = hsv(0.40f + hue, 0.55f, 0.32f); t.treeDensity = 0.85f; t.pineRatio = 0.85f; t.amp = r.range(65, 110);
    } else if (biome == 2) {  // cerrado
        t.biome = 2;
        t.grassA = hsv(0.11f + hue, 0.55f, 0.68f); t.grassB = hsv(0.14f + hue, 0.55f, 0.6f);
        t.leafA = hsv(0.22f + hue, 0.6f, 0.45f); t.treeDensity = 0.28f; t.pineRatio = 0.0f; t.amp = r.range(20, 45);
    } else if (biome == 4) {  // deserto
        t.biome = 4;
        t.grassA = hsv(0.10f + hue, 0.5f, 0.85f); t.grassB = hsv(0.08f + hue, 0.55f, 0.75f);
        t.leafA = hsv(0.27f + hue, 0.55f, 0.4f); t.treeDensity = 0.07f; t.pineRatio = 0.0f; t.amp = r.range(30, 70);
    } else if (biome == 5) {  // neve
        t.biome = 5;
        t.grassA = {0.9f, 0.93f, 0.97f}; t.grassB = {0.8f, 0.85f, 0.93f};
        t.leafA = hsv(0.45f + hue, 0.4f, 0.35f); t.treeDensity = 0.5f; t.pineRatio = 1.0f; t.amp = r.range(55, 100);
    } else {  // outono
        t.biome = 3;
        t.grassA = hsv(0.16f + hue, 0.5f, 0.55f); t.grassB = hsv(0.10f + hue, 0.55f, 0.58f);
        t.leafA = hsv(0.05f + hue, 0.75f, 0.7f); t.treeDensity = 0.65f; t.pineRatio = 0.2f; t.amp = r.range(35, 80);
    }
    t.leafB = mixv(t.leafA, hsv(r.f(), 0.6f, 0.6f), 0.25f);
    t.rock = hsv(r.range(0.04f, 0.1f), r.range(0.1f, 0.3f), r.range(0.45f, 0.6f));
    t.soil = hsv(r.range(0.03f, 0.09f), r.range(0.45f, 0.65f), r.range(0.4f, 0.55f));
    int period = r.irange(0, 3);
    float az = r.range(0, 6.28f);
    float el = 0.9f;
    if (period == 0) { t.period = 0; t.sky = {0.45f, 0.68f, 0.95f}; t.horizon = {0.85f, 0.86f, 0.88f}; t.sun = {1.0f, 0.93f, 0.8f}; t.dayLight = 0.95f; el = 0.6f; }
    else if (period == 1) { t.period = 1; t.sky = {0.32f, 0.58f, 0.93f}; t.horizon = {0.72f, 0.85f, 0.95f}; t.sun = {1.05f, 1.02f, 0.95f}; t.dayLight = 1.0f; el = 1.1f; }
    else if (period == 2) { t.period = 2; t.sky = {0.32f, 0.33f, 0.62f}; t.horizon = {0.98f, 0.6f, 0.38f}; t.sun = {1.1f, 0.68f, 0.42f}; t.dayLight = 0.75f; el = 0.35f; }
    else { t.period = 3; t.sky = {0.04f, 0.06f, 0.16f}; t.horizon = {0.13f, 0.17f, 0.3f}; t.sun = {0.42f, 0.5f, 0.75f}; t.dayLight = 0.45f; el = 0.8f; }
    t.sunDir = normalize({std::cos(az) * std::cos(el), std::sin(el), std::sin(az) * std::cos(el)});
    pts.push_back({0, 0, 0});
    back.push_back({0, 0, 0});
}

// Direção limitada: a linha serpenteia sem nunca cruzar a si mesma.
float World::headingAt(float s) const {
    float h = curveAmp * (1.15f * noise2(seed + 11, s / curveLen, 0.5f) + 0.3f * noise2(seed + 12, s / 190.0f, 3.5f));
    return h * smooth(60, 260, s);
}

float World::trackY(float s) const {
    float h = hillAmp * noise2(seed + 21, s / hillLen, 1.5f) + 2.0f * noise2(seed + 22, s / 230.0f, 7.5f);
    return 16 + h * smooth(60, 300, s);
}

V3 World::sample(int i) {
    std::vector<V3>& v = i >= 0 ? pts : back;
    int n = std::abs(i), sign = i >= 0 ? 1 : -1;
    while ((int)v.size() <= n) {
        float s = sign * ((float)v.size() - 0.5f) * STEP;
        float h = headingAt(s);
        v.push_back(v.back() + V3(std::sin(h), 0, std::cos(h)) * (STEP * sign));
    }
    return v[n];
}

TrackPoint World::at(float s) {
    int i = (int)std::floor(s / STEP);
    float t = s / STEP - i;
    V3 p = mixv(sample(i), sample(i + 1), t);
    p.y = trackY(s);
    float h = headingAt(s);
    return {p, {std::sin(h), 0, std::cos(h)}, {-std::cos(h), 0, std::sin(h)}, h};
}

V3 World::toWorld(float s, float d, float y) {
    TrackPoint p = at(s);
    V3 w = p.pos + p.right * d;
    w.y = y;
    return w;
}

float World::speedLimit(float s) const {
    float k = 0;
    for (float o = 0; o <= 60; o += 10) k = std::max(k, std::fabs(curvature(s + o)));
    float v = k < 1e-5f ? 55.0f : std::sqrt(3.0f / k);
    v = clampf(v, 25.0f, 55.0f);
    return std::floor(v * 3.6f / 5) * 5 / 3.6f;
}

const Station& World::station(int i) {
    while ((int)stations.size() <= i) {
        int n = (int)stations.size();
        float s = n == 0 ? 20.0f : stations.back().s + stationRng.range(1700, 2500);
        std::string name = makePlaceName(stationRng);
        stations.push_back({n, s, name});
    }
    return stations[i];
}

int World::firstStationAfter(float s) {
    int i = 0;
    while (station(i).s < s) i++;
    return i;
}

// 1 perto de estações (terreno plano), 0 longe.
float World::stationFlat(float s) {
    float best = 0;
    for (int i = std::max(0, firstStationAfter(s - 140) ); ; i++) {
        float ss = station(i).s;
        float mid = ss - PLATFORM / 2;
        best = std::max(best, 1 - smooth(PLATFORM / 2 + 10, PLATFORM / 2 + 60, std::fabs(s - mid)));
        if (ss > s + 140) break;
    }
    return best;
}

Region World::region(int i) const {
    if (i <= 0) return hash2(seed + 81, i, 0) < 0.5f ? PLAIN : HILLS;
    // cada bloco de 7 trechos percorre os tipos em ordem sorteada: todo mapa tem de tudo
    int block = (i - 1) / REGION_COUNT, pos = (i - 1) % REGION_COUNT;
    int order[REGION_COUNT];
    for (int k = 0; k < REGION_COUNT; k++) order[k] = k;
    for (int k = REGION_COUNT - 1; k > 0; k--)
        std::swap(order[k], order[(int)(hash2(seed + 83, block, k) * (k + 1))]);
    return (Region)order[pos];
}

float World::relief(Region r, int i, float, float d, V3 w, float base) {
    float ad = std::fabs(d), side = hash2(seed + 82, i, 1) < 0.5f ? -1.f : 1.f;
    float near = smooth(7, 34, ad);
    float hills = fbm(seed + 31, w.x / 70, w.z / 70) * 14;
    float mount = std::max(0.0f, fbm(seed + 41, w.x / 190, w.z / 190) + 0.28f) * theme.amp * smooth(45, 170, ad);
    float rough = fbm(seed + 91, w.x / 21, w.z / 21);
    switch (r) {
        case PLAIN: return near * (hills * 0.15f + mount * 0.15f);
        case HILLS: return near * (std::fabs(fbm(seed + 92, w.x / 60, w.z / 60)) * 36 + mount * 0.5f);
        case MOUNTAINS: return near * (hills + mount * 1.3f + smooth(18, 85, ad) * (22 + 35 * std::fabs(fbm(seed + 93, w.x / 100, w.z / 100))));
        case CLIFF:
            if (d * side > 0) return smooth(13, 19, ad) * (30 + rough * 12) + mount * 0.3f;
            return -smooth(8, 13, ad) * (15 + rough * 6) + smooth(80, 170, ad) * 20;
        case CANYON: return smooth(13.5f, 20, ad) * (27 + rough * 16 + mount * 0.3f) + rough * 1.5f * smooth(8, 13, ad);
        case BRIDGE: return (WATER_Y - 4 + fbm(seed + 94, w.x / 40, w.z / 40) * 5 - base) * (1 - smooth(45, 130, ad)) + mount * 0.6f;
        case LAKE:
            if (d * side > 0) return (WATER_Y - 3 - base) * smooth(9, 30, ad) * (1 - smooth(110, 180, ad)) + mount * 0.5f;
            return near * (hills * 0.7f + mount * 0.6f);
        default: return 0;
    }
}

float World::walkY(float s, float d) {
    float y = ground(s, d), deck = trackY(s) - 0.05f;
    if (std::fabs(d) < 4.0f && onBridge(s)) return deck;
    return std::fabs(d) < 2.7f ? std::max(y, deck) : y;
}

float World::walkLimit(float s) {
    if (onBridge(s)) return 3.6f;
    Region r = regionAt(s);
    return r == CANYON || r == CLIFF || r == LAKE ? 11.0f : 25.0f;
}

float World::ground(float s, float d) {
    float base = trackY(s) - 0.35f;
    float ad = std::fabs(d);
    V3 w = toWorld(s, d, 0);
    float flat = stationFlat(s);
    int i = (int)std::floor(s / REGION_LEN);
    float local = s - i * REGION_LEN, h = relief(region(i), i, s, d, w, base);
    // transição suave entre trechos vizinhos
    const float B = 90;
    if (local < B) h = lerpf(relief(region(i - 1), i - 1, s, d, w, base), h, smooth(-B, B, local));
    else if (local > REGION_LEN - B) h = lerpf(h, relief(region(i + 1), i + 1, s, d, w, base), smooth(REGION_LEN - B, REGION_LEN + B, local));
    // ao redor das estações o terreno fica plano
    float wide = smooth(30, 80, ad);
    return base + h * (1 - flat * (1 - wide));
}

Mesh World::buildChunk(int ci) {
    Builder b;
    Rng r(seed, 1000 + (uint64_t)(int64_t)ci);
    float s0 = ci * CHUNK;
    static const float lat[] = {-240, -185, -140, -105, -78, -58, -43, -31, -21, -19, -15, -13, -10, -6, -3.2f, 0,
                                3.2f, 6, 10, 13, 15, 19, 21, 31, 43, 58, 78, 105, 140, 185, 240};
    const int NL = sizeof lat / sizeof lat[0], NS = 16;
    const float ds = CHUNK / NS;
    std::vector<V3> grid((NS + 1) * NL);
    for (int i = 0; i <= NS; i++)
        for (int j = 0; j < NL; j++) {
            float s = s0 + i * ds, d = lat[j];
            grid[i * NL + j] = toWorld(s, d, ground(s, d));
        }
    for (int i = 0; i < NS; i++)
        for (int j = 0; j + 1 < NL; j++) {
            V3 a = grid[i * NL + j], c = grid[(i + 1) * NL + j + 1], e = grid[(i + 1) * NL + j], f = grid[i * NL + j + 1];
            float s = s0 + i * ds;
            V3 tris[2][3] = {{a, f, c}, {a, c, e}};
            for (auto& t : tris) {
                V3 n = normalize(cross(t[1] - t[0], t[2] - t[0]));
                V3 m = (t[0] + t[1] + t[2]) * (1.0f / 3);
                V3 col = mixv(theme.grassA, theme.grassB, clampf(noise2(seed + 51, m.x / 23, m.z / 23) * 1.5f + 0.5f, 0, 1));
                float height = m.y - trackY(s);
                if (std::fabs(n.y) < 0.82f) col = theme.rock;
                if (height > theme.amp * 0.55f && theme.biome == 1) col = {0.93f, 0.95f, 0.98f};
                if (std::fabs(lat[j] + lat[j + 1]) < 10) col = theme.soil;
                col = col * (0.94f + 0.12f * hash2(seed, (int)(m.x * 3), (int)(m.z * 3)));
                b.tri(t[0], t[1], t[2], col);
            }
        }

    // água dos lagos e vales
    for (int i = 0; i < NS; i++)
        for (int j = 0; j + 1 < NL; j++) {
            V3 q[4] = {grid[i * NL + j], grid[i * NL + j + 1], grid[(i + 1) * NL + j + 1], grid[(i + 1) * NL + j]};
            if (std::min({q[0].y, q[1].y, q[2].y, q[3].y}) >= WATER_Y) continue;
            V3 col = mixv(V3(0.16f, 0.36f, 0.55f), theme.sky, 0.3f) * (0.93f + 0.14f * hash2(seed, i + ci * NS, j));
            for (V3& v : q) v.y = WATER_Y;
            b.quad(q[0], q[1], q[2], q[3], col);
        }
    // pontes: tabuleiro, guarda-corpo e pilares
    for (float s = s0; s < s0 + CHUNK - 0.01f; s += 4) {
        if (!onBridge(s + 2)) continue;
        TrackPoint p = at(s + 2);
        b.xf = M4::translate(p.pos) * M4::rotY(p.heading);
        V3 wood = theme.soil * 0.8f;
        b.box({0, -0.75f, 0}, {8.4f, 0.55f, 4.15f}, wood);
        for (int side = -1; side <= 1; side += 2) {
            b.box({side * 4.1f, 0.75f, 0}, {0.14f, 0.14f, 4.15f}, {0.8f, 0.3f, 0.2f});
            b.box({side * 4.1f, 0.1f, 0}, {0.16f, 1.3f, 0.16f}, {0.8f, 0.3f, 0.2f});
        }
        if ((int)std::floor(s / 4) % 4 == 0) {
            float depth = p.pos.y - ground(s + 2, 0);
            b.box({0, -depth / 2 - 1.0f, 0}, {3.6f, depth, 1.4f}, theme.rock * 0.9f);
        }
    }
    b.xf = M4();

    // Via: lastro, dormentes e trilhos.
    for (float s = s0; s < s0 + CHUNK - 0.01f; s += 4) {
        TrackPoint p = at(s), q = at(s + 4);
        auto pt = [](const TrackPoint& k, float d, float y) { return k.pos + k.right * d + V3(0, y, 0); };
        V3 gravel = V3(0.45f, 0.42f, 0.4f) * r.range(0.9f, 1.08f);
        b.quad(pt(p, -1.7f, -0.08f), pt(p, 1.7f, -0.08f), pt(q, 1.7f, -0.08f), pt(q, -1.7f, -0.08f), gravel);
        b.quad(pt(p, -2.7f, -0.55f), pt(p, -1.7f, -0.08f), pt(q, -1.7f, -0.08f), pt(q, -2.7f, -0.55f), gravel * 0.85f);
        b.quad(pt(p, 1.7f, -0.08f), pt(p, 2.7f, -0.55f), pt(q, 2.7f, -0.55f), pt(q, 1.7f, -0.08f), gravel * 0.85f);
        for (int side = -1; side <= 1; side += 2) {
            float d = side * 0.8f;
            V3 steel(0.62f, 0.63f, 0.68f);
            b.quad(pt(p, d - 0.06f, 0.16f), pt(p, d + 0.06f, 0.16f), pt(q, d + 0.06f, 0.16f), pt(q, d - 0.06f, 0.16f), steel);
            b.quad(pt(p, d - 0.06f, 0.0f), pt(p, d - 0.06f, 0.16f), pt(q, d - 0.06f, 0.16f), pt(q, d - 0.06f, 0.0f), steel * 0.6f);
            b.quad(pt(p, d + 0.06f, 0.16f), pt(p, d + 0.06f, 0.0f), pt(q, d + 0.06f, 0.0f), pt(q, d + 0.06f, 0.16f), steel * 0.6f);
        }
    }
    for (float s = s0; s < s0 + CHUNK - 0.01f; s += 0.8f) {
        TrackPoint p = at(s);
        b.xf = M4::translate(p.pos) * M4::rotY(p.heading);
        b.box({0, -0.04f, 0}, {2.5f, 0.1f, 0.3f}, V3(0.32f, 0.21f, 0.13f) * r.range(0.85f, 1.15f));
    }
    b.xf = M4();

    // Postes e placas de limite de velocidade.
    for (float s = s0 + 20; s < s0 + CHUNK; s += 48) {
        if (onBridge(s)) continue;
        TrackPoint p = at(s);
        b.xf = M4::translate(toWorld(s, -5.5f, ground(s, -5.5f))) * M4::rotY(p.heading);
        b.cyl({0, 3, 0}, 0.14f, 0.1f, 6, 5, {0.35f, 0.24f, 0.15f});
        b.box({0, 5.6f, 0}, {1.3f, 0.12f, 0.12f}, {0.3f, 0.2f, 0.13f});
    }
    if (at(s0).pos.z > -1e8f && speedLimit(s0 + 100) < speedLimit(s0) - 1) {
        float s = s0 + 20;
        TrackPoint p = at(s);
        b.xf = M4::translate(toWorld(s, 4.2f, ground(s, 4.2f))) * M4::rotY(p.heading);
        b.cyl({0, 1.2f, 0}, 0.08f, 0.08f, 2.4f, 5, {0.2f, 0.2f, 0.2f});
        b.cyl({0, 2.8f, 0}, 0.75f, 0.75f, 0.1f, 14, {0.9f, 0.1f, 0.1f}, 2);
        b.cyl({0, 2.8f, -0.07f}, 0.55f, 0.55f, 0.05f, 14, {1.0f, 0.95f, 0.85f}, 2);
    }
    b.xf = M4();

    // Estações.
    for (int i = std::max(0, firstStationAfter(s0 - 5)); station(i).s - PLATFORM / 2 < s0 + CHUNK; i++) {
        float mid = station(i).s - PLATFORM / 2;
        if (mid < s0) continue;
        Rng sr(seed, 5000 + i);
        V3 roof = hsv(sr.f(), 0.6f, 0.65f), wall = hsv(sr.f(), 0.25f, 0.92f), floor = V3(0.7f, 0.68f, 0.64f);
        for (float o = -PLATFORM / 2; o < PLATFORM / 2; o += 4) {
            TrackPoint p = at(mid + o + 2);
            b.xf = M4::translate(p.pos) * M4::rotY(p.heading);
            // local -x = lado direito da linha
            b.box({-4.2f, 0.2f, 0}, {4.6f, 1.3f, 4.15f}, floor * ((int)(o / 4) % 2 ? 0.95f : 1.0f));
            b.box({-2.05f, 0.87f, 0}, {0.25f, 0.06f, 4.15f}, {0.98f, 0.82f, 0.15f});
            if (std::fabs(o + 2) < 16) {
                b.box({-5.0f, 4.5f, 0}, {4.4f, 0.2f, 4.15f}, roof);
                b.box({-6.0f, 2.6f, 0}, {0.18f, 3.7f, 0.18f}, wall * 0.6f);
            }
        }
        TrackPoint p = at(mid);
        b.xf = M4::translate(p.pos) * M4::rotY(p.heading);
        b.box({-9.2f, 2.3f, 0}, {5.0f, 4.6f, 14}, wall);
        b.box({-9.2f, 5.0f, 0}, {5.8f, 0.8f, 15}, roof);
        b.box({-9.2f, 5.8f, 0}, {3.6f, 0.9f, 13}, roof * 0.9f);
        for (int k = -2; k <= 2; k++)
            b.box({-6.68f, 2.3f, k * 2.6f}, {0.1f, k ? 1.4f : 2.8f, 1.2f}, k ? V3(0.55f, 0.75f, 0.9f) : roof * 0.6f);
        float clockY = 5.9f;
        b.cyl({-7.3f, clockY, 0}, 0.75f, 0.75f, 0.25f, 14, {0.98f, 0.98f, 0.95f}, 0);
        b.box({-7.14f, clockY + 0.2f, 0}, {0.04f, 0.45f, 0.07f}, {0.05f, 0.05f, 0.05f});
        for (int k = -1; k <= 1; k += 2) {
            b.box({-5.6f, 1.25f, k * 9.0f}, {0.6f, 0.15f, 2.2f}, {0.5f, 0.3f, 0.15f});
            b.box({-5.9f, 1.65f, k * 9.0f}, {0.12f, 0.6f, 2.2f}, {0.5f, 0.3f, 0.15f});
            b.box({-6.0f, 2.2f, k * (PLATFORM / 2 - 3)}, {0.15f, 2.8f, 0.15f}, {0.15f, 0.15f, 0.18f});
            b.ball({-6.0f, 3.7f, k * (PLATFORM / 2 - 3)}, {0.3f, 0.3f, 0.3f}, {1.6f, 1.45f, 0.8f});
        }
        // marco de parada
        TrackPoint q = at(station(i).s);
        b.xf = M4::translate(q.pos) * M4::rotY(q.heading);
        b.box({2.4f, 1.0f, 0}, {0.18f, 2.0f, 0.18f}, {0.9f, 0.9f, 0.9f});
        b.box({2.4f, 2.3f, 0}, {0.9f, 0.9f, 0.12f}, {0.1f, 0.8f, 0.3f});
    }
    b.xf = M4();

    // Vegetação, pedras, casas e cercas.
    std::vector<Mesh> trees, rocks;
    for (int i = 0; i < 6; i++) trees.push_back(makeTree(r, i & 1 ? theme.leafB : theme.leafA, r.chance(theme.pineRatio)));
    for (int i = 0; i < 3; i++) rocks.push_back(makeRock(r, theme.rock));
    float village = noise2(seed + 61, s0 / 300.0f, 2.5f);
    bool hasStation = stationFlat(s0 + CHUNK / 2) > 0.01f;
    std::vector<V3> houses;
    Region reg = regionAt(s0 + CHUNK / 2);
    bool tight = reg == CANYON || reg == BRIDGE || reg == CLIFF;
    int nh = hasStation ? 5 : tight ? 0 : village > 0.25f ? r.irange(2, 5) : r.chance(0.12f) ? 1 : 0;
    for (int i = 0; i < nh; i++) {
        float s = s0 + r.range(5, CHUNK - 5), d = (r.chance(0.5f) ? 1 : -1) * r.range(hasStation ? 22 : 16, 55);
        V3 w = toWorld(s, d, ground(s, d));
        if (w.y < WATER_Y + 0.5f) continue;
        b.add(makeHouse(r), M4::translate(w) * M4::rotY(at(s).heading + (d > 0 ? 1.5708f : -1.5708f) + r.range(-0.2f, 0.2f)));
        houses.push_back(w);
    }
    int nt = (int)(190 * theme.treeDensity);
    for (int i = 0; i < nt; i++) {
        float s = s0 + r.range(0, CHUNK), side = r.chance(0.5f) ? 1.f : -1.f;
        float d = side * (9 + std::pow(r.f(), 1.4f) * 150);
        if (noise2(seed + 71, s / 60, d / 40) < -0.05f) continue;
        if (std::fabs(d) < 30 && stationFlat(s) > 0.05f) continue;
        V3 w = toWorld(s, d, ground(s, d) - 0.2f);
        if (w.y < WATER_Y) continue;
        bool blocked = false;
        for (V3 h : houses)
            if (std::hypot(h.x - w.x, h.z - w.z) < 8) blocked = true;
        if (blocked) continue;
        float k = r.range(0.7f, 1.35f);
        b.add(trees[r.irange(0, 5)], M4::translate(w) * M4::rotY(r.range(0, 6.28f)) * M4::scale({k, k, k}));
    }
    for (int i = 0; i < 22; i++) {
        float s = s0 + r.range(0, CHUNK), d = (r.chance(0.5f) ? 1 : -1) * r.range(5.5f, 60);
        if (std::fabs(d) < 30 && stationFlat(s) > 0.05f) continue;
        if (onBridge(s)) continue;
        b.add(rocks[r.irange(0, 2)], M4::translate(toWorld(s, d, ground(s, d))) * M4::rotY(r.range(0, 6.28f)));
    }
    V3 flower = hsv(r.f(), 0.7f, 0.95f);
    for (int i = 0; i < 70; i++) {
        float s = s0 + r.range(0, CHUNK), d = (r.chance(0.5f) ? 1 : -1) * r.range(3.2f, 16);
        if (stationFlat(s) > 0.05f || onBridge(s)) continue;
        V3 w = toWorld(s, d, ground(s, d));
        b.xf = M4::translate(w) * M4::rotY(r.range(0, 6.28f));
        b.tri({-0.25f, 0, 0}, {0.25f, 0, 0}, {0, r.range(0.25f, 0.6f), 0}, theme.grassA * 0.8f);
        b.tri({0.25f, 0, 0}, {-0.25f, 0, 0}, {0, r.range(0.25f, 0.6f), 0}, theme.grassA * 0.8f);
        if (i % 4 == 0) b.box({0, 0.35f, 0.1f}, {0.12f, 0.1f, 0.12f}, flower);
    }
    b.xf = M4();
    if (r.chance(0.35f) && !hasStation && (reg == PLAIN || reg == HILLS)) {
        float d = (r.chance(0.5f) ? 1 : -1) * r.range(11, 14);
        for (float s = s0; s < s0 + CHUNK; s += 4) {
            float h = at(s + 2).heading;
            b.xf = M4::translate(toWorld(s + 2, d, ground(s + 2, d))) * M4::rotY(h);
            b.box({0, 0.6f, -2}, {0.15f, 1.3f, 0.15f}, {0.45f, 0.3f, 0.18f});
            b.box({0, 0.95f, 0}, {0.08f, 0.14f, 4.1f}, {0.55f, 0.38f, 0.22f});
            b.box({0, 0.5f, 0}, {0.08f, 0.14f, 4.1f}, {0.55f, 0.38f, 0.22f});
        }
        b.xf = M4();
    }
    return b.m;
}
