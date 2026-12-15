#include "game.h"

Game::Game(World& w, uint64_t seed) : world(w), rng(seed, 7) {
    Rng r(seed, 8);
    cars = r.irange(2, 4);
    maxSpeed = r.range(38, 70);
    power = r.range(0.7f, 1.35f);
    brakeForce = r.range(0.85f, 1.2f);
    driverName = makePersonName(r);
    front = world.station(0).s;
    onboard = r.irange(4, 9);
    preparePlatform();
}

void Game::say(const std::string& m, float secs) {
    message = m;
    messageTime = secs;
}

void Game::loseLife(const std::string& why) {
    if (invulnerable > 0 || state != State::Playing) return;
    lives--;
    hurtFlash = 1;
    shake = 1;
    invulnerable = 3;
    satisfaction = std::max(20.0f, satisfaction - 15);
    sounds.push_back(SND_HURT);
    if (lives <= 0) {
        lives = 0;
        state = State::GameOver;
        say(why, 1e9f);
    } else {
        say(trf(S_LOST_LIFE, why.c_str()), 5);
    }
}

float Game::brakingDistance() const {
    float decel = 2.8f * brakeForce * brakePower * (1 - 0.25f * rain);
    return speed * speed / (2 * decel);
}

bool Game::atPlatform() {
    return std::fabs(speed) < 0.05f && std::fabs(front - world.station(nextStation).s) <= diff().stopZone;
}

// Passageiros esperando na plataforma da próxima estação.
void Game::preparePlatform() {
    passengers.clear();
    const Station& st = world.station(nextStation);
    int n = rng.irange(2, 9);
    for (int i = 0; i < n; i++) {
        Passenger p;
        p.look = rng.irange(0, 23);
        p.s = st.s - rng.range(6, World::PLATFORM - 6);
        p.d = rng.range(2.8f, 5.6f);
        p.ts = p.s; p.td = p.d;
        p.wait = 0;
        p.boarding = true;
        p.heading = 1.5708f;
        passengers.push_back(p);
    }
}

