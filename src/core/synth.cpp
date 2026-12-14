#include "synth.h"

static float osc(float f, float t) { return std::sin(6.2831853f * f * t); }

Synth::Synth(uint64_t seed) {
    Rng r(seed, 30);
    hornF = r.range(220, 370);
    mooF = r.range(95, 160);
    bellF = r.range(700, 1100);
    tempo = r.range(1.6f, 2.6f);
    root = r.range(196, 294);
    static const int penta[] = {0, 2, 4, 7, 9, 12, 14, 16};
    int n = 3;
    for (int i = 0; i < 32; i++) {
        n = std::min(7, std::max(0, n + r.irange(-2, 2)));
        melody[i] = r.chance(0.2f) ? -1 : penta[n];
    }
}

void Synth::update(Game& g, bool paused) {
    speed = std::fabs(g.speed);
    rain = g.rain;
    horn = g.horn;
    braking = (g.notch < 0 || g.emergency) && speed > 0.5f;
    brake = g.emergency ? 1.0f : -g.notch / 3.0f;
    engine = g.state == State::Playing && !paused;
    quiet = muted || paused;
    for (Sound s : g.sounds)
        if (voices.size() < 12) voices.push_back({s, 0});
    g.sounds.clear();
}

float Synth::sample() {
    const float dt = 1.0f / RATE;
    t += dt;
    float v = 0, n = noise();
    lp += (n - lp) * 0.08f;
    if (engine) {
        chugPhase += dt * (speed > 0.3f ? 1.2f + speed * 0.24f : 0.7f);
        if (chugPhase >= 1) { chugPhase -= 1; chugEnv = 1; }
        chugEnv *= 1 - dt * 14;
        v += lp * chugEnv * (speed > 0.3f ? 0.55f : 0.12f);
        v += lp * std::min(speed / 55, 1.0f) * 0.35f;
        if (braking) v += osc(2300 + 300 * osc(3, t), t) * 0.035f * brake * (speed < 10 ? 1.0f : 0.4f);
        v += n * rain * 0.045f;
    }
    hornEnv += ((horn ? 1.0f : 0.0f) - hornEnv) * 0.002f;
    if (hornEnv > 0.001f) v += hornEnv * 0.13f * (osc(hornF, t) + osc(hornF * 1.26f, t) + 0.6f * osc(hornF * 1.5f, t) + 0.3f * osc(hornF * 2, t));

    // melodia suave
    musicT += dt * tempo;
    if (musicT >= 32) musicT -= 32;
    int note = melody[(int)musicT];
    float frac = musicT - (int)musicT;
    if (note >= 0) {
        float f = root * std::pow(2.0f, note / 12.0f);
        v += osc(f, t) * std::exp(-frac * 3) * std::min(1.0f, frac * 40) * (engine ? 0.035f : 0.1f);
    }

    for (Voice& s : voices) {
        float x = s.t;
        s.t += dt;
        float e = std::exp(-x * 5);
        switch (s.type) {
            case SND_BELL: v += (osc(bellF, x) + 0.5f * osc(bellF * 2.4f, x)) * e * 0.14f; break;
            case SND_HURT: v += (osc(150 - x * 80, x) + n * 0.5f) * e * 0.35f; break;
            case SND_MOO:
                if (x < 1.1f) {
                    float f = mooF * (1 + 0.12f * std::sin(x * 3));
                    v += (osc(f, x) + 0.6f * osc(f * 2, x) + 0.4f * osc(f * 3, x)) * std::sin(x / 1.1f * 3.14159f) * 0.09f;
                }
                break;
            case SND_GOOD: v += osc(x < 0.12f ? bellF * 0.75f : bellF * 1.125f, x) * std::exp(-x * 4) * 0.15f; break;
            case SND_BAD: v += osc(x < 0.18f ? 180.0f : 130.0f, x) * std::exp(-x * 4) * 0.25f; break;
            case SND_HIT: v += lp * std::exp(-x * 12) * 1.2f; break;
            case SND_SHOUT: if (x < 0.35f) v += (osc(320 - x * 250, x) + 0.5f * osc(650 - x * 400, x) + n * 0.2f) * std::sin(x / 0.35f * 3.14159f) * 0.14f; break;
            case SND_DOOR: v += n * std::exp(-x * 9) * 0.12f + osc(90, x) * std::exp(-x * 7) * 0.2f; break;
            default: break;
        }
    }
    if (!voices.empty() && voices.front().t > 1.3f) voices.erase(voices.begin());
    return quiet ? 0 : clampf(v, -0.9f, 0.9f);
}

void Synth::render(float* out, int count) {
    for (int i = 0; i < count; i++) out[i] = sample();
}
