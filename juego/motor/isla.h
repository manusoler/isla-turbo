#pragma once
#include "geo.h"
#include "malla.h"
namespace isla {
struct Scene {
    V center;
    float extent; // negativo para mar, cielo y montes
    Mesh mesh;
};
constexpr V ferris{59, 58};
constexpr V track{-90, 90}, fountain{0, 0};
constexpr float wheelYaw = 35 * DEG;
constexpr V start{33.55f, 125};
constexpr int Nstars = 24;
constexpr array<V, Nstars> homePrizes{{{33.55f, 101}, {33.55f, 46}, {57, 72},       {1, 133},    {116, 109},
                                   {165, 79},     {93.55f, 3},  {153.55f, -66}, {120, -143}, {64, -167},
                                   {-33, -133},   {-91, -108},  {-125, -63},    {-166, 4},   {-117, 32},
                                   {0, -66},      {-87, -28},   {13, 2},        {-30, 66},   {-65, 50},
                                   {-129, 103},   {-94, 165},   {-166, -150},   {-46, -169}}};
// Estrellas de la isla actual. Isla Nevada reparte las suyas al crearse.
inline array<V, Nstars> prizes = homePrizes;
constexpr int NCHECK = 12;
// Vueltas en sentido horario, con dos puertas por recta y una en cada curva.
constexpr array<V, NCHECK> checks{{{-103, 50},
                                   {-77, 50},
                                   {-55.858f, 55.858f},
                                   {-50, 77},
                                   {-50, 103},
                                   {-55.858f, 124.142f},
                                   {-77, 130},
                                   {-103, 130},
                                   {-124.142f, 124.142f},
                                   {-130, 103},
                                   {-130, 77},
                                   {-124.142f, 55.858f}}};
inline float checkAngle(int i) {
    return (2 + ((i + 1) / 3 + (i / 3))) * PI * .25f;
}
inline bool onCircuit(V p) {
    return fabsf(p.x + 90) < 51.f && fabsf(p.z - 90) < 51.f;
}
inline V trackNormal(V p) {
    V q = p - track;
    V d{q.x - std::clamp(q.x, -20.f, 20.f), q.z - std::clamp(q.z, -20.f, 20.f)};
    return d;
}
// Rampas en calles sin tráfico. Son badenes de dos caras: se puede saltar en ambos sentidos.
struct Ramp {
    V p;
    bool alongX;
};
constexpr int rampCount = 6;
constexpr float rampLength = 4, rampWidth = 6.6f, rampTop = 1.3f;
constexpr Ramp ramps[rampCount] = {{{30, -120}, false}, {{90, 120}, false},  {{60, -30}, true},
                                   {{120, 30}, true},   {{-60, -30}, true}, {{-90, -120}, false}};
// Altura del badén bajo un punto y, si interesa, su índice y la posición a lo largo de la rampa.
inline float rampHeight(V p, int* which = nullptr, float* along = nullptr) {
    for (int i = 0; i < rampCount; i++) {
        V d = p - ramps[i].p;
        float u = ramps[i].alongX ? d.x : d.z, v = ramps[i].alongX ? d.z : d.x;
        if (fabsf(u) >= rampLength || fabsf(v) >= rampWidth)
            continue;
        if (which)
            *which = i;
        if (along)
            *along = u;
        return rampTop * (1 - fabsf(u) / rampLength);
    }
    return 0;
}
// Punto del circuito a s metros del inicio de la recta de salida. El radio r elige el carril.
inline float trackLength(float r = 20) {
    return 160 + TAU * r;
}
inline void trackPoint(float s, float r, V& p, float& yaw) {
    float side = 40 + r * PI * .5f;
    s = fmodf(s, 4 * side);
    if (s < 0)
        s += 4 * side;
    int k = std::min(3, int(s / side));
    float u = s - k * side, rot = (k + 1) * PI * .5f;
    V d = fwd(rot), q = track + fwd(k * PI * .5f) * (20 + r) - d * 20;
    if (u <= 40) {
        p = q + d * u;
        yaw = wrap(rot);
        return;
    }
    V center = q + d * 40 + d.right() * r;
    rot += (u - 40) / r;
    p = center - fwd(rot).right() * r;
    yaw = wrap(rot);
}
class Island {
  public:
    Town town;
    vector<Scene> scenes;
    void create();

  private:
    Random rng;
    Mesh& tile(V pos, float size);
    void streets();
    void surroundings();
    void circuit();
    void block(int ix, int iz);
    void facade(Mesh& m, V center, float w, float l, int floors, int style, int kind);
    void home(Mesh& m, V center, float a, int style);
    void garden(Mesh& m, V p, int type);
    void plaza(Mesh& m);
    void fair(Mesh& m);
    void beach();
    void stunts();
    void frost();
    void scatter();

  public:
    // Tema del paisaje: 0, Isla Turbo; 1, Isla Nevada.
    int theme = 0;
    bool reachable(V p) const;

  private:
    void lamp(Mesh& m, V p, float rot);
    void tree(Mesh& m, V p, float h, int type);
    void hedge(Mesh& m, V p, float w, float l);
    void bench(Mesh& m, V p, float a);
    void crossing(Mesh& m, V p, float a);
    void tower(Mesh& m, V p);
    void umbrella(Mesh& m, V p, Color col);
};
} // namespace isla
