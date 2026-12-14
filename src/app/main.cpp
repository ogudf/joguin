// Trilhos do Acaso - jogo de trem 3D totalmente procedural.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <memory>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
// Devolve o controle ao navegador até o próximo quadro (requer -sASYNCIFY).
EM_ASYNC_JS(void, nextFrame, (), { await new Promise(requestAnimationFrame); });
#endif
#include "audio.h"
#include "controls.h"
#include "../core/bot.h"
#include "../core/scene.h"

static const float STEP = 1.0f / 60.0f;

struct Session {
    std::unique_ptr<World> world;
    std::unique_ptr<Game> game;
    explicit Session(uint64_t seed) : world(new World(seed)), game(new Game(*world, seed)) {}
};

// Joga sozinho, sem janela, para verificar regras e jogabilidade.
static int selfTest(uint64_t base, int runs) {
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        if (!ok) { std::printf("FALHOU: %s\n", what); failures++; }
    };
    int wins = 0, lost = 0;
    for (int i = 0; i < runs; i++) {
        uint64_t seed = mix64(base + i);
        Session s(seed);
        Game& g = *s.game;
        g.difficulty = i % 4;
        float t = 0;
        int lives = g.lives;
        bool won = false;
        for (; t < 3600 && !won && g.state != State::GameOver; t += STEP) {
            g.update(botInput(g), STEP);
            g.sounds.clear();
            if (g.lives < lives) {
                std::printf("  seed %llu t=%.0f: %s\n", (unsigned long long)seed, t, g.message.c_str());
                lives = g.lives;
            }
            won = g.state == State::Victory;
        }
        wins += won;
        lost += 4 - g.lives;
        std::printf("partida %d [%s, %d km/h]: %s estações=%d vidas=%d pontos=%d tempo=%.0fs\n", i, tr(S_DIFF0 + g.difficulty), (int)(g.maxSpeed * 3.6f),
                    won ? "venceu" : g.state == State::GameOver ? "perdeu" : "TRAVOU", g.served, g.lives, g.score, t);
        if (!won && g.state != State::GameOver)
            std::printf("  travada: hazard=%d pé=%d frente=%.1f v=%.2f notch=%d ré=%d portas=%d hazardS=%.1f footS=%.1f footD=%.1f freio=%.2f estação=%.1f msg=%s\n",
                        (int)g.hazard, g.onFoot, g.front, g.speed, g.notch, g.reverseGear, g.doorsOpen, g.hazardS, g.footS, g.footD, g.brakePower, g.world.station(g.nextStation).s, g.message.c_str());
        check(won || g.state == State::GameOver, "partida travada");
        check(!won || (g.professorVisits >= 2 && g.professorVisits <= 4), "professor a cada 2 estações");
    }
    check(wins >= runs * 8 / 10, "o jogador automático deveria vencer quase sempre");

    // Acelerar sem nunca frear tem que acabar em fim de jogo após 4 vidas.
    for (int i = 0; i < 5; i++) {
        Session s(mix64(base + 100 + i));
        Game& g = *s.game;
        Input start; start.start = true;
        g.update(start, STEP);
        for (float t = 0; t < 1200 && g.state == State::Playing; t += STEP) {
            Input in;
            in.notchUp = g.notch < 5;
            g.update(in, STEP);
        }
        check(g.state == State::GameOver && g.lives == 0, "imprudência deveria terminar o jogo");
    }
    // Professor de Matemática: duas contas, um cronômetro; errar corta a satisfação pela metade.
    for (int mode = 0; mode < 4; mode++) {
        Session s(mix64(base + 200 + mode));
        Game& g = *s.game;
        g.difficulty = mode;
        Input start; start.start = true;
        g.update(start, STEP);
        auto answer = [&](bool right) {
            Input in;
            in.answer = right ? g.question.correct + 1 : (g.question.correct + 1) % 3 + 1;
            g.update(in, STEP);
        };
        g.satisfaction = 80; g.startProfessor();
        check(mode != 0 || g.question.total == 30, "30 s no fácil");
        answer(true);
        check(g.question.active && g.question.professor == 2, "deveria haver a segunda conta");
        answer(true);
        check(!g.question.active && g.satisfaction == 90, "acertar as duas");
        g.satisfaction = 80; g.startProfessor(); answer(true); answer(false);
        check(!g.question.active && g.satisfaction == 40, "errar tira metade");
        g.satisfaction = 80; g.startProfessor();
        for (float t = 0; t < 31 && g.question.active; t += STEP) g.update(Input(), STEP);
        check(!g.question.active && g.satisfaction == 40, "tempo esgotado tira metade");
    }
    {  // com a satisfação em 70% ou menos o professor não aparece
        Session s(mix64(base + 300));
        Game& g = *s.game;
        Input start; start.start = true;
        g.update(start, STEP);
        for (float t = 0; t < 900 && g.state != State::GameOver; t += STEP) {
            g.satisfaction = 55;  // os bônus de um quadro não chegam a passar de 70
            g.update(botInput(g), STEP);
            g.sounds.clear();
        }
        check(g.served >= 3 && g.professorVisits == 0, "professor só acima de 70%");
    }
    {  // botões de toque não podem se sobrepor, em qualquer situação
        Session s(mix64(base + 400));
        Game& g = *s.game;
        g.state = State::Playing;
        g.question.active = true;
        for (int foot = 0; foot < 2; foot++) {
            g.onFoot = foot;
            auto b = touchButtons(g, 1280, 720);
            for (size_t i = 0; i < b.size(); i++)
                for (size_t j = i + 1; j < b.size(); j++)
                    check(std::hypot(b[i].x - b[j].x, b[i].y - b[j].y) >= b[i].r + b[j].r, "botões de toque sobrepostos");
        }
    }
    // Mesma seed gera o mesmo mundo; seeds diferentes, mundos diferentes.
    World a(base), b(base), c(base + 1);
    check(a.buildChunk(3).size() == b.buildChunk(3).size() && a.station(5).name == b.station(5).name, "determinismo");
    check(a.station(5).name != c.station(5).name || a.station(5).s != c.station(5).s, "variação por seed");
    std::printf("%d/%d vitórias, %d vidas perdidas, %d falhas\n", wins, runs, lost, failures);
    return failures ? 1 : 0;
}

