// Capturas de la versión 2.3 para revisar la interfaz. Uso: build/host/fotos2 [ancho alto]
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
    auto& q = g.save.quest;
    g.save.traffic = false;
    g.perform(Act::Games);
    shot("f2-retos-nuevo");
    g.perform(Act::Boss);
    shot("f2-jefe-cerrado");
    q.owned = 3;
    q.equipped = Weapon::Laser;
    q.count = {6, 12, 8};
    g.save.more.cup = 1;
    g.save.more.taxiBest = 4;
    g.save.more.bossWins = 1;
    g.save.more.jumps = 5;
    g.setupEnemies();
    g.switchMode(Mode::Games);
    shot("f2-retos");
    g.perform(Act::Race);
    tick(1.2f);
    shot("f2-carrera-semaforo");
    hold(Act::Go, 3);
    tick(4.5f);
    shot("f2-carrera-salida");
    tick(9);
    shot("f2-carrera");
    g.cancel();
    g.trial.done = raceLaps;
    g.trial.clock = 30;
    g.finishTrial(true);
    shot("f2-carrera-resultado");
    g.perform(Act::Taxi);
    g.reset(g.trial.stop + V{4, 9}, (g.trial.stop - (g.trial.stop + V{4, 9})).dir());
    g.speed = 8;
    shot("f2-taxi-recoger");
    g.speed = 0;
    tick(.4f);
    shot("f2-taxi-llevar");
    g.reset(g.trial.stop + V{-5, 10}, (g.trial.stop - (g.trial.stop + V{-5, 10})).dir());
    g.speed = 8;
    shot("f2-taxi-destino");
    g.trial.done = 5;
    g.trial.left = .01f;
    tick(.2f);
    shot("f2-taxi-resultado");
    g.perform(Act::QuitTrack);
    // Rampa: acercamiento y salto.
    g.reset(ramps[1].p + V{0, -30}, PI);
    shot("f2-rampa");
    hold(Act::Go, 3);
    for (int i = 0; i < 400 && !g.flying; i++)
        g.step(1 / 60.f);
    tick(.3f);
    shot("f2-salto");
    g.cancel();
    tick(2);
    // Monstruos nuevos, a pie.
    g.reset({30, 122}, 0);
    g.perform(Act::Door);
    g.child = {30, 116};
    g.childYaw = g.camYaw = 0;
    g.hunt.enemies.clear();
    for (int k = 0; k < 3; k++) {
        Enemy e;
        e.type = k;
        e.kind = k == 0 ? Enemy::Runner : k == 1 ? Enemy::Flyer : Enemy::Big;
        e.hp = e.full = k == 2 ? 3 : e.life();
        e.home = e.p = V{24 + k * 6.f, 107};
        e.lift = k == 1 ? 2.1f : 0;
        e.angle = PI;
        e.retreat = 0;
        g.hunt.enemies.push_back(e);
    }
    Enemy mini;
    mini.type = 2;
    mini.kind = Enemy::Mini;
    mini.hp = mini.full = 1;
    mini.home = mini.p = {33, 111};
    mini.angle = PI;
    g.hunt.enemies.push_back(mini);
    shot("f2-monstruos");
    g.perform(Act::Pause);
    g.perform(Act::Games);
    g.perform(Act::Boss);
    tick(2.9f);
    shot("f2-jefe-salto");
    while (g.trial.boss.phase != Boss::Tired && g.mode == Mode::Play) {
        // Apartarse del aro para llegar entero al descanso.
        if (g.trial.boss.phase == Boss::Jump)
            g.child = g.trial.boss.to + V{5.5f, 2};
        g.step(1 / 30.f);
    }
    g.child = g.trial.boss.p + V{1.5f, 6.5f};
    g.camYaw = g.childYaw = (g.trial.boss.p - g.child).dir();
    tick(.4f);
    g.attack();
    tick(.1f);
    shot("f2-jefe-cansado");
    g.trial.boss.hp = 1;
    g.hurtBoss(5);
    shot("f2-jefe-resultado");
    g.perform(Act::QuitTrack);
    g.save.more.jumps = 63;
    g.perform(Act::Pause);
    g.perform(Act::Wardrobe);
    g.perform(portraitAction(14));
    shot("f2-traje-rey");
    g.perform(portraitAction(15));
    shot("f2-traje-nitro");
    g.perform(Act::Wear);
    g.perform(Act::Play);
    g.perform(Act::Door);
    tick(.3f);
    shot("f2-nitro-a-pie");
    g.perform(Act::Map);
    shot("f2-mapa");
}
