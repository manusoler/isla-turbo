#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <utility>
#ifdef __ANDROID__
#include <android/log.h>
#define INFO(...) __android_log_print(ANDROID_LOG_INFO, "IslaTurbo", __VA_ARGS__)
#else
#define INFO(...)                                                                                            \
    do {                                                                                                     \
        fprintf(stderr, __VA_ARGS__);                                                                        \
        fprintf(stderr, "\n");                                                                               \
    } while (0)
#endif
namespace isla {
using std::array;
using std::string;
using std::vector;
constexpr float PI = 3.141592654f, TAU = 2 * PI, DEG = PI / 180.f;
inline float sq(float x) {
    return x * x;
}
inline float sat(float x) {
    return std::clamp(x, 0.f, 1.f);
}
inline float mix(float a, float b, float t) {
    return a + (b - a) * t;
}
inline float smooth(float x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
inline float approach(float a, float b, float step) {
    return a + std::clamp(b - a, -step, step);
}
inline float follow(float s, float dt) {
    return 1.f - expf(-s * dt);
}
inline float wrap(float a) {
    return a - TAU * floorf((a + PI) / TAU);
}
inline float lerpAngle(float a, float b, float f) {
    return wrap(a + wrap(b - a) * f);
}
struct Random {
    uint32_t s = 1224567;
    uint32_t next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    float range(float a = 0, float b = 1) { return mix(a, b, (next() >> 8) / 16777216.f); }
    int pick(int n) { return int(next() % n); }
};
struct V {
    float x = 0, z = 0;
    V operator+(V v) const { return {x + v.x, z + v.z}; }
    V operator-(V v) const { return {x - v.x, z - v.z}; }
    V operator-() const { return {-x, -z}; }
    V operator*(float f) const { return {x * f, z * f}; }
    V operator/(float f) const { return {x / f, z / f}; }
    V& operator+=(V v) { return *this = *this + v; }
    V& operator-=(V v) { return *this = *this - v; }
    float len2() const { return x * x + z * z; }
    float len() const { return sqrtf(len2()); }
    V unit() const { return *this / std::max(.000001f, len()); }
    float dir() const { return atan2f(x, -z); }
    V right() const { return {-z, x}; }
};
inline V fwd(float a) {
    return {sinf(a), -cosf(a)};
}
inline float dot(V a, V b) {
    return a.x * b.x + a.z * b.z;
}
inline V mix(V a, V b, float t) {
    return a + (b - a) * t;
}
struct V3 {
    float x = 0, y = 0, z = 0;
    V3 operator+(V3 v) const { return {x + v.x, y + v.y, z + v.z}; }
    V3 operator-(V3 v) const { return {x - v.x, y - v.y, z - v.z}; }
    V3 operator-() const { return {-x, -y, -z}; }
    V3 operator*(float f) const { return {x * f, y * f, z * f}; }
    V3 operator/(float f) const { return {x / f, y / f, z / f}; }
    V3& operator+=(V3 v) { return *this = *this + v; }
    float len2() const { return x * x + y * y + z * z; }
    float len() const { return sqrtf(len2()); }
    V3 unit() const { return *this / std::max(.000001f, len()); }
    V flat() const { return {x, z}; }
};
inline V3 at(V p, float y = 0) {
    return {p.x, y, p.z};
}
inline float dot(V3 a, V3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline V3 cross(V3 a, V3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline V3 mix(V3 a, V3 b, float t) {
    return a + (b - a) * t;
}
constexpr V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
// Cámara y vehículos usan el mismo convenio. El frente local es -Z.
struct Pose {
    V3 p, x = X, y = Y, z = Z;
    V3 vec(V3 a) const { return x * a.x + y * a.y + z * a.z; }
    V3 operator()(V3 a) const { return p + vec(a); }
    Pose moved(V3 a) const { return {(*this)(a), x, y, z}; }
    Pose yaw(float a) const {
        float c = cosf(a), s = sinf(a);
        return {p, x * c + z * s, y, z * c - x * s};
    }
    Pose pitch(float a) const {
        float c = cosf(a), s = sinf(a);
        return {p, x, y * c + z * s, z * c - y * s};
    }
    Pose roll(float a) const {
        float c = cosf(a), s = sinf(a);
        return {p, x * c + y * s, y * c - x * s, z};
    }
    Pose scaled(float k) const { return {p, x * k, y * k, z * k}; }
};
struct Mat {
    float v[16]{};
    Mat operator*(const Mat& b) const {
        Mat c;
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                for (int k = 0; k < 4; k++)
                    c.v[i * 4 + j] += v[k * 4 + j] * b.v[i * 4 + k];
        return c;
    }
    static Mat perspective(float tanHalf, float aspect, float n = .16f, float f = 670.f) {
        float a = 1 / tanHalf;
        return {{a / aspect, 0, 0, 0, 0, a, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * n * f / (n - f), 0}};
    }
    static Mat view(V3 eye, V3 forward) {
        V3 z = -forward.unit(), x = cross(Y, z).unit(), y = cross(z, x);
        return {{x.x, y.x, z.x, 0, x.y, y.y, z.y, 0, x.z, y.z, z.z, 0, -dot(x, eye), -dot(y, eye),
                 -dot(z, eye), 1}};
    }
};
using Color = uint32_t;
constexpr Color white = 0xffffff, ink = 0x142946;
constexpr float red(Color c) {
    return float((c >> 16) & 255);
}
constexpr float green(Color c) {
    return float((c >> 8) & 255);
}
constexpr float blue(Color c) {
    return float(c & 255);
}
inline uint32_t byte(float v) {
    return uint32_t(std::clamp(v + .5f, 0.f, 255.f));
}
inline Color rgb(float r, float g, float b) {
    return byte(r) << 16 | byte(g) << 8 | byte(b);
}
inline Color tint(Color c, float b) {
    return rgb(red(c) * b, green(c) * b, blue(c) * b);
}
inline Color blend(Color a, Color b, float t) {
    return rgb(mix(red(a), red(b), t), mix(green(a), green(b), t), mix(blue(a), blue(b), t));
}
inline uint32_t pack(Color c, int a = 255) {
    return (c & 255) << 16 | (c & 0xff00) | ((c >> 16) & 255) | (uint32_t(a) << 24);
}
inline int letter(const char*& p) {
    int i = (unsigned char)*p++;
    if (i > 191 && *p)
        i = ((i & 3) << 6) | (*p++ & 63);
    return i;
}
} // namespace isla