void Game::updateTrain(const Input& in, float dt) {
    if (!onFoot) {
        if (in.notchUp) notch = std::min(5, notch + 1);
        if (in.notchDown) notch = std::max(-3, notch - 1);
        emergency = in.emergency;
        horn = in.horn;
        if (in.reverse) {
            if (std::fabs(speed) < 0.05f) {
                reverseGear = !reverseGear;
                say(tr(reverseGear ? S_REVERSE_ON : S_FORWARD_ON), 2);
            } else {
                say(tr(S_STOP_TO_REVERSE), 2);
            }
        }
        if (doorsOpen && notch > 0) {
            notch = 0;
            say(tr(S_SHUT_DOORS), 3);
        }
    } else {
        emergency = false;
        horn = false;
    }
    float dir = reverseGear ? -1.f : 1.f;
    float wet = 1 - 0.25f * rain;
    float traction = 0;
    if (!onFoot && notch > 0 && !emergency) {
        float maxV = reverseGear ? 5.0f : maxSpeed;
        float a = 0.5f * power * notch * (1 - std::min(1.0f, std::fabs(speed) / maxV * 0.6f));
        if (std::fabs(speed) < maxV) traction = a * dir;
    }
    float brake = 0.025f;  // atrito
    if (notch < 0) brake += 0.95f * brakeForce * -notch * brakePower * wet;
    if (emergency) brake += 4.2f * brakeForce * std::max(0.3f, brakePower) * wet;
    if (notch > 0 && reverseGear && std::fabs(speed) > 5) brake += 0.5f;
    float grade = -9.8f * world.slope(front - length() / 2) * 0.35f;
    // freio aplicado ou parado em ponto morto: a composição não desce sozinha
    bool holding = notch <= 0 || onFoot || emergency;
    speed += (traction + (std::fabs(speed) > 0.01f || !holding ? grade : 0)) * dt;
    float b = brake * dt;
    if (std::fabs(speed) <= b) speed = traction != 0 && std::fabs(traction) > brake ? speed : 0;
    else speed -= (speed > 0 ? b : -b);
    speed = clampf(speed, -6.0f, maxSpeed);
    // marcha à frente com aceleração: a gravidade na subida não pode inverter o sentido (ré fantasma)
    if (!reverseGear && !onFoot && notch > 0 && speed < 0) speed = 0;
    float old = front;
    front += speed * dt;
    front = std::max(front, world.station(0).s - 40);

    if (emergency && std::fabs(speed) > 8) satisfaction = std::max(0.0f, satisfaction - 2.0f * dt);

    // excesso de velocidade em curva
    float limit = world.speedLimit(front);
    if (speed > limit * diff().tolerance + 0.5f) {
        overspeed += dt;
        shake = std::max(shake, 0.35f);
        satisfaction = std::max(0.0f, satisfaction - 1.5f * diff().penalty * dt);
        if (overspeed > diff().overspeedTime) {
            overspeed = 0;
            loseLife(tr(S_CURVE_CRASH));
            speed *= 0.45f;
        }
    } else {
        overspeed = std::max(0.0f, overspeed - dt);
    }

    // colisões na linha (frente ou traseira, conforme o sentido)
    float lo = std::min(old, front), hi = std::max(old, front);
    float tlo = lo - length(), thi = hi - length();
    for (Animal& a : animals) {
        if (a.gone || std::fabs(a.d) > 1.9f) continue;
        bool hit = (speed > 0.6f && a.s > lo - 1 && a.s < hi + 0.8f) || (speed < -0.6f && a.s < thi + 1 && a.s > tlo - 0.8f);
        if (hit) {
            a.gone = true;
            sounds.push_back(SND_HIT);
            loseLife(trf(S_RUN_OVER, tr(S_ANIMAL0 + a.species)));
            speed *= 0.5f;
        }
    }
    if (hazard == Hazard::Tree && hazardWork > 0 && speed > 0.3f && front >= hazardS - 0.8f && old < hazardS + 1) {
        sounds.push_back(SND_HIT);
        loseLife(tr(S_HIT_TREE));
        speed = 0;
        clearHazard();
    }
    if (hazard == Hazard::Signal && !signalGreen && old <= hazardS && front > hazardS) {
        loseLife(tr(S_RAN_SIGNAL));
        clearHazard();
    }
}

void Game::updateFoot(const Input& in, float dt) {
    if (in.interact) {
        if (!onFoot) {
            if (std::fabs(speed) > 0.05f) say(tr(S_ONLY_STOPPED), 2);
            else {
                onFoot = true;
                footS = front - 9.5f;
                footD = -2.8f;
                footHeading = world.at(footS).heading;
                notch = std::min(notch, 0);
                sounds.push_back(SND_DOOR);
            }
        } else if (footS > front - 14 && footS < front + 1 && std::fabs(footD) < 4.2f) {
            onFoot = false;
            sounds.push_back(SND_DOOR);
        } else {
            say(tr(S_BACK_TO_CAB), 2.5f);
        }
    }
    shout = std::max(0.0f, shout - dt);
    if (!onFoot) return;

    float v = in.run ? 7.5f : 4.5f;
    float ms = in.moveS, md = in.moveD;
    float l = std::hypot(ms, md);
    if (l > 1) { ms /= l; md /= l; }
    if (l > 0.05f) {
        float limit = world.walkLimit(footS);
        float ns = footS + ms * v * dt, nd = clampf(footD + md * v * dt, -limit, limit);
        ns = clampf(ns, tail() - 60, front + 700);
        auto inTrain = [&](float s, float d) { return s < front + 0.4f && s > tail() - 0.4f && std::fabs(d) < 1.85f; };
        if (!inTrain(ns, footD)) footS = ns;
        if (!inTrain(footS, nd)) footD = nd;
        float after = world.walkLimit(footS);
        footD = clampf(footD, -after, after);
        TrackPoint p = world.at(footS);
        V3 dirv = p.fwd * ms + p.right * md;
        footHeading = std::atan2(dirv.x, dirv.z);
        footWalk += v * dt;
    }

    if (in.action && shout <= 0) {
        shout = 0.55f;
        sounds.push_back(SND_SHOUT);
        for (Animal& a : animals) {
            float dist = std::hypot(a.s - footS, a.d - footD);
            if (a.gone || a.fleeing || dist > 9) continue;
            if (a.species == BULL && a.charging && dist < 2.5f) continue;
            a.fleeing = true;
            a.charging = false;
            score += 25;
        }
        if (hazard == Hazard::Tree && hazardWork > 0 && std::fabs(footS - hazardS) < 5 && std::fabs(footD) < 6) {
            if (--hazardWork == 0) {
                score += 120;
                say(tr(S_LINE_CLEARED));
                sounds.push_back(SND_GOOD);
                clearHazard();
            } else {
                sounds.push_back(SND_HIT);
            }
        }
        if (hazard == Hazard::Brakes && std::fabs(footS - hazardS) < 3.5f && std::fabs(footD) < 4) {
            if (--hazardWork <= 0) {
                brakePower = 1;
                score += 150;
                say(tr(S_BRAKES_FIXED));
                sounds.push_back(SND_GOOD);
                clearHazard();
            } else {
                sounds.push_back(SND_HIT);
            }
        }
    }
}

