#pragma once
#include "base.h"

namespace isla {
enum class Weapon : int { None = 0, Laser = 1, Sword = 2 };
constexpr Color aqua = 0x14e4ff, violet = 0xff56bf;
constexpr Color monsterColor[] = {0x83ef43, 0xb577ff, 0xff922b};
constexpr int goals[] = {5, 10, 7};
constexpr const char* names[] = {"Verdes", "Morados", "Naranjas"};
constexpr const char* upgrades[] = {"Láser doble", "Espada gigante", "Botas turbo"};
struct Pickup {
    V p;
    Weapon item;
};
// Un primer hallazgo al salir del coche y rutas alternativas por los barrios y la costa.
constexpr Pickup pickups[] = {{{31, 118}, Weapon::Laser},   {{40, 99}, Weapon::Sword},
                              {{-17, 30}, Weapon::Sword},   {{-86, 4}, Weapon::Laser},
                              {{-147, -74}, Weapon::Sword}, {{-24, -90}, Weapon::Laser},
                              {{73, -144}, Weapon::Sword},  {{144, -52}, Weapon::Laser},
                              {{164, 49}, Weapon::Sword},   {{97, 147}, Weapon::Laser}};
enum class Unlock { Free, Stars, Lap, Green, Purple, Orange, Missions, Weapons, Monsters, Boss, Jumps };
struct Outfit {
    const char* name;
    const char* role;
    Color suit, trim, accent;
    Unlock rule;
    int target;
};
// El orden es parte del guardado. Los primeros ocho corresponden a la versión 2.0.
constexpr Outfit outfitList[] = {
    {"Piloto", "As del volante", 0x1971c6, 0, 0xffc539, Unlock::Free, 0},
    {"Panda", "Explorador de bambú", 0x293449, 0x07d0aa, 0x68f7be, Unlock::Stars, 3},
    {"Astro", "Piloto espacial", 0xdeeffe, 0xff6026, 0x7ddaef, Unlock::Lap, 1},
    {"Dragón", "Guardián de la isla", 0x00b192, 0xff9b38, 0x3eeba4, Unlock::Green, goals[0]},
    {"Maga lunar", "Hechicera de las estrellas", 0x5c36bc, 0x26c4f5, 0xc17eff, Unlock::Purple, goals[1]},
    {"Robot", "Inventor a pilas", 0xc04b23, 0x52dceb, 0xff8549, Unlock::Orange, goals[2]},
    {"Tiburón", "Rey de las olas", 0x347de0, 0x193e8e, 0x70bfff, Unlock::Stars, 12},
    {"Piloto de oro", "Campeón de las misiones", 0xffcb16, 0x811be1, 0xffdc30, Unlock::Missions, 3},
    {"Pipo", "Duende del bosque", 0x48a537, 0xf98b23, 0xc1f773, Unlock::Stars, 1},
    {"Vera Prisma", "Aprendiz de magia", 0x047990, 0x09ecdb, 0x54f5fe, Unlock::Weapons, 2},
    {"Ónix", "Caballero escarabajo", 0x242555, 0xff7047, 0xff9563, Unlock::Orange, 3},
    {"Luma", "Maestra del lago", 0x5252c3, 0xf568a7, 0xffacd9, Unlock::Stars, 6},
    {"DJ Pico", "Tucán mecánico", 0x151b47, 0x00e3ff, 0x46d9ff, Unlock::Purple, 3},
    {"Rai", "Tigre del trueno", 0xb81943, 0x28ebcd, 0xffcf3c, Unlock::Monsters, 15},
    {"Rey Gelatina", "Antiguo jefe de los monstruos", 0x2f9a3c, 0xffd02e, 0x9bff5a, Unlock::Boss, 1},
    {"Nitro", "Acróbata de las rampas", 0xe8501c, 0xffd02e, 0xffb13a, Unlock::Jumps, 6},
};
constexpr int classicCount = 8;
constexpr int outfitCount = sizeof(outfitList) / sizeof(Outfit);
static_assert(outfitCount <= 16, "Hay cuatro bits para el traje seleccionado");
struct Adventure {
    array<int, 3> count{};
    int owned = 0, skin = 0, peak = 0;
    Weapon equipped = Weapon::None;
    bool enabled = true;
    bool has(Weapon weapon) const { return (owned & int(weapon)) != 0; }
    bool complete(int type) const { return count[type] >= goals[type]; }
    int stars() const { return complete(0) + complete(1) + complete(2); }
    // Rondas: la primera pide 5, 10 y 7. Cada ronda siguiente pide tres monstruos más de cada color.
    // Se calculan con los contadores acumulados, así que no ocupan sitio en el guardado.
    static int total(int type, int rounds) { return rounds * goals[type] + 3 * rounds * (rounds - 1) / 2; }
    int tier(int type) const {
        int r = 0;
        while (r < 60 && count[type] >= total(type, r + 1))
            r++;
        return r;
    }
    int rounds() const { return std::min({tier(0), tier(1), tier(2)}); }
    int need(int type) const { return total(type, rounds() + 1) - total(type, rounds()); }
    int progress(int type) const { return std::clamp(count[type] - total(type, rounds()), 0, need(type)); }
    bool done(int type) const { return progress(type) >= need(type); }
    int doneCount() const { return done(0) + done(1) + done(2); }
    uint64_t bits() const;
    void restore(uint64_t value);
};
struct Enemy {
    V p, home;
    int type = 0, hp = 1, full = 1;
    float phase = 0, angle = 0, respawn = 0, blink = 0, retreat = 0, birth = 0, pace = 1;
    bool wave = false; // Los de las oleadas persiguen siempre y no reaparecen.
    // Variantes que aparecen tras la primera ronda: el veloz huye y se atrapa con el coche,
    // el volador solo cae con láser y el gordo se parte en dos pequeños.
    enum Kind { Normal, Runner, Flyer, Big, Mini };
    int kind = Normal;
    bool once = false; // Los pequeños no reaparecen.
    float lift = 0;
    float detour = 0;
    int lean = 1;
    int life() const { return type == 2 ? 2 : 1; }
    bool alive() const { return respawn <= 0 && hp > 0; }
};
struct Beam {
    V3 origin, end;
    float left = 0;
};
struct Hunt {
    vector<Enemy> enemies, born;
    Random rng{2318};
    array<Beam, 2> beams{};
    float delay = 0, swing = 0, hit = 0, shieldTime = 0, regen = 0, noticeTime = 0, streakTime = 0,
          burstYaw = 0;
    int shields = 3, target = -1, guide = -1, streak = 0, lastType = -1;
    // Guías 0-2 corresponden a criaturas. 3 y 4 indican las armas del mapa.
    bool map = false;
    string notice;
    Color noticeColor = 0xffffff;
};
struct Goal {
    V p;
    int kind = -1, index = -1;
    bool valid() const { return kind >= 0; }
};
} // namespace isla
