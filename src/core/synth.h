// Síntese de som e música (independe de plataforma), com timbres definidos pela seed.
#pragma once
#include "game.h"

class Synth {
public:
    explicit Synth(uint64_t seed);
    static constexpr int RATE = 44100;
    void update(Game& g, bool paused);      // chamar com o áudio travado
    void render(float* out, int count);
    bool muted = false;

private:
    struct Voice { Sound type; float t; };
    std::vector<Voice> voices;
    float speed = 0, rain = 0, brake = 0, chugPhase = 0, chugEnv = 0, lp = 0, hornEnv = 0, musicT = 0, t = 0;
    bool horn = false, quiet = true, engine = false, braking = false;
    float hornF, mooF, bellF, tempo, root;
    int melody[32];
    uint32_t noiseState = 12345;
    float noise() { noiseState ^= noiseState << 13; noiseState ^= noiseState >> 17; noiseState ^= noiseState << 5; return (noiseState >> 8) / 8388608.0f - 1; }
    float sample();
};
