#include "juego.h"
namespace isla {
constexpr float CAR_RADIUS = 1.135f, FOOT_RADIUS = .433f;
constexpr float ENDS[] = {1.059f, -1.059f, 0.f};
constexpr float SEGMENTS[] = {-1.09f, 0.f, 1.09f};
constexpr uint32_t ALL_STARS = (1u << Nstars) - 1;
uint64_t Save::bits() const {
    uint64_t b = type | (color << 2) | (sound << 5) | (traffic << 6) | (fast << 7) | (overhead << 8);
    return b | (uint64_t(stars & ALL_STARS) << 9) | (uint64_t(std::clamp(best, 0, 9999999)) << 33) |
           (uint64_t(0x15) << 57);
}
void Save::restore(uint64_t value) {
    if (value >> 57 != 0x15)
        return;
    type = std::min(2, int(value & 3));
    color = std::min(NPAINT - 1, int((value >> 2) & 7));
    sound = value & 32;
    traffic = value & 64;
    fast = value & 128;
    overhead = value & 256;
    stars = (value >> 9) & ALL_STARS;
    best = (value >> 33) & 0xffffff;
}
void TrafficCar::sample(float d, V& position, float& angle) const {
    // El carril derecho queda al interior si se recorre el rectángulo en sentido horario.
    float offset = clockwise ? 3.53f : -3.53f;
    V lo = a + V{offset, offset}, hi = b - V{offset, offset};
    float radius = clockwise ? 6.26f : 11.77f;
    float lengths[] = {hi.x - lo.x - 2 * radius, hi.z - lo.z - 2 * radius};
    float perimeter = 2 * (lengths[0] + lengths[1]) + TAU * radius;
    float u = fmodf(clockwise ? d : -d, perimeter);
    if (u < 0)
        u += perimeter;
    V q{lo.x + radius, lo.z};
    for (int i = 0; i < 4; i++) {
        float rot = PI * .5f * (i + 1), len = lengths[i % 2];
        V dir = fwd(rot);
        if (u <= len) {
            position = q + dir * u;
            angle = wrap(rot + (clockwise ? 0 : PI));
            return;
        }
        q += dir * len;
        u -= len;
        V center = q + dir.right() * radius;
        if (u <= radius * PI * .5f || i == 3) {
            rot += u / radius;
            position = center - fwd(rot).right() * radius;
            angle = wrap(rot + (clockwise ? 0 : PI));
            return;
        }
        q = center + dir * radius;
        u -= radius * PI * .5f;
    }
}
void TrafficCar::step(float dt) {
    distance += speed * dt;
    wheel = wrap(wheel + speed * dt / .44f);
    sample(distance, p, yaw);
}
void Game::populate() {
    traffic.clear();
    auto add = [&](V a, V b, float d, float cruise, bool clockwise, Color color, int type) {
        TrafficCar t;
        t.a = a;
        t.b = b;
        t.clockwise = clockwise;
        t.distance = d;
        t.cruise = cruise;
        t.speed = cruise;
        t.paint = color;
        t.type = type;
        t.step(0);
        traffic.push_back(t);
    };
    add({-150, -150}, {150, 150}, 84, 7.44f, true, 0x3299ef, 2);
    add({-150, -150}, {150, 150}, 385, 7.44f, true, 0xffb92f, 0);
    add({-150, -150}, {150, 150}, 650, 7.44f, true, 0xff6564, 1);
    add({-150, -150}, {150, 150}, 951, 7.44f, true, 0x0cc99e, 0);
    add({-150, -150}, {150, 150}, 226, 6.25f, false, 0xff84ae, 0);
    add({-150, -150}, {150, 150}, 685, 6.25f, false, 0xf79a34, 2);
    add({-150, -150}, {150, 150}, 1048, 6.25f, false, 0x72d1ff, 1);
    add({-90, -90}, {90, 30}, 125, 6.65f, true, 0xb06afd, 1);
    add({-90, -90}, {90, 30}, 387, 6.65f, true, 0xff9218, 2);
    add({-30, -30}, {30, 90}, 56, 6.57f, true, 0x44bde8, 0);
    add({-30, -30}, {30, 90}, 202, 6.57f, true, 0xffcc26, 2);
    add({30, 30}, {90, 90}, 24, 5.75f, true, 0x71d45a, 1);
    add({30, 30}, {90, 90}, 144, 5.75f, true, 0xff9122, 0);
    add({90, -90}, {150, 90}, 61, 6.2f, true, 0xff79ad, 0);
    add({-150, -90}, {-90, 30}, 67, 6.81f, true, 0x2285cf, 0);
}
void Game::init(uint64_t state, uint64_t progress, const array<uint64_t, extraWords>& extra, int day) {
    save.restore(state);
    save.quest.restore(progress);
    for (int i = 0; i < extraWords; i++)
        save.more.restore(i, extra[i]);
    today = day;
    land.theme = save.more.island;
    landChanged = false;
    trial = {};
    outcome = {};
    medalWon = 0;
    if (!paintUnlocked(save.color))
        save.color = 0;
    save.quest.peak = std::max(save.quest.peak, stars());
    if (!unlocked(save.quest.skin))
        save.quest.skin = 0;
    outfits = false;
    outfitIndex = save.quest.skin;
    announced = 0;
    prizeTime = 0;
    prizeOutfit = -1;
    for (int i = 0; i < outfitCount; ++i)
        if (unlocked(i))
            announced |= 1u << i;
    land.create();
    populate();
    hide();
    reset();
    setupEnemies();
    switchMode(Mode::Home);
    view(0);
}
void Game::resetGraphics(Render& r) {
    if (land.scenes.empty() || land.scenes.front().mesh.indices.empty())
        land.create();
    if (!r.init(land))
        INFO("No se pudo iniciar OpenGL");
    landChanged = false;
}
// Tras viajar de isla hay que volver a subir el paisaje a la tarjeta gráfica.
void Game::reloadGraphics(Render& r) {
    if (!landChanged)
        return;
    if (land.scenes.empty() || land.scenes.front().mesh.indices.empty())
        land.create();
    r.reload(land);
    landChanged = false;
}
void Game::earn(int coins) {
    if (coins <= 0)
        return;
    save.more.coins = std::min(save.more.coins + coins, 16383);
    coinPop = .5f;
    dirty = true;
}
void Game::buy(int item) {
    auto& more = save.more;
    const int group = item / 3, slot = item % 3 + 1;
    if (!(more.owned & (1 << item))) {
        int price = shopItems[item].price;
        if (more.coins < price) {
            int missing = price - more.coins;
            hint = missing == 1 ? "Te falta 1 moneda" : "Te faltan " + std::to_string(missing) + " monedas";
            hintTime = 2.4f;
            sound(Effect::Bump);
            return;
        }
        more.coins -= price;
        more.owned |= 1 << item;
        more.worn[group] = slot;
        sound(Effect::Upgrade);
    } else {
        // Tocar lo que ya llevas puesto lo quita.
        more.worn[group] = more.worn[group] == slot ? 0 : slot;
        sound(group == 2 && more.worn[group] ? Effect(int(Effect::Horn1) + slot - 1) : Effect::Color);
    }
    dirty = true;
}
// Seis llaves y seis cofres escondidos dentro de las manzanas, lejos de la calzada.
void Game::hide() {
    Random pick;
    pick.s = 5521;
    int found = 0;
    V spots[2 * chestCount];
    for (float spacing : {70.f, 50.f, 30.f})
        for (int tries = 0; tries < 8000 && found < 2 * chestCount; tries++) {
            V p{roundf(pick.range(-160, 160)), roundf(pick.range(-160, 160))};
            if (onCircuit(p) || toRoad(p) < ROAD + 9 || p.len() < 40 || !land.town.clear(p, 1.6f) ||
                !land.reachable(p))
                continue;
            bool far = true;
            for (int i = 0; i < found; i++)
                far = far && (spots[i] - p).len() > spacing;
            for (auto star : homePrizes)
                far = far && (star - p).len() > 7;
            for (auto& d : pickups)
                far = far && (d.p - p).len() > 8;
            if (far)
                spots[found++] = p;
        }
    for (int i = 0; i < chestCount; i++) {
        keySpots[i] = spots[2 * i];
        chestSpots[i] = spots[2 * i + 1];
    }
}
// Llaves y cofres solo se cogen a pie.
void Game::treasure() {
    auto& more = save.more;
    if (!walking)
        return;
    for (int i = 0; i < chestCount; i++) {
        if (!(more.keysTaken & (1 << i)) && (child - keySpots[i]).len2() < sq(1.9f)) {
            more.keysTaken |= 1 << i;
            more.keys++;
            dirty = true;
            sound(Effect::Pickup);
            particles(at(keySpots[i], 1.3f), 22, false, 0xffd02e);
            tell("¡Una llave! Busca un cofre", 0xffdd31, 2.6f);
        }
        if ((more.chests & (1 << i)) || (child - chestSpots[i]).len2() > sq(2.5f))
            continue;
        if (!more.keys) {
            if (hunt.noticeTime <= 0)
                tell("Necesitas una llave", 0xff9ee9, 1.8f);
            continue;
        }
        more.keys--;
        more.chests |= 1 << i;
        bool last = more.chests == (1 << chestCount) - 1;
        earn(last ? 140 : 40);
        pop = .587f;
        sound(last ? Effect::Finish : Effect::Upgrade);
        particles(at(chestSpots[i], 1.4f), last ? 90 : 44, false);
        tell(last ? "¡Todos los cofres!  +140 monedas" : "¡Cofre abierto!  +40 monedas", 0xffdd31, 3);
    }
}
// Ferry entre Isla Turbo e Isla Nevada. Cada isla guarda sus propias estrellas.
void Game::travel() {
    auto& more = save.more;
    lap = -1;
    leaveTrial();
    std::swap(save.stars, more.stars2);
    more.island ^= 1;
    land.theme = more.island;
    land.create();
    landChanged = true;
    taxiStops.clear();
    celebration = 0;
    hintTime = 0;
    reset();
    setupEnemies();
    dirty = true;
    switchMode(Mode::Play);
    sound(Effect::Finish);
    tell(string("¡Bienvenido a ") + islandNames[more.island] + "!", 0xffdd31, 3.4f);
}
void Game::resize(Screen s) {
    screen = s;
    cancel();
    view(0);
    interface();
}
void Game::reset(V p, float a) {
    car = p;
    yaw = camYaw = a;
    walking = false;
    child = car;
    speed = steer = spin = roll = pitch = 0;
    brakeLamp = false;
    flying = false;
    lift = tilt = lastAlong = 0;
    lastRamp = -1;
    carHeight = level(car);
    lookTimer = collisionTime = reverseDelay = shake = assistTime = stuckTime = boostTime = skid = 0;
    camTilt = save.overhead ? .968f : .342f;
    fx.clear();
    resetAttack();
    cancel();
}
void Game::trackStart() {
    lap = 0;
    firstLap = !save.best;
    lapTime = gateFx = 0;
    reset({-115, 50}, PI * .5f);
    switchMode(Mode::Play);
    sound(Effect::Ready);
}
void Game::toStreet() {
    if (lap >= 0) {
        int i = lap % NCHECK;
        V q = checks[i] - fwd(checkAngle(i)) * 11.25f;
        reset(q, checkAngle(i));
    } else {
        float best = 1.e7f;
        V q = start;
        float angle = 0;
        for (int i = 0; i < 6; i++)
            for (int j = 0; j < 5; j++)
                for (int dir = 0; dir < 4; dir++) {
                    V candidate =
                        dir % 2 ? V{j * 60.f - 120, i * 60.f - 150} : V{i * 60.f - 150, j * 60.f - 120};
                    if (onCircuit(candidate))
                        continue;
                    candidate += fwd(dir * PI * .5f).right() * 3.51f;
                    float diff = (candidate - location()).len2() + 60 * fabsf(wrap(dir * PI * .5f - yaw));
                    if (busy())
                        for (auto& t : traffic)
                            if ((t.p - candidate).len() < 7)
                                diff += 9000;
                    if (diff < best) {
                        best = diff;
                        q = candidate;
                        angle = dir * PI * .5f;
                    }
                }
        reset(q, angle);
    }
    switchMode(Mode::Play);
}
void Game::changeSeat() {
    if (arena())
        return; // En las oleadas no hay coche donde refugiarse.
    if (!walking) {
        // Preferir el lado del conductor. Si hay una pared, probar las otras puertas y los extremos.
        V chosen = car;
        bool ok = false;
        for (float extra : {0.f, .67f, 1.4f, 2.1f, 3.8f}) {
            for (float angle : {-.5f, .5f, -.35f, .35f, -.65f, .65f, -.85f, .85f, -.15f, .15f, 1.f, 0.f}) {
                V dir = fwd(yaw + angle * PI);
                V p = car + dir * (2.127f + 1.153f * fabsf(cosf(angle * PI)) + extra);
                if (!land.town.clear(p, .575f))
                    continue;
                bool empty = true;
                if (busy())
                    for (auto& t : traffic)
                        if ((t.p - p).len2() < sq(2.98f))
                            empty = false;
                if (!empty)
                    continue;
                chosen = p;
                ok = true;
                break;
            }
            if (ok)
                break;
        }
        if (!ok) {
            for (int i = 0; i < 36; i++) {
                V p = car + fwd(i * TAU / 36) * 3.222f;
                if (land.town.clear(p, FOOT_RADIUS)) {
                    chosen = p;
                    ok = true;
                    break;
                }
            }
        }
        if (!ok)
            return;
        child = chosen;
        childYaw = wrap(camYaw + PI);
        walking = true;
        phase = run = 0;
    } else {
        walking = false;
        camYaw = yaw;
    }
    resetAttack();
    sound(Effect::Door);
    speed = steer = roll = pitch = reverseDelay = assistTime = stuckTime = 0;
    brakeLamp = false;
    lookTimer = 0;
    cancel();
    view(0);
}
static V separate(V point, V center, float r) {
    V d = point - center;
    if (d.len2() >= r * r)
        return {};
    float l = d.len();
    return l < .00001f ? V{r, 0} : d * ((r - l) / l);
}
static V bound(V p, float r) {
    float k = LIM - r;
    return {std::clamp(p.x, -k, k) - p.x, std::clamp(p.z, -k, k) - p.z};
}
void Game::others(float dt) {
    if (!busy())
        return;
    for (size_t i = 0; i < traffic.size(); i++) {
        auto& t = traffic[i];
        float want = t.cruise;
        V dir = fwd(t.yaw);
        auto yield = [&](V object, float gap, float width) {
            V d = object - t.p;
            float ahead = dot(d, dir), side = fabsf(dot(d, dir.right()));
            if (ahead < 0 || side > width || ahead > gap + 9)
                return;
            want = std::min(want, std::max(0.f, (ahead - gap) * 1.32f));
        };
        // Reducir la velocidad antes de llegar al jugador, incluso en las curvas.
        yield(car, 5.396f, 2.947f);
        if (walking)
            yield(child, 4.479f, 2.207f);
        for (size_t j = 0; j < traffic.size(); j++)
            if (i != j) {
                auto& o = traffic[j];
                if ((t.p - o.p).len2() > sq(16.f))
                    continue;
                yield(o.p, 5.581f, 2.524f);
                V q, oQ;
                float r = 0;
                t.sample(t.distance + 4.105f, q, r);
                o.sample(o.distance + 4.105f, oQ, r);
                if ((oQ - q).len() < 5.446f && i > j && dot(o.p - t.p, dir) > 0)
                    want = 0;
            }
        t.speed = approach(t.speed, want, dt * (want < t.speed ? 18 : 3.47f));
        if (t.speed < .1f)
            t.stalled += dt;
        else
            t.stalled = 0;
        if (t.stalled > 7.5f && (t.p - location()).len() > 86.f) {
            // Despejar un atasco solo cuando el coche se encuentra lejos del jugador.
            V q;
            float a = 0;
            t.sample(t.distance + 22, q, a);
            bool free = (q - location()).len() > 78 && (q - car).len() > 15;
            for (auto& o : traffic)
                if ((o.p - q).len() < 9)
                    free = false;
            if (free) {
                t.distance += 22;
                t.stalled = 0;
            }
        }
        t.step(dt);
    }
}
void Game::pedestrian(float dt) {
    V f = fwd(camYaw);
    V input = f.right() * walkStick.x - f * walkStick.z;
    float power = sat((input.len() - .107f) / .893f);
    if (power > .01f)
        childYaw = lerpAngle(childYaw, input.dir(), follow(16, dt));
    run = mix(run, power, follow(17, dt));
    float old = phase;
    phase = wrap(phase + dt * run * 10.428f);
    if (run > .33f && old * phase < 0)
        sound(Effect::Step);
    float footSpeed = adventure() && save.quest.complete(2) ? 7.054f : 5.183f;
    child += input.unit() * (footSpeed * power * dt);
    for (int k = 0; k < 4; k++) {
        child += bound(child, FOOT_RADIUS);
        for (int i : land.town.around(child))
            child += land.town.items[i].push(child, FOOT_RADIUS);
        for (float end : SEGMENTS)
            child += separate(child, car + fwd(yaw) * end, CAR_RADIUS + FOOT_RADIUS);
        if (busy())
            for (auto& t : traffic) {
                if ((t.p - child).len2() > 12)
                    continue;
                for (float end : SEGMENTS)
                    child += separate(child, t.p + fwd(t.yaw) * end, CAR_RADIUS + FOOT_RADIUS);
            }
    }
}
void Game::collide(float) {
    V strongest{};
    float force = 0;
    V forward = fwd(yaw);
    for (int k = 0; k < 5; k++) {
        float total = 0;
        for (float e : ENDS) {
            auto apply = [&](V fix) {
                float n = fix.len2();
                if (n <= .00000001f)
                    return;
                car += fix;
                total += n;
                if (n > force) {
                    strongest = fix;
                    force = n;
                }
            };
            V center = car + forward * e;
            apply(bound(center, CAR_RADIUS));
            for (int i : land.town.around(center))
                apply(land.town.items[i].push(car + forward * e, CAR_RADIUS));
            if (busy())
                for (auto& t : traffic) {
                    if ((car - t.p).len2() > sq(5.126f))
                        continue;
                    for (float a : SEGMENTS)
                        apply(separate(car + forward * e, t.p + fwd(t.yaw) * a, CAR_RADIUS * 2));
                }
        }
        if (total < .00000001f)
            break;
    }
    if (!force)
        return;
    V normal = strongest.unit();
    float side = speed < 0 ? -1.f : 1.f;
    float head = -dot(normal, forward) * side;
    float forceIn = head * fabsf(speed);
    if (forceIn <= 0)
        return;
    if (collisionTime <= 0 && forceIn > 1.3f) {
        collisionTime = .465f;
        shake = std::min(.122f, forceIn * .007f);
        sound(Effect::Bump);
        particles(at(car + forward * side * 1.853f, .709f), 13, false);
        if (head > .622f && !down(Act::Left) && !down(Act::Right)) {
            float turn = dot(normal, forward.right());
            assistSide = fabsf(turn) > .015f ? (turn > 0 ? 1 : -1) : (car.x > 0 ? -1 : 1);
            if (assistTime <= 0)
                helpTurn();
        }
    }
    if (head > .548f)
        speed = -side * std::min(3.21f, forceIn * .296f);
    else {
        speed *= 1 - .117f * head;
        yaw = wrap(yaw + std::clamp(dot(normal, forward.right()) * side * head, -.041f, .041f));
    }
}
void Game::helpTurn() {
    // Medir el espacio libre. Un giro hacia la carretera es preferible a quedar
    // en paralelo a una pared. Las flechas cancelan esta ayuda inmediatamente.
    float best = -1.e6f;
    escapeAngle = wrap(yaw + PI);
    for (int k = 0; k < 32; k++) {
        float a = k * TAU / 32;
        float turn = fabsf(wrap(a - yaw));
        if (turn < .29f)
            continue;
        V dir = fwd(a), end = car;
        int available = 0;
        for (int i = 1; i <= 16; i++) {
            V q = car + dir * float(i);
            bool empty = land.town.clear(q, CAR_RADIUS + .13f);
            if (busy())
                for (auto& t : traffic) {
                    if ((q - t.p).len() < 3.618f) {
                        empty = false;
                        break;
                    }
                }
            if (!empty)
                break;
            end = q;
            available = i;
        }
        float road = onCircuit(end) ? fabsf(trackNormal(end).len() - 20) : toRoad(end);
        float score = available * 2.7f - turn * 2.68f - std::min(16.f, road) * .47f;
        score += std::min(10.f, LIM - std::max(fabsf(end.x), fabsf(end.z))) * .82f;
        if (wrap(a - yaw) * assistSide > 0)
            score += .6f;
        if (available > 8)
            score += cosf(4 * a) * 1.41f;
        if (score > best) {
            best = score;
            escapeAngle = wrap(a);
        }
    }
    assistTime = 1.96f;
    stuckTime = 0;
}
void Game::drive(float dt) {
    bool gas = down(Act::Go), brake = down(Act::Brake);
    float turn = (down(Act::Right) ? 1.f : 0.f) - (down(Act::Left) ? 1.f : 0.f);
    if (racing() && trial.rest > 0)
        gas = brake = false, turn = 0; // Semáforo de salida.
    if (flying)
        gas = brake = false, turn = 0; // En el aire el coche sigue recto.
    float oldSpeed = speed;
    float limit = save.fast ? 22.5f : 13.9f;
    if (toRoad(car) > ROAD + .51f && (!onCircuit(car) || fabsf(trackNormal(car).len() - 20) > 8.22f))
        limit *= .752f;
    brakeLamp = brake && speed > -.064f;
    const bool ice = snowy(); // En la nieve se frena y se gira con más calma.
    if (brake && speed > .04f) {
        speed = approach(speed, 0, dt * (ice ? 10.f : 22.2f));
        reverseDelay = .162f;
    } else if (brake && reverseDelay > 0) {
        speed = 0;
        reverseDelay -= dt;
    } else if (brake) {
        speed = approach(speed, -6.807f, dt * 6.953f);
    } else if (gas) {
        reverseDelay = 0;
        speed = approach(speed, limit, dt * (speed < 0 ? 14.1f : save.fast ? 9.53f : 7.3f));
    } else if (!flying) {
        reverseDelay = 0;
        // Las flechas solas sirven también para maniobrar con un único dedo.
        speed = approach(speed, turn ? 3.81f : 0.f, dt * (turn && fabsf(speed) < 3.8f ? 5.7f : 9.241f));
    }
    if (turn || brake || !gas)
        assistTime = stuckTime = 0;
    if (gas && !turn && !brake && assistTime <= 0) {
        stuckTime = fabsf(speed) < .832f ? stuckTime + dt : 0;
        if (stuckTime > .564f)
            helpTurn();
    }
    float desired = wrap(escapeAngle - yaw);
    if (fabsf(desired) < .131f)
        assistTime = 0;
    bool help = assistTime > 0 && gas;
    if (help)
        turn = std::clamp(desired * 2.01f, -1.f, 1.f);
    steer = mix(steer, turn, follow(ice ? (turn ? 4.4f : 5.6f) : turn ? 9.425f : 13.84f, dt));
    float mag = fabsf(speed);
    float rate = std::min(1.776f, .401f + mag * .164f);
    if (save.fast)
        rate = std::min(2.013f, rate + .116f);
    if (mag < 2)
        rate *= .618f + .382f * mag / 2;
    if (help)
        rate = 1.966f;
    float sign = (speed < -.076f && !help) ? -1 : 1;
    yaw = wrap(yaw + steer * sign * dt * rate);
    if (!turn && fabsf(steer) < .207f && mag > .316f) {
        if (onCircuit(car)) {
            // Seguir el carril del circuito al soltar las flechas. Se puede girar libremente.
            V n = trackNormal(car);
            if (n.len() > 6 && n.len() < 32) {
                bool cw = lap >= 0 || dot(n.right(), fwd(yaw)) >= 0;
                V future = car + fwd(yaw) * std::min(8.76f, 2.47f + mag * .295f) * sign;
                V q = trackNormal(future);
                float desired =
                    wrap(q.dir() +
                         (cw ? 1 : -1) * (PI * .5f + sign * std::clamp((q.len() - 20) * .093f, -.69f, .69f)));
                float delta = wrap(desired - yaw);
                if (fabsf(delta) < (lap >= 0 ? 1.6f : .623f))
                    yaw = wrap(yaw + std::clamp(delta * 4.76f, -1.858f, 1.858f) * dt);
            }
        } else {
            float straight = roundf(yaw / (PI * .5f)) * PI * .5f;
            float d = wrap(straight - yaw);
            if (fabsf(d) < .214f && toRoad(car) < ROAD + 1.18f)
                yaw = lerpAngle(yaw, straight, follow(4.494f, dt));
        }
    }
    spin = wrap(spin + speed * dt / (save.type == 1 ? .481f : .434f));
    roll = mix(roll, steer * sign * std::min(.066f, mag * .0046f), follow(7.5f, dt));
    pitch = mix(pitch, std::clamp((speed - oldSpeed) * .003f / dt, -.046f, .035f), follow(6.6f, dt));
    car += fwd(yaw) * (speed * dt);
    collide(dt);
    stunt(dt);
    // Estela comprada en la tienda.
    if (int trail = save.more.worn[0]; trail && mag > 5 && !flying && rng.range() < dt * 34 && fx.size() < 200) {
        constexpr Color fire[] = {0xff682f, 0xffb13a, 0xffe635};
        Color c = trail == 1 ? fire[rng.pick(3)] : trail == 2 ? 0xffe635 : rainbow(time * 1.3f + rng.range(0, .2f));
        float life = rng.range(.45f, .8f);
        V side = fwd(yaw).right() * rng.range(-.7f, .7f);
        fx.push_back({at(car - fwd(yaw) * 2.3f + side, carHeight + rng.range(.25f, .6f)),
                      V3{rng.range(-.4f, .4f), rng.range(.3f, 1.3f), rng.range(-.4f, .4f)}, c, life, life,
                      trail == 2 ? rng.range(.16f, .26f) : rng.range(.1f, .2f), rng.range(-6, 6), true});
    }
    skid = mix(skid, sat((fabsf(steer) * mag - 11.71f) / 7.343f + (brake && speed > 6 ? .67f : 0)),
               follow(12, dt));
    if ((skid > .24f || (toRoad(car) > 8 && mag > 7.3f && !onCircuit(car))) && rng.range() < dt * 17.f) {
        particles(at(car - fwd(yaw) * 1.69f, .216f), 2, true);
    }
}
void Game::particles(V3 center, int count, bool dust, Color col) {
    Color palette[] = {0xffe635, 0xff682f, 0x29eece, 0xffffff, 0xfb4087, 0x2176ff};
    while (count-- > 0 && fx.size() < 216) {
        float life = dust ? rng.range(.24f, .56f) : rng.range(.404f, 1.213f);
        float speed = dust ? 1.6f : 4.7f;
        V3 v = at(fwd(rng.range(0, TAU)) * rng.range(.16f, speed), rng.range(.5f, dust ? 1.715f : 7.78f));
        fx.push_back({center, v,
                      dust  ? 0xd4dce1
                      : col ? col
                            : palette[rng.pick(6)],
                      life, life, rng.range(.038f, .155f), rng.range(-6, 6), dust});
    }
}
void Game::rewards(float dt) {
    for (int j = 0; j < Nstars; j++) {
        if (save.stars & (1u << j))
            continue;
        float d = (location() - prizes[j]).len2();
        if (d > sq(walking ? 1.83f : 2.923f))
            continue;
        save.stars |= 1u << j;
        if (stars() > save.quest.peak)
            save.quest.peak = stars();
        dirty = true;
        particles(at(prizes[j], 1.702f), 26, false, 0xffdd37);
        pop = .587f;
        earn(3);
        if (save.stars == ALL_STARS) {
            celebration = 3.1f;
            sound(Effect::Finish);
            particles(at(location(), 1.92f), 78, false);
        } else
            sound(Effect::Collect);
    }
    treasure();
    if (lap < 0 || walking)
        return;
    if (racing() && trial.rest > 0)
        return;
    if (lapTime > 0 || fabsf(speed) > .1f)
        lapTime += dt;
    V target = lap < NCHECK ? checks[lap] : V{-108.1f, 50};
    V dir = fwd(lap == NCHECK ? PI * .5f : checkAngle(lap));
    // Contabilizar la puerta al pasar su arco, sin contar la aproximación.
    if (fabsf(dot(car - target, dir)) < 1.6f && fabsf(dot(car - target, dir.right())) < 8.5f) {
        if (lap == NCHECK && racing()) {
            if (++trial.done >= raceLaps) {
                finishTrial(true);
            } else {
                lap = 0;
                gateFx = .359f;
                sound(Effect::Ready);
                particles(at(car, 1.863f), 30, false);
                tell("¡Última vuelta!", 0xffdd31, 2.2f);
            }
        } else if (lap == NCHECK) {
            int ticks = std::max(1, int(lapTime * 100 + .5f));
            int before = medal();
            record = !save.best || ticks < save.best;
            if (record) {
                save.best = ticks;
                dirty = true;
            }
            medalWon = medal() > before ? medal() : 0;
            earn(5 + 10 * medalWon);
            announced |= 1u << 2; // El podio ya anuncia a Astro al acabar la primera vuelta.
            sound(Effect::Finish);
            particles(at(car, 1.44f), 108, false);
            switchMode(Mode::Finish);
        } else {
            ++lap;
            gateFx = .359f;
            sound(Effect::Gate);
            particles(at(car, 1.863f), 11, false);
        }
    }
}
bool Game::down(Act a) const {
    for (auto& finger : fingers)
        if (finger.id >= 0 && finger.action == a)
            return true;
    return false;
}
void Game::cancel() {
    for (auto& finger : fingers)
        finger = {};
    walkStick = {};
}
void Game::pause() {
    cancel();
    if (mode == Mode::Play)
        switchMode(Mode::Pause);
    if (audio.engine)
        audio.engine(0, 0, 0, false);
}
void Game::back() {
    switch (mode) {
        case Mode::Play:
            pause();
            break;
        case Mode::Garage:
        case Mode::Map:
        case Mode::Games:
            switchMode(previous);
            break;
        case Mode::Result:
            leaveTrial();
            reset();
            switchMode(Mode::Play);
            break;
        case Mode::Shop: {
            Mode keep = previous;
            switchMode(Mode::Garage);
            previous = keep;
            break;
        }
        case Mode::Pause:
            switchMode(Mode::Play);
            break;
        case Mode::Finish:
            lap = -1;
            reset();
            switchMode(Mode::Play);
            break;
        default:
            break;
    }
}
void Game::switchMode(Mode next) {
    if ((next == Mode::Garage || next == Mode::Map || next == Mode::Games) && mode != next)
        previous = mode;
    mode = next;
    menuTime = 0;
    displayYaw = 0;
    cancel();
    if (mode != Mode::Play && audio.engine)
        audio.engine(0, 0, 0, false);
    view(0);
    interface();
}
void Game::perform(Act a) {
    if (a >= Act::Item0 && a <= Act::ItemLast) {
        if (mode == Mode::Shop) {
            buy(int(a) - int(Act::Item0));
            interface();
        }
        return;
    }
    if (a >= Act::Portrait0 && a <= Act::PortraitLast) {
        if (mode == Mode::Garage && outfits) {
            outfitIndex = int(a) - int(Act::Portrait0);
            displayYaw = 0;
            menuTime = 0;
            sound(Effect::Color);
            interface();
        }
        return;
    }
    switch (a) {
        case Act::Home:
            lap = -1;
            leaveTrial();
            reset();
            switchMode(Mode::Home);
            break;
        case Act::Another:
            if (save.stars == ALL_STARS) {
                save.stars = 0;
                celebration = 0;
                dirty = true;
                switchMode(Mode::Play);
                sound(Effect::Ready);
                return;
            }
            break;
        case Act::Pause:
            pause();
            sound(Effect::Click);
            return;
        case Act::Play:
            if (mode == Mode::Home) {
                sound(Effect::Ready);
                reset();
            } else
                sound(Effect::Click);
            switchMode(Mode::Play);
            return;
        case Act::Back:
            back();
            sound(Effect::Click);
            return;
        case Act::Green:
        case Act::Purple:
        case Act::Orange:
        case Act::SeekLaser:
        case Act::SeekSword: {
            if (!adventure())
                return;
            int id = int(a) - int(Act::Green);
            if (id >= 3 && save.quest.has(id == 3 ? Weapon::Laser : Weapon::Sword)) {
                save.quest.equipped = id == 3 ? Weapon::Laser : Weapon::Sword;
                dirty = true;
                resetAttack();
                hunt.guide = -1;
            } else
                hunt.guide = hunt.guide == id ? -1 : id;
            if (id < 3 && !save.quest.owned)
                tell("Busca un arma a pie", aqua, 2.1f);
            sound(Effect::Click);
            switchMode(Mode::Play);
            return;
        }
        case Act::Attack:
            attack();
            return;
        case Act::Swap:
            if (armed() && save.quest.owned == 3) {
                save.quest.equipped = save.quest.equipped == Weapon::Laser ? Weapon::Sword : Weapon::Laser;
                hunt.delay = hunt.swing = 0;
                hunt.target = -1;
                hunt.beams = {};
                dirty = true;
                sound(Effect::Color);
                interface();
            }
            return;
        case Act::ToggleEnemies:
            if (lap < 0 && trial.kind == Event::None) {
                save.quest.enabled = !save.quest.enabled;
                hunt.guide = -1;
                resetAttack();
                dirty = true;
            }
            break;
        case Act::MapTab:
            hunt.map = !hunt.map;
            break;
        case Act::HuntMap:
        case Act::Map:
            hunt.map = a == Act::HuntMap;
            switchMode(Mode::Map);
            break;
        case Act::Wardrobe:
        case Act::Garage:
            outfits = a == Act::Wardrobe;
            outfitIndex = outfits && mode == Mode::Pause && prizeTime > 0 ? prizeOutfit : save.quest.skin;
            switchMode(Mode::Garage);
            break;
        case Act::OutfitsTab:
            outfits = !outfits;
            outfitIndex = save.quest.skin;
            displayYaw = 0;
            view(0);
            break;
        case Act::Wear:
            if (mode == Mode::Garage && outfits && unlocked(outfitIndex)) {
                save.quest.skin = outfitIndex;
                if (prizeOutfit == outfitIndex)
                    prizeTime = 0;
                dirty = true;
                sound(Effect::Pickup);
                switchMode(previous);
            }
            return;
        case Act::Cam:
            save.overhead = !save.overhead;
            camYaw = yaw;
            lookTimer = 0;
            dirty = true;
            break;
        case Act::Traffic:
            save.traffic = !save.traffic;
            dirty = true;
            if (save.traffic) {
                for (auto& t : traffic)
                    for (int tries = 0; tries < 8 && ((t.p - car).len() < 8 || (t.p - location()).len() < 7);
                         tries++) {
                        t.distance += 14;
                        t.step(0);
                    }
            }
            break;
        case Act::Speed:
            save.fast = !save.fast;
            dirty = true;
            break;
        case Act::Sound:
            save.sound = !save.sound;
            dirty = true;
            break;
        case Act::Door:
            changeSeat();
            interface();
            return;
        case Act::Horn:
            if (hornTime <= 0) {
                sound(Effect(int(Effect::Horn) + save.more.worn[2]));
                hornTime = .517f;
            }
            return;
        case Act::Track:
        case Act::Replay:
            leaveTrial();
            trackStart();
            return;
        case Act::QuitTrack:
            lap = -1;
            leaveTrial();
            reset();
            switchMode(Mode::Play);
            break;
        case Act::Games:
            switchMode(Mode::Games);
            break;
        case Act::Waves:
            startWaves();
            return;
        case Act::Daily:
            startDaily();
            return;
        case Act::Shop:
            hintTime = 0;
            switchMode(Mode::Shop);
            break;
        case Act::Ferry:
            if (!ferryOpen()) {
                hint = "Reúne " + std::to_string(ferryStars) + " estrellas para el ferry";
                hintTime = 2.6f;
                sound(Effect::Bump);
                break;
            }
            travel();
            return;
        case Act::Race:
            startRace();
            return;
        case Act::Taxi:
            startTaxi();
            return;
        case Act::Boss:
            if (!save.quest.owned || save.quest.rounds() < 1) {
                hint = !save.quest.owned ? "Antes busca un arma a pie" : "Completa antes las tres misiones";
                hintTime = 2.6f;
                sound(Effect::Bump);
                break;
            }
            startBoss();
            return;
        case Act::Retry:
            if (outcome.kind == Event::Waves)
                startWaves();
            else if (outcome.kind == Event::Daily)
                startDaily();
            else if (outcome.kind == Event::Race)
                startRace();
            else if (outcome.kind == Event::Taxi)
                startTaxi();
            else if (outcome.kind == Event::Boss)
                startBoss();
            return;
        case Act::ReturnToRoad:
            toStreet();
            break;
        case Act::CarPrev:
        case Act::CarNext:
            if (outfits) {
                outfitIndex = (outfitIndex + (a == Act::CarPrev ? outfitCount - 1 : 1)) % outfitCount;
                menuTime = 0;
                interface();
            } else {
                save.type = (save.type + (a == Act::CarPrev ? 2 : 1)) % 3;
                dirty = true;
            }
            displayYaw = 0;
            sound(Effect::Color);
            return;
        case Act::Color0:
        case Act::Color1:
        case Act::Color2:
        case Act::Color3:
        case Act::Color4:
        case Act::Color5:
        case Act::Color6:
        case Act::Color7: {
            int wanted = int(a) - int(Act::Color0);
            if (!paintUnlocked(wanted)) {
                hint = paintRule(wanted);
                hintTime = 3.2f;
                sound(Effect::Click);
                interface();
                return;
            }
            save.color = wanted;
            hintTime = 0;
            dirty = true;
            sound(Effect::Color);
            return;
        }
        default:
            return;
    }
    sound(Effect::Click);
    interface();
}
void Game::touch(int action, int id, float px, float py) {
    V pos{px / screen.px, py / screen.px};
    if (action == 3) {
        cancel();
        return;
    }
    Finger* finger = nullptr;
    for (auto& f : fingers)
        if (f.id == id) {
            finger = &f;
            break;
        }
    if (action == 0) {
        if (!finger)
            for (auto& f : fingers)
                if (f.id == -1) {
                    finger = &f;
                    break;
                }
        if (!finger)
            return;
        *finger = {id, Act::None, pos, pos, false};
        for (auto it = buttons.rbegin(); it != buttons.rend(); it++)
            if (it->contains(pos)) {
                finger->action = it->act;
                break;
            }
        if (finger->action == Act::None) {
            if (mode == Mode::Play && walking && pos.x < screen.w * .59f && pos.z > screen.T + 179 &&
                !down(Act::Walk)) {
                finger->action = Act::Walk;
            } else if (mode == Mode::Play || mode == Mode::Garage || mode == Mode::Home)
                finger->action = Act::Look;
        }
        if (finger->action == Act::Horn || finger->action == Act::Attack)
            perform(finger->action);
        if (finger->action == Act::Walk) {
            if ((pos - walkCenter).len() > 135)
                walkCenter = pos;
            else
                walkStick = (pos - walkCenter) / 77;
            if (walkStick.len() > 1)
                walkStick = walkStick.unit();
        }
        return;
    }
    if (!finger)
        return;
    V delta = pos - finger->pos;
    finger->pos = pos;
    finger->moved |= (pos - finger->origin).len() > 16;
    Act act = finger->action;
    if (action == 2) {
        if (act == Act::Walk) {
            walkStick = (pos - walkCenter) / 77;
            if (walkStick.len() > 1)
                walkStick = walkStick.unit();
        } else if (act == Act::Look && finger->moved) {
            if (mode == Mode::Play) {
                camYaw = wrap(camYaw - delta.x * .00644f);
                lookTimer = 1.473f;
            } else
                displayYaw = wrap(displayYaw + delta.x * .007f);
        } else if (act == Act::Left || act == Act::Right || act == Act::Go || act == Act::Brake) {
            bool steerButton = act == Act::Left || act == Act::Right;
            for (auto& btn : buttons) {
                bool same = steerButton ? (btn.act == Act::Left || btn.act == Act::Right)
                                        : (btn.act == Act::Go || btn.act == Act::Brake);
                if (same && btn.contains(pos, -3)) {
                    finger->action = btn.act;
                    break;
                }
            }
        }
        return;
    }
    if (action == 1) {
        bool tap = !finger->moved;
        *finger = {};
        if (act == Act::Walk) {
            walkStick = {};
            return;
        }
        if (act == Act::Look && walking && mode == Mode::Play && tap) {
            V projected;
            if ((child - car).len() < 11 && camera.project(at(car, 1), projected, screen) &&
                (pos - projected).len() < 142)
                perform(Act::Door);
            return;
        }
        if (act == Act::Horn || act == Act::Attack)
            return;
        bool valid = false;
        for (auto& btn : buttons)
            if (btn.act == act && btn.contains(pos, 23)) {
                valid = true;
                break;
            }
        if (valid)
            perform(act);
    }
}
void Game::step(float dt) {
    dt = std::clamp(dt, .00001f, .122f);
    menuTime += dt;
    clock += dt;
    hintTime = std::max(0.f, hintTime - dt);
    coinPop = std::max(0.f, coinPop - dt);
    if (mode == Mode::Play || mode == Mode::Home || mode == Mode::Garage || mode == Mode::Finish ||
        mode == Mode::Shop)
        time += dt;
    int steps = std::max(1, int(ceilf(dt * 100)));
    float delta = dt / steps;
    for (int j = 0; j < steps; j++) {
        if (mode == Mode::Play) {
            for (float* n : {&collisionTime, &assistTime, &hornTime, &lookTimer, &celebration, &pop, &gateFx})
                *n = std::max(0.f, *n - delta);
            shake = approach(shake, 0, delta * .406f);
            others(delta);
            if (walking)
                pedestrian(delta);
            else
                drive(delta);
            rewards(delta);
        }
        if (mode == Mode::Play || mode == Mode::Finish) {
            for (auto& f : fx) {
                f.life -= delta;
                f.p += f.velocity * delta;
                if (!f.dust)
                    f.velocity.y -= delta * 13;
            }
        }
    }
    if (mode == Mode::Play) {
        updateHunt(dt);
        announceOutfits(dt);
        updateTrial(dt);
    }
    fx.erase(std::remove_if(fx.begin(), fx.end(), [](auto& f) { return f.life <= 0 || f.p.y < 0; }),
             fx.end());
    if (audio.engine)
        audio.engine(fabsf(speed), skid, down(Act::Go) ? 1.f : 0.f,
                     mode == Mode::Play && save.sound && !walking);
    view(dt);
}
} // namespace isla
