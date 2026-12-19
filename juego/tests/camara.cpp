#include "juego.h"
#include "egl.h"
using namespace isla;
int main() {
    Screen s;
    s.size(900, 480);
    DisplayTest test(s.width, s.height, 4);
    Game g;
    g.init();
    Render r;
    g.resetGraphics(r);
    test.bind();
    g.resize(s);
    g.switchMode(Mode::Play);
    auto shot = [&](const char* name, V p, float a, bool foot) {
        g.reset(p, a);
        g.walking = foot;
        g.child = p;
        g.car = foot ? start : p;
        g.view(0);
        g.draw();
        r.frame(g.camera, s, g.mobile, g.shadows, g.ui, g.time);
        test.capture((string("build/") + name + ".png").c_str());
    };
    shot("c1", {-69.98f, 88.93f}, -2.45f, true);
    shot("c2", {68.48f, -1.75f}, 2.58f, true);
    shot("c3", {118.38f, -36.19f}, -2.64f, false);
    shot("c4", {-136.61f, 49.21f}, -2.70f, false);
    shot("c5", {-9.19f, -40.12f}, -1.89f, true);
    shot("c6", {51.85f, -80.63f}, 1.85f, true);
    g.save.overhead = true;
    shot("c7", start, 0, false);
}