void Game::spawnAnimals(float ahead, int species, int count) {
    hazard = Hazard::Animals;
    animals.clear();
    int sp = species >= 0 ? species : rng.irange(0, SPECIES_COUNT - 1);
    int n = count > 0 ? count : (sp == SHEEP ? rng.irange(3, 6) : sp == BULL ? 1 : rng.irange(1, 3));
    float s = front + ahead;
    for (int i = 0; i < n; i++) {
        Animal a;
        a.species = sp;
        a.look = rng.irange(0, 3);
        a.s = s + i * rng.range(1.5f, 3.5f);
        a.d = rng.range(-1.2f, 1.2f);
        a.courage = rng.f();
        a.heading = rng.range(0, 6.28f);
        a.t = rng.range(0, 10);
        animals.push_back(a);
    }
    hazardS = s;
    sounds.push_back(SND_MOO);
    say(trf(S_ANIMAL_ALERT, tr(S_ANIMAL0 + sp)), 6);
}

void Game::spawnTree(float ahead) {
    hazard = Hazard::Tree;
    hazardS = front + ahead;
    hazardWork = rng.irange(5, 9);
    say(tr(S_TREE_ALERT), 6);
    sounds.push_back(SND_BELL);
}

void Game::spawnSignal(float ahead) {
    hazard = Hazard::Signal;
    hazardS = front + ahead;
    signalGreen = false;
    signalTimer = rng.range(4, 9);
    say(tr(S_SIGNAL_ALERT), 6);
    sounds.push_back(SND_BELL);
}

void Game::spawnBrakeFault() {
    hazard = Hazard::Brakes;
    brakePower = 0.45f;
    int car = rng.irange(0, cars - 1);
    hazardS = -(LOCO + car * CAR + CAR / 2);  // relativo à frente enquanto em movimento
    hazardWork = rng.irange(3, 6);
    say(tr(S_BRAKE_ALERT), 7);
    sounds.push_back(SND_BELL);
}

void Game::clearHazard() {
    hazard = Hazard::None;
    hazardWork = 0;
    eventTimer = rng.range(14, 30) * diff().eventGap;
}

