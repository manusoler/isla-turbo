#pragma once
#include "isla.h"
#include "pantalla.h"
#include <GLES3/gl3.h>

namespace isla {
struct Camera {
    V3 p, aim;
    float fov = 54;
    float aspect = 1.778f;
    V3 subject{};
    float guard = 0;
    float offset = 0;
    float tangent() const { return tanf(.5f * fov * DEG); }
    V3 front() const { return (aim - p).unit(); }
    V3 right() const { return cross(front(), Y).unit(); }
    bool project(V3 point, V& out, Screen s) const {
        auto d = point - p, f = front(), r = right(), up = cross(r, f);
        float z = dot(d, f);
        if (z <= .11f)
            return false;
        float half = s.h * .5f;
        out = {s.w * .5f * (1 + offset) + dot(r, d) * half / (tangent() * z),
               half - dot(up, d) * half / (tangent() * z)};
        return true;
    }
};
class Render {
    struct Batch {
        GLuint vao = 0, vbo = 0, ibo = 0;
        int n = 0;
        void bind(const Mesh& m, bool dyn = false);
        void draw() const;
        void range(int start, int count) const;
    };
    struct Part {
        Batch data;
        V center;
        float radius;
        vector<Cover> covers;
    };
    Batch moving, shades;
    vector<Part> parts;
    GLuint map = 0, atlas = 0, portraits = 0, world = 0, sky = 0, shadow = 0, overlay = 0, hudVbo = 0,
           hudVao = 0;
    int shadowRes = 0;
    void lightMap();
    void makePortraits();

  public:
    float winter = 0; // 1 en Isla Nevada: cielo y bruma de invierno.
    bool init(Island& land);
    void reload(Island& land);
    void frame(Camera cam, Screen s, const Mesh& m, const Mesh& shadows, const Canvas& ui, float time);
};
} // namespace isla
