#include "modelos.h"

namespace isla {
namespace {
constexpr Color porcelain = 0xf5f9ff, coal = 0x1d2541, gold = 0xffbd16;
}
// Eje frontal local -Z. La misma pieza se usa en los pedestales y en la mano.
void gadget(Mesh& m, Weapon w, bool upgrade) {
    auto old = m.pose;
    if (w == Weapon::Laser) {
        m.roundBox({0, -.045f, .022f}, {.16f, .335f, .178f}, .046f, coal);
        m.roundBox({0, .133f, -.176f}, {.226f, .241f, .54f}, .067f, porcelain, Pintura);
        m.roundBox({0, .166f, -.136f}, {.251f, .14f, .378f}, .06f, 0x2362ed, Pintura);
        m.box({0, .25f, -.085f}, {.132f, .085f, .216f}, 0xffa900);
        m.box({0, .306f, -.085f}, {.07f, .035f, .128f}, aqua, Luz);
        for (float s : {-1.f, 1.f}) {
            m.box({.128f * s, .168f, -.133f}, {.017f, .061f, .245f}, aqua, Luz);
        }
        for (int i = 0; i < (upgrade ? 2 : 1); i++) {
            float x = upgrade ? (i ? .112f : -.112f) : 0;
            float radius = upgrade ? .111f : .142f;
            V3 axis{x, .133f, 0};
            m.rod(axis - Z * .365f, axis - Z * .62f, radius * .81f, radius, coal, 10);
            m.rod(axis - Z * .438f, axis - Z * .548f, radius, radius, aqua, 10, Luz);
            m.rod(axis - Z * .57f, axis - Z * .634f, radius * 1.08f, radius * 1.08f,
                  upgrade ? gold : 0x367bff, 10);
            m.rod(axis - Z * .622f, axis - Z * .651f, radius * .79f, radius * .79f, porcelain, 10, Luz);
        }
    } else if (w == Weapon::Sword) {
        m.rod(Z * .246f, -Z * .249f, .081f, .077f, coal, 10);
        m.rod(Z * .218f, Z * .273f, .103f, .107f, gold, 10);
        for (int i = 0; i < 4; i++)
            m.rod(Z * (.171f - i * .092f), Z * (.136f - i * .092f), .088f, .088f, violet, 10, Luz);
        m.roundBox({0, 0, -.234f}, {.644f, .153f, .131f}, .053f, gold, Oro);
        m.ball({0, 0, -.253f}, {.164f, .122f, .152f}, 0x6436df, 10, 5);
        float len = upgrade ? 2.16f : 1.591f, w0 = upgrade ? .225f : .152f;
        V3 a{0, 0, -.32f}, b{0, 0, -len + .19f}, c = -Z * len;
        for (float sign : {-1.f, 1.f}) {
            V3 side = Y * (.072f * sign);
            for (float s : {-1.f, 1.f}) {
                V3 edge = X * (w0 * s);
                m.quad(a + side, b + side, b + edge * .85f, a + edge, violet, Luz);
                m.tri(b + side, c, b + edge * .85f, violet, Luz);
            }
            m.quad(a + side - X * .025f, b + side - X * .025f, b + side + X * .025f, a + side + X * .025f,
                   white, Luz);
        }
    }
    m.pose = old;
}
void faceOutfit(Mesh& m, int skin, float time, Color paint) {
    Pose base = m.pose;
    float blink = fmodf(time + 1.153f, 3.8f) < .091f ? .32f : 1.f;
    auto eyes = [&](float x, float y, float z, float r, Color color) {
        for (float s : {-1.f, 1.f}) {
            m.ball({s * x, y, z}, {r, r * 1.276f * blink, r * .47f}, color, 9, 6);
            if (blink > .5f)
                m.ball({s * x - .014f, y + .023f, z - r * .479f}, {r * .34f, r * .34f, .019f}, white, 7, 4,
                       Luz);
        }
    };
    if (skin >= classicCount) {
        heroHead(m, skin, time);
    } else if (skin == 1) {
        // Panda de montaña con orejas y parche de bambú.
        for (float s : {-1.f, 1.f}) {
            m.ball({s * .346f, .326f, 0}, {.21f, .206f, .187f}, coal, 12, 8);
            m.ball({s * .343f, .336f, -.112f}, {.127f, .119f, .079f}, 0x515576, 10, 6);
        }
        m.ball({}, {.53f, .479f, .463f}, porcelain, 18, 11);
        for (float s : {-1.f, 1.f}) {
            m.pose = base.moved({s * .189f, .02f, -.409f}).roll(.51f * s);
            m.ball({}, {.127f, .164f, .059f}, coal, 10, 7);
            m.pose = base;
            m.ball({s * .319f, -.099f, -.352f}, {.062f, .034f, .035f}, 0xffafa9);
        }
        eyes(.187f, .032f, -.451f, .072f, 0x102032);
        m.ball({0, -.114f, -.438f}, {.17f, .114f, .084f}, 0xfff0cc, 12, 7);
        m.ball({0, -.074f, -.519f}, {.066f, .047f, .035f}, coal);
        for (float s : {-1.f, 1.f})
            m.rod({0, -.126f, -.519f}, {s * .058f, -.15f, -.513f}, .012f, .01f, coal, 6);
    } else if (skin == 2) {
        // Casco de exploración espacial y dos pequeños módulos laterales.
        m.ball({}, {.525f, .501f, .497f}, porcelain, 18, 11, Pintura);
        m.ball({0, .01f, -.241f}, {.493f, .419f, .343f}, 0x154368, 16, 10);
        m.ball({0, .01f, -.27f}, {.469f, .374f, .33f}, 0x0b2f6d, 16, 10, Cristal);
        eyes(.157f, .019f, -.574f, .067f, aqua);
        for (float s : {-1.f, 1.f}) {
            m.rod(X * (s * .427f), X * (s * .556f), .2f, .15f, 0x267ce9, 10);
            m.rod(X * (s * .55f), X * (s * .583f), .087f, .087f, 0xff8821, 9);
        }
        m.rod({.477f, .023f, .031f}, {.51f, .461f, .075f}, .022f, .016f, ink);
        m.ball({.51f, .461f, .075f}, {.055f, .055f, .055f}, 0xff4b3b, 9, 6, Luz);
        m.roundBox({0, .063f, .47f}, {.382f, .14f, .066f}, .028f, 0x2370dd);
    } else if (skin == 3) {
        m.ball({}, {.481f, .443f, .465f}, 0x0cbea0, 14, 9);
        for (float s : {-1.f, 1.f}) {
            m.rod({s * .29f, .22f, .01f}, {s * .454f, .593f, .118f}, .139f, .008f, 0xffc329, 9);
            m.tri({s * .29f, .28f, .22f}, {s * .68f, .24f, .376f}, {s * .38f, -.109f, .131f}, 0x067876);
            m.ball({s * .208f, .089f, -.38f}, {.129f, .16f, .089f}, porcelain, 10, 7);
        }
        eyes(.21f, .091f, -.465f, .072f, coal);
        m.ball({0, -.129f, -.391f}, {.339f, .172f, .274f}, 0x9dfa69, 12, 7);
        for (float s : {-1.f, 1.f})
            m.ball({s * .102f, -.087f, -.634f}, {.031f, .033f, .021f}, 0x0c7555);
        for (int i = 0; i < 4; i++) {
            float a = .27f + i * .54f;
            V3 v = {0, cosf(a), sinf(a)};
            m.rod(v * .384f, v * .612f, .126f, 0.f, 0xff8e27, 5);
        }
    } else if (skin == 4) {
        m.ball({0, -.016f, .034f}, {.47f, .442f, .45f}, 0x382a78, 16, 8);
        m.ball({0, -.053f, -.202f}, {.398f, .376f, .32f}, 0xf1ad78, 14, 8);
        eyes(.134f, -.049f, -.503f, .057f, 0x342445);
        for (float s : {-1.f, 1.f}) {
            m.rod({0, -.196f, -.503f}, {s * .061f, -.171f, -.51f}, .013f, .009f, 0x852d44, 6);
            m.ball({s * .219f, -.116f, -.469f}, {.051f, .023f, .015f}, 0xff846e, 8, 4);
        }
        for (float s : {-1.f, 1.f}) {
            m.ball({s * .334f, -.08f, -.12f}, {.108f, .348f, .241f}, 0x4a2d95, 9, 7);
            m.ball({s * .35f, -.296f, -.207f}, {.055f, .064f, .059f}, gold, 8, 5, Oro);
        }
        m.pose = base.moved({0, .234f, .023f}).roll(-.09f);
        m.cylinder({}, .68f, .068f, 0x4f2db2, 22);
        m.cylinder({0, .006f, 0}, .687f, .023f, gold, 22);
        m.rod({}, {-.111f, .48f, .034f}, .438f, .213f, 0x6851e7, 14);
        m.rod({-.111f, .462f, .034f}, {.155f, .652f, .064f}, .218f, .023f, 0x7157f4, 11);
        m.rod({-.013f, .059f, .004f}, {-.034f, .151f, .011f}, .427f, .384f, 0x19dfe7, 14, Luz);
        m.ball({.17f, .663f, .064f}, {.084f, .085f, .086f}, gold, 9, 6, Oro);
        m.pose = m.pose.moved({-.116f, .26f, -.29f});
        star(m, .132f);
    } else if (skin == 5) {
        m.roundBox({}, {.943f, .784f, .813f}, .198f, 0xf26929, Pintura);
        m.roundBox({0, .016f, -.356f}, {.842f, .533f, .233f}, .115f, coal);
        for (float s : {-1.f, 1.f}) {
            m.roundBox({s * .179f, .05f, -.478f}, {.1f, .187f * blink, .038f}, .018f, aqua, Luz);
            m.cylinder({s * .481f, .013f, 0}, .123f, .322f, 0x2a4662, 8);
            m.box({s * .131f, .01f, .411f}, {.153f, .24f, .053f}, coal);
            m.box({s * .131f, .01f, .441f}, {.063f, .132f, .026f}, aqua, Luz);
        }
        m.box({0, -.125f, -.48f}, {.254f, .041f, .029f}, white);
        m.rod({0, .39f, 0}, {.045f, .606f, 0}, .035f, .032f, coal);
        m.ball({.045f, .609f, 0}, {.084f, .084f, .084f}, aqua, 10, 6, Luz);
    } else if (skin == 6) {
        m.ball({}, {.512f, .479f, .521f}, 0x387ae5, 16, 10);
        m.ball({0, .043f, -.268f}, {.444f, .262f, .4f}, 0x428eeb, 12, 8);
        m.ball({0, -.154f, -.253f}, {.422f, .225f, .373f}, porcelain, 12, 7);
        m.ball({0, -.096f, -.453f}, {.342f, .097f, .213f}, coal, 12, 7);
        for (int j = -2; j <= 2; j++) {
            float x = j * .113f;
            m.rod({x, -.015f, -.649f + x * x * .9f}, {x, -.135f, -.671f + x * x * .96f}, .063f, 0, white, 4);
        }
        eyes(.278f, .133f, -.553f, .064f, coal);
        for (float side : {-1.f, 1.f})
            m.tri({side * .342f, -.18f, .096f}, {side * .739f, -.27f, .213f}, {side * .37f, .037f, -.053f},
                  0x285abe);
        for (float side : {-1.f, 1.f})
            m.tri({side * .086f, .399f, -.208f}, {0, .789f, .289f}, {side * .042f, .277f, .397f}, 0x1762cd);
    } else {
        m.ball({}, {.5f, .475f, .481f}, gold, 16, 10, Oro);
        m.ball({0, 0, -.231f}, {.478f, .342f, .373f}, 0x2f1e52, 16, 8, Cristal);
        eyes(.153f, 0, -.579f, .064f, 0xffdc40);
        m.cylinder({0, .387f, 0}, .364f, .09f, 0xf59212, 16, Oro);
        for (int i = 0; i < 7; i++) {
            V3 u = at(fwd(i * TAU / 7) * .278f, .398f);
            m.rod(u, u + Y * .213f, .131f, 0, 0xffd544, 5, Oro);
            m.ball(u + Y * .204f, {.044f, .044f, .044f}, i % 2 ? paint : aqua, 7, 4, Luz);
        }
    }
    m.pose = base;
}
} // namespace isla
