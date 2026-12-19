#include "juego.h"

namespace isla {
namespace {
void face(Mesh& m, int type, bool simple, float time) {
    auto old = m.pose;
    Color body = monsterColor[type], dark = type == 0 ? 0x227e46 : type == 1 ? 0x6825ad : 0xc95121;
    int n = simple ? 7 : 13;
    if (type == 0) {
        // Gelatina con dos antenas. Se comprime al tocar el suelo.
        float bounce = fabsf(sinf(time * 3.1f));
        m.pose = old.moved({0, .758f + .37f * bounce, 0});
        m.ball({}, {.816f - .1f * bounce, .67f + .103f * bounce, .705f}, body, n, simple ? 4 : 8, Pintura);
        for (float s : {-1.f, 1.f}) {
            m.ball({s * .443f, -.445f, -.125f}, {.32f, .218f, .421f}, dark, 7, 4);
            m.rod({s * .225f, .407f, .063f}, {s * .368f, .929f, .067f}, .069f, .037f, dark, 6);
            m.ball({s * .367f, .93f, .067f}, {.112f, .118f, .113f}, 0xffd726, 7, 4, Luz);
        }
    } else if (type == 1) {
        // Esfera cíclope con aletas flexibles.
        m.pose = old.moved({0, 1.52f + .22f * sinf(time * 3.4f), 0});
        m.ball({}, {.751f, .75f, .688f}, body, n, simple ? 4 : 8, Pintura);
        auto root = m.pose;
        for (float s : {-1.f, 1.f}) {
            m.pose = root.moved({s * .514f, .12f, .09f}).roll(s * sinf(time * 9.1f) * .574f);
            V3 a{0, .211f, 0}, b{.885f * s, .574f, .077f}, c{.698f * s, -.131f, 0},
                d{.231f * s, -.281f, .03f};
            m.tri(a, b, c, 0x7937dd);
            m.tri(a, c, d, 0xf260fa);
            m.tri(d, {0, -.418f, 0}, a, 0x732fba);
            m.rod(a, b, .085f, .018f, dark, 6);
            m.pose = root;
            m.rod({s * .338f, .449f, .098f}, {s * .568f, .854f, .136f}, .145f, .008f, 0xff87fc, 6);
            m.ball({s * .29f, -.54f, .045f}, {.17f, .171f, .21f}, dark, 7, 4);
        }
    } else {
        m.pose = old.moved({0, 1.024f + .068f * sinf(time * 4), 0});
        m.roundBox({}, {1.503f, 1.368f, 1.3f}, .336f, body, Pintura, .82f);
        for (float s : {-1.f, 1.f}) {
            m.rod({s * .414f, .522f, 0}, {s * .638f, .973f, .13f}, .219f, .015f, 0xfff0a3, 7);
            m.ball({s * .783f, -.129f + s * .117f * sinf(time * 4.2f), -.153f}, {.264f, .268f, .316f}, dark,
                   8, 5);
            m.roundBox({s * .325f, -.69f + s * .09f * sinf(time * 4), -.094f}, {.477f, .429f, .76f}, .183f,
                       dark);
        }
        m.roundBox({0, .127f, -.647f}, {1.233f, .553f, .206f}, .102f, dark);
    }
    float z = type == 2 ? -.733f : -.626f;
    if (type == 1) {
        m.ball({0, .064f, z}, {.428f, .397f, .163f}, white, n, 6);
        m.ball({0, .047f, z - .125f}, {.213f, .235f, .093f}, ink, n, 5);
        if (!simple)
            m.ball({.058f, .145f, z - .197f}, {.068f, .072f, .035f}, white, 7, 4, Luz);
    } else {
        for (float s : {-1.f, 1.f}) {
            m.ball({s * .238f, .083f, z}, {.19f, .258f, .135f}, white, n, 6);
            m.ball({s * .226f, .065f, z - .111f}, {.1f, .14f, .061f}, ink, n, 5);
            if (!simple) {
                m.ball({s * .222f - .016f, .119f, z - .166f}, {.035f, .036f, .026f}, white, 6, 4, Luz);
                m.rod({s * .09f, .307f, z - .072f}, {s * .414f, .412f, z + .023f}, .048f, .072f, ink, 7);
            }
        }
    }
    if (!simple) {
        float mouth = type == 1 ? -.394f : -.239f;
        m.ball({0, mouth, -.618f}, {.224f, .112f, .073f}, ink, 9, 5);
        for (float s : {-1.f, 1.f})
            m.rod({s * .108f, mouth + .051f, -.69f}, {s * .094f, mouth - .053f, -.702f}, .06f, .003f, white,
                  5);
    }
    m.pose = old;
}
void circle(Mesh& m, V3 center, float r, float w, Color color, int n = 24, float start = 0, float end = TAU) {
    for (int i = 0; i < n; i++) {
        V3 a = at(fwd(mix(start, end, float(i) / n))), b = at(fwd(mix(start, end, float(i + 1) / n)));
        m.quad(center + a * r, center + b * r, center + b * (r + w), center + a * (r + w), color, Luz);
    }
}
} // namespace
void Game::drawHunt() {
    Mesh& m = mobile;
    auto& q = save.quest;
    for (const auto& item : pickups) {
        V p = item.p;
        if (q.has(item.item) || (p - location()).len2() > sq(68.f))
            continue;
        float y = level(p);
        bool gun = item.item == Weapon::Laser;
        Color col = gun ? aqua : violet;
        m.pose = Pose{at(p, y + .04f)};
        m.cylinder({}, 1.083f, .129f, ink, 18);
        m.cylinder(Y * .074f, .925f, .045f, 0x2556ae, 18);
        circle(m, Y * .107f, .848f, .145f, col, 26);
        for (int i = 0; i < 5; i++) {
            float a = i * TAU / 5.f + time * 1.43f;
            V3 pos = at(fwd(a) * .856f, .44f + fmodf(time * .89f + i * .67f, 1.23f));
            m.ball(pos, {.041f, .076f, .041f}, col, 5, 3, Luz);
        }
        float bob = sinf(time * 2.7f) * .128f;
        if (gun)
            m.pose = m.pose.moved({-.268f, 1.167f + bob, 0})
                         .yaw(1.476f + .684f * sinf(time * 1.64f))
                         .pitch(.202f)
                         .scaled(2.42f);
        else
            m.pose = m.pose.moved({-.399f, .709f + bob, 0})
                         .yaw(1.311f + sinf(time * 1.86f) * .534f)
                         .pitch(.869f)
                         .roll(.81f)
                         .scaled(1.21f);
        gadget(m, item.item);
    }
    for (size_t i = 0; i < hunt.enemies.size(); i++) {
        auto& e = hunt.enemies[i];
        if (!e.alive())
            continue;
        float d2 = (location() - e.p).len2();
        if (d2 > sq(55.f))
            continue;
        V3 foot = at(e.p, level(e.p));
        if (dot(foot - camera.p, camera.front()) < -.93f)
            continue;
        float size = smooth(1 - e.birth / .45f) * (1.f + .136f * sinf(e.blink * 14.61f));
        m.pose = Pose{foot}.yaw(e.angle).scaled(size);
        bool simple = d2 > sq(22.f);
        const int first = int(m.indices.size());
        if (d2 > sq(38.f))
            m.ball(Y * (e.type == 1 ? 1.47f : .913f), {.822f, .792f, .723f}, monsterColor[e.type], 7, 4);
        else
            face(m, e.type, simple, time + e.phase);
        if (walking && d2 < sq(9.f)) {
            // Solo el cuerpo puede tapar al héroe. El indicador del objetivo sigue visible.
            const float y = e.type == 1 ? 1.52f : .97f;
            const float w = e.type == 1 ? 1.13f : .92f;
            m.cover(first, foot + Y * (y * size), V3{w, 1.02f, .85f} * size);
        }
        shadows.ground(at(e.p, .19f), 2.735f * size, 2.214f * size, 0x152440, Sombra);
        if (int(i) == hunt.target && armed()) {
            m.pose = Pose{foot};
            for (int j = 0; j < 4; j++) {
                float a = time * 2.33f + j * PI * .5f;
                circle(m, Y * .129f, 1.134f, .096f, q.equipped == Weapon::Laser ? aqua : violet, 7, a,
                       a + 1.236f);
            }
        }
    }
    m.pose = {};
    if (!armed())
        return;
    for (auto& b : hunt.beams) {
        if (b.left <= 0)
            continue;
        float r = .081f * sqrtf(b.left / .158f);
        V3 side = cross(b.end - b.origin, camera.p - b.origin).unit();
        m.rod(b.origin, b.end, r * .74f, r * .54f, white, 7, Luz);
        for (float s : {-1.f, 1.f})
            m.rod(b.origin + side * (s * r * .808f), b.end + side * (s * r * .808f), r * .387f, r * .376f,
                  aqua, 6, Luz);
        m.ball(b.end, {r * 3.6f, r * 3.6f, r * 3.6f}, aqua, 9, 5, Luz);
        m.ball(b.origin, {r * 2, r * 2, r * 2}, white, 8, 5, Luz);
    }
    if (q.equipped == Weapon::Sword && hunt.swing > 0) {
        float t = 1 - hunt.swing / .586f;
        float r = (q.complete(1) ? 5.92f : 3.47f) * (.23f + .828f * smooth(t * 1.6f));
        float thickness = sinf(t * PI);
        m.pose = Pose{at(child, .931f)}.yaw(hunt.burstYaw).roll(.129f);
        for (int i = 0; i < 3; i++) {
            float a = t * 3.58f + i * TAU / 3;
            circle(m, {}, r, .164f * thickness, violet, 21, a, a + 1.96f);
            circle(m, {}, r + .137f * thickness, .077f * thickness, white, 21, a, a + 1.818f);
        }
    }
    m.pose = {};
    if (hunt.shieldTime > 0) {
        for (int i = 0; i < 6; i++) {
            float a = i * TAU / 6 + time * 2.7f;
            V3 c = at(child + fwd(a) * 1.034f, 1.156f + .443f * sinf(time * 4 + a * 2));
            m.ball(c, {.048f, .081f, .048f}, aqua, 6, 4, Luz);
            circle(m, at(child, .18f), .976f, .068f, white, 7, a, a + .77f);
        }
    }
}
} // namespace isla