static void savePpm(const std::string& path, int w, int h, const std::vector<unsigned char>& rgb) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) { std::perror(path.c_str()); return; }
    std::fprintf(f, "P6\n%d %d\n255\n", w, h);
    std::fwrite(rgb.data(), 1, rgb.size(), f);
    std::fclose(f);
}

// Capturas de tela fora da janela, em momentos representativos.
static int shots(uint64_t seed, const std::string& dir, Gfx& gfx) {
    const int W = 1280, H = 720;
    Session s(seed);
    Game& g = *s.game;
    Scene scene(*s.world, seed, gfx);
    Camera cam;
    int failed = 0;
    auto save = [&](const std::string& name, const Menu* menu) {
        std::vector<unsigned char> rgb;
        if (gfx.capture(scene.build(g, cam, STEP, W, H, menu), rgb)) savePpm(dir + "/" + name + ".ppm", W, H, rgb);
        else failed++;
    };
    auto shot = [&](const std::string& name) {
        for (int i = 0; i < 40; i++) scene.build(g, cam, STEP, W, H);
        save(name, nullptr);
    };
    auto run = [&](float secs) {
        for (float t = 0; t < secs; t += STEP) { g.update(botInput(g), STEP); g.sounds.clear(); }
    };
    auto until = [&](auto pred) {
        for (float t = 0; t < 400 && !pred(); t += STEP) { g.update(botInput(g), STEP); g.sounds.clear(); }
    };
    shot("1-titulo");
    run(12);
    shot("2-viagem");
    scene.touch.show = true;
    shot("toque-trem");
    g.onFoot = true; g.footS = g.front - 9; g.footD = -3; scene.touch.stickY = -0.8f;
    shot("toque-a-pe");
    g.onFoot = false; scene.touch = TouchView();
    until([&] { return g.doorsOpen; });
    run(1.2f);
    shot("3-estacao");
    until([&] { return !g.doorsOpen; });
    run(8);
    cam.mode = 1; shot("4-cabine"); cam.mode = 0;
    until([&] { return g.hazard == Hazard::None && std::fabs(g.speed) > 8; });
    g.animals.clear();
    g.spawnAnimals(220, COW, 3);
    for (Animal& a : g.animals) a.courage = 1;
    until([&] { return g.onFoot; });
    run(1.4f);
    shot("5-espantar");
    cam.mode = 2;
    until([&] { return !g.onFoot; });
    shot("6-panorama");
    cam.mode = 0;
    g.rain = 1; g.rainTarget = 1;
    run(10);
    shot("7-chuva");
    g.rain = 0; g.rainTarget = 0;
    for (int kind = 0; kind < REGION_COUNT; kind++) {
        int i = 1;
        while (s.world->region(i) != kind) i++;
        g.front = (i + 0.5f) * World::REGION_LEN;
        g.nextStation = s.world->firstStationAfter(g.front + 200);
        g.hazard = Hazard::None; g.animals.clear(); g.speed = 0; g.messageTime = 0; g.question.active = false;
        std::string name = "r" + std::to_string(kind);
        shot(name.c_str());
    }
    Menu menu; menu.open = true;
    save("menu", &menu);
    menu.help = true;
    save("comandos", &menu);
    Input none;
    for (int i = 0; i < 4; i++) { g.invulnerable = 0; g.loseLife("Teste de fim de jogo"); }
    g.update(none, STEP);
    shot("8-fim");
    std::printf("%s: capturas em %s (%d falhas)\n", gfx.name(), dir.c_str(), failed);
    return failed ? 1 : 0;
}

