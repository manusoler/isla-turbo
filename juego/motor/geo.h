#pragma once
#include "base.h"
namespace isla {
// Las mismas coordenadas se usan para la generación del barrio, el mapa y las colisiones.
constexpr float LIM = 179, ROAD = 7.1f, BLOCK = 60;
inline float axisDist(float a) {
    return fabsf(a - std::clamp(60 * roundf((a - 30) / 60) + 30, -150.f, 150.f));
}
inline float toRoad(V p) {
    return std::min(axisDist(p.x), axisDist(p.z));
}
inline float level(V p) {
    if (fabsf(p.x) > 159 || fabsf(p.z) > 159)
        return .07f;
    return .015f + smooth((toRoad(p) - ROAD + .4f) / .8f) * .104f;
}
struct Solid {
    V p, half;
    float height, radius;
    bool round;
    // Vector de separación mínima para un círculo. Normal estable incluso en el centro.
    V push(V point, float r) const {
        V d = point - p;
        if (round) {
            float m = r + radius;
            if (d.len2() >= m * m)
                return {};
            float l = d.len();
            if (l < 1.e-6f)
                return {m, 0};
            return d * ((m - l) / l);
        }
        V gap{fabsf(d.x) - half.x, fabsf(d.z) - half.z};
        if (gap.x >= r || gap.z >= r)
            return {};
        if (gap.x <= 0 && gap.z <= 0) {
            if (gap.x > gap.z)
                return {copysignf(r - gap.x, d.x), 0};
            return {0, copysignf(r - gap.z, d.z)};
        }
        V u{copysignf(std::max(gap.x, 0.f), d.x), copysignf(std::max(gap.z, 0.f), d.z)};
        float length = u.len();
        if (length >= r || length == 0)
            return {};
        return u * ((r - length) / length);
    }
};
struct Town {
    vector<Solid> items;
    static constexpr int N = 20;
    array<vector<int>, N * N> cells;
    static int cell(float xy) { return std::clamp(int((xy + 200) / 20), 0, N - 1); }
    void add(Solid s) {
        int i = items.size();
        items.push_back(s);
        for (int j = cell(s.p.z - s.half.z - 3); j <= cell(s.p.z + s.half.z + 3); j++)
            for (int k = cell(s.p.x - s.half.x - 3); k <= cell(s.p.x + s.half.x + 3); k++)
                cells[j * N + k].push_back(i);
    }
    void rect(V p, float w, float l, float h) { add({p, {w * .5f, l * .5f}, h, 0, false}); }
    void pole(V p, float r, float h = 3) { add({p, {r, r}, h, r, true}); }
    const vector<int>& around(V p) const { return cells[cell(p.z) * N + cell(p.x)]; }
    bool clear(V p, float r) const {
        if (fabsf(p.x) + r > LIM || fabsf(p.z) + r > LIM)
            return false;
        for (int i : around(p))
            if (items[i].push(p, r).len2() > 0)
                return false;
        return true;
    }
};
} // namespace isla
