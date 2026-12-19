#include "juego.h"

namespace isla {
namespace {
constexpr V plazaSpot{0, 12.5f}, plazaParking{-12, 26.49f};
constexpr const char* lowerNames[] = {"verdes", "morados", "naranjas"};
string seconds(float t) {
    return std::to_string(int(t + .5f)) + " s";
}
} // namespace

bool Game::paintUnlocked(int i) const {
    if (i == goldPaint)
        return medal() >= 3;
    if (i == rainbowPaint)
        return save.more.waveBest >= rainbowWave;
    return i >= 0 && i < NPAINT;
}
string Game::paintRule(int i) const {
    if (i == goldPaint)
        return "Gana la medalla de oro en el circuito";
    if (i == rainbowPaint)
        return "Supera " + std::to_string(rainbowWave) + " oleadas seguidas";
    return {};
}
// El fantasma corre al ritmo de la siguiente medalla. Con el oro ganado, corre a tu récord.
int Game::ghostTicks() const {
    int m = medal();
    return m < 3 ? medalTicks[m] : save.best;
}
bool Game::ghost(V& p, float& angle) const {
    if (lap < 0)
        return false;
    const float total = trackLength() + 1.9f, t0 = 1.6f, T = ghostTicks() * .01f;
    float v = total / std::max(1.f, T - t0 * .5f);
    float s = lapTime < t0 ? v * lapTime * lapTime / (2 * t0) : v * (lapTime - t0 * .5f);
    trackPoint(std::min(s, total), 20, p, angle);
    return true;
}
Trial Game::plan(int seed) const {
    Trial t;
    t.kind = Event::Daily;
    Random r{uint32_t(seed) * 2654435761u + 0x9e3779b9u};
    if (!r.s)
        r.s = 4711;
    for (int i = 0; i < 5; i++)
        r.next();
    auto& q = save.quest;
    int kind = r.pick(4);
    if (!q.enabled || (kind == 1 && !q.owned) || (kind == 2 && !q.has(Weapon::Sword)) ||
        (kind == 3 && !q.has(Weapon::Laser)))
        kind = 0;
    t.task = Task(kind);
    if (t.task == Task::Gems) {
        // Un camino de cruces vecinos desde la calle de salida, sin pasar dos veces por el mismo.
        for (int attempt = 0; attempt < 24 && t.gems.size() < 8; attempt++) {
            t.gems.clear();
            int ix = 3, iz = 4;
            uint64_t seen = uint64_t(1) << (iz * 6 + ix);
            while (t.gems.size() < 8) {
                int options[4][2], n = 0;
                for (int k = 0; k < 4; k++) {
                    int x = ix + (k == 0) - (k == 1), z = iz + (k == 2) - (k == 3);
                    if (x < 0 || x > 5 || z < 0 || z > 5 || (x == 1 && z == 4) ||
                        (seen & (uint64_t(1) << (z * 6 + x))))
                        continue;
                    options[n][0] = x;
                    options[n++][1] = z;
                }
                if (!n)
                    break;
                int k = r.pick(n);
                ix = options[k][0];
                iz = options[k][1];
                seen |= uint64_t(1) << (iz * 6 + ix);
                t.gems.push_back({ix * 60.f - 150, iz * 60.f - 150});
            }
        }
        t.need = int(t.gems.size());
        t.left = 80;
    } else if (t.task == Task::Colour) {
        t.color = r.pick(3);
        t.need = 4;
        t.left = 120;
    } else {
        t.need = 6;
        t.left = 100;
    }
    t.total = t.left;
    return t;
}
string Game::describe(const Trial& t) const {
    string n = std::to_string(t.need);
    switch (t.task) {
        case Task::Gems:
            return "Recoge " + n + " gemas en " + seconds(t.total);
        case Task::Colour:
            return "Derrota a " + n + " " + lowerNames[t.color] + " en " + seconds(t.total);
        case Task::Sword:
            return "Derrota a " + n + " solo con la espada";
        case Task::Laser:
            return "Derrota a " + n + " solo con el láser";
    }
    return {};
}
void Game::startWaves() {
    auto& q = save.quest;
    if (!q.owned) {
        sound(Effect::Click);
        return;
    }
    lap = -1;
    leaveTrial();
    reset(plazaParking, -PI * .5f);
    trial.kind = Event::Waves;
    trial.rest = 2.4f;
    walking = true;
    child = plazaSpot;
    childYaw = camYaw = 0;
    phase = run = 0;
    if (q.equipped == Weapon::None)
        q.equipped = q.has(Weapon::Laser) ? Weapon::Laser : Weapon::Sword;
    hunt.enemies.clear();
    hunt.guide = -1;
    tell("¡Defiende la plaza!", 0xffdd31, 2.3f);
    switchMode(Mode::Play);
    sound(Effect::Ready);
}
void Game::nextWave() {
    auto& t = trial;
    t.wave++;
    hunt.enemies.clear();
    const int n = std::min(3 + 2 * t.wave, 17);
    for (int i = 0; i < n; i++) {
        Enemy e;
        e.wave = true;
        e.type = t.wave == 1 ? 0 : t.wave == 2 ? i % 2 : hunt.rng.pick(3);
        e.hp = e.full = e.life() + (t.wave - 1) / 2;
        e.pace = std::min(3.4f, 1 + .22f * (t.wave - 1));
        e.phase = hunt.rng.range(0, TAU);
        bool placed = false;
        for (int tries = 0; tries < 80 && !placed; tries++) {
            V p = fwd(hunt.rng.range(0, TAU)) * hunt.rng.range(23.f, 33.f);
            if (!land.town.clear(p, 1.346f) || (p - child).len2() < sq(13.f) || (p - car).len2() < 30)
                continue;
            placed = true;
            for (auto& o : hunt.enemies)
                if ((o.p - p).len2() < sq(2.7f))
                    placed = false;
            e.home = e.p = p;
        }
        if (!placed)
            continue;
        e.birth = .45f + .28f * i;
        e.angle = (child - e.p).dir();
        hunt.enemies.push_back(e);
    }
    hunt.shields = 3;
    hunt.shieldTime = hunt.regen = 0;
    tell("Oleada " + std::to_string(t.wave), 0xffdd31, 1.9f);
    sound(Effect::Ready);
}
void Game::startDaily() {
    lap = -1;
    leaveTrial();
    bool practice = dailyDone();
    Trial next = plan(practice ? today * 31 + ++practiceSeed : today);
    next.practice = practice;
    reset();
    trial = next;
    auto& q = save.quest;
    hunt.guide = trial.task == Task::Colour ? trial.color : -1;
    if (trial.task == Task::Sword)
        q.equipped = Weapon::Sword;
    if (trial.task == Task::Laser)
        q.equipped = Weapon::Laser;
    tell(describe(trial), 0xffdd31, 4.2f);
    switchMode(Mode::Play);
    sound(Effect::Ready);
}
void Game::scored(int type) {
    auto& t = trial;
    if (t.kind != Event::Daily || t.task == Task::Gems)
        return;
    Weapon used = save.quest.equipped;
    bool valid = t.task == Task::Colour  ? type == t.color
                 : t.task == Task::Sword ? used == Weapon::Sword
                                         : used == Weapon::Laser;
    if (valid)
        t.done++;
    else if (t.task != Task::Colour && hunt.noticeTime <= 0)
        tell(t.task == Task::Sword ? "¡Solo vale la espada!" : "¡Solo vale el láser!", 0xff9ee9, 1.8f);
}
void Game::updateTrial(float dt) {
    auto& t = trial;
    if (t.kind == Event::Waves) {
        if (t.failed) {
            finishTrial(false);
            return;
        }
        if (t.rest > 0) {
            t.rest -= dt;
            if (t.rest <= 0)
                nextWave();
            return;
        }
        for (auto& e : hunt.enemies)
            if (e.alive())
                return;
        int before = save.more.waveBest;
        if (t.wave > before) {
            save.more.waveBest = t.wave;
            dirty = true;
        }
        if (before < rainbowWave && t.wave >= rainbowWave)
            tell("¡Pintura arcoíris para tu coche!", 0xffdd31, 3.4f);
        else
            tell("¡Oleada " + std::to_string(t.wave) + " superada!", 0x8cf5c0, 2.4f);
        particles(at(child, 1.9f), 40, false);
        sound(Effect::Upgrade);
        hunt.shields = 3;
        t.rest = 3.1f;
    } else if (t.kind == Event::Daily) {
        t.left -= dt;
        for (int i = 0; i < int(t.gems.size()); i++) {
            if ((t.taken & (1u << i)) || (t.gems[i] - location()).len2() > sq(walking ? 3.f : 6.f))
                continue;
            t.taken |= 1u << i;
            t.done++;
            pop = .587f;
            particles(at(t.gems[i], 1.7f), 24, false, 0x35e8ff);
            sound(Effect::Collect);
        }
        if (t.done >= t.need)
            finishTrial(true);
        else if (t.left <= 0)
            finishTrial(false);
    }
}
void Game::finishTrial(bool win) {
    auto& t = trial;
    auto& more = save.more;
    outcome = {};
    outcome.kind = t.kind;
    outcome.win = win;
    if (t.kind == Event::Waves) {
        int cleared = t.wave - 1;
        outcome.win = cleared > 0 && cleared >= more.waveBest;
        outcome.title = outcome.win ? "¡Nuevo récord!" : cleared > 0 ? "¡Bien luchado!" : "¡Casi!";
        outcome.big = cleared == 1 ? "1 oleada" : std::to_string(cleared) + " oleadas";
        outcome.detail = "Récord: " + std::to_string(more.waveBest) +
                         (more.waveBest < rainbowWave
                              ? "   ·   Pintura arcoíris al superar " + std::to_string(rainbowWave)
                              : "   ·   Pintura arcoíris ganada");
    } else if (t.kind == Event::Daily) {
        outcome.big = std::to_string(std::min(t.done, t.need)) + " / " + std::to_string(t.need);
        if (win) {
            bool first = !t.practice && today > 0 && !dailyDone();
            if (first) {
                more.dailyDay = today & 0xffff;
                more.dailyCount = std::min(more.dailyCount + 1, 1023);
                dirty = true;
            }
            outcome.title = t.practice ? "¡Práctica superada!" : "¡Reto conseguido!";
            outcome.detail = "Retos del día conseguidos: " + std::to_string(more.dailyCount);
        } else {
            outcome.title = "¡Casi!";
            outcome.detail = "Se acabó el tiempo. ¡Prueba otra vez!";
        }
    }
    sound(outcome.win ? Effect::Finish : Effect::Ready);
    leaveTrial();
    switchMode(Mode::Result);
}
void Game::leaveTrial() {
    if (trial.kind == Event::None)
        return;
    bool waves = arena();
    trial = {};
    if (waves)
        setupEnemies();
    hunt.guide = -1;
    resetAttack();
}
void Game::drawTrial() {
    auto& m = mobile;
    auto& t = trial;
    if (t.kind != Event::Daily)
        return;
    for (int i = 0; i < int(t.gems.size()); i++) {
        if (t.taken & (1u << i))
            continue;
        V p = t.gems[i];
        if ((p - location()).len2() > sq(150.f))
            continue;
        float a = time * 2.1f + i * 1.3f, y = 1.9f + .22f * sinf(a);
        m.pose = Pose{at(p, y)}.yaw(a);
        m.rod({0, 0, 0}, {0, 1.05f, 0}, .68f, 0, 0x35e8ff, 6, Pintura, false);
        m.rod({0, 0, 0}, {0, -1.05f, 0}, .68f, 0, 0x12b7e6, 6, Pintura, false);
        m.pose = Pose{at(p, .2f)};
        // Un haz de luz alto para ver la gema desde lejos.
        m.rod({0, 3.4f, 0}, {0, 26, 0}, .2f, .05f, 0xb9fbff, 5, Luz, false);
        shadows.ground(at(p, .216f), 2.3f, 1.5f, 0x0b3d5c, Sombra);
    }
    m.pose = {};
}
} // namespace isla
