// Simulação do jogo (sem nada gráfico, para poder ser testada sozinha).
#pragma once
#include "i18n.h"
#include "world.h"

struct Input {
    // pulsos (valem um quadro)
    bool notchUp = false, notchDown = false, interact = false, doors = false, action = false,
         reverse = false, start = false;
    int answer = 0;              // 1..3
    // contínuos
    bool emergency = false, horn = false, run = false;
    float moveS = 0, moveD = 0;  // a pé: ao longo da linha e lateral
};

enum class State { Title, Playing, Victory, GameOver };
enum Sound { SND_BELL, SND_HURT, SND_MOO, SND_GOOD, SND_BAD, SND_HIT, SND_SHOUT, SND_DOOR, SND_COUNT };

struct Animal {
    int species, look;
    float s, d, courage;
    float heading = 0, walk = 0, t = 0, fleeDelay = -1, cooldown = 0;
    bool fleeing = false, charging = false, gone = false;
};

struct Passenger {
    int look;
    float s, d, ts, td;          // posição e destino
    float wait, walk = 0, heading = 0;
    bool boarding, done = false;
};

struct Question {
    bool active = false;
    std::string text, options[3];
    int correct = 0;
    float time = 0, total = 1;
    int professor = 0;   // 0 = passageiro comum; 1 ou 2 = conta do professor
};

enum class Hazard { None, Animals, Tree, Signal, Brakes };

struct Difficulty {
    float eventGap;      // multiplica o intervalo entre eventos
    float brakeSlack, margin, minAhead;   // aviso dos obstáculos
    float stopZone, questionTime, penalty, tolerance, overspeedTime;
    float professorTime;   // para as duas contas
    float skittish, bullSpeed, sickPace, badWeather, passLimit;
    bool aids;           // distância de frenagem e dos obstáculos no painel
};
inline const Difficulty DIFFICULTIES[4] = {
    {1.6f,  1.6f, 260, 420, 22, 26, 0.6f, 1.30f, 6.0f, 30, 0.70f, 3.0f, 14, 0.2f, 220, true},
    {1.0f,  1.35f, 170, 340, 14, 18, 1.0f, 1.18f, 4.0f, 24, 0.40f, 3.6f, 20, 0.4f, 120, true},
    {0.6f,  1.2f, 100, 270, 9, 12, 1.5f, 1.11f, 2.5f, 18, 0.20f, 4.3f, 25, 0.65f, 80, true},
    {0.33f, 1.08f, 55, 200, 5, 8, 2.2f, 1.05f, 1.2f, 12, 0.05f, 5.0f, 30, 0.85f, 45, false},
};

class Game {
public:
    static constexpr int MAX_LIVES = 4;
    static constexpr int GOAL_STATIONS = 8;
    static constexpr float LOCO = 12.0f, CAR = 12.0f;

    World& world;
    Rng rng;
    State state = State::Title;
    int lives = MAX_LIVES, score = 0, served = 0, delivered = 0, onboard = 0, cars;
    float front = 20, speed = 0;   // posição da frente e velocidade (m/s, negativa = ré)
    int notch = 0;                 // -3..5
    bool reverseGear = false, emergency = false, horn = false;
    float satisfaction = 80, time = 0;
    int difficulty = 1;
    const Difficulty& diff() const { return DIFFICULTIES[difficulty]; }
    float maxSpeed, power, brakeForce;   // cada partida tem um trem diferente
    std::string driverName;

    bool onFoot = false;
    float footS = 0, footD = -3, footHeading = 0, footWalk = 0, shout = 0;

    int nextStation = 1;
    bool doorsOpen = false, stopped = false;  // stopped: parada atual já atendida
    std::vector<Passenger> passengers;

    Hazard hazard = Hazard::None;
    std::vector<Animal> animals;
    float hazardS = 0;             // posição de árvore / sinal / ponto de reparo
    int hazardWork = 0;            // ações restantes
    float signalTimer = 0;
    bool signalGreen = false;
    float brakePower = 1;

    float rain = 0, fog = 0, rainTarget = 0, fogTarget = 0, weatherTimer = 30;
    float eventTimer = 14, questionTimer = 28;
    Question question;
    static constexpr float PROF_MOOD = 70;   // o professor só aparece acima disto
    int professorDue = 1, professorVisits = 0;  // estações atendidas para a próxima visita
    bool sick = false;
    float sickTimer = 0;

    std::string message;
    float messageTime = 0;
    float hurtFlash = 0, invulnerable = 0, overspeed = 0, shake = 0;
    std::vector<Sound> sounds;     // consumidos pelo áudio a cada quadro

    Game(World& w, uint64_t seed);
    void update(const Input& in, float dt);
    void say(const std::string& m, float secs = 4.5f);
    float length() const { return LOCO + cars * CAR; }
    float tail() const { return front - length(); }
    float brakingDistance() const;
    bool atPlatform();             // parado e alinhado com a plataforma
    std::string prompt();          // dica contextual

    // usados pelos testes
    void spawnAnimals(float ahead, int species = -1, int count = 0);
    void spawnTree(float ahead);
    void spawnSignal(float ahead);
    void spawnBrakeFault();
    void startProfessor();
    void loseLife(const std::string& why);

private:
    void updateTrain(const Input& in, float dt);
    void updateFoot(const Input& in, float dt);
    void updateAnimals(float dt);
    void updateStation(const Input& in, float dt);
    void updateEvents(float dt);
    void updateQuestion(const Input& in, float dt);
    void askQuestion();
    void professorSum(int step);
    void preparePlatform();
    void clearHazard();
};