void Game::updateAnimals(float dt) {
    for (Animal& a : animals) {
        if (a.gone) continue;
        a.t += dt;
        a.cooldown = std::max(0.0f, a.cooldown - dt);
        float distTrain = a.s - front;
        if (horn && !a.fleeing && a.fleeDelay < 0 && distTrain > -5 && distTrain < 320 && a.species != BULL) {
            // cada animal reage (ou não) conforme sua coragem
            if (a.courage < diff().skittish) a.fleeDelay = 0.6f + a.courage * 3;
        }
        if (a.fleeDelay >= 0) {
            a.fleeDelay -= dt;
            if (a.fleeDelay < 0) a.fleeing = true;
        }
        float vs = 0, vd = 0, v = 0;
        if (a.fleeing) {
            vd = (a.d >= 0 ? 1.f : -1.f);
            v = a.species == PIG ? 3.5f : 5.0f;
            a.charging = false;
            if (std::fabs(a.d) > 16) a.gone = true;
        } else if (a.species == BULL && onFoot) {
            float ds = footS - a.s, dd = footD - a.d, dist = std::hypot(ds, dd);
            if (!a.charging && dist < 14 && a.cooldown <= 0) {
                a.charging = true;
                sounds.push_back(SND_MOO);
                say(tr(S_BULL_CHARGE), 3);
            }
            if (a.charging) {
                vs = ds / (dist + 1e-3f); vd = dd / (dist + 1e-3f); v = diff().bullSpeed;
                if (dist < 1.1f) {
                    loseLife(tr(S_BULL_HIT));
                    a.charging = false;
                    a.cooldown = 5;
                }
            }
        } else {
            // pasta sobre os trilhos, andando devagar
            vd = std::sin(a.t * 0.5f + a.courage * 9) * 0.6f;
            if (std::fabs(a.d) > 1.3f) vd = a.d > 0 ? -0.6f : 0.6f;
            v = std::sin(a.t * 0.27f + a.courage * 5) > 0.3f ? 0.7f : 0.0f;
        }
        a.s += vs * v * dt;
        a.d += vd * v * dt;
        if (v > 0.05f && (vs != 0 || std::fabs(vd) > 0.01f)) {
            TrackPoint p = world.at(a.s);
            V3 dir = p.fwd * vs + p.right * vd;
            a.heading = std::atan2(dir.x, dir.z);
            a.walk += v * dt * (std::fabs(vd) + std::fabs(vs));
        }
        if (rng.chance(dt * 0.06f) && std::fabs(distTrain) < 250) sounds.push_back(SND_MOO);
    }
    if (hazard == Hazard::Animals) {
        bool blocking = false;
        for (const Animal& a : animals)
            if (!a.gone && std::fabs(a.d) <= 2.2f && a.s > tail()) blocking = true;
        if (!blocking) {
            clearHazard();
            say(tr(S_LINE_FREE), 2.5f);
            sounds.push_back(SND_GOOD);
        }
    }
    animals.erase(std::remove_if(animals.begin(), animals.end(),
                                 [&](const Animal& a) { return a.gone || a.s < tail() - 300; }),
                  animals.end());
}

void Game::updateStation(const Input& in, float dt) {
    const Station st = world.station(nextStation);
    if (in.doors && !onFoot) {
        if (doorsOpen) {
            doorsOpen = false;
            sounds.push_back(SND_DOOR);
            int left = 0;
            for (const Passenger& p : passengers)
                if (p.boarding && !p.done) left++;
            if (left > 0) {
                satisfaction = std::max(0.0f, satisfaction - 4.0f * diff().penalty * left);
                say(trf(S_LEFT_BEHIND, left));
            }
            // conclui a parada
            served++;
            score += 100;
            if (sick) {
                sick = false;
                score += 200;
                say(tr(S_SICK_SAVED));
                sounds.push_back(SND_GOOD);
            }
            nextStation++;
            stopped = false;
            preparePlatform();
            if (served == GOAL_STATIONS) state = State::Victory;
        } else if (atPlatform()) {
            doorsOpen = true;
            notch = std::min(notch, 0);
            sounds.push_back(SND_DOOR);
            float err = std::fabs(front - st.s);
            int bonus = err < 3 ? 150 : err < 8 ? 80 : 20;
            score += bonus;
            satisfaction = std::min(100.0f, satisfaction + (err < 3 ? 8 : 3));
            say(err < 3 ? trf(S_PERFECT, bonus) : trf(S_STOPPED_AT, st.name.c_str(), bonus), 3);
            int leaving = rng.irange(0, std::min(onboard, 7));
            delivered += leaving;
            score += leaving * (int)(10 + satisfaction / 5);
            onboard -= leaving;
            for (Passenger& p : passengers) {
                p.wait = rng.range(0.1f, 1.6f);
                // porta mais próxima de algum vagão
                int car = rng.irange(0, cars - 1);
                p.ts = front - LOCO - car * CAR - (rng.chance(0.5f) ? 1.5f : 9.5f);
                p.td = 1.6f;
            }
            for (int i = 0; i < leaving; i++) {
                Passenger p;
                p.look = rng.irange(0, 23);
                int car = rng.irange(0, cars - 1);
                p.s = front - LOCO - car * CAR - (rng.chance(0.5f) ? 1.5f : 9.5f);
                p.d = 1.7f;
                p.ts = st.s - rng.range(10, World::PLATFORM - 10);
                p.td = 6.3f;
                p.wait = rng.range(0, 3.0f);
                p.boarding = false;
                passengers.push_back(p);
            }
        } else {
            say(tr(S_ALIGN), 3);
        }
    }
    if (doorsOpen) {
        for (Passenger& p : passengers) {
            if (p.done) continue;
            if (p.wait > 0) { p.wait -= dt; continue; }
            float ds = p.ts - p.s, dd = p.td - p.d, dist = std::hypot(ds, dd);
            if (dist < 0.25f) {
                p.done = true;
                if (p.boarding) onboard++;
                continue;
            }
            float v = 3.4f;
            p.s += ds / dist * v * dt;
            p.d += dd / dist * v * dt;
            TrackPoint tp = world.at(p.s);
            V3 dir = tp.fwd * ds + tp.right * dd;
            p.heading = std::atan2(dir.x, dir.z);
            p.walk += v * dt;
        }
    }
    // passou direto pela estação
    if (!doorsOpen && front > st.s + diff().passLimit) {
        nextStation++;
        preparePlatform();
        loseLife(trf(S_PASSED, st.name.c_str()));
    }
}

