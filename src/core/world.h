// Mundo procedural: traçado da linha, estações, relevo e cenário.
#pragma once
#include "core.h"
#include "models.h"

struct Station {
    int index;
    float s;          // ponto de parada (frente da locomotiva)
    std::string name;
};

struct Theme {
    V3 grassA, grassB, rock, soil, sky, horizon, sun, leafA, leafB;
    V3 sunDir;
    float amp;        // altura das montanhas
    float treeDensity, pineRatio;
    float dayLight;   // 0 noite .. 1 dia
    int biome, period;
};

enum Region { PLAIN, HILLS, MOUNTAINS, CLIFF, CANYON, BRIDGE, LAKE, REGION_COUNT };

struct TrackPoint {
    V3 pos, fwd, right;
    float heading;
};

class World {
public:
    static constexpr float CHUNK = 96.0f;
    static constexpr float PLATFORM = 62.0f;
    uint64_t seed;
    Theme theme;
    static constexpr float REGION_LEN = 700.0f, WATER_Y = -9.0f;

    explicit World(uint64_t seed);
    TrackPoint at(float s);                  // ponto da linha na distância s
    float trackY(float s) const;
    float slope(float s) const { return (trackY(s + 4) - trackY(s - 4)) / 8; }
    float curvature(float s) const { return (headingAt(s + 5) - headingAt(s - 5)) / 10; }
    float speedLimit(float s) const;         // m/s, conforme a curva
    float ground(float s, float d);          // altura do terreno em (s, lateral d)
    float walkY(float s, float d);           // altura onde se pisa (inclui via e ponte)
    float walkLimit(float s);                // até onde dá para se afastar da via
    bool onBridge(float s) { return ground(s, 0) < trackY(s) - 1.2f; }
    Region region(int i) const;
    Region regionAt(float s) const { return region((int)std::floor(s / REGION_LEN)); }
    V3 toWorld(float s, float d, float y);
    const Station& station(int i);
    int firstStationAfter(float s);
    Mesh buildChunk(int index);

private:
    std::vector<V3> pts;                     // amostras da linha (a cada STEP)
    std::vector<V3> back;                    // amostras para s < 0
    std::vector<Station> stations;
    Rng stationRng;
    static constexpr float STEP = 2.0f;
    float headingAt(float s) const;
    V3 sample(int i);
    float stationFlat(float s);
    float relief(Region r, int i, float s, float d, V3 w, float base);
    float curveAmp = 1, curveLen = 420, hillAmp = 9, hillLen = 520;
};
