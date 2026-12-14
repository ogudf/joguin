// Botões na tela (celular): a mesma disposição serve para desenhar e para reconhecer o toque.
#pragma once
#include "game.h"

enum TouchId { TB_NONE = -1, TB_UP, TB_DOWN, TB_EMERGENCY, TB_HORN, TB_DOORS, TB_EXIT, TB_REVERSE,
               TB_CAMERA, TB_MENU, TB_ACTION, TB_ANSWER1, TB_ANSWER2, TB_ANSWER3 };

struct TouchButton { TouchId id; float x, y, r; const char* label; };

struct TouchView {
    bool show = false;
    float stickX = 0, stickY = 0;  // alavanca virtual a pé, de -1 a 1
};

inline float touchUnit(int h) { return std::max(1.0f, h / 360.0f); }
struct TouchStick { float x, y, r; };
inline TouchStick touchStick(int h) { float u = touchUnit(h); return {70 * u, h - 130 * u, 45 * u}; }

inline std::vector<TouchButton> touchButtons(const Game& g, int w, int h) {
    float u = touchUnit(h), W = (float)w, H = (float)h;
    std::vector<TouchButton> b;
    auto add = [&](TouchId id, float right, float bottom, float r, const char* label) {
        b.push_back({id, W - right * u, H - bottom * u, r * u, label});
    };
    b.push_back({TB_MENU, W - 28 * u, 90 * u, 18 * u, "="});
    if (g.state != State::Playing) return b;
    b.push_back({TB_CAMERA, W - 72 * u, 90 * u, 18 * u, "C"});
    bool stopped = std::fabs(g.speed) < 0.05f;
    if (g.onFoot) {
        add(TB_ACTION, 50, 62, 36, "!");
        add(TB_EXIT, 132, 46, 26, "E");
    } else {
        add(TB_UP, 36, 110, 28, "+");
        add(TB_DOWN, 36, 46, 28, "-");
        add(TB_EMERGENCY, 100, 40, 24, "!!");
        add(TB_HORN, 100, 96, 22, "H");
        if (g.doorsOpen || const_cast<Game&>(g).atPlatform()) add(TB_DOORS, 156, 40, 22, "F");
        if (stopped) {
            add(TB_EXIT, 156, 96, 22, "E");
            add(TB_REVERSE, 208, 40, 18, "R");
        }
    }
    if (g.question.active)
        for (int i = 0; i < 3; i++) {
            static const char* n[] = {"1", "2", "3"};
            b.push_back({TouchId(TB_ANSWER1 + i), W / 2 + (i - 1) * 56 * u, H - 54 * u, 20 * u, n[i]});
        }
    return b;
}

inline TouchId touchHit(const Game& g, int w, int h, float x, float y) {
    for (const TouchButton& b : touchButtons(g, w, h))
        if (std::hypot(x - b.x, y - b.y) <= b.r * 1.12f) return b.id;
    return TB_NONE;
}