void Game::askQuestion() {
    Question q;
    q.active = true;
    q.time = q.total = diff().questionTime;
    int kind = rng.irange(0, 2);
    q.correct = rng.irange(0, 2);
    const Station& st = world.station(nextStation);
    if (kind == 0) {
        int price = rng.irange(3, 17), paid = price <= 10 && rng.chance(0.5f) ? 20 : 50;
        q.text = trf(S_Q_CHANGE, price, paid);
        int right = paid - price;
        int step = rng.irange(1, 3);
        for (int i = 0; i < 3; i++) q.options[i] = trf(S_MONEY, right + (i - q.correct) * step);
    } else if (kind == 1) {
        q.text = tr(S_Q_NEXT);
        Rng other(rng.next());
        for (int i = 0; i < 3; i++) q.options[i] = i == q.correct ? st.name : makePlaceName(other);
    } else {
        float km = std::max(0.1f, (st.s - front) / 1000);
        q.text = tr(S_Q_FAR);
        for (int i = 0; i < 3; i++) {
            char buf[32];
            float v = km + (i - q.correct) * 0.5f;
            if (v <= 0) v = km + 1.5f + i * 0.3f;
            std::snprintf(buf, sizeof buf, "%.1f km", v);
            q.options[i] = buf;
        }
    }
    question = q;
    sounds.push_back(SND_BELL);
}

// Contas geradas na hora; quanto mais difícil o modo, maiores os números.
void Game::professorSum(int step) {
    Question& q = question;
    q.professor = step;
    q.correct = rng.irange(0, 2);
    int level = difficulty, a, b, c, result;
    std::string expr;
    switch (rng.irange(0, level == 0 ? 1 : 2)) {
        case 0:
            a = rng.irange(3, 12 + level * 25); b = rng.irange(3, 12 + level * 25);
            expr = std::to_string(a) + " + " + std::to_string(b);
            result = a + b;
            break;
        case 1:
            a = rng.irange(2, 6 + level * 3); b = rng.irange(2, 9 + level * 3);
            expr = std::to_string(a) + " x " + std::to_string(b);
            result = a * b;
            break;
        default:
            a = rng.irange(2, 5 + level * 2); b = rng.irange(2, 9 + level * 2); c = rng.irange(2, 20 + level * 10);
            expr = std::to_string(a) + " x " + std::to_string(b) + " - " + std::to_string(c);
            result = a * b - c;
            break;
    }
    int gap = rng.irange(1, 4);
    for (int i = 0; i < 3; i++) q.options[i] = std::to_string(result + (i - q.correct) * gap);
    q.text = trf(S_PROF_Q, step, expr.c_str());
}

void Game::startProfessor() {
    question = Question();
    question.active = true;
    question.time = question.total = diff().professorTime;  // um cronômetro para as duas
    professorSum(1);
    say(tr(S_PROF_ARRIVES), 4);
    sounds.push_back(SND_BELL);
}

