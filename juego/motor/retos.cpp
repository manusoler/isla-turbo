#include "juego.h"

namespace isla {
namespace {
constexpr V plazaSpot{0, 12.5f}, plazaParking{-12, 26.49f};
constexpr const char* lowerNames[] = {"verdes", "morados", "naranjas"};
constexpr float taxiReach = 12.5f; // Basta con parar en la calzada, junto a la acera del pasajero.
// Carril y casilla de salida de cada rival, en metros desde el inicio de la recta.
constexpr float rivalLane[rivalCount] = {15.5f, 24.5f, 20}, rivalGrid[rivalCount] = {2, 2, 10};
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
    if (lap < 0 || racing())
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
// Oleadas y jefe comparten la plaza de la fuente: a pie, sin tráfico y con el coche aparcado.
void Game::enterPlaza() {
    auto& q = save.quest;
    lap = -1;
    leaveTrial();
    reset(plazaParking, -PI * .5f);
    walking = true;
    child = plazaSpot;
    childYaw = camYaw = 0;
    phase = run = 0;
    if (q.equipped == Weapon::None)
        q.equipped = q.has(Weapon::Laser) ? Weapon::Laser : Weapon::Sword;
    hunt.enemies.clear();
    hunt.born.clear();
    hunt.guide = -1;
}
void Game::startWaves() {
    auto& q = save.quest;
    if (!q.owned) {
        sound(Effect::Click);
        return;
    }
    enterPlaza();
    trial.kind = Event::Waves;
    trial.rest = 2.4f;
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
        earn(2 + t.wave);
        hunt.shields = 3;
        t.rest = 3.1f;
    } else if (t.kind == Event::Boss) {
        updateBoss(dt);
    } else if (t.kind == Event::Race) {
        if (t.rest > 0) {
            float before = t.rest;
            t.rest -= dt;
            if (ceilf(before) != ceilf(t.rest))
                sound(t.rest <= 0 ? Effect::Ready : Effect::Click);
            return;
        }
        t.clock += dt;
        for (int i = 0; i < rivalCount; i++) {
            auto& rival = t.rivals[i];
            // Arranque suave y un vaivén ligero para que no parezcan trenes.
            constexpr float t0 = 2;
            float v = (raceLaps * trackLength(rivalLane[i]) + 1.9f - rivalGrid[i]) / (rival.finish - t0 * .5f);
            float run = t.clock < t0 ? v * t.clock * t.clock / (2 * t0) : v * (t.clock - t0 * .5f);
            rival.s = rivalGrid[i] + run + 1.1f * sinf(t.clock * .9f + i * 2.1f) * sat(t.clock * .3f);
            rival.s = std::min(rival.s, raceLaps * trackLength(rivalLane[i]) + 14);
            trackPoint(rival.s, rivalLane[i], rival.p, rival.yaw);
            // Los rivales van sobre raíles. Al tocarlos, el coche del jugador se desliza hacia
            // un lado para poder adelantar en lugar de quedarse frenado detrás.
            V away = car - rival.p;
            float gap = away.len();
            if (gap < 2.6f) {
                V side = fwd(rival.yaw).right();
                if (dot(away, side) < 0)
                    side = -side;
                V next = car + side * std::min(2.6f - gap, 9 * dt);
                if (land.town.clear(next, 1.2f))
                    car = next;
                if (collisionTime <= 0) {
                    collisionTime = .6f;
                    sound(Effect::Bump);
                }
            }
        }
    } else if (t.kind == Event::Taxi) {
        t.left -= dt;
        if (!walking && fabsf(speed) < 2.6f && (car - t.stop).len2() < sq(taxiReach)) {
            if (!t.aboard) {
                t.aboard = true;
                sound(Effect::Door);
                nextStop(95, 230);
                tell("¡Llévame a la bandera!", 0x8cf5c0, 2.2f);
            } else {
                // Cada viaje da un poco menos de tiempo que el anterior, así la partida siempre acaba.
                const int bonus = std::max(8, 24 - 2 * t.done);
                t.aboard = false;
                t.done++;
                t.left = std::min(t.left + bonus, 99.f);
                t.total = std::max(t.total, t.left);
                pop = .587f;
                particles(at(car, 1.9f), 30, false);
                sound(Effect::Collect);
                t.rider = int(rng.next() % outfitCount);
                nextStop(50, 170);
                tell((t.done == 1 ? string("¡1 pasajero!") : "¡" + std::to_string(t.done) + " pasajeros!") + "  +" +
                         std::to_string(bonus) + " s",
                     0xffdd31, 2.2f);
            }
        }
        if (t.left <= 0)
            finishTrial(false);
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
    } else if (t.kind == Event::Taxi) {
        bool record = t.done > more.taxiBest;
        if (record) {
            more.taxiBest = std::min(t.done, 63);
            dirty = true;
        }
        earn(4 * t.done);
        outcome.win = record;
        outcome.title = record ? "¡Nuevo récord!" : t.done ? "¡Buen servicio!" : "¡Casi!";
        outcome.big = t.done == 1 ? "1 pasajero" : std::to_string(t.done) + " pasajeros";
        outcome.detail = "Récord: " + std::to_string(more.taxiBest) + "   ·   Cada viaje da tiempo extra";
    } else if (t.kind == Event::Race) {
        int place = racePlace();
        earn(place == 1 ? 20 + 5 * t.level : 5);
        outcome.win = place == 1;
        outcome.big = std::to_string(place) + ".º de " + std::to_string(rivalCount + 1);
        if (place == 1) {
            if (more.cup < t.level + 1) {
                more.cup = t.level + 1;
                dirty = true;
            }
            outcome.title = "¡" + string(cupNames[t.level]) + "!";
            outcome.detail = t.level < 2 ? "Siguiente: " + string(cupNames[t.level + 1]) + ", con rivales más rápidos"
                                         : string("¡Has ganado las tres copas!");
        } else {
            outcome.title = "¡Buena carrera!";
            outcome.detail = "Llega el primero para ganar la " + string(cupNames[t.level]);
        }
    } else if (t.kind == Event::Boss) {
        if (win) {
            more.bossWins = std::min(more.bossWins + 1, 15);
            earn(30);
            dirty = true;
            outcome.title = "¡Jefe derrotado!";
            outcome.big = "Rey Gelatina";
            outcome.detail = more.bossWins == 1 ? "Has ganado su traje. La próxima vez será más fuerte"
                                                : "Victorias: " + std::to_string(more.bossWins) +
                                                      "   ·   Cada vez vuelve más fuerte";
        } else {
            outcome.title = "¡Casi!";
            outcome.big = "Le quedaban " + std::to_string(std::max(1, t.boss.hp));
            outcome.detail = "Esquiva sus tres saltos y ataca mientras descansa";
        }
    } else if (t.kind == Event::Daily) {
        outcome.big = std::to_string(std::min(t.done, t.need)) + " / " + std::to_string(t.need);
        if (win) {
            bool first = !t.practice && today > 0 && !dailyDone();
            if (first) {
                more.dailyDay = today & 0xffff;
                more.dailyCount = std::min(more.dailyCount + 1, 1023);
                dirty = true;
            }
            earn(t.practice ? 5 : 20);
            outcome.title = t.practice ? "¡Práctica superada!" : "¡Reto conseguido!";
            outcome.detail = "Retos del día conseguidos: " + std::to_string(more.dailyCount);
        } else {
            outcome.title = "¡Casi!";
            outcome.detail = "Se acabó el tiempo. ¡Prueba otra vez!";
        }
    }
    sound(outcome.win ? Effect::Finish : Effect::Ready);
    if (outcome.win)
        particles(at(location(), 1.9f), 90, false);
    leaveTrial();
    lap = -1;
    switchMode(Mode::Result);
}
void Game::leaveTrial() {
    if (trial.kind == Event::None)
        return;
    bool plaza = arena();
    trial = {};
    if (plaza)
        setupEnemies();
    hunt.guide = -1;
    resetAttack();
}
bool Game::beacon(V& p) const {
    auto& t = trial;
    if (t.kind == Event::Taxi) {
        p = t.stop;
        return true;
    }
    if (t.kind != Event::Daily)
        return false;
    float best = 1.e9f;
    for (int i = 0; i < int(t.gems.size()); i++) {
        float d = (t.gems[i] - location()).len2();
        if (!(t.taken & (1u << i)) && d < best) {
            best = d;
            p = t.gems[i];
        }
    }
    return best < 1.e9f;
}
int Game::racePlace() const {
    // Durante la carrera se compara el avance. En la meta, el tiempo de llegada de cada rival.
    int place = 1;
    // Avance propio: el punto del carril central más cercano al coche.
    const float length = trackLength();
    float best = 1.e9f, along = 0;
    for (int k = 0; k < 96; k++) {
        V p;
        float angle;
        trackPoint(k * length / 96, 20, p, angle);
        float d = (p - car).len2();
        if (d < best) {
            best = d;
            along = k * length / 96;
        }
    }
    // La meta está 1,9 m después del origen del carril. Las puertas deshacen la ambigüedad.
    along -= 1.9f;
    if (lap < 3 && along > length * .7f)
        along -= length;
    if (lap > NCHECK - 3 && along < length * .3f)
        along += length;
    float mine = trial.done + along / length;
    for (int i = 0; i < rivalCount; i++) {
        auto& rival = trial.rivals[i];
        if (trial.done >= raceLaps)
            place += rival.finish < trial.clock;
        else
            place += (rival.s - 1.9f) / trackLength(rivalLane[i]) > mine;
    }
    return place;
}
void Game::startRace() {
    leaveTrial();
    trackStart();
    auto& t = trial;
    t.kind = Event::Race;
    t.level = std::min(save.more.cup, 2);
    t.rest = 3;
    // Segundos por vuelta de cada rival en las copas de bronce, plata y oro.
    constexpr float pace[3][rivalCount] = {{27, 29, 31.5f}, {18.75f, 20.4f, 22}, {11.8f, 12.6f, 13.6f}};
    for (int i = 0; i < rivalCount; i++) {
        t.rivals[i].s = rivalGrid[i];
        t.rivals[i].finish = raceLaps * pace[t.level][i] + 1;
        trackPoint(rivalGrid[i], rivalLane[i], t.rivals[i].p, t.rivals[i].yaw);
    }
    interface();
}
void Game::nextStop(float nearest, float farthest) {
    V from = car, chosen = trial.stop;
    for (int tries = 0; tries < 60; tries++) {
        V p = taxiStops[rng.next() % taxiStops.size()];
        float d = (p - from).len();
        if (d < nearest || d > farthest || (p - trial.stop).len2() < 100)
            continue;
        chosen = p;
        break;
    }
    trial.stop = chosen;
}
void Game::startTaxi() {
    lap = -1;
    leaveTrial();
    reset();
    if (taxiStops.empty()) {
        // Paradas en la acera, a media manzana. Se descartan las que tocan un árbol o una farola.
        for (int i = 0; i < 6; i++)
            for (int j = 0; j < 5; j++)
                for (int across = 0; across < 2; across++) {
                    V mid = across ? V{j * 60.f - 120, i * 60.f - 150} : V{i * 60.f - 150, j * 60.f - 120};
                    if (onCircuit(mid) || toRoad(mid) > 1)
                        continue;
                    for (float side : {-1.f, 1.f}) {
                        V p = mid + (across ? V{0, side * 9.6f} : V{side * 9.6f, 0});
                        if (fabsf(p.x) < 166 && fabsf(p.z) < 166 && !onCircuit(p) && land.town.clear(p, .95f))
                            taxiStops.push_back(p);
                    }
                }
    }
    auto& t = trial;
    t.kind = Event::Taxi;
    t.left = t.total = 60;
    t.rider = int(rng.next() % outfitCount);
    t.stop = car;
    nextStop(40, 120);
    tell("¡Recoge al pasajero!", 0xffdd31, 2.6f);
    switchMode(Mode::Play);
    sound(Effect::Ready);
}
// Saltos en las rampas. El coche despega al cruzar la cresta con velocidad.
void Game::stunt(float dt) {
    int ramp = -1;
    float along = 0, bump = rampHeight(car, &ramp, &along), ground = level(car) + bump;
    float mag = fabsf(speed);
    if (flying) {
        lift -= 19 * dt;
        carHeight += lift * dt;
        tilt = mix(tilt, std::clamp(lift * .035f, -.3f, .3f), follow(8, dt));
        if (carHeight - level(car) > 2.5f && lastRamp >= 0 && !(save.more.jumps & (1 << lastRamp))) {
            save.more.jumps |= 1 << lastRamp;
            earn(10);
            dirty = true;
            pop = .587f;
            sound(Effect::Collect);
            particles(at(car, carHeight + 1), 26, false, 0xffb13a);
            tell(jumps() == rampCount ? "¡Las seis rampas!"
                                      : "¡Salto " + std::to_string(jumps()) + " de " + std::to_string(rampCount) + "!",
                 0xffdd31, 2.6f);
        }
        if (carHeight <= ground) {
            flying = false;
            carHeight = ground;
            shake = std::max(shake, .07f);
            sound(Effect::Bump);
            particles(at(car, .3f), 10, true);
        }
    } else {
        if (ramp >= 0 && ramp == lastRamp && along * lastAlong < 0 && mag > 6) {
            flying = true;
            lift = std::min(9.f, 2.2f + mag * .42f);
            carHeight = level(car) + rampTop;
        } else {
            carHeight = mix(carHeight, ground, follow(bump > 0 ? 30 : 15, dt));
            // Morro arriba al subir y abajo al bajar, según el sentido de la marcha.
            V axis = ramp >= 0 && ramps[ramp].alongX ? V{1, 0} : V{0, 1};
            float heading = dot(fwd(yaw), axis) * (speed < 0 ? -1 : 1);
            float slope = ramp < 0 ? 0 : (along * heading < 0 ? .31f : -.31f) * fabsf(heading);
            tilt = mix(tilt, slope, follow(12, dt));
        }
        // En el aire se conserva la rampa del despegue para poder premiar el salto.
        lastRamp = ramp;
        lastAlong = along;
    }
}
void Game::drawTrial() {
    auto& m = mobile;
    auto& t = trial;
    // Estrellas que flotan sobre las rampas donde aún no se ha saltado.
    if (mode == Mode::Play || mode == Mode::Pause)
        for (int i = 0; i < rampCount; i++) {
            if ((save.more.jumps & (1 << i)) || (ramps[i].p - location()).len2() > sq(120.f))
                continue;
            m.pose = Pose{at(ramps[i].p, 4.3f + .25f * sinf(time * 2.4f + i))}.yaw(time * 1.7f + i);
            star(m, .85f);
            m.pose = Pose{at(ramps[i].p, 0)};
            m.rod({0, 5.4f, 0}, {0, 20, 0}, .16f, .04f, 0xffe9a8, 5, Luz, false);
        }
    m.pose = {};
    if (mode == Mode::Play || mode == Mode::Pause)
        for (int i = 0; i < chestCount; i++) {
            V k = keySpots[i], c = chestSpots[i];
            if (!(save.more.keysTaken & (1 << i)) && (k - location()).len2() < sq(90.f)) {
                // Llave dorada que gira, con un haz de luz para verla desde lejos.
                m.pose = Pose{at(k, 1.25f + .15f * sinf(time * 2.6f + i))}.yaw(time * 2.2f).roll(.5f);
                m.rod({0, .28f, 0}, {0, .3f, 0}, .3f, .3f, 0xffc21a, 12, Oro);
                m.cylinder({0, .29f, 0}, .17f, .07f, 0x7a5a12, 10);
                m.rod({0, .05f, 0}, {0, -.62f, 0}, .07f, .07f, 0xffc21a, 6, Oro);
                m.box({.13f, -.5f, 0}, {.2f, .09f, .09f}, 0xffc21a, Oro);
                m.box({.1f, -.32f, 0}, {.14f, .09f, .09f}, 0xffc21a, Oro);
                m.pose = Pose{at(k, 0)};
                m.rod({0, 2.6f, 0}, {0, 16, 0}, .12f, .03f, 0xffe9a8, 5, Luz, false);
                shadows.ground(at(k, .21f), .9f, .9f, 0x19142f, Sombra);
            }
            if ((c - location()).len2() > sq(90.f))
                continue;
            const bool open = save.more.chests & (1 << i);
            m.pose = Pose{at(c, level(c))}.yaw(i * 1.3f);
            m.box({0, .42f, 0}, {1.5f, .84f, 1.f}, open ? 0x7a5230 : 0x9a5a26);
            for (float s : {-1.f, 1.f})
                m.box({s * .62f, .42f, 0}, {.14f, .88f, 1.04f}, 0xffc21a, Oro);
            Pose base = m.pose;
            m.pose = base.moved({0, .84f, .5f}).pitch(open ? 1.9f : 0);
            m.roundBox({0, .2f, -.5f}, {1.54f, .4f, 1.04f}, .16f, open ? 0x7a5230 : 0xb06a2c);
            for (float s : {-1.f, 1.f})
                m.box({s * .62f, .2f, -.5f}, {.15f, .44f, 1.08f}, 0xffc21a, Oro);
            m.pose = base;
            if (!open) {
                m.box({0, .72f, -.53f}, {.3f, .34f, .08f}, 0xffd544, Oro);
                m.pose = Pose{at(c, 0)};
                if (save.more.keys > 0)
                    m.rod({0, 2.4f, 0}, {0, 14, 0}, .12f, .03f, 0x9fe8ff, 5, Luz, false);
            } else {
                m.ball({0, .8f, 0}, {.55f, .22f, .35f}, 0xffd02e, 8, 4, Oro);
            }
            shadows.ground(at(c, .21f), 2.3f, 1.8f, 0x19142f, Sombra);
        }
    m.pose = {};
    if (snowy() && mode != Mode::Home && mode != Mode::Garage) {
        // Copos alrededor de la cámara. Cada uno cae en su columna y vuelve a empezar arriba.
        V3 eye = camera.p;
        for (int i = 0; i < 150; i++) {
            float a = i * 12.9898f, b = i * 78.233f;
            float fx0 = sinf(a) * 43758.547f, fz0 = sinf(b) * 24634.633f, fy0 = sinf(a + b) * 13758.21f;
            fx0 -= floorf(fx0), fz0 -= floorf(fz0), fy0 -= floorf(fy0);
            float fall = fy0 * 16 - time * (1.6f + fx0);
            fall -= floorf(fall / 16) * 16;
            V3 p{floorf(eye.x / 36) * 36 + fx0 * 36, fall, floorf(eye.z / 36) * 36 + fz0 * 36};
            // Elegir la copia más cercana de la columna para rodear siempre a la cámara.
            p.x += roundf((eye.x - p.x) / 36) * 36 + .8f * sinf(time + i);
            p.z += roundf((eye.z - p.z) / 36) * 36;
            float r = .08f + .07f * fz0;
            m.tri(p + V3{-r, 0, 0}, p + V3{r, 0, 0}, p + V3{0, r * 1.7f, 0}, white, Luz);
            m.tri(p + V3{0, 0, -r}, p + V3{0, 0, r}, p + V3{0, r * 1.7f, 0}, white, Luz);
        }
    }
    if (t.kind == Event::Taxi) {
        V p = t.stop;
        Color c = t.aboard ? 0x4dffa6 : 0xffdd31;
        if (!t.aboard) {
            // El pasajero espera en la acera mirando a la calzada y saluda con un saltito.
            V road = p;
            float best = 1.e9f;
            for (float a : {0.f, PI * .5f, PI, PI * 1.5f}) {
                V q = p + fwd(a) * 6;
                if (toRoad(q) < best) {
                    best = toRoad(q);
                    road = q;
                }
            }
            float hop = fabsf(sinf(time * 5)) * .18f;
            m.pose = Pose{at(p, level(p) + hop)}.yaw((road - p).dir());
            walker(m, time * 6, .12f, time, paints[t.rider % 6], t.rider);
            shadows.ground(at(p, .22f), 1.1f, 1.1f, 0x19142f, Sombra);
        } else {
            m.pose = Pose{at(p, level(p))};
            m.cylinder({0, 2.2f, 0}, .07f, 4.4f, 0xfdfdfd, 6);
            for (int k = 0; k < 6; k++)
                m.face({.42f + (k % 3) * .44f, 4 - (k / 3) * .44f, 0}, .44f, .44f, (k + k / 3) % 2 ? ink : white);
        }
        m.pose = Pose{at(p, .2f)};
        m.rod({0, 5.4f, 0}, {0, 30, 0}, .24f, .05f, c, 5, Luz, false);
        for (int k = 0; k < 20; k++) {
            float a = k * TAU / 20 + time, b = a + TAU / 40;
            V3 u = at(fwd(a)), v = at(fwd(b));
            m.quad(u * 1.9f, v * 1.9f, v * 2.25f, u * 2.25f, c, Luz);
        }
        m.pose = {};
    }
    if (t.kind == Event::Boss)
        drawBoss();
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
