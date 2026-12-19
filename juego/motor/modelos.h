#pragma once
#include "malla.h"
#include "aventura.h"
namespace isla {
// Las dos últimas pinturas son premios: oro por la medalla del circuito y arcoíris por las oleadas.
constexpr Color paints[] = {0xff3826, 0xffbb0b, 0x14cfba, 0x2085ff, 0xa063ff, 0xff559d, 0xffc21a, 0xfdfdfd};
constexpr int goldPaint = 6, rainbowPaint = 7;
inline Color rainbow(float t) {
    float h = t - floorf(t);
    auto wave = [&](float shift) { return 255 * sat(fabsf(fmodf(h * 6 + shift, 6) - 3) - 1); };
    return rgb(wave(0), wave(4), wave(2));
}
constexpr int NPAINT = sizeof(paints) / sizeof(Color);
constexpr const char* cars[] = {"Rayo", "Montaña", "Combi"};
struct CarModel {
    int type = 0;
    Color paint = paints[0];
    float steer = 0, wheel = 0;
    bool brake = false, back = false, simple = false;
    int rims = 0; // Llantas de la tienda: 1, rosas; 2, neón; 3, oro.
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
