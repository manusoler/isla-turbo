#include "audio.h"
#include <cassert>
#include <queue>
#include <set>
#include <thread>
using namespace isla;
static void check(bool ok, const char* why) {
    if (!ok) {
        INFO("ERROR: %s", why);
        std::exit(2);
    }
}
static V center(const Game& g, Act key) {
    for (auto& btn : g.buttons)
        if (btn.act == key)
            return btn.pos * g.screen.px;
    INFO("Falta control %d en pantalla %d", int(key), int(g.mode));
    std::exit(3);
}
static void press(Game& g, Act key, int id = 0) {
    V p = center(g, key);
    g.touch(0, id, p.x, p.z);
}
static void release(Game& g, Act key, int id = 0) {
    V p = center(g, key);
    g.touch(1, id, p.x, p.z);
}
static void tap(Game& g, Act key) {
    press(g, key);
    release(g, key);
}
static void tick(Game& g, float duration, float hz = 60) {
    for (int i = 0; i < roundf(duration * hz); i++)
        g.step(1 / hz);
}
static void checkGeometry(const Game& g) {
    check(g.ui.points.size() % 3 == 0, "triángulos incompletos");
    check(g.camera.front().len() > .99f, "cámara no finita");
    for (auto p : g.ui.points) {
        check(std::isfinite(p.x + p.y + p.u + p.v), "coordenadas de interfaz no finitas");
    }
    for (auto& vert : g.mobile.vertices)
        check(std::isfinite(vert.p.len2()), "vértice no finito");
    for (auto i : g.mobile.indices)
        check(i < g.mobile.vertices.size(), "índice inválido");
}
static void access(const Game& g) {
    // Accesibilidad real por terreno continuo para un personaje de radio 0,433 m.
    constexpr int n = 721;
    vector<bool> seen(n * n);
    std::queue<int> q;
    q.push(360 * n + 360 + 24);
    seen[q.front()] = true;
    int count = 0;
    while (!q.empty()) {
        int code = q.front();
        q.pop();
        count++;
        for (int i : {-n, n, -1, 1}) {
            int k = code + i;
            if (k < 0 || k >= n * n || seen[k])
                continue;
            V p{.5f * (k % n - 360), .5f * (k / n - 360)};
            if (!g.land.town.clear(p, .55f))
                continue;
            seen[k] = true;
            q.push(k);
        }
    }
    for (auto item : pickups) {
        V p = item.p;
        int idx = int(roundf(p.x * 2) + 360) + (int(roundf(p.z * 2)) + 360) * n;
        check(g.land.town.clear(p, 1.3f) && seen[idx], "arma inaccesible");
    }
    for (auto p : prizes) {
        check(g.land.town.clear(p, 1.3f), "una estrella está dentro de un obstáculo");
        int idx = int(roundf(p.x * 2) + 360) + (int(roundf(p.z * 2)) + 360) * n;
        check(seen[idx], "hay una estrella inaccesible");
    }
    INFO("Mapa: %zu obstáculos, %i puntos conectados y las %d estrellas accesibles.",
         g.land.town.items.size(), count, Nstars);
}
static void flow(Game& g) {
    check(g.mode == Mode::Home, "inicio");
    tap(g, Act::Garage);
    check(g.mode == Mode::Garage, "abrir garaje");
    for (int car = 0; car < 3; car++) {
        for (int color = 0; color < 6; color++) {
            tap(g, Act(int(Act::Color0) + color));
            check(g.save.type == car && g.save.color == color, "opciones de garaje");
            g.draw();
            checkGeometry(g);
        }
        tap(g, Act::CarNext);
    }
    tap(g, Act::Color0);
    tap(g, Act::Back);
    tap(g, Act::Play);
    check(g.mode == Mode::Play && !g.walking, "inicio en coche");
    press(g, Act::Go);
    tick(g, 2.77f);
    check(g.speed > 11 && g.car.z < 102 && g.stars() >= 1, "acelerar y recoger la primera estrella");
    release(g, Act::Go);
    tick(g, 1.68f);
    check(g.speed == 0, "autofreno");
    V p = g.car;
    press(g, Act::Brake);
    tick(g, 1.15f);
    release(g, Act::Brake);
    check(g.speed < 0 && g.car.z > p.z + 3, "marcha atrás");
    tap(g, Act::Door);
    check(g.walking && g.speed == 0, "bajar y parar");
    p = g.car;
    V child = g.child;
    g.draw();
    checkGeometry(g);
    auto stick = g.walkCenter * g.screen.px;
    g.touch(0, 4, stick.x, stick.z);
    g.touch(2, 4, stick.x, stick.z - 100 * g.screen.px);
    tick(g, 1.5f);
    g.touch(1, 4, stick.x, stick.z - 100 * g.screen.px);
    check((p - g.car).len() < .01f && (child - g.child).len() > 5.7f, "caminar sin mover el coche");
    tap(g, Act::Door);
    check(!g.walking && (p - g.car).len() < .01f, "regreso al coche");
    press(g, Act::Go);
    press(g, Act::Right, 2);
    tick(g, .75f);
    check(g.yaw > .38f, "volante y gas simultáneos");
    g.touch(3, 0, 0, 0);
    check(!g.down(Act::Go) && !g.down(Act::Right), "cancelar dedos");
    tap(g, Act::Cam);
    check(g.save.overhead, "cambiar cámara");
    tap(g, Act::Pause);
    p = g.car;
    tick(g, 1);
    check(g.mode == Mode::Pause && (p - g.car).len() == 0, "pausa");
    tap(g, Act::Sound);
    tap(g, Act::Speed);
    tap(g, Act::Traffic);
    check(!g.save.sound && g.save.fast && !g.save.traffic, "ajustes");
    tap(g, Act::ReturnToRoad);
    check(g.mode == Mode::Play && g.speed == 0 && !g.walking, "recolocar");
    tap(g, Act::Map);
    check(g.mode == Mode::Map, "minimapa");
    g.back();
    check(g.mode == Mode::Play, "volver del mapa");
    g.pause();
    tap(g, Act::Map);
    g.back();
    check(g.mode == Mode::Pause, "mapa desde pausa");
    tap(g, Act::Garage);
    tap(g, Act::CarNext);
    tap(g, Act::Back);
    check(g.mode == Mode::Pause, "garaje en pausa");
    Save stored;
    stored.restore(g.save.bits());
    check(stored.bits() == g.save.bits(), "guardar y recuperar preferencias");
    tap(g, Act::Play);
    for (auto p : prizes) {
        g.walking = true;
        g.child = p;
        g.car = start;
        g.rewards(0);
    }
    check(g.stars() == Nstars, "colección completa");
    tap(g, Act::Map);
    tap(g, Act::Another);
    check(g.stars() == 0 && g.mode == Mode::Play && g.dirty, "otra ronda de estrellas");
    g.pause();
    tap(g, Act::Home);
    check(!g.walking && g.mode == Mode::Home && g.lap < 0, "volver al inicio desde pausa");
    tap(g, Act::Play);
    check(g.mode == Mode::Play && g.save.fast && !g.save.traffic && !g.save.sound, "conservar los ajustes");
    INFO("Pantalla %d × %d: garaje, paseo, marcha atrás, caminar, volver, multitáctil, ajustes y progreso "
         "correctos.",
         g.screen.width, g.screen.height);
}
static void circuits(Game& g) {
    g.save = Save();
    for (float hz : {60.f, 30.f, 20.f, 12.f})
        for (bool fast : {false, true}) {
            g.pause();
            g.save.fast = fast;
            tap(g, Act::Games);
    tap(g, Act::Track);
            float maxError = 0;
            press(g, Act::Go);
            int prev = 0;
            for (int j = 0; j < hz * 38 && g.mode == Mode::Play; j++) {
                g.step(1 / hz);
                float e = fabsf(trackNormal(g.car).len() - 20);
                maxError = std::max(e, maxError);
                check(g.lap >= prev && g.lap <= prev + 1, "orden de puertas");
                prev = g.lap;
            }
            check(g.mode == Mode::Finish && prev == NCHECK && maxError < 5.4f,
                  "recorrido asistido del circuito");
            INFO("Circuito %s %d Hz: %d controles, %.2f segundos, máximo desvío %.2f m.",
                 fast ? "rápido" : "tranquilo", int(hz), g.lap, g.lapTime, maxError);
            tap(g, Act::Replay);
            check(!g.lap && !g.lapTime && g.mode == Mode::Play, "reiniciar circuito");
            g.pause();
            tap(g, Act::QuitTrack);
            check(g.lap == -1, "salir del circuito");
        }
    Save s;
    s.restore(g.save.bits());
    check(s.best > 0 && s.best == g.save.best, "guardar récord");
}
static void bumps(Game& g) {
    g.save.traffic = false;
    for (int i = 0; i < 4; i++) {
        V dir = fwd(i * PI * .5f);
        V lane = dir.right() * 20;
        g.reset(dir * 163 + lane, i * PI * .5f);
        press(g, Act::Go);
        tick(g, 2.24f);
        check(g.collisionTime > 0 || (g.car - dir * 177 - lane).len() < 1, "choque con barandilla");
        check(dot(g.car, dir) < 177.952f, "límites");
        g.cancel();
        tap(g, Act::Door);
        check(g.walking && g.land.town.clear(g.child, .433f), "bajar sin atravesar barandilla");
        tap(g, Act::Door);
    }
    g.reset({0, 14.32f}, 0);
    press(g, Act::Go);
    tick(g, 1.28f);
    check(g.car.z > 8.85f && g.collisionTime > 0, "colisión con la fuente");
    g.cancel();
    g.reset();
    press(g, Act::Left);
    tick(g, 1);
    check(g.yaw < -.36f && g.speed > 2, "manejo con un solo dedo");
    g.cancel();
    g.reset();
    press(g, Act::Go);
    float recorrido = 0;
    for (int i = 0; i < 20; i++) {
        float tramo = 0;
        for (int j = 0; j < 300; j++) {
            V antes = g.car;
            g.step(1 / 60.f);
            tramo += (g.car - antes).len();
        }
        check(tramo > 3.f, "ayuda para salir de las esquinas");
        recorrido += tramo;
    }
    check(recorrido > 460.f, "paseo con un dedo demasiado corto");
    g.cancel();
    INFO("Paseo con el acelerador pulsado durante 100 segundos, %.1f metros recorridos.", recorrido);
    INFO("Colisiones y ayuda de maniobra correctas.");
}
static void chaos(Game& g) {
    Random rng;
    g.save.traffic = true;
    g.save.fast = true;
    int maxInside = 0, bindings = 0;
    for (int j = 0; j < 800; j++) {
        V p{rng.range(-176, 176), rng.range(-176, 176)};
        if (!g.land.town.clear(p, 2.34f))
            continue;
        g.reset(p, rng.range(-PI, PI));
        g.switchMode(Mode::Play);
        press(g, rng.pick(5) ? Act::Go : Act::Brake);
        if (rng.pick(2))
            press(g, rng.pick(2) ? Act::Left : Act::Right, 1);
        for (int t = 0; t < 109; t++) {
            g.step(1 / 45.f);
            if (t == 62) {
                g.cancel();
                tap(g, Act::Door);
                bindings++;
                check(g.walking, "no se puede bajar del coche");
                check(g.land.town.clear(g.child, .42f), "al bajar pisa un objeto");
                g.walkStick = fwd(rng.range(-PI, PI));
            }
            if (t == 91) {
                tap(g, Act::Door);
                check(!g.walking, "no se puede volver al coche");
            }
            V loc = g.location();
            check(std::isfinite(loc.len2() + g.camTilt) && fabsf(loc.x) < 179.2f && fabsf(loc.z) < 179.2f,
                  "posición inválida");
            if (!g.land.town.clear(loc, g.walking ? .386f : .95f))
                maxInside++;
        }
        if (j % 19 == 0) {
            g.draw();
            checkGeometry(g);
        }
    }
    INFO("Prueba aleatoria: %d salidas y regresos, %d posiciones en colisión profunda.", bindings, maxInside);
    check(maxInside == 0, "respuesta de las colisiones");
}
static void soundTest() {
    int16_t block[384]{};
    mixer.silence();
    mixer.produce(block, 384);
    for (auto sample : block)
        check(sample == 0, "silencio al inicio");
    for (int i = 0; i < int(Effect::Count); i++) {
        mixer.sound(Effect(i));
        int peak = 0;
        for (int k = 0; k < 95; k++) {
            mixer.produce(block, 384);
            for (auto sample : block)
                peak = std::max(peak, std::abs(int(sample)));
        }
        check(peak > 140, "efecto sin señal");
    }
    INFO("Audio: el motor y los %d efectos se generan en local.", int(Effect::Count));
}
#include "retos.h"
#include "modos.h"
#include "fase2.h"
#include "fase3.h"
int main() {
    Game g;
    g.init();
    access(g);
    flow(g);
    g.save = Save();
    g.init();
    Screen s;
    s.size(2340, 1080, 99, 11);
    g.resize(s);
    flow(g);
    g.save = Save();
    g.init();
    s.size(1024, 768);
    g.resize(s);
    flow(g);
    g.save = Save();
    g.init();
    s.size(960, 480);
    g.resize(s);
    flow(g);
    circuits(g);
    bumps(g);
    chaos(g);
    soundTest();
    checkAdventure(s);
    s.size(2340, 1080, 99, 11);
    checkAdventure(s);
    s.size(1024, 768);
    checkAdventure(s);
    earning();
    outfitTests();
    checkWardrobeGestures();
    checkModes();
    checkPhase2();
    checkPhase3();
    INFO("Todas las pruebas han pasado.");
}
