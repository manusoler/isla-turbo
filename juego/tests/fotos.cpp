// Capturas de los retos para revisar la interfaz. Uso: build/host/fotos [ancho alto]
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
    auto& q = g.save.quest;
    shot("inicio");
    g.perform(Act::Games);
    shot("retos-nuevo");
    g.perform(Act::Back);
    g.perform(Act::Garage);
    g.perform(Act::Color7);
    shot("garaje-bloqueado");
    g.perform(Act::Back);
    q.owned = 3;
    q.equipped = Weapon::Laser;
    q.count = {14, 25, 12};
    g.save.best = 1890;
    g.save.more.waveBest = 6;
    g.save.color = rainbowPaint;
    g.perform(Act::Games);
    shot("retos");
    g.perform(Act::Track);
    g.down(Act::Go);
    g.speed = 12;
    g.lapTime = .1f;
    for (int i = 0; i < 70; i++) {
        g.speed = 13;
        g.step(1 / 30.f);
    }
    shot("fantasma");
    g.medalWon = 2;
    g.record = true;
    g.lapTime = 18.9f;
    g.switchMode(Mode::Finish);
    shot("meta-plata");
    g.perform(Act::QuitTrack);
    g.perform(Act::HuntMap);
    shot("ronda2");
    g.perform(Act::Play);
    g.pause();
    shot("pausa");
    g.perform(Act::Games);
    g.perform(Act::Waves);
    tick(5.4f);
    shot("oleada1");
    for (auto& e : g.hunt.enemies)
        g.damage(e, 9);
    tick(3.4f);
    tick(4);
    g.attack();
    shot("oleada2");
    g.trial.wave = 7;
    g.finishTrial(false);
    shot("resultado-oleadas");
    g.perform(Act::QuitTrack);
    g.perform(Act::Pause);
    g.perform(Act::Games);
    g.perform(Act::Daily);
    if (g.trial.task != Task::Gems) {
        g.leaveTrial();
        q.owned = 0;
        g.perform(Act::Pause);
        g.perform(Act::Games);
        g.perform(Act::Daily);
        q.owned = 3;
    }
    shot("reto-inicio");
    g.reset(g.trial.gems[0] + V{0, 26}, 0);
    tick(.3f);
    shot("reto-gema");
    g.trial.done = g.trial.need;
    tick(.1f);
    shot("resultado-reto");
    g.perform(Act::QuitTrack);
    g.perform(Act::Pause);
    g.perform(Act::Garage);
    shot("garaje-arcoiris");
}
