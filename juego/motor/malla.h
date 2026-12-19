#pragma once
#include "base.h"
#include "../datos/glifos.h"

namespace isla {
enum Material : uint8_t {
    Mate,
    Luz,
    Cristal,
    Asfalto,
    Hierba,
    Mar,
    Texto,
    Lejano,
    Pintura,
    Arena,
    Nube,
    Sombra,
    Oro,
    Baldosa,
    Goma,
    Cromo,
    Roca,
    Linea,
    Espuma
};
struct Vert {
    V3 p;
    uint32_t color;
    int8_t nx, ny, nz, pad;
    uint16_t u, v;
};
static_assert(sizeof(Vert) == 24, "Disposición de los atributos");
struct Cover {
    int first, count;
    V3 center, half;
};
struct Mesh {
    vector<Vert> vertices;
    vector<uint32_t> indices;
    // Elementos elevados que se pueden volver translúcidos si se interponen en la vista.
    vector<Cover> covers;
    void cover(int first, V3 center, V3 half) {
        if (int(indices.size()) > first)
            covers.push_back({first, int(indices.size()) - first, center, half});
    }
    Pose pose{};
    void clear() {
        covers.clear();
        vertices.clear();
        indices.clear();
        pose = {};
    }
    void free() {
        vector<Cover>().swap(covers);
        vector<Vert>().swap(vertices);
        vector<uint32_t>().swap(indices);
        pose = {};
    }
    void vertex(V3 p, V3 n, Color c, Material m, float u = 0, float v = 0) {
        vertices.push_back({p, pack(c, m), int8_t(n.x * 126.9f), int8_t(n.y * 126.9f), int8_t(n.z * 126.9f),
                            0, uint16_t(u * 65535.f + .5f), uint16_t(v * 65535.f + .5f)});
    }
    void tri(V3 a, V3 b, V3 c, Color col, Material m = Mate) {
        a = pose(a);
        b = pose(b);
        c = pose(c);
        auto n = cross(b - a, c - a).unit();
        uint32_t i = vertices.size();
        vertex(a, n, col, m);
        vertex(b, n, col, m);
        vertex(c, n, col, m);
        indices.insert(indices.end(), {i, i + 1, i + 2});
    }
    void quadGrad(V3 a, V3 b, V3 c, V3 d, Color ca, Color cb, Color cc, Color cd, Material m = Mate) {
        a = pose(a);
        b = pose(b);
        c = pose(c);
        d = pose(d);
        auto n = cross(b - a, d - a).unit();
        uint32_t i = vertices.size();
        vertex(a, n, ca, m, 0, 1);
        vertex(b, n, cb, m, 1, 1);
        vertex(c, n, cc, m, 1, 0);
        vertex(d, n, cd, m, 0, 0);
        indices.insert(indices.end(), {i, i + 1, i + 2, i, i + 2, i + 3});
    }
    void quad(V3 a, V3 b, V3 c, V3 d, Color col, Material m = Mate) {
        quadGrad(a, b, c, d, col, col, col, col, m);
    }
    void ground(V3 p, float w, float l, Color c, Material m = Mate) {
        V3 x = X * (w * .5f), z = Z * (l * .5f);
        quad(p - x + z, p + x + z, p + x - z, p - x - z, c, m);
    }
    void face(V3 p, float w, float h, Color c, Material m = Mate) {
        V3 x = X * (w * .5f), y = Y * (h * .5f);
        quad(p - x - y, p + x - y, p + x + y, p - x + y, c, m);
    }
    void box(V3 p, V3 s, Color c, Material m = Mate, float ao = 1, bool bottom = true) {
        V3 dx = X * (s.x * .5f), dy = Y * (s.y * .5f), dz = Z * (s.z * .5f);
        Color lo = ao == 1 ? c : tint(c, ao);
        V3 a = p - dx - dz, b = p - dx + dz, d = p + dx - dz, e = p + dx + dz;
        quad(b + dy, e + dy, d + dy, a + dy, c, m);
        quadGrad(b - dy, e - dy, e + dy, b + dy, lo, lo, c, c, m);
        quadGrad(d - dy, a - dy, a + dy, d + dy, lo, lo, c, c, m);
        quadGrad(a - dy, b - dy, b + dy, a + dy, lo, lo, c, c, m);
        quadGrad(e - dy, d - dy, d + dy, e + dy, lo, lo, c, c, m);
        if (bottom)
            quad(a - dy, d - dy, e - dy, b - dy, lo, m);
    }
    void rod(V3 a, V3 b, float ra, float rb, Color c, int sides = 8, Material mat = Mate, bool caps = true,
             float ao = 1) {
        V3 axis = (b - a).unit(), u = cross(fabsf(axis.y) > .96f ? Z : Y, axis).unit(), v = cross(axis, u);
        V3 prev = u;
        Color lo = ao == 1 ? c : tint(c, ao);
        for (int i = 1; i <= sides; i++) {
            float theta = TAU * i / sides;
            V3 next = i == sides ? u : u * cosf(theta) + v * sinf(theta);
            if (rb > .00005f)
                quadGrad(a + prev * ra, a + next * ra, b + next * rb, b + prev * rb, lo, lo, c, c, mat);
            else
                tri(a + prev * ra, a + next * ra, b, c, mat);
            if (caps) {
                tri(a, a + next * ra, a + prev * ra, lo, mat);
                if (rb > 0)
                    tri(b, b + prev * rb, b + next * rb, c, mat);
            }
            prev = next;
        }
    }
    void cylinder(V3 p, float r, float h, Color c, int n = 10, Material mat = Mate) {
        rod(p - Y * (h * .5f), p + Y * (h * .5f), r, r, c, n, mat);
    }
    void ball(V3 p, V3 radius, Color col, int n = 8, int rings = 5, Material mat = Mate, float ao = .89f) {
        auto point = [&](int i, int j) {
            float phi = PI * (float(j) / rings - .5f), t = (TAU / n) * (i + .32f * (j % 2));
            return p +
                   V3{radius.x * cosf(t) * cosf(phi), radius.y * sinf(phi), -radius.z * sinf(t) * cosf(phi)};
        };
        for (int j = 0; j < rings; j++) {
            Color c = tint(col, mix(ao, 1, sat((j + .5f) * 1.6f / rings)));
            for (int i = 0; i < n; i++) {
                V3 a = point(i, j), b = point(i + 1, j), d = point(i, j + 1), e = point(i + 1, j + 1);
                if (!j)
                    tri(a, e, d, c, mat);
                else if (j == rings - 1)
                    tri(a, b, d, c, mat);
                else if (j % 2) {
                    tri(a, b, e, c, mat);
                    tri(a, e, d, c, mat);
                } else {
                    tri(a, b, d, c, mat);
                    tri(b, e, d, c, mat);
                }
            }
        }
    }
    // Perfil de una carrocería, con esquinas recortadas.
    struct Ring {
        float y, w, l, z, r;
    };
    using Loop = array<V3, 8>;
    static Loop ring(Ring t) {
        float x = t.w * .5f, b = t.z + t.l * .5f, f = t.z - t.l * .5f, r = t.r, y = t.y;
        return {{{-x + r, y, b},
                 {x - r, y, b},
                 {x, y, b - r},
                 {x, y, f + r},
                 {x - r, y, f},
                 {-x + r, y, f},
                 {-x, y, f + r},
                 {-x, y, b - r}}};
    }
    void belt(Ring low, Ring high, Color col, Material mat = Mate, float ao = 1, bool top = true) {
        auto a = ring(low), b = ring(high);
        Color lo = tint(col, ao);
        for (int i = 0; i < 8; i++) {
            int j = (i + 1) & 7;
            quadGrad(a[i], a[j], b[j], b[i], lo, lo, col, col, mat);
            if (top)
                tri({0, high.y, high.z}, b[i], b[j], col, mat);
        }
    }
    void roundBox(V3 p, V3 s, float r, Color col, Material m = Mate, float ao = 1) {
        Pose keep = pose;
        pose = pose.moved(p);
        belt({-s.y * .5f, s.x, s.z, 0, r}, {s.y * .5f, s.x, s.z, 0, r}, col, m, ao);
        pose = keep;
    }
    void label(V3 center, const char* text, float height, float maxW, Color col) {
        float width = 0;
        for (auto p = text; *p;)
            width += glyph[letter(p)].adv;
        if (!width)
            return;
        float k = std::min(height / 52.f, maxW / width);
        V3 cursor = center - X * (k * width * .5f) - Y * (26 * k);
        auto n = pose.z.unit();
        for (auto p = text; *p;) {
            auto g = glyph[letter(p)];
            V3 o = cursor + X * (k * g.l) - Y * (k * g.t);
            V3 dx = X * (k * g.w), dy = Y * (k * g.h);
            float u = g.x / 2048.f, v = g.y / 1024.f, r = (g.x + g.w) / 2048.f, b = (g.y + g.h) / 1024.f;
            uint32_t i = vertices.size();
            vertex(pose(o - dy), n, col, Texto, u, b);
            vertex(pose(o + dx - dy), n, col, Texto, r, b);
            vertex(pose(o + dx), n, col, Texto, r, v);
            vertex(pose(o), n, col, Texto, u, v);
            indices.insert(indices.end(), {i, i + 1, i + 2, i, i + 2, i + 3});
            cursor += dx + X * (k * (g.adv - g.w));
        }
    }
};
} // namespace isla