void Game::updateQuestion(const Input& in, float dt) {
    if (!question.active) {
        questionTimer -= dt;
        if (questionTimer <= 0 && !onFoot && !doorsOpen && onboard > 0 && hazard == Hazard::None) askQuestion();
        return;
    }
    question.time -= dt;
    bool end = false;
    if (question.professor) {
        bool answered = in.answer >= 1 && in.answer <= 3;
        bool wrong = question.time <= 0 || (answered && in.answer - 1 != question.correct);
        if (wrong) {
            end = true;
            satisfaction *= 0.5f;
            say(tr(S_PROF_LOSE), 4);
            sounds.push_back(SND_BAD);
        } else if (answered) {
            sounds.push_back(SND_GOOD);
            if (question.professor == 1) {
                professorSum(2);
            } else {
                end = true;
                score += 200;
                satisfaction = std::min(100.0f, satisfaction + 10);
                say(tr(S_PROF_WIN), 3);
            }
        }
    } else if (in.answer >= 1 && in.answer <= 3) {
        end = true;
        if (in.answer - 1 == question.correct) {
            score += 75;
            satisfaction = std::min(100.0f, satisfaction + 9);
            say(tr(S_HAPPY), 2.5f);
            sounds.push_back(SND_GOOD);
        } else {
            satisfaction = std::max(0.0f, satisfaction - 14 * diff().penalty);
            say(tr(S_WRONG), 3);
            sounds.push_back(SND_BAD);
        }
    } else if (question.time <= 0) {
        end = true;
        satisfaction = std::max(0.0f, satisfaction - 18 * diff().penalty);
        say(tr(S_IGNORED), 3);
        sounds.push_back(SND_BAD);
    }
    if (end) {
        question.active = false;
        questionTimer = rng.range(30, 55) * diff().eventGap;
    }
}

void Game::updateEvents(float dt) {
    weatherTimer -= dt;
    if (weatherTimer <= 0) {
        weatherTimer = rng.range(40, 90);
        int w = !rng.chance(diff().badWeather) ? 2 : rng.irange(0, 1);
        rainTarget = w == 0 ? 1.0f : 0.0f;
        fogTarget = w == 1 ? 1.0f : 0.0f;
        if (w == 0) say(tr(S_RAIN), 4);
        if (w == 1) say(tr(S_FOG), 4);
    }
    // uma visita do professor a cada 2 estações atendidas, se o clima a bordo estiver bom
    if (served >= professorDue && satisfaction > PROF_MOOD && onboard > 0 && !question.active &&
        hazard == Hazard::None && !onFoot && !doorsOpen && std::fabs(speed) > 5 &&
        world.station(nextStation).s - front > 500) {
        startProfessor();
        professorVisits++;
        professorDue = served + 2;
    }
    rain += clampf(rainTarget - rain, -dt * 0.2f, dt * 0.2f);
    fog += clampf(fogTarget - fog, -dt * 0.15f, dt * 0.15f);

    if (sick) {
        sickTimer -= dt;
        if (sickTimer <= 0) {
            sick = false;
            loseLife(tr(S_SICK_DIED));
        }
    }

    if (hazard == Hazard::Signal && !signalGreen) {
        if (std::fabs(speed) < 0.05f && hazardS - front < 90 && hazardS >= front) {
            signalTimer -= dt;
            if (signalTimer <= 0) {
                signalGreen = true;
                score += 80;
                say(tr(S_GREEN), 3);
                sounds.push_back(SND_GOOD);
            }
        }
    }
    if (hazard == Hazard::Signal && signalGreen && front > hazardS + 60) clearHazard();

    if (hazard != Hazard::None || sick) return;  // a emergência médica corre sozinha
    eventTimer -= dt;
    if (eventTimer > 0 || onFoot || doorsOpen) return;
    float toStation = world.station(nextStation).s - front;
    int kind = rng.irange(0, 9);
    // eventos na via precisam de distância suficiente para frear
    float ahead = std::max(diff().minAhead + rng.range(0, 90), brakingDistance() * diff().brakeSlack + diff().margin);
    bool roomAhead = toStation > ahead + 130;
    // na ponte não há por onde o animal ou o tronco saírem
    if (kind <= 4 && world.onBridge(front + ahead)) { eventTimer = 3; return; }
    if (kind <= 3 && roomAhead) spawnAnimals(ahead);
    else if (kind == 4 && roomAhead) spawnTree(ahead);
    else if (kind == 5 && roomAhead) spawnSignal(ahead);
    else if (kind == 6 && speed > 5 && toStation > 600) spawnBrakeFault();
    else if (kind == 7 && !sick && onboard > 0 && toStation > 500) {
        sick = true;
        sickTimer = toStation / diff().sickPace + 40;
        say(tr(S_SICK_ALERT), 6);
        sounds.push_back(SND_BELL);
        eventTimer = rng.range(18, 30) * diff().eventGap;
    } else if (kind >= 8 && onboard > 0 && !question.active) {
        askQuestion();
        eventTimer = rng.range(14, 25) * diff().eventGap;
    } else {
        eventTimer = 5 * diff().eventGap;
    }
}

