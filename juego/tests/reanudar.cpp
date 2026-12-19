#include "juego.h"
#include "egl.h"
#include <array>

using namespace isla;

namespace {
void check(bool ok, const char* message) {
    if (!ok) {
        INFO("ERROR: %s", message);
        std::exit(2);
    }
}

void frame(Game& g, Render& render) {
    g.step(1.f / 60.f);
    g.draw();
    render.frame(g.camera, g.screen, g.mobile, g.shadows, g.ui, g.time);
    glFinish();
    check(glGetError() == GL_NO_ERROR, "error al recuperar recursos gráficos");
    check(!g.buttons.empty(), "faltan controles después del cambio de pantalla");
    for (const Button& b : g.buttons) {
        auto s = g.screen;
        check(b.pos.x >= s.L && b.pos.x <= s.R && b.pos.z >= s.T && b.pos.z <= s.B,
              "centro de botón fuera de la zona segura de la pantalla");
    }
}

void tap(Game& g, Act action) {
    for (const Button& b : g.buttons) {
        if (b.act == action) {
            V p = b.pos * g.screen.px;
            g.touch(0, 0, p.x, p.z);
            g.touch(1, 0, p.x, p.z);
            return;
        }
    }
    check(false, "falta el control de reanudación");
}
} // namespace

int main() {
    Game g;
    g.init();
    Render render;
    g.perform(Act::Play);
    g.reset(prizes[0], 0);
    g.step(1.f / 60.f);
    g.perform(Act::Door);
    check(g.walking && g.stars() == 1, "estado inicial de la prueba");
    auto obstacles = g.land.town.items.size();
    auto child = g.child;
    auto parked = g.car;
    auto state = g.save.bits();
    // Pérdida completa del contexto, con distintos tamaños, muescas y antialiasing.
    for (auto config : std::array<std::array<int, 5>, 5>{{{800, 480, 0, 0, 0},
                                                          {1024, 768, 0, 0, 4},
                                                          {1600, 720, 74, 0, 0},
                                                          {1600, 720, 0, 74, 4},
                                                          {960, 480, 0, 0, 0}}}) {
        auto [w, h, left, right, samples] = config;
        g.pause();
        DisplayTest display(w, h, samples);
        Screen screen;
        screen.size(w, h, left, right);
        g.resetGraphics(render);
        display.bind();
        g.resize(screen);
        frame(g, render);
        check(g.mode == Mode::Pause && g.walking && g.land.town.items.size() == obstacles,
              "cambios inesperados después de recuperar el contexto");
        tap(g, Act::Wardrobe);
        frame(g, render);
        check(g.mode == Mode::Garage && g.outfits, "vestuario al recuperar el contexto");
        tap(g, portraitAction(8));
        frame(g, render);
        tap(g, Act::Wear);
        frame(g, render);
        check(g.mode == Mode::Pause && g.save.quest.skin == 8,
              "pérdida del traje tras reanudar la aplicación");
        tap(g, Act::Map);
        frame(g, render);
        tap(g, Act::Play);
        frame(g, render);
        check(g.mode == Mode::Play && g.walking && (g.child - child).len() < .001f,
              "el personaje se movió durante la pausa");
        tap(g, Act::Door);
        frame(g, render);
        check(!g.walking && (g.car - parked).len() < .001f, "el coche aparcado se movió");
        tap(g, Act::Door);
        frame(g, render);
        check(g.save.bits() == state && g.walking, "pérdida de progreso al reanudar");
    }
    INFO("Correcto. Cinco contextos gráficos recreados con la misma partida y el traje de Pipo.");
}
