#include "vista.h"
#include "modelos.h"
#include "egl.h"
using namespace isla;
// Renderizar el mismo deportivo del garaje para los iconos de Android.
int main(int argc, char**) {
    bool adaptive = argc > 1;
    int side = adaptive ? 432 : 192;
    DisplayTest test(side, side, 4);
    Screen screen;
    screen.size(side, side);
    Island land;
    Render render;
    if (!render.init(land))
        return 1;
    test.bind();
    Mesh m, sh;
    Camera camera = {{-.265f, 2.285f, 7.143f}, {-.186f, 1.024f, 0}, adaptive ? 63.3f : 39.2f};
    m.pose = Pose{{0, 0, .225f}}.yaw(-2.377f);
    vehicle(m, {0, 0xff361b, .312f, 0});
    sh.pose = m.pose;
    sh.ground({0, .07f, .035f}, 3.41f, 5.72f, 0x0b1536, Sombra);
    m.pose = {};
    m.ground({0, 0, 0}, 64, 97, 0x1471ba, Luz);
    m.face({0, 4, -6}, 25, 10, 0x17acf2, Luz);
    m.pose = Pose{{.08f, 1.493f, -5.7f}}.roll(.13f);
    m.rod({0, 0, -.146f}, {0, 0, 0}, 4.52f, 4.52f, 0xffd21c, 80, Luz);
    for (int i = 0; i < 3; i++)
        m.face({0, 1.557f + i * .593f, .051f}, 22, .306f, 0xfff0a3, Luz);
    m.pose = Pose{{1.248f, 2.33f, .281f}}.roll(-.263f);
    star(m, .509f);
    render.frame(camera, screen, m, sh, {}, 0);
    test.capture(adaptive ? "juego/android/res/drawable-nodpi/icono.png"
                          : "juego/android/res/mipmap-xxxhdpi/coche.png");
    return 0;
}
