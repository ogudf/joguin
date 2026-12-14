// Jogador automático: usado nos testes e no modo de demonstração (--demo).
#pragma once
#include "game.h"

inline Input botInput(Game& g) {
    Input in;
    World& w = g.world;
    if (g.state == State::Title || g.state == State::Victory) { in.start = true; return in; }
    if (g.question.active) in.answer = g.question.correct + 1;

    bool stoppedNow = std::fabs(g.speed) < 0.05f;
    bool obstacle = g.hazard == Hazard::Animals || g.hazard == Hazard::Tree;

    auto walkTo = [&](float s, float d) {
        float ds = s - g.footS, dd = d - g.footD, l = std::hypot(ds, dd);
        if (l > 0.3f) { in.moveS = ds / l; in.moveD = dd / l; in.run = true; }
    };

    if (g.onFoot) {
        bool needWork = obstacle || g.hazard == Hazard::Brakes;
        if (needWork) {
            float ts = g.hazardS, td = -2.8f;
            if (g.hazard == Hazard::Animals) {
                float best = 1e9f;
                for (const Animal& a : g.animals) {
                    float dist = std::hypot(a.s - g.footS, a.d - g.footD);
                    if (!a.fleeing && std::fabs(a.d) < 2.5f && dist < best) { best = dist; ts = a.s; td = a.d; }
                }
                if (best < 7) in.action = true;
                else walkTo(ts, td);
            } else {
                if (std::fabs(g.footS - ts) < 2.5f) in.action = true;
                else walkTo(ts, td);
            }
        } else {
            float cab = g.front - 9.5f;
            if (std::fabs(g.footD + 2.8f) > 0.5f && std::fabs(g.footS - cab) > 3) walkTo(g.footS, -2.8f);
            else walkTo(cab, -2.8f);
            if (std::fabs(g.footS - cab) < 2 && std::fabs(g.footD) < 3.8f) in.interact = true;
        }
        return in;
    }

    const Station& st = w.station(g.nextStation);
    if (g.doorsOpen) {
        bool all = true;
        for (const Passenger& p : g.passengers) all = all && p.done;
        if (all) in.doors = true;
        return in;
    }
    if (g.atPlatform()) { in.doors = true; return in; }
    if (stoppedNow && g.hazard == Hazard::Brakes) { in.interact = true; return in; }

    // passou do ponto: volta de ré, devagar
    float behind = g.front - st.s;
    if (g.reverseGear) {
        if (behind <= g.diff().stopZone * 0.6f) {
            if (stoppedNow) in.reverse = true;
            else if (g.notch > -3) in.notchDown = true;
        } else {
            int t = g.speed > -2.5f ? 2 : g.speed < -3.5f ? -1 : 0;
            if (g.notch < t) in.notchUp = true;
            if (g.notch > t) in.notchDown = true;
        }
        return in;
    }
    if (stoppedNow && behind > g.diff().stopZone) {
        if (g.notch > 0) in.notchDown = true;
        else in.reverse = true;
        return in;
    }

    // velocidade desejada: a menor entre os limites à frente e os pontos de parada
    const float decel = g.hazard == Hazard::Brakes ? 0.7f : 1.5f * g.brakeForce;
    float want = g.maxSpeed - 1;
    for (float o = 0; o < 1100; o += 20) {
        float lim = w.speedLimit(g.front + o) * 0.95f;
        want = std::min(want, std::sqrt(lim * lim + 2 * decel * std::max(0.0f, o - 20)));
    }
    auto stopAt = [&](float s) {
        float d = s - g.front;
        want = std::min(want, d > 1 ? std::sqrt(2 * decel * (d - 0.5f)) + 0.4f : 0.0f);
    };
    stopAt(st.s);
    if (obstacle) stopAt(g.hazardS - 30);
    if (g.hazard == Hazard::Signal && !g.signalGreen) stopAt(g.hazardS - 20);

    if (obstacle && stoppedNow && g.hazardS - g.front < 50) { in.interact = true; return in; }
    if (obstacle && g.hazardS - g.front < 300) in.horn = true;

    int target;
    if (want <= 0.05f) target = -3;
    else if (g.speed > want + 2.5f) target = -3;
    else if (g.speed > want + 1.0f) target = -2;
    else if (g.speed > want + 0.15f) target = -1;
    else if (g.speed < want - 3) target = 5;
    else if (g.speed < want - 0.4f) target = 3;
    else target = 0;
    if (stoppedNow && want > 0.3f) target = 3;
    if (g.speed > want + 5 && want < g.speed * 0.6f) in.emergency = true;
    if (g.notch < target) in.notchUp = true;
    if (g.notch > target) in.notchDown = true;
    return in;
}
