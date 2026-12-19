// Capturas de la versión 2.4 para revisar la interfaz. Uso: build/host/fotos3 [ancho alto]
#include "juego.h"
#include "egl.h"
using namespace isla;
int main(int argc, char** argv) {
    Screen s;
    if (argc > 2)
        s.size(atoi(argv[1]), atoi(argv[2]));
    DisplayTest test(s.width, s.height, 4);
    Game g;
    g.init({}, {}, {}, 20000);
    Render r;
    g.resetGraphics(r);
    test.bind();
    g.resize(s);
    auto shot = [&](string name) {
        g.step(.016f);
        g.reloadGraphics(r);
        test.bind();
        g.draw();
        r.frame(g.camera, s, g.mobile, g.shadows, g.ui, g.time);
        test.capture(("build/fotos/" + name + ".png").c_str());
    };
    auto tick = [&](float t) {
        for (int i = 0; i < roundf(30 * t); i++)
            g.step(1 / 30.f);
    };
    auto hold = [&](Act a, int id) {
        for (auto& b : g.buttons)
            if (b.act == a)
                g.touch(0, id, b.pos.x * s.px, b.pos.z * s.px);
    };
    auto& more = g.save.more;
    g.save.traffic = false;
    g.save.quest.enabled = false;
    more.coins = 132;
    g.perform(Act::Garage);
    shot("f3-garaje");
    g.perform(Act::Shop);
    shot("f3-tienda");
    g.perform(Act(int(Act::Item0) + 2));
    g.perform(Act(int(Act::Item0) + 5));
    g.perform(Act(int(Act::Item0) + 11));
    g.perform(Act(int(Act::Item0) + 10));
    shot("f3-tienda-compras");
    g.perform(Act::Back);
    g.perform(Act::Back);
    g.perform(Act::Play);
    hold(Act::Go, 3);
    tick(3.5f);
    shot("f3-estela");
    g.cancel();
    g.perform(Act::Map);
    shot("f3-mapa");
    g.perform(Act::Ferry);
    shot("f3-ferry-cerrado");
    g.perform(Act::Play);
    // Llave y cofre.
    g.reset(g.keySpots[0] + V{0, 9}, 0);
    g.perform(Act::Door);
    g.child = g.keySpots[0] + V{0, 5};
    g.childYaw = g.camYaw = 0;
    tick(.3f);
    shot("f3-llave");
    g.child = g.keySpots[0];
    tick(.2f);
    g.child = g.chestSpots[0] + V{0, 5.5f};
    g.car = g.chestSpots[0] + V{9, 12};
    tick(.6f);
    shot("f3-cofre");
    g.child = g.chestSpots[0] + V{0, 2.2f};
    tick(.4f);
    shot("f3-cofre-abierto");
    // Isla Nevada.
    g.save.stars = 0xfff;
    g.save.quest.peak = 12;
    g.perform(Act::Map);
    shot("f3-mapa-ferry");
    g.perform(Act::Ferry);
    shot("f3-nevada-llegada");
    hold(Act::Go, 3);
    tick(4);
    shot("f3-nevada-calle");
    g.cancel();
    g.reset({150, 150}, PI * .75f);
    tick(.5f);
    shot("f3-nevada-playa");
    g.reset(prizes[3] + V{0, 14}, 0);
    tick(.5f);
    shot("f3-nevada-estrella");
    g.save.quest.enabled = true;
    g.save.quest.owned = 3;
    g.save.quest.equipped = Weapon::Laser;
    g.setupEnemies();
    g.reset({0, 40}, 0);
    g.perform(Act::Door);
    tick(1);
    shot("f3-nevada-plaza");
    g.perform(Act::Map);
    shot("f3-nevada-mapa");
    g.perform(Act::Play);
    g.pause();
    g.perform(Act::Games);
    g.perform(Act::Track);
    hold(Act::Go, 3);
    tick(5);
    shot("f3-nevada-circuito");
}
