#pragma once
#include "malla.h"
#include "aventura.h"
namespace isla {
constexpr Color paints[] = {0xff3826, 0xffbb0b, 0x14cfba, 0x2085ff, 0xa063ff, 0xff559d};
constexpr int NPAINT = sizeof(paints) / sizeof(Color);
constexpr const char* cars[] = {"Rayo", "Montaña", "Combi"};
struct CarModel {
    int type = 0;
    Color paint = paints[0];
    float steer = 0, wheel = 0;
    bool brake = false, back = false, simple = false;
};
void vehicle(Mesh& m, CarModel car);
void gadget(Mesh& m, Weapon w, bool upgrade = false);
void walker(Mesh& m, float phase, float run, float time, Color paint, int skin = 0,
            Weapon weapon = Weapon::None, float action = 0, bool upgraded = false);
void faceOutfit(Mesh& m, int skin, float time, Color paint);
void heroHead(Mesh& m, int skin, float time);
void heroSuit(Mesh& m, int skin, float time, float stride);
void heroWrist(Mesh& m, int skin, float time);
void star(Mesh& m, float size);
void palm(Mesh& m, float height, float phase);
void wheelPark(Mesh& m, float time);
void balloon(Mesh& m, float time, Color color);
} // namespace isla
