#include "audio.h"
#include <jni.h>
#include <chrono>
#include <memory>

namespace {
using namespace isla;
using Clock = std::chrono::steady_clock;
std::unique_ptr<Game> game;
Render renderer;
Clock::time_point lastFrame;
bool ready = false;
} // namespace

#define JNI_METHOD(ret, name) extern "C" JNIEXPORT ret JNICALL Java_es_islaturbo_juego_Isla_##name
// Los métodos del juego se llaman desde el hilo de GLSurfaceView. La mezcla de
// audio usa un productor y un consumidor independientes del contexto gráfico.
JNI_METHOD(jboolean, init)
(JNIEnv*, jclass, jlong stored, jlong progress, jlong e0, jlong e1, jlong e2, jlong e3, jint day) {
    if (!game) {
        game.reset(new Game);
        game->audio = gameSound();
        game->init(uint64_t(stored), uint64_t(progress),
                   {uint64_t(e0), uint64_t(e1), uint64_t(e2), uint64_t(e3)}, int(day));
    } else if (game->land.scenes.empty() || game->land.scenes.front().mesh.indices.empty()) {
        game->land.create();
    }
    ready = renderer.init(game->land);
    lastFrame = Clock::now();
    return ready;
}
JNI_METHOD(void, size)(JNIEnv*, jclass, jint width, jint height, jint l, jint r, jint t, jint b) {
    if (!ready)
        return;
    Screen screen;
    screen.size(width, height, l, r, t, b);
    game->resize(screen);
}
JNI_METHOD(jlong, render)(JNIEnv*, jclass) {
    if (!ready)
        return 0;
    auto now = Clock::now();
    float delta = std::chrono::duration<float>(now - lastFrame).count();
    lastFrame = now;
    game->step(delta);
    game->reloadGraphics(renderer);
    game->draw();
    renderer.frame(game->camera, game->screen, game->mobile, game->shadows, game->ui, game->time);
    if (!game->dirty)
        return 0;
    game->dirty = false;
    return jlong(game->save.bits());
}
JNI_METHOD(jlong, missions)(JNIEnv*, jclass) {
    return game ? jlong(game->save.quest.bits()) : 0;
}
JNI_METHOD(jlong, extra)(JNIEnv*, jclass, jint word) {
    return game && word >= 0 && word < extraWords ? jlong(game->save.more.bits(word)) : 0;
}
JNI_METHOD(void, today)(JNIEnv*, jclass, jint day) {
    if (game)
        game->today = day;
}
JNI_METHOD(jboolean, needsFrame)(JNIEnv*, jclass) {
    // No redibujar el mapa, la pausa ni los menús de retos si no hay entradas.
    return ready && game->mode != Mode::Map && game->mode != Mode::Pause && game->mode != Mode::Games &&
           game->mode != Mode::Result;
}
JNI_METHOD(void, touch)(JNIEnv*, jclass, jint action, jint id, jfloat x, jfloat y) {
    if (!ready)
        return;
    game->touch(action, id, x * game->screen.width, y * game->screen.height);
}
JNI_METHOD(jboolean, back)(JNIEnv*, jclass) {
    if (!ready || game->mode == Mode::Home)
        return true;
    game->back();
    return false;
}
JNI_METHOD(jlong, paused)(JNIEnv*, jclass) {
    if (!game)
        return 0;
    game->pause();
    lastFrame = Clock::now();
    return jlong(game->save.bits());
}
JNI_METHOD(void, pcm)(JNIEnv* env, jclass, jshortArray data) {
    int16_t block[384];
    int n = std::min(384, int(env->GetArrayLength(data)));
    mixer.produce(block, n);
    env->SetShortArrayRegion(data, 0, n, block);
}
JNI_METHOD(void, quiet)(JNIEnv*, jclass) {
    mixer.silence();
}
