#pragma once
#include "base.h"

namespace isla {
// Progreso de los retos. Se guarda en palabras de 64 bits aparte de «partida» y «misiones»,
// de modo que las versiones anteriores siguen leyendo sus dos valores sin cambios.
constexpr int extraWords = 4;
// Centésimas de segundo para bronce, plata y oro en el circuito.
constexpr int medalTicks[] = {3000, 1950, 1280};
constexpr const char* medalNames[] = {"Sin medalla", "Bronce", "Plata", "Oro"};
constexpr Color medalColors[] = {0x8094ac, 0xd98a4a, 0xd9e7f0, 0xffd02e};
inline int medalFor(int ticks) {
    if (ticks <= 0)
        return 0;
    return ticks <= medalTicks[2] ? 3 : ticks <= medalTicks[1] ? 2 : ticks <= medalTicks[0] ? 1 : 0;
}
constexpr int rainbowWave = 5; // Oleadas superadas para ganar la pintura arcoíris.
enum class Event { None, Waves, Daily };
enum class Task { Gems, Colour, Sword, Laser };
struct Extras {
    int waveBest = 0, dailyCount = 0, dailyDay = 0;
    uint64_t bits(int word) const {
        if (word != 0)
            return 0;
        return (uint64_t(0xE1) << 56) | uint64_t(std::clamp(waveBest, 0, 63)) |
               (uint64_t(std::clamp(dailyCount, 0, 1023)) << 6) | (uint64_t(dailyDay & 0xffff) << 16);
    }
    void restore(int word, uint64_t value) {
        if (word != 0 || value >> 56 != 0xE1)
            return;
        waveBest = value & 63;
        dailyCount = (value >> 6) & 1023;
        dailyDay = (value >> 16) & 0xffff;
    }
};
// Estado del reto en curso. No se guarda: al cerrar el juego se vuelve al paseo libre.
struct Trial {
    Event kind = Event::None;
    int wave = 0;      // Oleada actual, desde 1.
    float rest = 0;    // Pausa antes de la siguiente oleada.
    bool failed = false;
    Task task = Task::Gems;
    int need = 0, done = 0, color = 0;
    float left = 0, total = 0;
    bool practice = false;
    vector<V> gems;
    uint32_t taken = 0;
};
struct Outcome {
    Event kind = Event::None;
    string title, big, detail;
    bool win = false;
};
} // namespace isla
