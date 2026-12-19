#include "juego.h"
#include "egl.h"
using namespace isla;
int main(int argc, char** argv) {
    Screen s;
    if (argc > 2)
        s.size(atoi(argv[1]), atoi(argv[2]));
    DisplayTest test(s.width, s.height, 4);
    Game g;
    g.init();
    Render r;
    g.resetGraphics(r);
    test.bind();
    g.resize(s);
    auto shot = [&](string name) {
        g.step(.016f);
        g.draw();
        r.frame(g.camera, s, g.mobile, g.shadows, g.ui, g.time);
        test.capture(("build/" + name + ".png").c_str());
    };
    auto tick = [&](float t) {
        for (int i = 0; i < roundf(30 * t); i++)
            g.step(1 / 30.f);
    };
    shot("inicio20");
    g.perform(Act::Wardrobe);
    for (int k = 0; k < outfitCount; k++) {
        shot("personaje" + std::to_string(k));
        g.perform(Act::CarNext);
    }
    g.perform(Act::OutfitsTab);
    shot("coches20");
    g.perform(Act::Back);
    g.perform(Act::Play);
    shot("antes");
    g.perform(Act::HuntMap);
    shot("misiones");
    g.perform(Act::MapTab);
    shot("estrellas20");
    g.perform(Act::Back);
    g.perform(Act::Door);
    shot("fuera");
    g.walkStick = {0, -1};
    tick(1.09f);
    g.walkStick = {};
    tick(.36f);
    shot("armado");
    g.attack();
    shot("disparo");
    tick(1.64f);
    shot("bichos");
    for (int k = 0; k < 4; k++) {
        g.attack();
        tick(.58f);
    }
    shot("combo");
    g.child = {40, 99};
    g.childYaw = 0;
    tick(.16f);
    shot("espada");
    g.attack();
    tick(.237f);
    shot("corte");
    g.perform(Act::HuntMap);
    shot("avance");
    g.save.quest.count = {{5, 10, 7}};
    g.save.quest.peak = 18;
    g.save.best = 2300;
    shot("completo");
    g.perform(Act::Play);
    g.perform(Act::Pause);
    g.perform(Act::Wardrobe);
    g.outfitIndex = 7;
    shot("oro");
    g.perform(Act::Wear);
    g.perform(Act::Play);
    tick(1);
    g.attack();
    tick(.29f);
    shot("sable");
}
