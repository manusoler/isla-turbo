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
constexpr int raceLaps = 2, rivalCount = 3;
constexpr const char* cupNames[] = {"Copa de bronce", "Copa de plata", "Copa de oro"};
enum class Event { None, Waves, Daily, Taxi, Boss, Race };
enum class Task { Gems, Colour, Sword, Laser };
struct Extras {
    int waveBest = 0, dailyCount = 0, dailyDay = 0;
    // Versión 2.3: pasajeros del taxi, victorias contra el jefe, copas y saltos de las rampas.
    int taxiBest = 0, bossWins = 0, cup = 0, jumps = 0;
    uint64_t bits(int word) const {
        if (word != 0)
            return 0;
        return (uint64_t(0xE1) << 56) | uint64_t(std::clamp(waveBest, 0, 63)) |
               (uint64_t(std::clamp(dailyCount, 0, 1023)) << 6) | (uint64_t(dailyDay & 0xffff) << 16) |
               (uint64_t(std::clamp(taxiBest, 0, 63)) << 32) | (uint64_t(std::clamp(bossWins, 0, 15)) << 38) |
               (uint64_t(std::clamp(cup, 0, 3)) << 42) | (uint64_t(jumps & 255) << 44);
    }
    void restore(int word, uint64_t value) {
        if (word != 0 || value >> 56 != 0xE1)
            return;
        waveBest = value & 63;
        dailyCount = (value >> 6) & 1023;
        dailyDay = (value >> 16) & 0xffff;
        taxiBest = (value >> 32) & 63;
        bossWins = (value >> 38) & 15;
        cup = (value >> 42) & 3;
        jumps = (value >> 44) & 255;
    }
};
// El jefe salta tres veces hacia el jugador y después descansa. Solo entonces se le puede dañar.
struct Boss {
    enum Phase { Wait, Jump, Tired };
    V p{}, from{}, to{};
    int hp = 0, full = 0, phase = Wait, jumps = 0, level = 0;
    float timer = 0, span = 1, y = 0, hurt = 0, block = 0;
};
struct Rival {
    V p{};
    float yaw = 0, s = 0, finish = 0;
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
    // Taxi: parada actual, pasajero a bordo y traje del pasajero.
    V stop{};
    bool aboard = false;
    int rider = 0;
    // Carrera: copa disputada, reloj desde la salida y rivales sobre raíles.
    int level = 0;
    float clock = 0;
    array<Rival, rivalCount> rivals{};
    Boss boss;
};
struct Outcome {
    Event kind = Event::None;
    string title, big, detail;
    bool win = false;
};
} // namespace isla
