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
    auto shot = [&](const char* name) {
        g.step(.016f);
        g.draw();
        r.frame(g.camera, s, g.mobile, g.shadows, g.ui, g.time);
        test.capture((string("build/") + name + ".png").c_str());
    };
    shot("inicio");
    g.perform(Act::Garage);
    g.perform(Act::CarNext);
    g.perform(Act::Color2);
    shot("garaje");
    g.perform(Act::CarNext);
    g.perform(Act::Color1);
    shot("combi");
    g.perform(Act::CarNext);
    g.perform(Act::Color0);
    g.perform(Act::Back);
    g.perform(Act::Play);
    shot("coche");
    g.perform(Act::Door);
    shot("pie");
    g.pause();
    shot("pausa");
    g.perform(Act::Map);
    shot("mapa");
    g.trackStart();
    shot("circuito");
    g.switchMode(Mode::Finish);
    g.lapTime = 26.37f;
    g.record = true;
    shot("meta");
}
