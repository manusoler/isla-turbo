#pragma once
#include "juego.h"
#include <atomic>
namespace isla {
// El hilo de renderizado solo publica cambios de estado y efectos cortos.
// AudioTrack consume las muestras en su propio hilo, sin esperar a OpenGL.
class Mixer {
    static constexpr int RATE = 24000, CAP = 64;
    static constexpr int COUNT = int(Effect::Count);
    struct Playing {
        int index = 0, frame = -1;
    };
    array<vector<float>, COUNT> sounds;
    array<Playing, 12> voices{};
    array<int, CAP> queue{};
    std::atomic<int> readPos{0}, writePos{0};
    std::atomic<float> active{0}, velocity{0}, skid{0}, throttle{0};
    float frequency = 47.f, position = 0, level = 0, noise = 0, grit = 0, slide = 0, slidePhase = 0;
    Random rnd;
    int slot = 0;
    void synth();

  public:
    Mixer() { synth(); }
    void sound(Effect fx);
    void engine(float speed, float slip, float pedal, bool on);
    void produce(int16_t* dest, int n);
    void silence();
};
extern Mixer mixer;
Sfx gameSound();
} // namespace isla
