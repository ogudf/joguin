// Base: seed segura, gerador pseudoaleatório, ruído e matemática 3D.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <random>
#ifdef __linux__
#include <sys/random.h>
#endif

// Seed do gerador criptográfico do sistema: getrandom no Linux; nos demais,
// std::random_device (RtlGenRandom no Windows, arc4random no macOS).
inline uint64_t secureSeed() {
#ifndef __linux__
    std::random_device rd;
    return ((uint64_t)rd() << 32) ^ rd();
#else
    uint64_t s = 0;
    if (getrandom(&s, sizeof s, 0) != (ssize_t)sizeof s) {
        std::perror("getrandom");
        std::exit(1);
    }
    return s;
#endif
}

inline uint64_t mix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

// Splitmix64: cada sistema do jogo tem seu próprio fluxo derivado da seed.
struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed, uint64_t stream = 0) : s(mix64(seed ^ mix64(stream))) {}
    uint64_t next() { s += 0x9e3779b97f4a7c15ULL; return mix64(s); }
    float f() { return (next() >> 40) * (1.0f / 16777216.0f); }
    float range(float a, float b) { return a + (b - a) * f(); }
    int irange(int a, int b) { return a + (int)(next() % (uint64_t)(b - a + 1)); }
    bool chance(float p) { return f() < p; }
};

inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float x) {
    float t = clampf((x - a) / (b - a), 0, 1);
    return t * t * (3 - 2 * t);
}

inline float hash2(uint64_t seed, int x, int y) {
    uint64_t h = mix64(seed ^ mix64(((uint64_t)(uint32_t)x << 32) | (uint32_t)y));
    return (h >> 40) * (1.0f / 16777216.0f);
}
// Value noise em [-1,1].
inline float noise2(uint64_t seed, float x, float y) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    float a = lerpf(hash2(seed, ix, iy), hash2(seed, ix + 1, iy), fx);
    float b = lerpf(hash2(seed, ix, iy + 1), hash2(seed, ix + 1, iy + 1), fx);
    return lerpf(a, b, fy) * 2 - 1;
}
inline float fbm(uint64_t seed, float x, float y, int oct = 4) {
    float v = 0, a = 0.5f;
    for (int i = 0; i < oct; i++) {
        v += a * noise2(seed + i, x, y);
        x *= 2.03f; y *= 2.03f; a *= 0.5f;
    }
    return v;
}

struct V3 {
    float x = 0, y = 0, z = 0;
    V3() = default;
    V3(float x, float y, float z) : x(x), y(y), z(z) {}
    V3 operator+(V3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    V3 operator-(V3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    V3 operator*(float k) const { return {x * k, y * k, z * k}; }
};
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline V3 normalize(V3 a) {
    float l = std::sqrt(dot(a, a));
    return l > 1e-6f ? a * (1 / l) : V3(0, 1, 0);
}
inline V3 mixv(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline V3 hsv(float h, float s, float v) {
    h = (h - std::floor(h)) * 6;
    float c = v * s, x = c * (1 - std::fabs(std::fmod(h, 2.0f) - 1)), m = v - c;
    V3 r = h < 1 ? V3(c, x, 0) : h < 2 ? V3(x, c, 0) : h < 3 ? V3(0, c, x)
         : h < 4 ? V3(0, x, c) : h < 5 ? V3(x, 0, c) : V3(c, 0, x);
    return r + V3(m, m, m);
}

// Matriz 4x4 em ordem de colunas (padrão OpenGL).
struct M4 {
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    M4 operator*(const M4& o) const {
        M4 r;
        for (int c = 0; c < 4; c++)
            for (int w = 0; w < 4; w++) {
                float v = 0;
                for (int k = 0; k < 4; k++) v += m[k * 4 + w] * o.m[c * 4 + k];
                r.m[c * 4 + w] = v;
            }
        return r;
    }
    V3 point(V3 p) const {
        return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
                m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
                m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]};
    }
    V3 dir(V3 p) const {
        return {m[0] * p.x + m[4] * p.y + m[8] * p.z,
                m[1] * p.x + m[5] * p.y + m[9] * p.z,
                m[2] * p.x + m[6] * p.y + m[10] * p.z};
    }
    static M4 translate(V3 t) { M4 r; r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
    static M4 scale(V3 s) { M4 r; r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z; return r; }
    static M4 rotX(float a) { M4 r; float c = std::cos(a), s = std::sin(a); r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r; }
    static M4 rotY(float a) { M4 r; float c = std::cos(a), s = std::sin(a); r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r; }
    static M4 rotZ(float a) { M4 r; float c = std::cos(a), s = std::sin(a); r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r; }
    static M4 perspective(float fovy, float asp, float n, float f) {
        M4 r; float t = 1 / std::tan(fovy / 2);
        r.m[0] = t / asp; r.m[5] = t; r.m[10] = (f + n) / (n - f);
        r.m[11] = -1; r.m[14] = 2 * f * n / (n - f); r.m[15] = 0;
        return r;
    }
    static M4 ortho(float l, float rt, float b, float t, float n, float f) {
        M4 r;
        r.m[0] = 2 / (rt - l); r.m[5] = 2 / (t - b); r.m[10] = -2 / (f - n);
        r.m[12] = -(rt + l) / (rt - l); r.m[13] = -(t + b) / (t - b); r.m[14] = -(f + n) / (f - n);
        return r;
    }
    static M4 lookAt(V3 e, V3 c, V3 up) {
        V3 f = normalize(c - e), s = normalize(cross(f, up)), u = cross(s, f);
        M4 r;
        r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;
        r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
        r.m[12] = -dot(s, e); r.m[13] = -dot(u, e); r.m[14] = dot(f, e);
        return r;
    }
};

struct Vertex { V3 p, n, c; };
using Mesh = std::vector<Vertex>;
