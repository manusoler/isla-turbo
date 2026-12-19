#include "juego.h"
#include "egl.h"
using namespace isla;
// Fotos de grupo en la calle principal, con los mismos modelos que se usan a pie.
int main(int argc, char**) {
    bool heroes = argc > 1;
    bool reverse = argc > 2;
    Screen s;
    s.size(heroes ? 1584 : 1760, 584);
    DisplayTest surface(s.width, s.height, 4);
    Game g;
    g.init();
    Render r;
    g.resetGraphics(r);
    surface.bind();
    g.resize(s);
    g.time = heroes ? 1.18f : 1.54f;
    g.camera.p = {31, 2.13f, 126};
    g.camera.aim = {31, 1.645f, 112};
    g.camera.fov = 19.5f;
    auto& m = g.mobile;
    int count = heroes ? outfitCount - classicCount : classicCount;
    for (int i = 0; i < count; ++i) {
        int k = heroes ? classicCount + i : i;
        float spacing = heroes ? 1.912f : 1.627f;
        float x = (i - (count - 1) * .5f) * spacing;
        V3 center = {31 + x, .291f, 112};
        Pose plinth = Pose{center};
        m.pose = plinth;
        m.roundBox({}, {spacing - .061f, .547f, 1.59f}, .164f, ink);
        m.roundBox(Y * .29f, {spacing - .063f, .05f, 1.59f}, .162f, outfitList[k].accent, Luz);
        m.roundBox(Y * .323f, {spacing - .096f, .036f, 1.55f}, .152f, 0x2d4d70);
        m.label({0, .028f, .799f}, outfitList[k].name, .178f, spacing - .364f, white);
        m.pose = plinth.moved(Y * .351f).yaw((reverse ? 0 : PI) + x * .065f -
                                             (heroes && k == 12 && !reverse ? .51f : .158f));
        walker(m, .41f * k, .025f, g.time, 0xff3a23, k);
        g.shadows.ground(center + Y * .3415f, 1.363f, 1.439f, 0x131638, Sombra);
    }
    g.decorate();
    r.frame(g.camera, s, m, g.shadows, {}, g.time);
    surface.capture(reverse ? "build/espaldas.png" : heroes ? "build/heroes.png" : "build/vestuario.png");
}
