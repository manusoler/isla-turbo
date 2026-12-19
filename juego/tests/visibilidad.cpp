#include "juego.h"
#include "egl.h"
#include <cassert>
using namespace isla;

// La cámara es la misma que en la partida. Se mide cuánto cambia el aspecto del
// personaje con varios monstruos interpuestos entre la cámara y la calle.
int main(int argc, char** argv) {
    const int w = argc > 1 ? std::atoi(argv[1]) : 960;
    const int h = argc > 2 ? std::atoi(argv[2]) : 480;
    Screen s;
    s.size(w, h);
    const int samples = argc > 3 ? std::atoi(argv[3]) : 0;
    DisplayTest egl(w, h, samples);
    Game g;
    g.init();
    Render r;
    g.resetGraphics(r);
    egl.bind();
    g.resize(s);
    g.perform(Act::Play);
    g.perform(Act::Door);
    g.child = {40, 97.4f};
    g.save.traffic = false;
    auto& q = g.save.quest;
    q.owned = 3;
    g.save.best = 2340;
    auto render = [&](const char* picture = nullptr) {
        r.frame(g.camera, s, g.mobile, g.shadows, g.ui, g.time);
        if (picture)
            egl.capture(picture);
        return egl.pixels();
    };
    auto add = [&](int type, V pos) {
        Enemy e;
        e.type = type;
        e.home = e.p = g.child + pos;
        e.hp = e.life();
        e.angle = (-pos).dir();
        e.phase = g.hunt.enemies.size() * .823f;
        g.hunt.enemies.push_back(e);
    };
    int total = 0;
    for (int k = 0; k < outfitCount; ++k) {
        q.skin = k;
        for (int j = 0; j < 4; ++j) {
            const bool full = k < classicCount || j >= 2;
            q.count = full ? array<int, 3>{6, 10, 7} : array<int, 3>{6, 8, 4};
            q.peak = full ? 12 : 6;
            g.save.stars = (1u << q.peak) - 1;
            assert(g.unlocked(k));
            const bool report = k == 12 && j == 0;
            g.save.overhead = j == 3;
            g.camYaw = j * 1.421f;
            g.childYaw = g.camYaw + (j % 2 ? .4f : 3.73f);
            g.time = 10.1f + k * .156f + j * 2.61f;
            q.equipped = j % 2 ? Weapon::Laser : Weapon::Sword;
            g.view(0);
            const V ahead = fwd(g.camYaw), across = ahead.right();
            g.hunt.enemies.clear();
            add(2, ahead * 5 + across * 2);
            add(0, ahead * 2 - across * 2.2f);
            g.draw();
            auto clear = render();
            g.mobile.covers.clear();
            assert(render() == clear); // A los que están delante se les sigue viendo igual.
            add(1, -ahead * 1.51f);
            add(0, -ahead * 2.72f + across * .76f);
            add(0, -ahead * 2.72f - across * .76f);
            add(2, -ahead * 1.28f + across * 1.72f);
            add(1, -ahead * 1.15f - across * 1.59f);
            g.draw();
            const auto view = render(report ? "build/grupo.png" : nullptr);
            g.mobile.covers.clear();
            const auto blocked = render(report ? "build/grupo-anterior.png" : nullptr);
            V center;
            assert(g.camera.project(g.camera.subject, center, s));
            int rawError = 0, newError = 0;
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    if (sq((x - center.x * s.px) / (.087f * h)) +
                            sq((h - y - center.z * s.px) / (.151f * h)) > 1.f)
                        continue;
                    int i = 4 * (y * w + x);
                    for (int c = i; c < i + 3; c++) {
                        rawError += std::abs(int(blocked[c]) - clear[c]);
                        newError += std::abs(int(view[c]) - clear[c]);
                    }
                }
            }
            INFO("%s, ángulo %d: error antes %d, después %d", outfitList[k].name, j, rawError, newError);
            if (!rawError || newError > rawError * .4f)
                return 1;
            ++total;
        }
    }
    INFO("Visibilidad verificada con %d vistas en %d × %d.", total, w, h);
}
