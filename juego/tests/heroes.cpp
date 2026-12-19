#include "juego.h"
#include "egl.h"
using namespace isla;
// Recorrido visual del vestuario con distintos tamaños, muescas y grados de progreso.
int main(int argc, char** argv) {
    int w = argc > 1 ? atoi(argv[1]) : 1280, h = argc > 2 ? atoi(argv[2]) : 720;
    int left = argc > 3 ? atoi(argv[3]) : 0, right = argc > 4 ? atoi(argv[4]) : 0;
    Screen screen;
    screen.size(w, h, left, right);
    DisplayTest egl(w, h);
    Game g;
    g.init();
    Render r;
    g.resetGraphics(r);
    egl.bind();
    g.resize(screen);
    auto shot = [&](string name) {
        g.step(.016f);
        g.draw();
        r.frame(g.camera, screen, g.mobile, g.shadows, g.ui, g.time);
        egl.capture(("build/" + name + std::to_string(w) + ".png").c_str());
    };
    auto tick = [&](float t) {
        for (int i = 0; i < roundf(30 * t); ++i)
            g.step(1 / 30.f);
    };
    g.perform(Act::Play);
    g.reset(prizes[0], 0);
    tick(.49f);
    shot("premio");
    g.perform(Act::Pause);
    shot("menu");
    g.perform(Act::Wardrobe);
    shot("pipo");
    g.perform(Act::Wear);
    g.perform(Act::Play);
    g.perform(Act::Door);
    shot("paseo");
    g.perform(Act::Pause);
    g.perform(Act::Wardrobe);
    g.save.quest.count = {3, 4, 0};
    g.save.quest.peak = 4;
    g.save.quest.owned = 3;
    g.save.quest.equipped = Weapon::Laser;
    g.perform(portraitAction(11));
    shot("luma");
    g.perform(portraitAction(13));
    shot("rai");
    g.perform(portraitAction(9));
    shot("vera");
    g.save.best = 2100;
    g.save.quest.peak = 19;
    g.save.quest.count = {5, 10, 7};
    g.perform(portraitAction(10));
    shot("onix");
}
