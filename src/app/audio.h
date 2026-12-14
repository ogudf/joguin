// Saída de áudio pela SDL; a síntese fica no núcleo (core/synth).
#pragma once
#include <SDL3/SDL.h>
#include "../core/synth.h"

class Audio {
public:
    explicit Audio(uint64_t seed) : synth(seed) {
        SDL_AudioSpec spec{SDL_AUDIO_F32, 1, Synth::RATE};
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, this);
        if (stream) SDL_ResumeAudioStreamDevice(stream);
        else std::fprintf(stderr, "sem áudio: %s\n", SDL_GetError());
    }
    ~Audio() {
        if (stream) SDL_DestroyAudioStream(stream);
    }
    void update(Game& g, bool paused) {
        if (stream) SDL_LockAudioStream(stream);
        synth.muted = muted;
        synth.update(g, paused);
        if (stream) SDL_UnlockAudioStream(stream);
    }
    bool muted = false;

private:
    Synth synth;
    SDL_AudioStream* stream = nullptr;
    static void SDLCALL feed(void* self, SDL_AudioStream* s, int need, int) {
        float buf[512];
        while (need > 0) {
            int n = std::min(need / 4 + 1, 512);
            ((Audio*)self)->synth.render(buf, n);
            SDL_PutAudioStreamData(s, buf, n * 4);
            need -= n * 4;
        }
    }
};
