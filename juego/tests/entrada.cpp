// Ejercitar las funciones del puente JNI con las coordenadas normalizadas del móvil.
// No se requiere una JVM. Se usa una superficie OpenGL ES de Linux.
#include "../motor/android.cpp"
#include "egl.h"

using namespace isla;

#define APP(method) Java_es_islaturbo_juego_Isla_##method

static void check(bool valid, const char* message) {
    if (!valid) {
        INFO("ERROR: %s", message);
        std::exit(2);
    }
}

static void pointer(int action, float x, float y, int id = 0) {
    APP(touch)(nullptr, nullptr, action, id, x / 960.f, y / 480.f);
}
static void tap(float x, float y) {
    pointer(0, x, y);
    pointer(1, x, y);
}
static void draw() {
    APP(render)(nullptr, nullptr);
    glFinish();
    check(glGetError() == GL_NO_ERROR, "error al pintar la pantalla");
}

int main() {
    DisplayTest surface(960, 480, 0);
    check(APP(init)(nullptr, nullptr, 0, 0, 0, 0, 0, 0, 20000), "inicio JNI");
    APP(size)(nullptr, nullptr, 960, 480, 0, 0, 0, 0);
    surface.bind();
    draw();
    check(game->mode == Mode::Home, "menú");
    tap(244, 311);
    draw();
    check(game->mode == Mode::Play, "botón Jugar");
    auto origin = game->car;
    pointer(0, 885, 388);
    for (int i = 0; i < 44 && game->stars() == 0; ++i)
        draw();
    check(game->speed > 1 && (game->car - origin).len() > 2, "acelerador");
    pointer(0, 181, 402, 1);
    draw();
    check(game->steer > 0, "dos dedos a la vez");
    pointer(1, 181, 402, 1);
    pointer(1, 885, 388);
    tap(863, 277);
    draw();
    check(game->walking && game->speed == 0, "salir del coche");
    surface.capture("build/android-a-pie.png");
    auto from = game->child;
    pointer(0, 109, 375);
    pointer(2, 109, 303);
    for (int i = 0; i < 6; ++i)
        draw();
    pointer(1, 109, 303);
    check((game->child - from).len() > .001f, "mando de caminar");
    // Si el paseo alcanzó la primera pistola, el láser ocupa el botón inferior
    // y la puerta se traslada arriba. La distancia varía con la velocidad de renderizado.
    if (game->armed())
        tap(863, 278);
    else
        tap(847, 401);
    draw();
    check(!game->walking, "volver a conducir");
    surface.capture("build/android-al-volante.png");
    tap(74, 73);
    draw();
    check(game->mode == Mode::Map && !APP(needsFrame)(nullptr, nullptr), "pausar al abrir mapa");
    check(!APP(back)(nullptr, nullptr), "volver del mapa");
    draw();
    check(game->mode == Mode::Play && APP(needsFrame)(nullptr, nullptr), "animación al cerrar mapa");
    tap(914, 45);
    draw();
    check(game->mode == Mode::Pause && !APP(needsFrame)(nullptr, nullptr), "abrir la pausa");
    tap(480, 380);
    draw();
    check(!game->save.traffic, "quitar tráfico en pausa");
    tap(480, 154);
    draw();
    check(APP(needsFrame)(nullptr, nullptr), "reanudar desde pausa");
    Save restored;
    restored.restore(APP(paused)(nullptr, nullptr));
    check(!restored.traffic && game->mode == Mode::Pause, "guardar al perder el foco");
    tap(271, 79);
    draw();
    check(game->mode == Mode::Home && APP(back)(nullptr, nullptr), "salir desde el menú");
    INFO("Puente JNI correcto. Se completaron los gestos en la superficie de 960 × 480.");
}