int main(int argc, char** argv) {
    uint64_t seed = 0;
    bool fixed = false, demo = false, test = false;
    std::string shotDir, renderer = "auto", lang;
    // idioma do sistema, a menos que --lang diga outro
    int nloc = 0;
    if (SDL_Locale** loc = SDL_GetPreferredLocales(&nloc)) {
        if (nloc > 0) lang = loc[0]->language;
        SDL_free(loc);
    }
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--seed" && i + 1 < argc) { seed = std::strtoull(argv[++i], nullptr, 0); fixed = true; }
        else if (a == "--test") test = true;
        else if (a == "--demo") demo = true;
        else if (a == "--renderer" && i + 1 < argc) renderer = argv[++i];
        else if (a == "--lang" && i + 1 < argc) lang = argv[++i];
        else if (a == "--shots" && i + 1 < argc) shotDir = argv[++i];
        else {
            std::printf("uso: %s [--seed N] [--lang pt|en|es] [--renderer auto|opengl|vulkan|d3d12|metal] [--demo] [--test] [--shots DIR]\n", argv[0]);
            return a == "--help" ? 0 : 1;
        }
    }
    language = lang == "en" ? EN : lang == "es" ? ES : lang.empty() || lang == "pt" ? PT : EN;
    if (!fixed) seed = secureSeed();
    if (test) return selfTest(seed, 30);

    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");  // o toque é tratado em controls.h
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    std::unique_ptr<Gfx> gfx = createGfx(renderer, "Trilhos do Acaso", 1280, 720, !shotDir.empty());
    if (!gfx) {
        std::fprintf(stderr, "renderizador '%s' indisponível: %s\n", renderer.c_str(), SDL_GetError());
        SDL_Quit();
        return 1;
    }
    std::printf("renderizador: %s\n", gfx->name());
    SDL_Window* win = gfx->window;
    if (!shotDir.empty()) {
        int rc = shots(seed, shotDir, *gfx);
        gfx.reset();
        SDL_Quit();
        return rc;
    }

    std::unique_ptr<Session> session(new Session(seed));
    std::unique_ptr<Scene> scene(new Scene(*session->world, seed, *gfx));
    std::unique_ptr<Audio> audio(new Audio(seed));
    Camera cam;
    Input pending;
    Menu menu;
    bool running = true;
    auto openMenu = [&] { menu = Menu(); menu.open = true; };
    // recria o mundo (mesma seed ou outra), mantendo o modo escolhido
    auto restart = [&](bool newMap) {
        int mode = session->game->difficulty;
        if (newMap) seed = fixed ? mix64(seed) : secureSeed();
        audio.reset();
        scene.reset();
        session.reset(new Session(seed));
        session->game->difficulty = mode;
        scene.reset(new Scene(*session->world, seed, *gfx));
        audio.reset(new Audio(seed));
        cam = Camera();
        pending = Input();
        menu = Menu();
    };
    auto choose = [&] {
        if (menu.sel == 0) menu.open = false;
        else if (menu.sel == 1) menu.help = true;
        else if (menu.sel == 2) restart(false);
        else if (menu.sel == 3) restart(true);
        else if (menu.sel == 4) language = Lang((language + 1) % LANG_COUNT);
        else running = false;
    };
    Controls controls;
    Controls::Host host{win, menu, cam, pending, openMenu, choose};
    Uint64 last = SDL_GetPerformanceCounter();
    float acc = 0;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            Game& g = *session->game;
            if (e.type == SDL_EVENT_QUIT) running = false;
            if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST && g.state == State::Playing && !demo && !menu.open)
                openMenu();
            if (controls.handle(e, g, host)) continue;
            if (menu.open) {
                // item sob o mouse
                if ((e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) && !menu.help) {
                    int ww, wh;
                    SDL_GetWindowSize(win, &ww, &wh);
                    float y = (e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.y : e.button.y) / std::max(1, wh);
                    for (int i = 0; i < Menu::COUNT; i++)
                        if (y > Menu::itemY(i) - 0.02f && y < Menu::itemY(i) + 0.065f) {
                            menu.sel = i;
                            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) choose();
                        }
                }
                if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                    SDL_Scancode c = e.key.scancode;
                    bool ok = c == SDL_SCANCODE_RETURN || c == SDL_SCANCODE_KP_ENTER;
                    if (menu.help) {
                        if (ok || c == SDL_SCANCODE_ESCAPE) menu.help = false;
                    } else if (c == SDL_SCANCODE_ESCAPE || c == SDL_SCANCODE_P) menu.open = false;
                    else if (c == SDL_SCANCODE_W || c == SDL_SCANCODE_UP) menu.sel = (menu.sel + Menu::COUNT - 1) % Menu::COUNT;
                    else if (c == SDL_SCANCODE_S || c == SDL_SCANCODE_DOWN) menu.sel = (menu.sel + 1) % Menu::COUNT;
                    else if (ok) choose();
                }
                continue;
            }
            if (e.type == SDL_EVENT_MOUSE_MOTION && (e.motion.state & (SDL_BUTTON_LMASK | SDL_BUTTON_RMASK))) {
                if (g.onFoot) cam.footYaw += e.motion.xrel * 0.006f;
                else cam.yaw += e.motion.xrel * 0.006f;
                cam.pitch = clampf(cam.pitch + e.motion.yrel * 0.004f, -0.35f, 1.1f);
            }
            if (e.type == SDL_EVENT_MOUSE_WHEEL) cam.zoom = clampf(cam.zoom * (e.wheel.y > 0 ? 0.9f : 1.1f), 0.45f, 2.5f);
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                switch (e.key.scancode) {
                    case SDL_SCANCODE_ESCAPE:
                    case SDL_SCANCODE_P: openMenu(); break;
                    case SDL_SCANCODE_L:
                        if (g.state == State::Title) language = Lang((language + 1) % LANG_COUNT);
                        break;
                    case SDL_SCANCODE_M: audio->muted = !audio->muted; break;
                    case SDL_SCANCODE_C: cam.mode = (cam.mode + 1) % 3; cam.yaw = cam.pitch = 0; break;
                    case SDL_SCANCODE_RETURN:
                    case SDL_SCANCODE_KP_ENTER: pending.start = true; break;
                    case SDL_SCANCODE_W: case SDL_SCANCODE_UP: pending.notchUp = true; break;
                    case SDL_SCANCODE_S: case SDL_SCANCODE_DOWN: pending.notchDown = true; break;
                    case SDL_SCANCODE_E: pending.interact = true; break;
                    case SDL_SCANCODE_F: pending.doors = true; break;
                    case SDL_SCANCODE_R: pending.reverse = true; break;
                    case SDL_SCANCODE_SPACE: pending.action = true; break;
                    case SDL_SCANCODE_1: case SDL_SCANCODE_KP_1: pending.answer = 1; break;
                    case SDL_SCANCODE_2: case SDL_SCANCODE_KP_2: pending.answer = 2; break;
                    case SDL_SCANCODE_3: case SDL_SCANCODE_KP_3: pending.answer = 3; break;
                    case SDL_SCANCODE_4: case SDL_SCANCODE_KP_4: pending.answer = 4; break;
                    default: break;
                }
            }
        }

        // fim de jogo: um mundo inteiramente novo
        if (session->game->state == State::GameOver && pending.start && !menu.open) restart(true);
        Game& g = *session->game;

        Uint64 now = SDL_GetPerformanceCounter();
        float dt = std::min(0.1f, (float)(now - last) / SDL_GetPerformanceFrequency());
        last = now;
        const bool* k = SDL_GetKeyboardState(nullptr);
        if (g.onFoot) {
            float turn = (k[SDL_SCANCODE_RIGHT] ? 1.f : 0.f) - (k[SDL_SCANCODE_LEFT] ? 1.f : 0.f);
            cam.footYaw += turn * 2.2f * dt;
        } else {
            cam.footYaw = 0;
        }

        acc = menu.open ? 0 : acc + dt;
        while (acc >= STEP) {
            Input in = pending;
            if (g.onFoot) {
                // movimento relativo à câmera (as setas laterais apenas giram)
                float fy = (k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP] ? 1.f : 0.f) - (k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN] ? 1.f : 0.f);
                float fx = (k[SDL_SCANCODE_D] ? 1.f : 0.f) - (k[SDL_SCANCODE_A] ? 1.f : 0.f);
                float c = std::cos(cam.footYaw), sn = std::sin(cam.footYaw);
                in.moveS = fy * c - fx * sn;
                in.moveD = fy * sn + fx * c;
                in.run = k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT];
            } else {
                in.emergency = k[SDL_SCANCODE_SPACE];
                in.horn = k[SDL_SCANCODE_H];
            }
            controls.apply(in, g, cam, STEP);
            if (demo) in = botInput(g);
            g.update(in, STEP);
            pending = Input();
            acc -= STEP;
        }
        audio->update(g, menu.open);
        if (menu.open) controls.release();
        scene->touch = controls.view;
        int w, h;
        SDL_GetWindowSizeInPixels(win, &w, &h);
        gfx->render(scene->build(g, cam, menu.open ? 0 : dt, std::max(1, w), std::max(1, h), &menu));
#ifdef __EMSCRIPTEN__
        nextFrame();
#endif
    }
#ifdef __EMSCRIPTEN__
    EM_ASM({ location.reload(); });  // "sair" volta ao começo, com mundo novo
#endif
    controls.close();
    audio.reset();
    scene.reset();
    gfx.reset();
    SDL_Quit();
    return 0;
}