std::string Game::prompt() {
    if (onFoot) {
        if (hazard == Hazard::Tree && std::fabs(footS - hazardS) < 5 && std::fabs(footD) < 6) return trf(S_P_CUT, hazardWork);
        if (hazard == Hazard::Brakes && std::fabs(footS - hazardS) < 3.5f && std::fabs(footD) < 4) return trf(S_P_FIX, hazardWork);
        for (const Animal& a : animals)
            if (!a.fleeing && std::hypot(a.s - footS, a.d - footD) < 9) return tr(S_P_SHOO);
        if (footS > front - 14 && footS < front + 1 && std::fabs(footD) < 4.2f) return tr(S_P_BOARD);
        return tr(S_P_WALK);
    }
    if (doorsOpen) return tr(S_P_CLOSE);
    if (atPlatform()) return tr(S_P_OPEN);
    float to = world.station(nextStation).s - front;
    if (to < -14 && std::fabs(speed) < 0.05f) return tr(S_P_BACK);
    if (std::fabs(speed) < 0.05f && hazard != Hazard::None && hazard != Hazard::Signal) return tr(S_P_GETOFF);
    if (served == 0 && std::fabs(speed) < 0.05f && diff().aids) return tr(S_P_DRIVE);
    if (to > 0 && to < std::max(120.0f, brakingDistance() + 100)) return trf(S_P_ARRIVING, (int)to);
    return "";
}

void Game::update(const Input& in, float dt) {
    if (state == State::Title) {
        if (in.answer >= 1 && in.answer <= 4) difficulty = in.answer - 1;
        if (in.notchUp) difficulty = (difficulty + 3) % 4;
        if (in.notchDown) difficulty = (difficulty + 1) % 4;
        if (in.start) {
            state = State::Playing;
            eventTimer *= diff().eventGap;
            say(trf(S_SHIFT_START, GOAL_STATIONS, world.station(nextStation).name.c_str()), 6);
        }
        return;
    }
    if (state == State::Victory) {
        if (in.start) state = State::Playing;  // continua em modo livre
        return;
    }
    if (state == State::GameOver) return;

    time += dt;
    messageTime -= dt;
    invulnerable = std::max(0.0f, invulnerable - dt);
    hurtFlash = std::max(0.0f, hurtFlash - dt * 1.2f);
    shake = std::max(0.0f, shake - dt * 1.5f);

    updateFoot(in, dt);
    updateTrain(in, dt);
    if (state != State::Playing) return;
    // o vagão com defeito acompanha o trem
    if (hazard == Hazard::Brakes && hazardS < 0 && std::fabs(speed) < 0.05f && onFoot) hazardS = front + hazardS;
    else if (hazard == Hazard::Brakes && hazardS > 0 && std::fabs(speed) > 0.5f) hazardS = hazardS - front;
    updateAnimals(dt);
    updateStation(in, dt);
    updateQuestion(in, dt);
    updateEvents(dt);
    if (state != State::Playing) return;

    if (satisfaction <= 0) {
        satisfaction = 50;
        invulnerable = 0;
        loseLife(tr(S_REVOLT));
    }
}
