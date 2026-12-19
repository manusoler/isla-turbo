#include "juego.h"
#include <cstdio>

using namespace isla;

// Una ruta completa de prueba por calles públicas. Todas las órdenes pasan por la entrada táctil.
namespace {
struct Route {
    Game g;
    float elapsed = 0;
    int fired = 0;
    V startPad;
    [[noreturn]] void fail(const char* label) const {
        INFO("ERROR: %s a los %.2f segundos en %.1f, %.1f", label, elapsed, g.location().x, g.location().z);
        std::exit(2);
    }
    V button(Act a) const {
        for (auto& btn : g.buttons)
            if (btn.act == a)
                return btn.pos * g.screen.px;
        fail("control ausente");
    }
    void touch(Act a, int id, int action) {
        V p = button(a);
        g.touch(action, id, p.x, p.z);
    }
    void tap(Act a) {
        touch(a, 2, 0);
        touch(a, 2, 1);
    }
    void frame() {
        g.step(1 / 30.f);
        g.interface();
        elapsed += 1 / 30.f;
        if (!g.walking)
            return;
        if (g.armed() && !g.down(Act::Attack)) {
            touch(Act::Attack, 1, 0);
            fired++;
        }
        if (g.save.quest.owned == 3 && g.save.quest.equipped == Weapon::Sword)
            tap(Act::Swap);
    }
    void move(V target) {
        startPad = g.walkCenter * g.screen.px;
        g.touch(0, 8, startPad.x, startPad.z);
        int n = 0;
        for (; n < 900 && (g.child - target).len() > 1; n++) {
            V d = target - g.child;
            V p = startPad + fwd(d.dir() - g.camYaw) * (82 * g.screen.px);
            g.touch(2, 8, p.x, p.z);
            frame();
        }
        g.touch(1, 8, startPad.x, startPad.z);
        for (int i = 0; i < 30; i++)
            frame();
        auto& q = g.save.quest;
        INFO("Segundo %5.1f | Posición (%6.1f, %6.1f) | Verdes %2d, morados %2d, naranjas %2d", elapsed,
             g.child.x, g.child.z, q.count[0], q.count[1], q.count[2]);
        if (n == 900)
            fail("trayecto interrumpido");
    }
    // Buscar una ruta por la ciudad real y recorrerla con el joystick. No se toca el estado guardado.
    void explore() {
        constexpr int span = 401, count = span * span;
        auto index = [](V point) { return (200 + int(roundf(point.z))) * span + 200 + int(roundf(point.x)); };
        auto position = [](int n) { return V{float(n % span - 200), float(n / span - 200)}; };
        vector<bool> free(count);
        for (int i = 0; i < count; ++i) {
            V p = position(i);
            free[i] = g.land.town.clear(p, .888f) && (p - g.car).len() > 2.83f;
        }
        vector<int> star(count, -1);
        for (int k = 0; k < Nstars; ++k)
            star[index(prizes[k])] = k;
        while (g.stars() < Nstars) {
            int before = g.stars(), start = index(g.child), finish = -1;
            vector<int> parent(count, -1), queue;
            queue.push_back(start);
            parent[start] = start;
            for (size_t j = 0; j < queue.size(); ++j) {
                int p = queue[j];
                if (star[p] >= 0 && !(g.save.stars & (1u << star[p]))) {
                    finish = p;
                    break;
                }
                for (int n : {p + 1, p - 1, p + span, p - span}) {
                    if (!free[n] || parent[n] != -1)
                        continue;
                    parent[n] = p;
                    queue.push_back(n);
                }
            }
            if (finish == -1)
                fail("no se llega a una estrella");
            vector<V> path;
            for (int p = finish; p != start; p = parent[p])
                path.push_back(position(p));
            auto origin = g.walkCenter * g.screen.px;
            g.touch(0, 8, origin.x, origin.z);
            for (auto it = path.rbegin(); it != path.rend(); ++it) {
                for (int j = 0; (*it - g.child).len() > .292f; ++j) {
                    if (j == 35)
                        fail("obstáculo inesperado en la ruta a pie");
                    V point = origin + fwd((*it - g.child).dir() - g.camYaw) * (82 * g.screen.px);
                    g.touch(2, 8, point.x, point.z);
                    frame();
                }
            }
            g.touch(1, 8, origin.x, origin.z);
            if (g.stars() == before)
                fail("estrella sin recoger");
            INFO("Exploración a pie sin monstruos: %d / %d estrellas.", g.stars(), Nstars);
        }
        if (!g.unlocked(8) || !g.unlocked(11))
            fail("faltan Pipo o Luma");
    }
    void run() {
        g.init();
        tap(Act::Play);
        tap(Act::Pause);
        tap(Act::Traffic);
        tap(Act::Play);
        tap(Act::Door);
        move({31, 118});
        move({40, 99});
        if (g.save.quest.owned != 3)
            fail("faltan armas");
        const V points[] = {{35, 90},  {90, 90},  {90, 30},  {150, 30},  {150, 90},  {30, 90}, {30, 30},
                            {30, -30}, {90, -30}, {90, -90}, {90, -150}, {30, -150}, {30, 90}, {150, 90}};
        for (auto p : points) {
            move(p);
            if (g.save.quest.stars() == 3)
                break;
        }
        if (!g.unlocked(7) || !fired)
            fail("misiones incompletas");
        touch(Act::Attack, 1, 1);
        tap(Act::Door);
        tap(Act::Pause);
        tap(Act::Wardrobe);
        for (int i : {9, 10, 12, 13}) {
            tap(portraitAction(i));
            if (g.outfitIndex != i || !g.unlocked(i))
                fail("falta un héroe tras completar las tres misiones");
        }
        tap(portraitAction(7));
        if (g.outfitIndex != 7)
            fail("índice del vestuario");
        tap(Act::Wear);
        tap(Act::Play);
        tap(Act::Door);
        if (!g.walking || g.save.quest.skin != 7)
            fail("traje no equipado");
        Game restored;
        restored.init(g.save.bits(), g.save.quest.bits());
        if (!restored.unlocked(7) || restored.save.quest.skin != 7)
            fail("traje perdido al volver a abrir");
        tap(Act::Pause);
        tap(Act::Wardrobe);
        tap(portraitAction(13));
        tap(Act::Wear);
        tap(Act::Play);
        if (g.save.quest.skin != 13 || !g.armed())
            fail("traje de Rai con arma");
        Game after;
        after.init(g.save.bits(), g.save.quest.bits());
        if (after.save.quest.skin != 13 || after.save.quest.count != restored.save.quest.count)
            fail("recuperación del traje de Rai");
        INFO("Vera Prisma, Ónix, DJ Pico y Rai desbloqueados. Rai sigue equipado al volver a abrir.");
        INFO("Tres misiones completadas con desplazamientos reales dentro de la ciudad y ambas armas "
             "encontradas.");
        tap(Act::HuntMap);
        tap(Act::ToggleEnemies);
        tap(Act::Play);
        explore();
        tap(Act::Map);
        tap(Act::Another);
        if (g.stars() != 0 || g.save.quest.peak != Nstars)
            fail("contador al reiniciar las estrellas");
        tap(Act::Door);
        tap(Act::Pause);
        tap(Act::Games);
        tap(Act::Track);
        touch(Act::Go, 3, 0);
        for (int i = 0; i < 900 && g.mode == Mode::Play; ++i)
            frame();
        if (g.mode != Mode::Finish)
            fail("carrera incompleta");
        tap(Act::QuitTrack);
        Game finalSave;
        finalSave.init(g.save.bits(), g.save.quest.bits());
        // Los catorce trajes de la aventura. Rey Gelatina y Nitro se ganan en los retos.
        const int questOutfits = 14;
        for (int i = 0; i < questOutfits; ++i)
            if (!finalSave.unlocked(i))
                fail(outfitList[i].name);
        if (finalSave.unlocked(14) || finalSave.unlocked(15))
            fail("trajes de los retos sin haberlos jugado");
        INFO("Al terminar la vuelta se recogieron %d estrellas del circuito.", finalSave.stars());
        for (int i = 0; i < Nstars; ++i)
            if ((finalSave.save.stars & (1u << i)) && !onCircuit(prizes[i]))
                fail("estrella ajena al circuito");
        if (finalSave.save.stars != g.save.stars || finalSave.save.quest.peak != Nstars ||
            finalSave.save.quest.skin != 13 || finalSave.save.quest.enabled)
            fail("progreso después de reiniciar las estrellas");
        INFO("Recorrido completo: %d trajes, 24 estrellas, 3 misiones y 1 vuelta en %.1f s de juego.",
             questOutfits, elapsed);
    }
};
} // namespace
int main() {
    Route route;
    route.run();
}
