#include "modelos.h"

namespace isla {
constexpr Color tire = 0x20243a, black = 0x192139, shade = 0x303f54, steel = 0xc6deeb, glass = 0x295174,
                cream = 0xfff9df, brilliant = 0xfaffff;

static void wheel(Mesh& m, int side, float r, float spin, bool simple, int rims = 0) {
    const Color rim = rims == 1 ? 0xff7fc0 : rims == 2 ? 0x3dffd0 : rims == 3 ? 0xffc21a : 0xe7f7ff;
    const Material rimMat = rims == 2 ? Luz : rims == 3 ? Oro : Cromo;
    auto keep = m.pose;
    m.pose = keep.yaw(-side * PI * .5f).roll(-spin);
    auto disc = [&](float a, float b, float ra, float rb, Color c, int n = 14, Material mat = Mate) {
        m.rod(Z * a, Z * b, ra * r, rb * r, c, n, mat, true);
    };
    if (simple) {
        disc(-.145f, .14f, 1, 1, tire, 10, Goma);
        disc(.14f, .155f, .59f, .59f, steel, 8, Cromo);
        disc(.155f, .17f, .36f, .36f, shade, 8);
    } else {
        disc(-.175f, .13f, .985f, 1, tire, 18, Goma);
        disc(.13f, .18f, 1, .91f, 0x292d3b, 18, Goma);
        disc(.18f, .186f, .68f, .65f, 0x12162b, 18);
        disc(.186f, .192f, .617f, .617f, rims ? rim : steel, 18, rims ? rimMat : Cromo);
        disc(.192f, .198f, .518f, .518f, 0x17243b, 18);
        auto p = m.pose;
        for (int i = 0; i < 5; i++) {
            m.pose = p.roll(i * TAU / 5);
            m.box({0, r * .342f, .206f}, {r * (rims ? .25f : .187f), r * .46f, .022f}, rim, rimMat);
        }
        m.pose = p;
        disc(.198f, .22f, .254f, .216f, shade, 10);
        disc(.22f, .235f, .124f, .124f, 0xffbf22, 8);
    }
    m.pose = keep;
}
// Dos franjas siguiendo el capó, el techo y la parte posterior del coche.
static void band(Mesh& m, Mesh::Ring a, Mesh::Ring b, bool rear, Color c) {
    float s = rear ? 1.f : -1.f;
    float z1 = a.z + s * (a.l * .5f + .009f), z2 = b.z + s * (b.l * .5f + .009f);
    for (float side : {-1.f, 1.f}) {
        float x = side * .144f, d = .098f * s;
        m.quad({x - d, a.y + .004f, z1}, {x + d, a.y + .004f, z1}, {x + d, b.y + .004f, z2},
               {x - d, b.y + .004f, z2}, c, Pintura);
    }
}
static void rally(Mesh& m, CarModel car) {
    Color c = car.paint;
    Mesh::Ring sk{.205f, 1.96f, 4.14f, .02f, .26f}, foot{.405f, 2.1f, 4.32f, 0, .29f},
        base{.52f, 2.11f, 4.34f, 0, .29f}, mid{.89f, 2.16f, 4.29f, 0, .29f},
        rim{1.078f, 2.01f, 4.065f, .025f, .28f}, dash{1.118f, 1.91f, 2.78f, .275f, .195f},
        top{1.69f, 1.59f, 1.85f, .358f, .152f}, lip{1.755f, 1.64f, 1.91f, .35f, .174f},
        roof{1.826f, 1.445f, 1.69f, .35f, .18f};
    m.belt(sk, foot, shade, Mate, .66f, false);
    m.belt(foot, base, c, Pintura, .76f, false);
    m.belt(base, mid, c, Pintura, .83f, false);
    m.belt(mid, rim, c, Pintura, 1, false);
    m.belt(rim, dash, c, Pintura, 1, false);
    m.belt(dash, top, glass, Cristal, 1, false);
    m.belt(top, lip, black, Mate, 1, false);
    m.belt(lip, roof, c, Pintura);
    m.ground({0, 1.834f, .35f}, .47f, 1.697f, cream, Pintura);
    m.ground({0, 1.838f, .35f}, .077f, 1.711f, c, Pintura);
    for (bool rear : {false, true}) {
        band(m, mid, rim, rear, cream);
        band(m, rim, dash, rear, cream);
        band(m, lip, roof, rear, cream);
    }
    auto keep = m.pose;
    for (float s : {-1.f, 1.f}) {
        auto a = Mesh::ring(dash), b = Mesh::ring(top);
        int start = s > 0 ? 1 : 5;
        for (int i = start; i <= start + 2; i++) {
            int j = (i + 1) & 7;
            if (i == start + 1) {
                V3 off = X * (s * .012f);
                V3 bot = mix(a[i], a[j], .45f) + off, t = mix(b[i], b[j], .45f) + off;
                m.quad(bot - Z * (.058f * s), t - Z * (.058f * s), t + Z * (.058f * s), bot + Z * (.058f * s),
                       black);
            } else {
                V3 off = X * (s * .014f) + Z * ((i == 1 || i == 6) ? .013f : -.013f);
                m.quad(a[i] + off, a[j] + off, b[j] + off, b[i] + off, c, Pintura);
            }
        }
        m.box({s * 1.065f, .34f, 0}, {.12f, .18f, 1.94f}, black);
        m.roundBox({s * 1.057f, 1.148f, -.656f}, {.4f, .167f, .276f}, .055f, c, Pintura, .61f);
        m.box({s * 1.17f, 1.157f, -.509f}, {.149f, .1f, .02f}, steel, Cristal);
        m.box({s * 1.074f, .834f, .299f}, {.055f, .08f, .29f}, black);
        if (!car.simple) {
            m.pose = keep.moved({s * 1.083f, .735f, -.046f}).yaw(-s * PI / 2);
            m.rod({0, 0, -.013f}, {0, 0, .012f}, .294f, .294f, cream, 16);
            m.label({0, 0, .018f}, "7", .415f, .3f, ink);
            m.pose = keep;
        }
    }
    // Alerón y luz de freno elevada.
    for (float s : {-1.f, 1.f})
        m.box({s * .59f, 1.215f, 1.828f}, {.104f, .29f, .22f}, black);
    m.roundBox({0, 1.377f, 1.879f}, {2.16f, .12f, .377f}, .076f, shade, Pintura, .58f);
    m.roundBox({0, 1.446f, 1.879f}, {2.15f, .045f, .371f}, .071f, c, Pintura);
    m.box({0, 1.365f, 2.073f}, {.777f, .05f, .018f}, car.brake ? 0xffefe3 : 0xfd3237, Luz);
    for (float s : {-1.f, 1.f}) {
        m.box({s * 1.057f, 1.389f, 1.866f}, {.09f, .228f, .435f}, c, Pintura);
    }
}
static void tall(Mesh& m, CarModel car) {
    bool van = car.type == 2;
    Color c = car.paint;
    Mesh::Ring a{.22f, 2, 4.06f, 0, .24f}, b{.49f, 2.17f, 4.29f, 0, .249f}, d{1.066f, 2.13f, 4.246f, 0, .25f},
        e{1.183f, 2.062f, van ? 4.1f : 3.18f, van ? 0.f : .464f, .196f},
        f{1.997f, 1.88f, van ? 3.77f : 2.536f, van ? .088f : .673f, .174f},
        g{2.079f, 1.996f, van ? 3.882f : 2.76f, van ? .08f : .669f, .188f},
        h{2.185f, 1.84f, g.l - .17f, g.z, .174f};
    m.belt(a, b, van ? steel : black, Mate, .7f, false);
    m.belt(b, d, c, Pintura, .81f, false);
    m.belt(d, e, van ? cream : c, Pintura, 1, false);
    m.belt(e, f, glass, Cristal, 1, false);
    Color frame = van ? cream : c;
    m.belt(f, g, frame, Pintura, 1, false);
    m.belt(g, h, frame, Pintura, 1, true);
    auto low = Mesh::ring(e), up = Mesh::ring(f);
    for (int i : {1, 3, 5, 7}) {
        int j = (i + 1) & 7;
        V3 offset = V3{i < 4 ? .014f : -.014f, 0, (i == 1 || i == 7) ? .014f : -.014f};
        m.quad(low[i] + offset, low[j] + offset, up[j] + offset, up[i] + offset, frame, Pintura);
    }
    for (float s : {-1.f, 1.f}) {
        for (int j = 0; j < (van ? 2 : 1); j++) {
            auto z = van ? (j == 0 ? .668f : -.668f) : .61f;
            m.box({s * .983f, 1.573f, z}, {.145f, .861f, .124f}, frame);
        }
        m.roundBox({s * 1.134f, 1.297f, van ? -1.587f : -.775f}, {.336f, .243f, .25f}, .045f,
                   van ? cream : black);
        m.box({s * 1.067f, .977f, .091f}, {.053f, .085f, .376f}, black);
        if (!van) {
            m.box({s * .742f, 2.222f, .651f}, {.089f, .133f, 2.2f}, black);
            for (float z : {-1.355f, 1.35f})
                m.roundBox({s * .982f, .827f, z}, {.338f, .167f, 1.166f}, .104f, shade);
        }
    }
    if (van) {
        m.quad({.048f, e.y, -2.066f}, {-.048f, e.y, -2.066f}, {-.048f, f.y, -1.813f}, {.048f, f.y, -1.813f},
               cream);
        for (float s : {-1.f, 1.f})
            m.box({0, 2.218f, .94f * s}, {1.74f, .081f, .09f}, black);
        m.roundBox({.206f, 2.314f, .028f}, {.66f, .112f, 3.546f}, .291f, 0xff873b, Pintura);
        m.ground({.206f, 2.372f, .028f}, .132f, 3.501f, cream);
    } else {
        m.rod({0, 1.354f, 2.04f}, {0, 1.354f, 2.33f}, .466f, .466f, tire, 16, Goma);
        m.rod({0, 1.354f, 2.331f}, {0, 1.354f, 2.357f}, .302f, .302f, steel, 14, Cromo);
        m.rod({0, 1.354f, 2.361f}, {0, 1.354f, 2.381f}, .213f, .213f, shade, 12);
        m.label({0, 1.354f, 2.386f}, "4x4", .138f, .309f, white);
    }
}
void vehicle(Mesh& m, CarModel car) {
    Pose keep = m.pose;
    if (car.type == 0)
        rally(m, car);
    else
        tall(m, car);
    float r = car.type == 0 ? .432f : car.type == 1 ? .481f : .434f;
    float front = car.type == 0 ? -2.158f : -2.141f, back = -front;
    for (int side : {-1, 1})
        for (int end : {-1, 1}) {
            float z = end * 1.348f;
            m.pose = keep.moved({side * .987f, r, z}).yaw(end < 0 ? car.steer : 0);
            wheel(m, side, r, car.wheel * side, car.simple, car.rims);
        }
    m.pose = keep;
    m.roundBox({0, .687f, back}, {1.783f, .332f, .115f}, .052f, black);
    for (float s : {-1.f, 1.f}) {
        Color stop = car.brake ? 0xff9892 : 0xff202c;
        m.box({s * .622f, .728f, back + .063f}, {.419f, .161f, .036f}, stop, Luz);
        m.box({s * .744f, .664f, back + .069f}, {.167f, .133f, .036f}, car.brake ? white : 0xff4541, Luz);
        m.box({s * .485f, .604f, back + .076f}, {.13f, .059f, .024f}, car.back ? white : 0xffaf39, Luz);
        if (!car.simple) {
            m.rod({s * .726f, .325f, back - .08f}, {s * .726f, .325f, back + .056f}, .094f, .094f, steel, 10,
                  Cromo);
            m.rod({s * .726f, .325f, back + .057f}, {s * .726f, .325f, back + .062f}, .068f, .068f, black,
                  10);
        }
        if (car.type == 0) {
            m.roundBox({s * .648f, .794f, front}, {.462f, .24f, .124f}, .056f, black);
            m.box({s * .646f, .818f, front - .065f}, {.369f, .112f, .025f}, 0xfff9c5, Luz);
            m.box({s * .737f, .748f, front - .065f}, {.186f, .047f, .025f}, 0xffb234, Luz);
        } else {
            m.rod({s * .69f, .846f, front + .037f}, {s * .69f, .846f, front - .05f}, .239f, .223f, black, 16);
            m.rod({s * .69f, .846f, front - .05f}, {s * .69f, .846f, front - .082f}, .178f, .165f, 0xfffacf,
                  16, Luz);
        }
    }
    m.box({0, .688f, back + .073f}, {.596f, .208f, .038f}, cream);
    if (!car.simple)
        m.label({0, .697f, back + .1f}, "TURBO", .134f, .49f, ink);
    m.roundBox({0, .59f, front}, {.93f, .281f, .087f}, .04f, black);
    m.box({0, .577f, front - .046f}, {.726f, .045f, .015f}, shade);
    m.rod({0, .849f, front}, {0, .849f, front - .079f}, .109f, .099f, steel, 6, Cromo);
    m.rod({0, .849f, front - .08f}, {0, .849f, front - .086f}, .062f, .062f, 0xffb711, 6, Luz);
    m.roundBox({0, .292f, front + .036f}, {1.905f, .135f, .246f}, .108f, shade);
    m.box({0, .493f, back + .01f}, {1.623f, .056f, .062f}, shade);
}
void walker(Mesh& m, float phase, float run, float time, Color paint, int skin, Weapon weapon, float action,
            bool upgraded) {
    Pose base = m.pose;
    float stride = sinf(phase) * run, hop = fabsf(stride) * .115f;
    float breathe = sinf(time * 3) * .016f * (1 - run);
    auto body = base.moved({0, hop + breathe, -.042f * run}).pitch(-.13f * run).roll(.067f * stride);
    if (skin < 0 || skin >= outfitCount)
        skin = 0;
    const auto& outfit = outfitList[skin];
    bool hero = skin >= classicCount;
    Color blueSuit = outfit.suit, helmet = 0xffb40e;
    Color sleeve = !hero        ? cream
                   : skin == 8  ? 0x7ddd49
                   : skin == 9  ? 0xd4f7ff
                   : skin == 10 ? 0x533692
                   : skin == 11 ? 0xffafd7
                   : skin == 12 ? 0x554fea
                   : skin == 14 ? 0x8be05a
                   : skin == 15 ? 0x2b2f45
                                : 0xf89519;
    Color gloves = !hero        ? cream
                   : skin == 8  ? 0x84492b
                   : skin == 9  ? 0x9c5330
                   : skin == 10 ? 0x413385
                   : skin == 11 ? 0xffc7db
                   : skin == 12 ? 0xffbc28
                   : skin == 14 ? 0xffd02e
                   : skin == 15 ? 0xfdfdfd
                                : 0xffae28;
    if (skin)
        paint = outfit.trim;
    for (float side : {-1.f, 1.f}) {
        m.pose = base.moved({.132f * side, .61f + hop, 0}).pitch(side * .785f * stride);
        m.rod({0, -.256f, 0}, {0, .03f, 0}, .133f, .15f, blueSuit);
        m.pose = m.pose.moved({0, -.227f, 0}).pitch(-run * (.44f - .415f * side * cosf(phase)));
        m.rod({0, -.213f, 0}, {0, .076f, 0}, .113f, .124f, hero ? tint(blueSuit, .69f) : 0x114888);
        m.roundBox({0, -.239f, -.062f}, {.267f, .201f, .398f}, .097f, paint, Pintura);
        m.roundBox({0, -.342f, -.062f}, {.275f, .076f, .411f}, .081f, cream);
        if (weapon != Weapon::None && side > 0) {
            bool laser = weapon == Weapon::Laser;
            float t = laser ? action / .435f : action / .586f;
            float swing = laser ? 0 : sinf(t * PI);
            m.pose = body;
            V3 shoulder{.291f, 1.022f, 0}, elbow{.37f, .883f, -.197f};
            V3 hand{.352f - .171f * swing, 1.042f + .053f * swing, -.464f + (laser ? .089f * t : 0)};
            m.rod(shoulder, elbow, .127f, .108f, sleeve);
            m.rod(elbow, hand, .113f, .101f, blueSuit);
            m.ball(hand, {.137f, .136f, .133f}, gloves);
            if (hero) {
                m.pose = body.moved(mix(elbow, hand, .59f)).pitch(laser ? 2.12f : 2.17f);
                heroWrist(m, skin, time);
            }
            m.pose = body.moved(hand)
                         .yaw(laser ? 0 : .428f - 1.42f * swing)
                         .pitch(laser ? t * .151f : 1.074f - .994f * swing);
            gadget(m, weapon, upgraded);
            continue;
        }
        m.pose = body.moved({.293f * side, 1.022f, 0})
                     .roll(side * (.168f + .17f * run))
                     .pitch(-side * .818f * stride);
        m.rod({0, -.211f, 0}, {0, .021f, 0}, .118f, .137f, sleeve);
        m.pose = m.pose.moved({0, -.206f, 0}).pitch(.305f + .629f * run);
        m.rod({0, -.214f, 0}, {0, 0, 0}, .097f, .115f, blueSuit);
        m.ball({0, -.251f, 0}, {.124f, .138f, .12f}, gloves);
        if (hero) {
            m.pose = m.pose.moved({0, -.139f, 0});
            heroWrist(m, skin, time);
        }
    }
    m.pose = body;
    m.rod({0, .539f, 0}, {0, 1.066f, 0}, .304f, .266f, blueSuit, 10, Mate, true, .75f);
    if (!hero)
        m.cylinder({0, .937f, 0}, .286f, .117f, cream);
    m.cylinder({0, 1.121f, 0}, .254f, .115f, paint);
    if (hero) {
        heroSuit(m, skin, time, stride);
    } else {
        m.roundBox({0, .832f, .284f}, {.466f, .503f, .237f}, .092f, 0x173961);
        m.roundBox({0, .853f, .326f}, {.389f, .423f, .236f}, .089f, paint, Pintura);
    }
    if (!skin)
        m.label({0, .862f, .451f}, "7", .245f, .224f, white);
    if (skin == 1) {
        m.ball({0, .777f, -.212f}, {.214f, .237f, .147f}, cream, 12, 8);
        m.ball({0, .639f, .415f}, {.118f, .12f, .105f}, ink);
    } else if (skin == 3) {
        for (float s : {-1.f, 1.f}) {
            m.pose = body.moved({s * .12f, .79f, .286f}).roll(s * .111f * sinf(time * 4));
            V3 a{0, .216f, .093f}, b{s * .595f, .411f, .22f}, c{s * .447f, -.093f, .291f},
                d{0, -.183f, .193f};
            m.tri(a, b, c, 0xff9834);
            m.tri(a, c, d, 0xffbf17);
            m.rod(a, b, .051f, .029f, 0x048978);
            m.rod(a, c, .039f, .021f, 0x048978);
        }
    } else if (skin == 4 || skin == 7) {
        m.pose = body.moved({0, .994f, .457f}).pitch(-.253f);
        m.quad({-.17f, 0, 0}, {.17f, 0, 0}, {.446f, -.697f, .091f}, {-.446f, -.697f, .091f},
               skin == 7 ? 0x921b8b : 0x482197);
        m.pose = m.pose.moved({0, -.283f, .072f});
        star(m, .157f);
    } else if (skin == 6) {
        m.tri({0, .541f, .256f}, {0, .673f, .83f}, {0, 1.019f, .3f}, 0x184d9e);
    } else if (skin && !hero) {
        m.pose = body.moved({0, .852f, .468f});
        star(m, .132f);
    }
    if (skin == 2 || skin == 5) {
        m.pose = body;
        m.roundBox({0, .823f, -.246f}, {.33f, .222f, .102f}, .036f, ink);
        for (int i = -1; i <= 1; i++)
            m.box({i * .088f, .828f, -.305f}, {.048f, .104f, .031f}, i == 0 ? 0xffbe1c : aqua, Luz);
    } else if (skin == 3 || skin == 6) {
        m.pose = body;
        m.ball({0, .726f, -.171f}, {.237f, .231f, .138f}, skin == 3 ? 0xabf689 : cream, 11, 7);
    }
    m.pose = body.moved({0, 1.553f, 0}).yaw(.112f * stride + .129f * sinf(time * 1.93f) * (1 - run));
    if (skin) {
        faceOutfit(m, skin, time, paint);
        m.pose = base;
        return;
    }
    m.ball({0, 0, 0}, {.476f, .475f, .467f}, helmet, 16, 10, Pintura);
    for (int i = 0; i < 16; i++) {
        float a = -PI * .38f + i * .155f, b = a + .155f;
        V3 u{0, .475f * sinf(a), .471f * cosf(a)}, v{0, .475f * sinf(b), .471f * cosf(b)};
        V3 d = X * .075f;
        m.quad(u - d, u + d, v + d, v - d, cream, Pintura);
    }
    m.ball({0, -.012f, -.218f}, {.475f, .329f, .343f}, ink, 14, 7);
    m.ball({0, -.016f, -.25f}, {.441f, .286f, .346f}, 0x214878, 14, 7, Cristal);
    for (float s : {-1.f, 1.f}) {
        m.ball({s * .443f, -.051f, .017f}, {.069f, .143f, .14f}, paint, 10, 5);
        m.ball({s * .144f, -.015f, -.577f}, {.046f, .092f, .03f}, white, 8, 6, Luz);
    }
    m.pose = base;
}
void star(Mesh& m, float scale) {
    Pose keep = m.pose;
    m.pose = keep.scaled(scale);
    for (int side : {-1, 1}) {
        float s = side;
        auto point = [&](int i) {
            float a = TAU * i / 10 * s, r = i % 2 ? .535f : 1;
            return V3{-sinf(a) * r, cosf(a) * r, 0};
        };
        for (int i = 0; i < 10; i++) {
            V3 a = point(i), b = point(i + 1), c = a * .78f + Z * (.146f * s), d = b * .78f + Z * (.146f * s);
            m.quad(a, b, d, c, 0xffa009, Oro);
            m.tri(c, d, Z * (.322f * s), i % 2 ? 0xffde18 : 0xfff450, Oro);
        }
    }
    m.pose = keep;
}
void palm(Mesh& m, float height, float phase) {
    auto keep = m.pose;
    m.pose = keep.yaw(phase).scaled(height / 7.f);
    auto pos = [](float f) { return V3{.59f * sinf(f * 2.52f), f * 7, 0}; };
    for (int i = 0; i < 7; i++) {
        float t = i / 7.f;
        m.rod(pos(t), pos(t + 1 / 7.f), .383f - .17f * t, .3f - .17f * t, i % 2 ? 0xa66647 : 0xbc7350, 7,
              Mate, false, .81f);
    }
    Pose crown = m.pose.moved(pos(1));
    for (int i = 0; i < 11; i++) {
        float a = i * 2.39f, lean = (i % 3) * .35f - .5f;
        m.pose = crown.yaw(a).pitch(lean);
        Color c[] = {0x189660, 0x60be39, 0x83d239, 0x29b75b};
        V3 v{0, .943f, -1.596f}, l = v - X * .676f - Y * .396f, r = v + X * .676f - Y * .396f, b{0, 0, 0},
                                 end{0, -.48f - .85f * cosf(a), -3.548f};
        m.tri(b, v, l, c[i % 4]);
        m.tri(b, r, v, c[(i + 1) % 4]);
        m.tri(l, v, end, c[i % 4]);
        m.tri(v, r, end, c[(i + 1) % 4]);
    }
    m.pose = crown;
    for (int j = 0; j < 3; j++)
        m.ball({.32f * cosf(j * 2.1f), -.17f, .32f * sinf(j * 2.1f)}, {.288f, .386f, .27f}, 0x865330, 6, 3);
    m.pose = keep;
}
void wheelPark(Mesh& m, float time) {
    auto keep = m.pose;
    Color seats[] = {0xf54250, 0xffb925, 0x09d9ba, 0x3281f5, 0xa866e5, 0xff6984};
    const int n = 18;
    float r = 13.7f;
    for (int j = 0; j < n; j++) {
        float a = TAU * j / n + time * .117f, b = a + TAU / n;
        V3 p{r * sinf(a), r * cosf(a), 0}, q{r * sinf(b), r * cosf(b), 0};
        m.rod({}, p, .071f, .102f, brilliant, 5, Mate, false);
        for (float s : {-1.f, 1.f}) {
            m.rod(p + Z * s, q + Z * s, .209f, .209f, 0xff4a48, 6, Mate, false);
            m.rod(p * .866f + Z * s, q * .866f + Z * s, .101f, .101f, cream, 6, Mate, false);
            m.rod(p + Z * s, q * .866f + Z * s, .081f, .081f, cream, 5, Mate, false);
        }
        m.rod(p - Z * 1.25f, p + Z * 1.25f, .148f, .148f, shade, 6);
        Color c = seats[j % 6];
        m.roundBox(p - Y * 1.896f, {2.162f, 1.168f, 1.922f}, .42f, 0x60cceb, Cristal);
        m.roundBox(p - Y * 2.496f, {2.286f, .909f, 2.035f}, .426f, c, Pintura);
        m.roundBox(p - Y * 1.174f, {2.363f, .377f, 2.174f}, .434f, c);
        m.rod(p, p - Y, .086f, .11f, shade, 6);
    }
    m.rod(Z * -2.089f, Z * 2.089f, 2.048f, 2.048f, 0xffbf22, 20);
    for (float s : {-1.f, 1.f}) {
        m.pose = keep.moved(Z * 2.094f * s).yaw(s < 0 ? PI : 0);
        star(m, 1.615f);
    }
    m.pose = keep;
}
void balloon(Mesh& m, float time, Color color) {
    auto keep = m.pose;
    m.pose = keep.moved(Y * (sinf(time * .51f) * 1.12f)).yaw(time * .125f);
    float radius[] = {1.52f, 4.91f, 6.45f, 5.83f, 3.719f, .11f};
    float y[] = {0, 4.3f, 8.781f, 12, 14.856f, 16};
    for (int i = 0; i < 16; i++) {
        V3 a{cosf(i * TAU / 16), 0, -sinf(i * TAU / 16)},
            b{cosf((i + 1) * TAU / 16), 0, -sinf((i + 1) * TAU / 16)};
        for (int j = 0; j < 5; j++) {
            V3 o = Y * y[j], p = Y * y[j + 1];
            m.quad(o + a * radius[j], o + b * radius[j], p + b * radius[j + 1], p + a * radius[j + 1],
                   i % 2 ? cream : color);
        }
        if (i % 4 == 0)
            m.rod(a * 1.5f, a * 1.244f - Y * 2.586f, .074f, .074f, shade, 5);
    }
    m.roundBox({0, -3.028f, 0}, {2.24f, 1.54f, 2.24f}, .34f, 0xba723a);
    m.roundBox({0, -2.36f, 0}, {2.44f, .314f, 2.44f}, .34f, 0xffbc28);
    m.pose = keep;
}
} // namespace isla
