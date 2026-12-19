#pragma once
#include "vista.h"
#include "modelos.h"
#include "aventura.h"
#include "extras.h"

namespace isla {
enum class Mode { Home, Play, Garage, Pause, Map, Finish, Games, Result, Shop };
enum class Act {
    None,
    Play,
    Garage,
    Back,
    Pause,
    Map,
    Sound,
    Traffic,
    Speed,
    Cam,
    Door,
    Horn,
    Go,
    Brake,
    Left,
    Right,
    Walk,
    Look,
    ReturnToRoad,
    Track,
    QuitTrack,
    Replay,
    Home,
    Another,
    Wardrobe,
    OutfitsTab,
    Wear,
    HuntMap,
    MapTab,
    ToggleEnemies,
    Attack,
    Swap,
    Green,
    Purple,
    Orange,
    SeekLaser,
    SeekSword,
    CarPrev,
    CarNext,
    Color0,
    Color1,
    Color2,
    Color3,
    Color4,
    Color5,
    Color6,
    Color7,
    Games,
    Waves,
    Daily,
    Retry,
    Race,
    Taxi,
    Boss,
    Shop,
    Ferry,
    Item0,
    ItemLast = Item0 + itemCount - 1,
    Portrait0,
    PortraitLast = Portrait0 + outfitCount - 1
};
constexpr Act portraitAction(int i) {
    return Act(int(Act::Portrait0) + i);
}
enum class Effect : uint8_t {
    Click,
    Ready,
    Collect,
    Finish,
    Bump,
    Horn,
    Horn1,
    Horn2,
    Horn3,
    Door,
    Step,
    Gate,
    Color,
    Laser,
    Saber,
    Pop,
    Shield,
    Pickup,
    Upgrade,
    Count
};
struct Sfx {
    void (*play)(Effect) = nullptr;
    void (*engine)(float, float, float, bool) = nullptr;
    void sound(Effect fx) {
        if (play)
            play(fx);
    }
};
struct Save {
    int type = 0, color = 0;
    bool sound = true, traffic = true, fast = false, overhead = false;
    uint32_t stars = 0;
    int best = 0;
    Adventure quest;
    Extras more;
    uint64_t bits() const;
    void restore(uint64_t value);
};
struct TrafficCar {
    V a, b, p; // vértices opuestos del bucle y centro del vehículo
    float distance = 0, yaw = 0, speed = 0, cruise = 0, wheel = 0;
    bool clockwise = true;
    int type = 0;
    Color paint = 0;
    float stalled = 0;
    void sample(float d, V& position, float& angle) const;
    void step(float dt);
};
struct Particle {
    V3 p, velocity;
    Color col;
    float life, total, size, spin;
    bool dust;
};
struct Finger {
    int id = -1;
    Act action = Act::None;
    V pos, origin;
    bool moved = false;
};
struct Button {
    Act act;
    V pos, half;
    bool contains(V p, float border = 0) const {
        return fabsf(pos.x - p.x) <= half.x + border && fabsf(pos.z - p.z) <= half.z + border;
    }
};
struct Game {
    Island land;
    Screen screen;
    Camera camera;
    Save save;
    Hunt hunt;
    bool outfits = false;
    int outfitIndex = 0;
    int prizeOutfit = -1;
    float prizeTime = 0;
    uint32_t announced = 0;
    int outfitProgress(int skin) const;
    bool unlocked(int skin) const;
    string requirement(int skin) const;
    void announceOutfits(float dt);
    Sfx audio;
    Mode mode = Mode::Home, previous = Mode::Home;
    array<Finger, 12> fingers{};
    vector<Button> buttons;
    vector<TrafficCar> traffic;
    vector<Particle> fx;
    Random rng;
    Mesh mobile, shadows;
    Canvas ui;
    float time = 0, menuTime = 0, clock = 0;
    bool walking = false, dirty = false;
    V car = start, child{};
    float yaw = 0, speed = 0, steer = 0, spin = 0, roll = 0, pitch = 0, carHeight = .016f;
    float childYaw = 0, phase = 0, run = 0;
    float camYaw = 0, camTilt = .347f, lookTimer = 0, displayYaw = 0;
    float collisionTime = 0, hornTime = 0, shake = 0, reverseDelay = 0, boostTime = 0, skid = 0;
    int assistSide = 0;
    float assistTime = 0, stuckTime = 0, escapeAngle = 0;
    bool brakeLamp = false;
    float celebration = 0, pop = 0;
    int lap = -1;
    float lapTime = 0, gateFx = 0;
    bool record = false, firstLap = false;
    V walkStick{}, walkCenter{};
    V location() const { return walking ? child : car; }
    Color paint() const { return save.color == rainbowPaint ? rainbow(time * .35f) : paints[save.color]; }
    // Retos: circuito con medallas y fantasma, oleadas y reto del día.
    Trial trial;
    Outcome outcome;
    int today = 0, practiceSeed = 0, medalWon = 0;
    float hintTime = 0;
    string hint;
    bool paintUnlocked(int i) const;
    string paintRule(int i) const;
    int medal() const { return medalFor(save.best); }
    int ghostTicks() const;
    bool ghost(V& p, float& angle) const;
    bool arena() const { return trial.kind == Event::Waves || trial.kind == Event::Boss; }
    bool racing() const { return trial.kind == Event::Race; }
    // Rampas: velocidad vertical, inclinación y rampa del último despegue.
    bool flying = false;
    float lift = 0, tilt = 0, lastAlong = 0;
    int lastRamp = -1;
    int jumps() const { return __builtin_popcount(save.more.jumps & ((1 << rampCount) - 1)); }
    // Versión 2.4: monedas, tienda, cofres con llave e Isla Nevada.
    float coinPop = 0;
    bool landChanged = false;
    array<V, chestCount> keySpots{}, chestSpots{};
    void earn(int coins);
    void buy(int item);
    void hide();
    void treasure();
    void travel();
    void reloadGraphics(Render& r);
    bool ferryOpen() const { return save.quest.peak >= ferryStars || save.more.island || save.more.stars2; }
    bool snowy() const { return save.more.island == 1; }
    void stunt(float dt);
    vector<V> taxiStops;
    bool beacon(V& p) const;
    void enterPlaza();
    void startRace();
    void startTaxi();
    void nextStop(float nearest, float farthest);
    void startBoss();
    void updateBoss(float dt);
    void hurtBoss(int amount);
    bool bossInReach(Weapon weapon) const;
    void strike();
    void defeat(Enemy& e);
    void drawBoss();
    int racePlace() const;
    bool busy() const { return save.traffic && !arena(); }
    Trial plan(int seed) const;
    string describe(const Trial& t) const;
    bool dailyDone() const { return today > 0 && save.more.dailyDay == (today & 0xffff); }
    void startWaves();
    void nextWave();
    void startDaily();
    void updateTrial(float dt);
    void scored(int type);
    void finishTrial(bool win);
    void leaveTrial();
    void drawTrial();
    int stars() const { return __builtin_popcount(save.stars); }
    bool down(Act a) const;
    void init(uint64_t state = 0, uint64_t progress = 0, const array<uint64_t, extraWords>& extra = {},
              int day = 0);
    bool adventure() const { return (save.quest.enabled || arena()) && lap < 0; }
    bool armed() const { return adventure() && walking && save.quest.equipped != Weapon::None; }
    void setupEnemies();
    void spawn(Enemy& e, bool initial);
    void updateHunt(float dt);
    void resetAttack();
    void attack();
    bool clearRay(V a, V b) const;
    int aim(Weapon weapon, int ignore = -1) const;
    Goal goal() const;
    void damage(Enemy& e, int amount);
    void tell(const string& label, Color c, float seconds);
    void drawHunt();
    void resetGraphics(Render& r);
    void resize(Screen s);
    void touch(int action, int id, float px, float py);
    void cancel();
    void back();
    void pause();
    void switchMode(Mode next);
    void sound(Effect effect) {
        if (save.sound)
            audio.sound(effect);
    }
    void perform(Act a);
    void step(float dt);
    void view(float dt);
    void draw();
    void interface();
    void populate();
    void reset(V p = start, float a = 0);
    void toStreet();
    void trackStart();
    void changeSeat();
    void pedestrian(float dt);
    void helpTurn();
    void drive(float dt);
    void others(float dt);
    void collide(float dt);
    void particles(V3 center, int count, bool dust, Color col = 0);
    void rewards(float dt);
    void decorate();
};
} // namespace isla
