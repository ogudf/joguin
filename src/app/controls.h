// Controle de videogame (SDL_Gamepad) e toque na tela.
#pragma once
#include <SDL3/SDL.h>
#include <functional>
#include <map>
#include "../core/scene.h"

class Controls {
public:
    struct Host {
        SDL_Window* window;
        Menu& menu;
        Camera& cam;
        Input& pending;
        std::function<void()> openMenu, choose;
    };
    TouchView view;

    // Devolve true quando o evento foi tratado aqui.
    bool handle(const SDL_Event& e, const Game& g, Host& h) {
        switch (e.type) {
            case SDL_EVENT_GAMEPAD_ADDED:
                if (!pad) pad = SDL_OpenGamepad(e.gdevice.which);
                return true;
            case SDL_EVENT_GAMEPAD_REMOVED:
                if (pad && SDL_GetGamepadID(pad) == e.gdevice.which) { SDL_CloseGamepad(pad); pad = nullptr; }
                return true;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                button((SDL_GamepadButton)e.gbutton.button, g, h);
                return true;
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                if (e.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {  // um aperto = um ponto de tração
                    bool down = e.gaxis.value > 16000;
                    if (down && !trigger && !h.menu.open) h.pending.notchUp = true;
                    trigger = down;
                }
                return true;
            case SDL_EVENT_FINGER_DOWN:
                view.show = true;
                fingerDown(e.tfinger, g, h);
                return true;
            case SDL_EVENT_FINGER_MOTION:
                fingerMove(e.tfinger, g, h);
                return true;
            case SDL_EVENT_FINGER_UP:
            case SDL_EVENT_FINGER_CANCELED:
                if (hasStick && e.tfinger.fingerID == stick) { hasStick = false; view.stickX = view.stickY = 0; }
                fingers.erase(e.tfinger.fingerID);
                return true;
            default:
                return false;
        }
    }

    // Comandos contínuos (segurar e alavancas), somados ao teclado.
    void apply(Input& in, const Game& g, Camera& cam, float dt) {
        float mx = view.stickX, my = view.stickY;
        if (pad) {
            float lx = axis(SDL_GAMEPAD_AXIS_LEFTX), ly = axis(SDL_GAMEPAD_AXIS_LEFTY);
            if (std::hypot(lx, ly) > 0) { mx = lx; my = ly; }
        }
        if (g.onFoot) {
            float len = std::hypot(mx, my);
            if (len > 0.05f) {
                float c = std::cos(cam.footYaw), s = std::sin(cam.footYaw);
                in.moveS = -my * c - mx * s;
                in.moveD = -my * s + mx * c;
                in.run = in.run || len > 0.9f;
            }
        } else {
            if (held(TB_EMERGENCY) || (pad && axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 0.5f)) in.emergency = true;
            if (held(TB_HORN) || padHeld(SDL_GAMEPAD_BUTTON_EAST)) in.horn = true;
        }
        if (pad) {
            (g.onFoot ? cam.footYaw : cam.yaw) += axis(SDL_GAMEPAD_AXIS_RIGHTX) * 2.4f * dt;
            cam.pitch = clampf(cam.pitch + axis(SDL_GAMEPAD_AXIS_RIGHTY) * 1.2f * dt, -0.35f, 1.1f);
        }
    }

    void release() {
        fingers.clear();
        hasStick = false;
        view.stickX = view.stickY = 0;
    }
    void close() {
        if (pad) SDL_CloseGamepad(pad);
        pad = nullptr;
    }

private:
    SDL_Gamepad* pad = nullptr;
    bool trigger = false, hasStick = false;
    SDL_FingerID stick = 0;
    std::map<SDL_FingerID, TouchId> fingers;

    bool held(TouchId id) const {
        for (auto& f : fingers)
            if (f.second == id) return true;
        return false;
    }
    bool padHeld(SDL_GamepadButton b) const { return pad && SDL_GetGamepadButton(pad, b); }
    float axis(SDL_GamepadAxis a) const {
        float v = SDL_GetGamepadAxis(pad, a) / 32767.0f;
        return std::fabs(v) < 0.2f ? 0 : clampf(v, -1, 1);  // zona morta
    }
    static void nextLanguage() { language = Lang((language + 1) % LANG_COUNT); }
    static void menuMove(Menu& m, int d) { m.sel = (m.sel + Menu::COUNT + d) % Menu::COUNT; }

    void button(SDL_GamepadButton b, const Game& g, Host& h) {
        Menu& m = h.menu;
        Input& in = h.pending;
        if (m.open) {
            if (m.help) {
                if (b == SDL_GAMEPAD_BUTTON_SOUTH || b == SDL_GAMEPAD_BUTTON_EAST || b == SDL_GAMEPAD_BUTTON_START) m.help = false;
            } else if (b == SDL_GAMEPAD_BUTTON_DPAD_UP) menuMove(m, -1);
            else if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN) menuMove(m, 1);
            else if (b == SDL_GAMEPAD_BUTTON_SOUTH) h.choose();
            else if (b == SDL_GAMEPAD_BUTTON_EAST || b == SDL_GAMEPAD_BUTTON_START) m.open = false;
            return;
        }
        if (b == SDL_GAMEPAD_BUTTON_START) { h.openMenu(); return; }
        if (g.state != State::Playing) {
            if (b == SDL_GAMEPAD_BUTTON_SOUTH) in.start = true;
            if (b == SDL_GAMEPAD_BUTTON_DPAD_UP) in.notchUp = true;
            if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN) in.notchDown = true;
            if (b == SDL_GAMEPAD_BUTTON_NORTH && g.state == State::Title) nextLanguage();
            return;
        }
        switch (b) {
            case SDL_GAMEPAD_BUTTON_SOUTH: (g.onFoot ? in.action : in.doors) = true; break;
            case SDL_GAMEPAD_BUTTON_WEST: in.interact = true; break;
            case SDL_GAMEPAD_BUTTON_NORTH: h.cam.mode = (h.cam.mode + 1) % 3; h.cam.yaw = h.cam.pitch = 0; break;
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: in.notchUp = true; break;
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: in.notchDown = true; break;
            case SDL_GAMEPAD_BUTTON_BACK: in.reverse = true; break;
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT: in.answer = 1; break;
            case SDL_GAMEPAD_BUTTON_DPAD_UP: in.answer = 2; break;
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: in.answer = 3; break;
            default: break;
        }
    }

    void fingerDown(const SDL_TouchFingerEvent& t, const Game& g, Host& h) {
        int w, ht;
        SDL_GetWindowSizeInPixels(h.window, &w, &ht);
        float x = t.x * w, y = t.y * ht;
        Menu& m = h.menu;
        if (m.open) {
            if (m.help) { m.help = false; return; }
            for (int i = 0; i < Menu::COUNT; i++)
                if (t.y > Menu::itemY(i) - 0.02f && t.y < Menu::itemY(i) + 0.065f) { m.sel = i; h.choose(); return; }
            return;
        }
        TouchId id = touchHit(g, w, ht, x, y);
        if (id == TB_MENU) { h.openMenu(); return; }
        if (g.state == State::Title) {
            for (int i = 0; i < 4; i++)
                if (t.y > 0.44f + i * 0.065f && t.y < 0.44f + (i + 1) * 0.065f) h.pending.answer = i + 1;
            if (t.y > 0.77f && t.y < 0.84f) nextLanguage();
            if (t.y >= 0.84f) h.pending.start = true;
            return;
        }
        if (g.state != State::Playing) { h.pending.start = true; return; }
        TouchStick s = touchStick(ht);
        if (g.onFoot && !hasStick && std::hypot(x - s.x, y - s.y) < s.r * 1.6f) {
            hasStick = true;
            stick = t.fingerID;
            fingerMove(t, g, h);
            return;
        }
        fingers[t.fingerID] = id;  // TB_NONE: arrastar gira a câmera
        Input& in = h.pending;
        switch (id) {
            case TB_UP: in.notchUp = true; break;
            case TB_DOWN: in.notchDown = true; break;
            case TB_DOORS: in.doors = true; break;
            case TB_EXIT: in.interact = true; break;
            case TB_REVERSE: in.reverse = true; break;
            case TB_ACTION: in.action = true; break;
            case TB_CAMERA: h.cam.mode = (h.cam.mode + 1) % 3; h.cam.yaw = h.cam.pitch = 0; break;
            case TB_ANSWER1: case TB_ANSWER2: case TB_ANSWER3: in.answer = id - TB_ANSWER1 + 1; break;
            default: break;
        }
    }

    void fingerMove(const SDL_TouchFingerEvent& t, const Game& g, Host& h) {
        int w, ht;
        SDL_GetWindowSizeInPixels(h.window, &w, &ht);
        if (hasStick && t.fingerID == stick) {
            TouchStick s = touchStick(ht);
            float x = (t.x * w - s.x) / s.r, y = (t.y * ht - s.y) / s.r, len = std::max(1.0f, std::hypot(x, y));
            view.stickX = x / len;
            view.stickY = y / len;
            return;
        }
        auto f = fingers.find(t.fingerID);
        if (f == fingers.end() || f->second != TB_NONE || h.menu.open) return;
        (g.onFoot ? h.cam.footYaw : h.cam.yaw) += t.dx * 4.0f;
        h.cam.pitch = clampf(h.cam.pitch + t.dy * 2.0f, -0.35f, 1.1f);
    }
};
