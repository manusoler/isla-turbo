#include "juego.h"

namespace isla {
namespace {
constexpr V zones[] = {{30, 113},  {30, 92},    {62, 90},   {90, 48},    {151, 91},    {150, 0},   {105, -30},
                       {90, -120}, {32, -150},  {-30, -86}, {-85, -146}, {-150, -61},  {-90, -11}, {-52, 29},
                       {-11, 7},   {-151, 113}, {-32, 148}, {153, -147}, {-151, -146}, {-6, -30}};
constexpr int zoneCount = int(sizeof(zones) / sizeof(zones[0]));
constexpr float radius = .73f;
inline int weaponGoal(Weapon w) {
    return w == Weapon::Laser ? 3 : 4;
}
inline float attackRange(const Adventure& q, Weapon w) {
    return w == Weapon::Laser ? 23.f : q.complete(1) ? 6.35f : 3.85f;
}
} // namespace

// El formato de la partida anterior continúa siendo válido independientemente de las misiones.
uint64_t Adventure::bits() const {
    uint64_t value = uint64_t(0x43) << 56;
    for (int k = 0; k < 3; k++)
        value |= uint64_t(std::clamp(count[k], 0, 16383)) << (k * 14);
    value |= uint64_t(peak & 31) << 42;
    // La cuarta cifra binaria ocupa el bit libre 47. Los tres bits de la versión 2.0 no se mueven.
    value |= uint64_t(skin & 8) << 44;
    value |= uint64_t(skin & 7) << 53;
    return value | (uint64_t(owned & 3) << 48) | (uint64_t(equipped) << 50) | (uint64_t(enabled) << 52);
}
void Adventure::restore(uint64_t value) {
    if (value >> 56 != 0x43)
        return;
    for (int k = 0; k < 3; k++)
        count[k] = (value >> (14 * k)) & 16383;
    peak = (value >> 42) & 31;
    skin = int(((value >> 53) & 7) | ((value >> 44) & 8));
    if (skin >= outfitCount)
        skin = 0;
    owned = (value >> 48) & 3;
    int w = (value >> 50) & 3;
    if (w < 1 || w > 2 || !(owned & w))
        w = owned & 1 ? 1 : owned & 2 ? 2 : 0;
    equipped = Weapon(w);
    enabled = (value >> 52) & 1;
}
int Game::outfitProgress(int skin) const {
    if (skin < 0 || skin >= outfitCount)
        return 0;
    const auto& q = save.quest;
    switch (outfitList[skin].rule) {
        case Unlock::Free:
            return 0;
        case Unlock::Stars:
            return q.peak;
        case Unlock::Lap:
            return save.best > 0;
        case Unlock::Green:
            return q.count[0];
        case Unlock::Purple:
            return q.count[1];
        case Unlock::Orange:
            return q.count[2];
        case Unlock::Missions:
            return q.stars();
        case Unlock::Weapons:
            return q.has(Weapon::Laser) + q.has(Weapon::Sword);
        case Unlock::Monsters:
            return q.count[0] + q.count[1] + q.count[2];
        case Unlock::Boss:
            return save.more.bossWins;
        case Unlock::Jumps:
            return jumps();
    }
    return 0;
}
bool Game::unlocked(int skin) const {
    return skin >= 0 && skin < outfitCount && outfitProgress(skin) >= outfitList[skin].target;
}
string Game::requirement(int skin) const {
    if (skin < 0 || skin >= outfitCount)
        return {};
    const auto& entry = outfitList[skin];
    auto total = std::to_string(entry.target);
    switch (entry.rule) {
        case Unlock::Free:
            return "Listo para la aventura";
        case Unlock::Stars:
            return entry.target == 1 ? "Recoge una estrella" : "Recoge " + total + " estrellas";
        case Unlock::Lap:
            return "Completa una vuelta";
        case Unlock::Green:
            return "Derrota a " + total + " verdes";
        case Unlock::Purple:
            return "Derrota a " + total + " morados";
        case Unlock::Orange:
            return "Derrota a " + total + " naranjas";
        case Unlock::Missions:
            return "Termina las tres misiones";
        case Unlock::Weapons:
            return "Busca la pistola y la espada";
        case Unlock::Monsters:
            return "Derrota a " + total + " monstruos";
        case Unlock::Boss:
            return "Vence al jefe en Retos";
        case Unlock::Jumps:
            return "Salta en las " + total + " rampas";
    }
    return {};
}
void Game::announceOutfits(float dt) {
    prizeTime = std::max(0.f, prizeTime - dt);
    if (prizeTime > 0 || lap >= 0)
        return;
    prizeOutfit = -1;
    // Si un mismo golpe da varios trajes, se muestra un retrato por turno.
    for (int i = 1; i < outfitCount; ++i) {
        if ((announced & (1u << i)) || !unlocked(i))
            continue;
        announced |= 1u << i;
        prizeOutfit = i;
        prizeTime = 3.35f;
        sound(Effect::Upgrade);
        return;
    }
}
void Game::resetAttack() {
    hunt.delay = hunt.swing = hunt.shieldTime = hunt.hit = hunt.regen = 0;
    hunt.noticeTime = hunt.streakTime = 0;
    hunt.streak = 0;
    hunt.shields = 3;
    hunt.beams = {};
    hunt.target = -1;
}
void Game::tell(const string& label, Color c, float seconds) {
    hunt.notice = label;
    hunt.noticeColor = c;
    hunt.noticeTime = seconds;
}
void Game::setupEnemies() {
    hunt = Hunt();
    hunt.enemies.reserve(zoneCount * 4);
    for (int i = 0; i < zoneCount; i++) {
        for (int j = 0; j < 4; j++) {
            Enemy e;
            e.type = (j + i) % 3;
            if (i == 0)
                e.type = j < 2 ? 0 : j - 1;
            e.phase = hunt.rng.range(0, TAU);
            e.angle = hunt.rng.range(-PI, PI);
            e.home = zones[i] + V{j % 2 ? 5.f : -4.f, j >= 2 ? 5.f : -6.f};
            if (i == 0) {
                constexpr V welcome[] = {{27, 111}, {35, 106}, {39, 113}, {25, 101}};
                e.home = welcome[j];
            }
            spawn(e, true);
            hunt.enemies.push_back(e);
        }
    }
}
void Game::spawn(Enemy& e, bool initial) {
    V center = e.home;
    // Elegir una nueva posición en el barrio. De vez en cuando se cambia de barrio.
    if (!initial && hunt.rng.pick(3) == 0)
        center = zones[hunt.rng.pick(zoneCount)];
    for (int i = 0; i < 110; i++) {
        if (i == 60 || i == 85)
            center = zones[hunt.rng.pick(zoneCount)];
        V p = i == 0 && initial ? center : center + fwd(hunt.rng.range(0, TAU)) * hunt.rng.range(2.3f, 14.f);
        if (onCircuit(p) || !land.town.clear(p, 1.346f) || (p - car).len2() < 36 ||
            (p - location()).len2() < sq(initial ? 6.f : 12.f))
            continue;
        bool free = true;
        for (auto& o : hunt.enemies)
            if (o.alive() && (p - o.p).len2() < sq(4.23f))
                free = false;
        for (auto& d : pickups)
            if ((p - d.p).len2() < sq(3.12f))
                free = false;
        for (auto q : prizes)
            if ((p - q).len2() < sq(2.37f))
                free = false;
        if (!free)
            continue;
        e.home = e.p = p;
        // Con la primera ronda superada, tres de cada diez son variantes de su color.
        e.kind = Enemy::Normal;
        e.lift = 0;
        if (save.quest.rounds() > 0 && hunt.rng.pick(10) < (snowy() ? 5 : 3))
            e.kind = e.type == 0 ? Enemy::Runner : e.type == 1 ? Enemy::Flyer : Enemy::Big;
        e.hp = e.full = e.kind == Enemy::Big ? 3 : e.life();
        e.respawn = e.retreat = e.blink = 0;
        e.birth = initial ? 0 : .45f;
        e.angle = (location() - p).dir();
        return;
    }
    e.hp = 0;
    e.respawn = .8f;
}
bool Game::clearRay(V a, V b) const {
    // Probar el rayo por encima del suelo. No disparar a través de muros.
    int n = std::max(1, int(ceilf((b - a).len() / .38f)));
    for (int j = 1; j < n; j++) {
        V q = mix(a, b, float(j) / n);
        for (int i : land.town.around(q)) {
            auto& o = land.town.items[i];
            if (o.height > 1.005f && o.push(q, .068f).len2() > 0)
                return false;
        }
    }
    return true;
}
Goal Game::goal() const {
    Goal result;
    if (!adventure())
        return result;
    auto& q = save.quest;
    float best = 1.e7f;
    if (hunt.guide >= 3 || q.owned != 3) {
        for (int k = 0; k < int(sizeof(pickups) / sizeof(pickups[0])); k++) {
            auto& d = pickups[k];
            if (q.has(d.item))
                continue;
            if (hunt.guide >= 3 && hunt.guide != weaponGoal(d.item))
                continue;
            if (q.owned != 0 && hunt.guide >= 0 && hunt.guide < 3)
                continue;
            float dist = (d.p - location()).len2();
            if (dist < best) {
                best = dist;
                result = {d.p, weaponGoal(d.item), k};
            }
        }
        if (result.valid())
            return result;
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < int(hunt.enemies.size()); i++) {
            auto& e = hunt.enemies[i];
            if (!e.alive() || (walking && e.kind == Enemy::Runner))
                continue; // A pie no se guía hacia los veloces: solo se atrapan en coche.
            if (!pass) {
                if (hunt.guide >= 0 && hunt.guide < 3 && e.type != hunt.guide)
                    continue;
                if (hunt.guide < 0 && q.done(e.type))
                    continue;
            }
            float d = (e.p - location()).len2();
            if (d < best) {
                best = d;
                result = {e.p, e.type, i};
            }
        }
        if (result.valid())
            break;
    }
    return result;
}
int Game::aim(Weapon w, int ignore) const {
    if (!armed() || w == Weapon::None || !save.quest.has(w))
        return -1;
    float limit = attackRange(save.quest, w);
    int target = -1;
    float best = 1.e6f;
    V front = fwd(camYaw);
    for (int i = 0; i < int(hunt.enemies.size()); i++) {
        auto& e = hunt.enemies[i];
        if (!e.alive() || e.birth > .21f || ignore == i)
            continue;
        if (w == Weapon::Sword && e.kind == Enemy::Flyer && e.lift > 1)
            continue; // La espada no llega a los voladores.
        V d = e.p - child;
        float distance = d.len();
        if (distance > limit)
            continue;
        float score = distance;
        if (distance > 3.f)
            score += std::max(0.f, .67f - dot(d.unit(), front)) * 5.2f;
        if (e.type == hunt.guide)
            score -= 1.4f;
        if (score >= best || !clearRay(child, e.p))
            continue;
        target = i;
        best = score;
    }
    return target;
}
void Game::damage(Enemy& e, int amount) {
    if (!armed() || !e.alive() || mode != Mode::Play)
        return;
    e.hp -= amount;
    if (e.hp > 0) {
        e.blink = .215f;
        e.retreat = .156f;
        particles(at(e.p, 1.16f + e.lift), 6, false, 0xffdb65);
        return;
    }
    defeat(e);
}
// Cuenta un monstruo vencido, con arma o atrapado con el coche.
void Game::defeat(Enemy& e) {
    auto& q = save.quest;
    V3 center = at(e.p, 1.16f + e.lift);
    e.hp = 0;
    e.respawn = e.wave || e.once ? 1.e9f : hunt.rng.range(9.f, 15.f);
    if (e.kind == Enemy::Big) {
        // Se parte en dos pequeños que salen corriendo en direcciones opuestas.
        for (float side : {-1.f, 1.f}) {
            Enemy mini;
            mini.type = e.type;
            mini.kind = Enemy::Mini;
            mini.once = true;
            mini.wave = e.wave;
            mini.pace = e.wave ? e.pace * 1.3f : 1.5f;
            mini.hp = mini.full = 1;
            mini.home = e.home;
            mini.p = e.p + fwd(e.angle).right() * (side * .9f);
            if (!land.town.clear(mini.p, .5f))
                mini.p = e.p;
            mini.angle = e.angle;
            mini.phase = hunt.rng.range(0, TAU);
            mini.birth = .3f;
            mini.retreat = .5f;
            hunt.born.push_back(mini);
        }
    }
    particles(center, 16, false, monsterColor[e.type]);
    earn(e.kind == Enemy::Big ? 2 : 1);
    particles(center, 9, false);
    hunt.streak = hunt.streakTime > 0 ? hunt.streak + 1 : 1;
    hunt.streakTime = 2.7f;
    hunt.lastType = e.type;
    sound(Effect::Pop);
    int& count = q.count[e.type];
    const int round = q.rounds();
    const bool pending = !q.done(e.type);
    count = std::min(count + 1, 16383);
    dirty = true;
    if (count == goals[e.type]) {
        particles(at(child, 1.83f), 38, false);
        string label = "¡" + string(upgrades[e.type]) + "!";
        if (q.stars() == 3)
            label = "¡Tres misiones!  +  " + string(upgrades[e.type]);
        tell(label, 0xffdd31, 3.8f);
        if (hunt.guide == e.type)
            hunt.guide = -1;
    } else if (q.rounds() > round) {
        // Con la primera ronda superada, cada ronda nueva trae monstruos más rápidos.
        particles(at(child, 1.83f), 46, false);
        sound(Effect::Upgrade);
        tell("¡Ronda " + std::to_string(round + 1) + " superada!", 0xffdd31, 3.8f);
        if (hunt.guide == e.type)
            hunt.guide = -1;
    } else if (round > 0 && pending && q.done(e.type)) {
        tell("¡" + string(names[e.type]) + " completados!", monsterColor[e.type], 2.6f);
        if (hunt.guide == e.type)
            hunt.guide = -1;
    }
    scored(e.type);
}
void Game::attack() {
    if (!armed() || mode != Mode::Play || hunt.delay > 0)
        return;
    auto& q = save.quest;
    bool laser = q.equipped == Weapon::Laser;
    int target = aim(q.equipped);
    V forward = target >= 0 ? (hunt.enemies[target].p - child).unit() : fwd(camYaw);
    // Contra el jefe se apunta a él cuando no hay otro monstruo a tiro.
    const bool bossAim = trial.kind == Event::Boss && target < 0 && bossInReach(q.equipped);
    if (bossAim)
        forward = (trial.boss.p - child).unit();
    if (forward.len2() < .3f)
        forward = fwd(camYaw);
    childYaw = hunt.burstYaw = forward.dir();
    hunt.swing = hunt.delay = laser ? .435f : .586f;
    if (!laser) {
        sound(Effect::Saber);
        for (auto& e : hunt.enemies) {
            if (!e.alive() || e.birth > .21f)
                continue;
            if ((e.p - child).len() >= attackRange(q, Weapon::Sword) || !clearRay(child, e.p))
                continue;
            if (e.kind == Enemy::Flyer && e.lift > 1) {
                if (hunt.noticeTime <= 0)
                    tell("¡Al volador, con el láser!", aqua, 1.8f);
                continue;
            }
            damage(e, 2);
        }
        if (bossAim && bossInReach(Weapon::Sword))
            hurtBoss(2);
        return;
    }
    sound(Effect::Laser);
    int second = q.complete(0) ? aim(q.equipped, target) : -1;
    V3 origin = at(child + forward * 1.13f + forward.right() * .339f, level(child) + 1.159f);
    const int shots = q.complete(0) ? 2 : 1;
    for (int i = 0; i < shots; i++) {
        int id = i ? second : target;
        if (i && id < 0)
            id = target;
        V3 end;
        if (id >= 0) {
            auto& e = hunt.enemies[id];
            end = at(e.p, level(e.p) + (e.type == 1 ? 1.37f : 1.027f) + e.lift);
            if (e.alive())
                damage(e, 1);
        } else if (bossAim) {
            end = at(trial.boss.p, trial.boss.y + 2.3f);
            hurtBoss(1);
        } else {
            float distance = 1;
            for (; distance < 21; distance += .42f)
                if (!land.town.clear(child + forward * distance, .075f))
                    break;
            end = origin + at(forward * (distance - .88f));
        }
        if (i) {
            end += at(forward.right() * .273f, .086f);
            origin += at(forward.right() * .199f, .067f);
        }
        hunt.beams[i] = {origin, end, .158f};
    }
}
bool Game::bossInReach(Weapon weapon) const {
    auto& b = trial.boss;
    if (trial.kind != Event::Boss || b.hp <= 0 || b.y > 1.5f)
        return false;
    float reach = weapon == Weapon::Sword ? attackRange(save.quest, weapon) + 2.2f : attackRange(save.quest, weapon);
    return (b.p - child).len() < reach;
}
void Game::hurtBoss(int amount) {
    auto& b = trial.boss;
    if (b.hp <= 0)
        return;
    if (b.phase != Boss::Tired) {
        // Despierto no le entra nada: hay que esperar a que se canse.
        if (b.block <= 0) {
            b.block = .9f;
            sound(Effect::Shield);
            particles(at(b.p, b.y + 2.4f), 6, false, 0xd8f6ff);
            if (hunt.noticeTime <= 0)
                tell("¡Espera a que se canse!", aqua, 1.7f);
        }
        return;
    }
    b.hp -= amount;
    b.hurt = .22f;
    sound(Effect::Pop);
    particles(at(b.p, 2.6f), 9, false, 0xffdb65);
    if (b.hp <= 0) {
        b.hp = 0;
        particles(at(b.p, 2.6f), 60, false, monsterColor[0]);
        finishTrial(true);
    }
}
void Game::startBoss() {
    auto& q = save.quest;
    if (!q.owned || q.rounds() < 1)
        return;
    enterPlaza();
    auto& t = trial;
    t.kind = Event::Boss;
    auto& b = t.boss;
    b.level = std::min(save.more.bossWins, 8);
    b.hp = b.full = 30 + 8 * b.level;
    b.p = b.from = b.to = {0, -15};
    b.phase = Boss::Wait;
    b.timer = 2.6f;
    hunt.shields = 3;
    hunt.shieldTime = 0;
    tell("¡Esquiva sus saltos!", 0xffdd31, 2.6f);
    switchMode(Mode::Play);
    sound(Effect::Ready);
}
void Game::updateBoss(float dt) {
    auto& b = trial.boss;
    if (trial.failed) {
        finishTrial(false);
        return;
    }
    b.hurt = std::max(0.f, b.hurt - dt);
    b.block = std::max(0.f, b.block - dt);
    b.timer -= dt;
    const float impact = 3.3f;
    if (b.phase == Boss::Jump) {
        float u = sat(1 - b.timer / b.span);
        b.p = mix(b.from, b.to, u);
        b.y = 7.5f * 4 * u * (1 - u);
        if (b.timer > 0)
            return;
        b.p = b.to;
        b.y = 0;
        b.jumps++;
        shake = std::max(shake, .09f);
        sound(Effect::Bump);
        particles(at(b.p, .4f), 22, true);
        if ((child - b.p).len() < impact)
            strike();
        if (b.jumps >= 3) {
            b.phase = Boss::Tired;
            b.timer = std::max(3.f, 3.8f - .1f * b.level);
            b.jumps = 0;
            // Cada descanso del jefe devuelve un escudo: los combates largos siguen siendo justos.
            hunt.shields = std::min(3, hunt.shields + 1);
            if (hunt.noticeTime <= 0)
                tell("¡Ahora! ¡Ataca!", 0x8cf5c0, 1.8f);
            // A partir de la tercera victoria llama a algún pequeño, que sale por el lado opuesto.
            const int helpers = b.level >= 5 ? 2 : b.level >= 2 ? 1 : 0;
            const float back = (b.p - child).dir();
            for (int i = 0; i < helpers; i++) {
                Enemy mini;
                mini.type = i % 3;
                mini.kind = Enemy::Mini;
                mini.once = mini.wave = true;
                mini.pace = 1.25f;
                mini.hp = mini.full = 1;
                mini.p = mini.home = b.p + fwd(back + (i ? .7f : -.7f)) * 5.5f;
                if (!land.town.clear(mini.p, .6f))
                    continue;
                mini.phase = hunt.rng.range(0, TAU);
                mini.birth = .45f;
                hunt.born.push_back(mini);
            }
        } else {
            b.phase = Boss::Wait;
            b.timer = std::max(.45f, .8f - .05f * b.level);
        }
        return;
    }
    if (b.timer > 0)
        return;
    // Salta hacia donde está el jugador ahora. El aro rojo del suelo avisa de dónde caerá.
    V to = child;
    if (to.len() < 7)
        to = (to.len() < .1f ? V{0, 1} : to.unit()) * 7; // Nunca cae encima de la fuente.
    if (to.len() > 33)
        to = to.unit() * 33;
    b.from = b.p;
    b.to = to;
    b.phase = Boss::Jump;
    b.timer = b.span = std::max(1.f, 1.5f - .06f * b.level);
}
// Un golpe al jugador gasta un escudo. En la plaza, sin escudos se acaba el reto.
void Game::strike() {
    auto& h = hunt;
    if (h.shieldTime > 0)
        return;
    h.hit = .36f;
    h.regen = 4.1f;
    h.shieldTime = 1.81f;
    h.shields--;
    sound(Effect::Shield);
    particles(at(child, 1.12f), 8, false, aqua);
    if (h.shields > 0)
        return;
    if (arena()) {
        trial.failed = true;
        h.shieldTime = 9;
        return;
    }
    h.shields = 3;
    h.shieldTime = 5.1f;
    if (h.noticeTime <= 0)
        tell("¡Escudo burbuja!", aqua, 1.6f);
    for (auto& o : h.enemies)
        if ((o.p - child).len2() < 100)
            o.retreat = 1.25f;
}
void Game::updateHunt(float dt) {
    if (!adventure()) {
        hunt.noticeTime = std::max(0.f, hunt.noticeTime - dt);
        return;
    }
    auto& h = hunt;
    auto& q = save.quest;
    for (auto timeLeft : {&h.delay, &h.swing, &h.hit, &h.shieldTime, &h.regen, &h.noticeTime, &h.streakTime})
        *timeLeft = std::max(0.f, *timeLeft - dt);
    for (auto& b : h.beams)
        b.left = std::max(0.f, b.left - dt);
    if (walking) {
        for (auto& d : pickups) {
            if (q.has(d.item) || (d.p - child).len2() > sq(2.17f) || !clearRay(child, d.p))
                continue;
            q.owned |= int(d.item);
            q.equipped = d.item;
            resetAttack();
            dirty = true;
            if (h.guide == weaponGoal(d.item))
                h.guide = -1;
            sound(Effect::Pickup);
            particles(at(d.p, 1.42f), 24, false, d.item == Weapon::Laser ? aqua : violet);
            tell(d.item == Weapon::Laser ? "¡Pistola láser!" : "¡Espada láser!",
                 d.item == Weapon::Laser ? aqua : 0xff9ee9, 2.4f);
        }
    }
    const bool waves = arena();
    // Cada ronda superada acelera un poco a los monstruos del paseo libre.
    const float hurry = (1 + .1f * std::min(q.rounds(), 6)) * (snowy() ? 1.2f : 1.f);
    if (h.shields < 3 && h.regen <= 0 && !waves) {
        h.shields++;
        h.regen = 2.1f;
    }
    // Los pequeños recién nacidos ocupan el hueco de otro ya vencido para no crecer sin límite.
    for (auto& baby : h.born) {
        bool placed = false;
        for (auto& o : h.enemies)
            if (o.once && !o.alive()) {
                o = baby;
                placed = true;
                break;
            }
        if (!placed)
            h.enemies.push_back(baby);
    }
    h.born.clear();
    // Solo los monstruos cercanos persiguen a pie. El coche es siempre un refugio.
    for (size_t k = 0; k < h.enemies.size(); k++) {
        auto& e = h.enemies[k];
        if (!e.alive()) {
            if (e.wave || e.once)
                continue;
            e.respawn -= dt;
            if (e.respawn <= 0)
                spawn(e, false);
            continue;
        }
        e.blink = std::max(0.f, e.blink - dt);
        e.birth = std::max(0.f, e.birth - dt);
        e.retreat = std::max(0.f, e.retreat - dt);
        if (e.wave && e.birth > .45f)
            continue; // Aún no ha aparecido.
        e.detour = std::max(0.f, e.detour - dt);
        V d = location() - e.p;
        if (d.len2() > sq(68.f))
            continue;
        float dist = d.len();
        V forward = d.unit(), toward = forward;
        float stride = (e.type == 0 ? 1.99f : e.type == 1 ? 2.54f : 1.61f) *
                       (e.wave ? e.pace : e.kind == Enemy::Mini ? e.pace * hurry : hurry);
        if (e.kind == Enemy::Big)
            stride *= .8f;
        // El veloz no pelea: huye a pie y en coche. Se le atrapa tocándolo con el coche en marcha.
        const bool runner = e.kind == Enemy::Runner && !e.wave;
        const bool scared = runner && dist < 17 && (walking || fabsf(speed) > 1.5f);
        if (runner && !walking && dist < 4.f && fabsf(speed) > 2.5f) {
            tell("¡Atrapado!", 0xffdd31, 1.6f);
            defeat(e);
            continue;
        }
        bool chase = !runner && armed() &&
                     (e.wave || (dist < (e.type == 1 ? 25.f : 21.5f) && (child - e.home).len() < 38));
        float height = e.kind == Enemy::Flyer ? (chase && dist < 3.2f ? 0.f : 2.1f) : 0.f;
        e.lift = mix(e.lift, height, follow(4, dt));
        if (e.retreat > 0) {
            toward = -forward;
            stride = 4.88f;
        } else if (scared) {
            // Del coche escapa calle adelante más que hacia los lados, para que se le pueda alcanzar.
            toward = walking ? -forward : (fwd(yaw) * (speed < 0 ? -1.f : 1.f) * .65f - forward * .35f).unit();
            stride = walking ? 6.1f : 7.5f;
        } else if (chase) {
            if (dist < 1.516f) {
                toward = {};
                if (h.shieldTime <= 0 && e.lift < .6f && clearRay(e.p, child)) {
                    e.retreat = .918f;
                    strike();
                }
            }
        } else {
            V dest = e.home + fwd(time * .631f + e.phase) * 1.52f;
            toward = dest - e.p;
            stride = std::min(1.47f, toward.len());
            toward = toward.unit();
            if (walking && dist < 3.6f) {
                toward = -forward;
                stride = 1.64f;
            }
        }
        if (dist < 37)
            e.angle = lerpAngle(e.angle, d.dir(), follow(5.5f, dt));
        V delta = toward * (stride * dt);
        auto avoid = [&](V other, float r) {
            V away = e.p - other;
            float distance = away.len();
            if (distance < r) {
                V n = distance < .0001f ? fwd(e.phase) : away / distance;
                delta += n * std::min(r - distance, dt * 11.f);
            }
        };
        if (walking)
            avoid(child, 1.23f);
        avoid(car, 2.99f);
        if (busy())
            for (auto& t : traffic)
                avoid(t.p, 2.93f);
        for (size_t i = 0; i < h.enemies.size(); i++)
            if (i != k && h.enemies[i].alive() && (h.enemies[i].p - e.p).len2() < 3.24f)
                avoid(h.enemies[i].p, 1.77f);
        if (delta.len2() > sq(.81f))
            delta = delta.unit() * .81f;
        auto move = [&](V step) {
            V next = e.p + step;
            if (!onCircuit(next) && land.town.clear(next, radius)) {
                e.p = next;
                return true;
            }
            return false;
        };
        if (move(delta)) {
        } else if (e.wave || scared) {
            // En las oleadas rodean bancos y fuentes. Mantienen el lado elegido mientras dure
            // el rodeo para no quedarse dudando delante del obstáculo.
            const float length = delta.len(), heading = delta.dir();
            if (e.detour <= 0)
                e.lean = k % 2 ? 1 : -1;
            e.detour = 1.2f;
            bool moved = false;
            for (int attempt = 0; attempt < 2 && !moved; attempt++) {
                for (float turn : {.6f, 1.1f, 1.6f, 2.2f, 2.8f})
                    if ((moved = move(fwd(heading + e.lean * turn) * length)))
                        break;
                if (!moved)
                    e.lean = -e.lean;
            }
        } else {
            bool a = move({delta.x, 0}), b = move({0, delta.z});
            if (!a && !b)
                move(delta.right() * (k % 2 ? 1.f : -1.f));
        }
    }
    if (armed()) {
        if (down(Act::Attack))
            attack();
        h.target = aim(q.equipped);
        if (h.swing > .211f)
            childYaw = h.burstYaw;
        else if (h.target >= 0 && walkStick.len() < .14f)
            childYaw = lerpAngle(childYaw, (h.enemies[h.target].p - child).dir(), follow(9.f, dt));
    } else
        h.target = -1;
}
} // namespace isla
