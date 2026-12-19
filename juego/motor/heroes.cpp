#include "modelos.h"

namespace isla {
namespace {
constexpr Color night = 0x182043, cream = 0xfff0cc, gold = 0xffbf22, lagoon = 0x19e5cd, rose = 0xff579b;
const float sides[] = {-1.f, 1.f};

// Las caras miran a -Z y todos los accesorios se mueven en el espacio de su articulación.
void eye(Mesh& m, V3 p, float r, float blink, Color color = night) {
    m.ball(p, {r, r * blink * 1.28f, r * .52f}, color, 11, 6);
    if (blink > .55f) {
        m.ball(p + V3{-.21f, .48f, -.5f} * r, {.35f * r, .36f * r, .16f * r}, white, 7, 4, Luz);
        m.ball(p + V3{.32f, -.43f, -.49f} * r, {.16f * r, .16f * r, .11f * r}, white, 6, 4, Luz);
    }
}
void smile(Mesh& m, V3 p, float radius, Color c) {
    for (float s : sides) {
        V3 a = p + V3{s * .58f, .073f, 0} * radius;
        m.rod(p, a, .014f, .013f, c, 7);
        m.rod(a, p + V3{s, .44f, .13f} * radius, .014f, .011f, c, 7);
    }
}
void gem(Mesh& m, V3 p, float r, Color c, Material mat = Luz) {
    V3 l = p - X * r * .69f, right = p + X * r * .69f, a = p + Y * r, b = p - Y * r;
    for (float s : sides) {
        V3 mid = p + Z * (s * r * .45f);
        m.tri(l, a, mid, blend(c, white, .49f), mat);
        m.tri(a, right, mid, c, mat);
        m.tri(right, b, mid, tint(c, .73f), mat);
        m.tri(b, l, mid, blend(c, night, .28f), mat);
    }
}
void leaf(Mesh& m, V3 root, V3 tip, float width, Color c) {
    V3 mid = mix(root, tip, .49f), perp = V3{tip.y - root.y, root.x - tip.x, 0}.unit() * width;
    V3 l = mid - perp, r = mid + perp;
    for (float s : sides) {
        V3 peak = mid + Z * (width * s * .49f);
        m.tri(root, l, peak, tint(c, .76f));
        m.tri(peak, l, tip, c);
        m.tri(root, peak, r, c);
        m.tri(r, peak, tip, blend(c, white, .21f));
    }
}
void blossom(Mesh& m, V3 p, float r, Color c) {
    for (int i = 0; i < 5; i++) {
        V3 b = p + V3{cosf(i * TAU / 5), sinf(i * TAU / 5), 0} * (r * .64f);
        m.ball(b, {r * .43f, r * .43f, r * .24f}, c, 7, 4);
    }
    m.ball(p - Z * r * .16f, {r * .5f, r * .5f, r * .29f}, gold, 8, 5, Oro);
}

// Pipo lleva una bellota de casco. El brote superior se balancea al caminar.
void pipo(Mesh& m, float time, float blink) {
    Pose head = m.pose;
    m.ball({}, {.469f, .442f, .432f}, 0x97502d, 16, 10);
    for (float s : sides) {
        m.ball({.427f * s, -.043f, .007f}, {.127f, .154f, .152f}, 0xc77834, 9, 6);
        m.ball({.451f * s, -.052f, -.096f}, {.081f, .094f, .073f}, 0xffbd63, 9, 5);
    }
    m.ball({0, -.071f, -.168f}, {.404f, .331f, .312f}, 0xffd995, 15, 9);
    for (float s : sides) {
        eye(m, {s * .157f, -.043f, -.451f}, .069f, blink, 0x542522);
        m.ball({.24f * s, -.143f, -.415f}, {.062f, .033f, .027f}, 0xff8167, 8, 5);
        for (int i = 0; i < 2; ++i)
            m.ball({(.251f - i * .031f) * s, -.129f + i * .009f, -.441f - i * .008f}, {.009f, .009f, .008f},
                   white, 6, 3, Luz);
    }
    smile(m, {0, -.198f, -.463f}, .065f, 0x7a351e);
    m.pose = head.moved({0, .15f, .01f}).roll(.077f);
    m.ball({0, .067f, 0}, {.537f, .326f, .518f}, 0xb65824, 16, 9);
    m.rod({0, -.033f, 0}, {0, .1f, 0}, .545f, .51f, 0x853819, 16);
    for (int k = 0; k < 2; k++) {
        int n = k ? 10 : 14;
        for (int i = 0; i < n; ++i) {
            auto a = TAU * (i + .5f * k) / n;
            V3 q = at(fwd(a) * (k ? .359f : .459f), k ? .21f : .088f);
            m.ball(q, {.124f, .11f, .124f}, k ? 0xd17625 : 0xed8521, 8, 5);
        }
    }
    m.pose = m.pose.moved({.019f, .322f, .022f}).roll(.14f * sinf(time * 3));
    m.rod({}, {.037f, .205f, .019f}, .066f, .041f, 0x719b26, 9);
    leaf(m, {.025f, .105f, 0}, {-.368f, .309f, -.04f}, .123f, 0x65d41c);
    leaf(m, {.037f, .12f, 0}, {.312f, .416f, -.022f}, .12f, 0xb0f830);
    m.pose = head;
    blossom(m, {-.373f, .159f, -.376f}, .138f, 0xfffdda);
}
void pipoSuit(Mesh& m, float time) {
    const Pose body = m.pose;
    m.cylinder({0, .64f, 0}, .319f, .105f, 0x914226);
    m.roundBox({0, .64f, -.304f}, {.176f, .134f, .067f}, .04f, gold, Oro);
    for (int i = 0; i < 8; i++) {
        float a = TAU * i / 8.f;
        m.pose = body.yaw(a);
        leaf(m, {0, 1.158f, -.156f}, {.029f, .78f + .044f * (i % 2), -.363f}, .133f,
             i % 2 ? 0xb7e83c : 0x68ce2f);
    }
    m.pose = body;
    // Farol de luciérnagas enganchado al cinturón.
    m.ball({0, .806f, .314f}, {.222f, .237f, .181f}, 0x85431c, 10, 7);
    m.cylinder({0, .97f, .38f}, .185f, .074f, 0xf7931e);
    m.ball({0, .801f, .457f}, {.163f, .159f, .163f}, 0xffdd24, 10, 7, Luz);
    m.ball({0, .82f, .557f}, {.096f, .088f, .098f}, 0xfff799, 8, 5, Luz);
    for (int i = 0; i < 3; i++) {
        float a = time * 2.83f + i * TAU / 3;
        V3 p = {.302f * cosf(a), .92f + .201f * sinf(a * 2), .53f + .13f * sinf(a)};
        m.ball(p, {.029f, .029f, .029f}, 0xfaff8c, 6, 4, Luz);
    }
}

// Vera estudia los colores que nacen al partir la luz con un prisma.
void vera(Mesh& m, float time, float blink) {
    Pose head = m.pose;
    constexpr Color hair = 0xb32c48, bronze = 0xad623f;
    m.ball({0, .028f, .076f}, {.491f, .464f, .425f}, hair, 16, 10);
    m.ball({0, -.061f, -.113f}, {.42f, .38f, .381f}, bronze, 16, 10);
    for (float s : sides) {
        eye(m, {s * .163f, -.054f, -.467f}, .062f, blink, 0x231e40);
        m.rod({s * .18f, -.023f, -.481f}, {s * .237f, .026f, -.47f}, .018f, .006f, 0x231a30, 6);
        m.rod({s * .098f, .061f, -.464f}, {s * .181f, .092f, -.425f}, .012f, .02f, 0x681b29, 7);
        m.ball({s * .243f, -.134f, -.42f}, {.058f, .029f, .025f}, 0xfd7364, 9, 4);
        m.ball({s * .397f, -.09f, -.074f}, {.085f, .097f, .088f}, bronze, 9, 5);
        // Dos moños de cobre, con cintas y pequeños pendientes de cristal.
        m.ball({s * .445f, .308f, .091f}, {.252f, .243f, .229f}, 0xd23745, 12, 8);
        for (int i = 0; i < 5; i++) {
            float a = i * TAU / 5 + s * .311f;
            m.ball({s * .469f + .119f * cosf(a), .326f + .119f * sinf(a), .071f}, {.147f, .157f, .202f},
                   i % 2 ? 0xf3533c : 0xdb3435, 9, 6);
        }
        m.rod({s * .321f, .218f, .021f}, {s * .396f, .27f, .045f}, .223f, .194f, lagoon, 12, Luz);
        m.ball({s * .363f, .087f, -.258f}, {.081f, .17f, .11f}, hair, 10, 7);
        gem(m, {s * .431f, -.201f + .031f * sinf(time * 3 + s), -.126f}, .108f, lagoon);
    }
    smile(m, {0, -.212f, -.464f}, .081f, 0x571631);
    // El flequillo cae a un lado.
    for (int i = -2; i <= 2; ++i) {
        m.pose = head.moved({i * .123f, .244f - std::abs(i) * .024f, -.323f + i * i * .023f}).roll(-.641f);
        m.ball({}, {.148f, .224f, .104f}, i % 2 ? 0xd53731 : 0xf2462c, 11, 7);
    }
    m.pose = head;
    for (int i = -1; i <= 1; i++) {
        float a = time * 2.7f + i * 1.1f;
        V3 p = {.212f * i, .671f - .076f * std::abs(i) + .038f * sinf(a), -.122f + .036f * cosf(a)};
        m.pose = head.moved(p).roll(-.35f * i).yaw(sinf(a) * .477f);
        gem(m, {}, i == 0 ? .161f : .094f, i == 0 ? 0x36fff3 : 0xffe445);
    }
    m.pose = head;
}
void veraSuit(Mesh& m, float time) {
    Pose body = m.pose;
    m.rod({0, .46f, 0}, {0, .705f, 0}, .393f, .246f, 0x047990, 12);
    m.rod({0, .456f, 0}, {0, .512f, 0}, .4f, .369f, gold, 12, Oro);
    for (float s : sides) {
        m.rod({.193f * s, 1.076f, -.162f}, {.003f * s, .815f, -.285f}, .071f, .043f, cream);
        m.rod({.166f * s, 1.07f, -.197f}, {.002f * s, .826f, -.309f}, .029f, .024f, gold, 7, Oro);
    }
    gem(m, {0, .859f, -.347f}, .112f, 0x2dfffe);
    m.cylinder({0, .686f, 0}, .301f, .089f, 0x133753);
    // Libro de prismas con lomo y cantoneras.
    m.pose = body.moved({0, .803f, .365f}).roll(-.166f);
    m.roundBox({}, {.491f, .578f, .167f}, .04f, cream);
    m.roundBox({0, 0, .098f}, {.521f, .605f, .063f}, .03f, 0x183f85);
    m.rod({-.231f, -.302f, .01f}, {-.231f, .302f, .01f}, .091f, .091f, 0x21437e);
    for (float a : sides)
        for (float b : sides)
            m.box({a * .204f, b * .251f, .14f}, {.087f, .076f, .026f}, gold, Oro);
    gem(m, {0, 0, .133f}, .188f, gold, Oro);
    gem(m, {0, 0, .202f}, .112f + .011f * sinf(time * 5), lagoon);
    m.pose = body;
}

// Ónix. Yelmo de escarabajo con cuerno bifurcado y alas de obsidiana.
void onix(Mesh& m, float time, float blink) {
    constexpr Color shell = 0x392774, fire = 0xff4b20;
    m.ball({0, .012f, 0}, {.516f, .458f, .497f}, shell, 12, 8, Pintura);
    m.ball({0, -.068f, -.246f}, {.439f, .362f, .317f}, 0x15163a, 12, 8);
    for (float s : sides) {
        // Visor en dos arcos y dos pinzas que protegen las mejillas.
        V3 a = {s * .044f, .017f, -.569f}, b = {s * .298f, .097f, -.477f};
        m.rod(a, b, .055f * blink, .083f * blink, fire, 7, Luz);
        m.rod(a - Z * .031f, b - Z * .046f, .024f * blink, .047f * blink, 0xffd536, 7, Luz);
        m.rod({s * .368f, .081f, -.328f}, {s * .285f, -.282f, -.392f}, .131f, .114f, 0x6641ab, 6, Pintura);
        m.rod({s * .281f, -.276f, -.398f}, {s * .138f, -.356f, -.523f}, .104f, .012f, gold, 6, Oro);
        m.rod({s * .355f, .183f, -.121f}, {s * .566f, .444f, .109f}, .133f, .012f, 0x8055e1, 7, Pintura);
        m.rod({s * .05f, .159f, -.472f}, {s * .399f, .255f, -.267f}, .069f, .133f, 0x5734a1, 6, Pintura);
        for (int i = 0; i < 3; i++) {
            float y = .237f - i * .173f;
            m.rod({s * .025f, y - .044f, .493f}, {s * .291f, y + .028f, .423f}, .022f, .018f,
                  i == 1 ? fire : 0x9061e9, 6, Luz);
        }
    }
    // El cuerno se curva hacia delante antes de abrirse.
    m.rod({0, .126f, -.391f}, {0, .506f, -.538f}, .164f, .088f, 0xff9827, 7, Oro);
    for (float s : sides) {
        m.rod({0, .498f, -.529f}, {s * .155f, .608f, -.558f}, .09f, .074f, 0xffb813, 6, Oro);
        m.rod({s * .155f, .606f, -.558f}, {s * .171f, .787f, -.493f}, .081f, .006f, 0xffd633, 6, Oro);
    }
    gem(m, {0, .275f, -.578f}, .099f + .014f * sinf(time * 4), fire);
    gem(m, {0, -.196f, -.53f}, .139f, 0x5d49a7, Mate);
}
void onixSuit(Mesh& m, float time, float stride) {
    Pose body = m.pose;
    for (float s : sides) {
        m.ball({s * .303f, 1.035f, 0}, {.219f, .167f, .23f}, 0x613dad, 9, 6, Pintura);
        m.rod({s * .189f, 1.017f, -.195f}, {0, .835f, -.299f}, .072f, .051f, 0xd18d22, 7, Oro);
        float angle = .243f + .068f * sinf(time * 2.3f) + .114f * std::abs(stride);
        m.pose = body.moved({s * .106f, .987f, .274f}).roll(s * angle);
        m.ball({s * .09f, -.279f, .045f}, {.214f, .425f, .215f}, 0x52289f, 10, 8, Pintura);
        m.rod({s * .009f, -.155f, .253f}, {s * .161f, -.327f, .248f}, .025f, .034f, 0xff6327, 7, Luz);
        m.rod({s * .161f, -.327f, .249f}, {s * .084f, -.562f, .204f}, .036f, .009f, 0xffd54e, 7, Luz);
        m.pose = body;
    }
    m.cylinder({0, .637f, 0}, .31f, .09f, 0x58369e, 9);
    gem(m, {0, .852f, -.326f}, .145f, 0xff6322);
}

// Luma, un ajolote con seis branquias de coral y una flor de loto.
void luma(Mesh& m, float time, float blink) {
    Pose head = m.pose;
    m.ball({}, {.507f, .43f, .451f}, 0xffbad4, 18, 11);
    m.ball({0, -.153f, -.163f}, {.408f, .236f, .318f}, 0xffebdc, 16, 8);
    for (float s : sides) {
        eye(m, {s * .207f, .027f, -.418f}, .074f, blink, 0x331655);
        m.ball({s * .309f, -.075f, -.361f}, {.076f, .035f, .043f}, rose, 10, 5);
        for (int i = -1; i <= 1; ++i) {
            m.pose = head.moved({s * .384f, i * .096f, .034f})
                         .roll(s * (.087f + i * .65f + .071f * cosf(time * 3 + i)));
            V3 tip = {s * (i == 0 ? .433f : .382f), .034f, -.018f};
            m.rod({}, tip, .067f, .05f, 0xe73981);
            m.ball(tip, {.079f, .08f, .069f}, 0xff6bab, 9, 5);
            for (float q : sides) {
                V3 end = tip * .798f + Y * (.089f * q);
                m.rod(tip * .462f, end, .033f, .052f, 0xff649d, 7);
                m.ball(end, {.05f, .052f, .055f}, 0xffacd8, 8, 4);
            }
        }
        m.pose = head;
    }
    smile(m, {0, -.108f, -.478f}, .126f, 0x943159);
    m.cylinder({0, .394f, .012f}, .279f, .04f, 0x147572, 14);
    m.cylinder({0, .428f, .012f}, .24f, .064f, gold, 14, Oro);
    for (int i = 0; i < 6; ++i) {
        m.pose = head.yaw(i * TAU / 6);
        leaf(m, {0, .442f, 0}, {.049f, .68f, -.212f}, .132f, i % 2 ? 0x5cfcff : 0x29dccf);
    }
    m.pose = head;
    m.ball({0, .651f + .035f * sinf(time * 3), 0}, {.114f, .126f, .113f}, 0xffd849, 11, 7, Oro);
    gem(m, {0, .248f, -.354f}, .087f, 0x7d4be3);
}
void lumaSuit(Mesh& m, float time, float stride) {
    Pose body = m.pose;
    for (int i = 0; i < 14; i++) {
        float a = TAU * i / 14.f;
        V3 p = at(fwd(a) * .334f, 1.076f - .15f * cosf(a));
        m.ball(p, {.081f, .082f, .081f}, i % 3 ? lagoon : gold, 8, 5, i % 3 ? Pintura : Oro);
    }
    gem(m, {0, .798f, -.326f}, .114f, gold, Oro);
    m.cylinder({0, .644f, 0}, .305f, .09f, 0x67f2de, 13, Luz);
    V3 p = {0, .691f, .21f};
    for (int i = 0; i < 5; i++) {
        float t = (i + 1) * .2f;
        V3 next = {t * (.33f * sinf(time * 4 + t) + .17f * stride), .637f - .349f * sinf(t * 2.88f),
                   .237f + t * .701f};
        m.rod(p, next, .133f - .081f * (t - .2f), .133f - .081f * t, 0xff9fce, 9);
        m.quad(p, p + Y * .202f, next + Y * .182f, next, 0xf557a6);
        p = next;
    }
    m.pose = body.moved(p).roll(-.64f * sinf(time * 4));
    for (float s : sides)
        leaf(m, {}, {s * .227f, .213f, .074f}, .111f, 0x23ffe3);
    m.pose = body;
}

// DJ Pico es un tucán de feria con auriculares y un altavoz que late al ritmo de sus pasos.
void pico(Mesh& m, float time, float blink) {
    Pose head = m.pose;
    m.ball({}, {.482f, .44f, .448f}, 0x132745, 14, 9, Pintura);
    for (float s : sides) {
        m.ball({s * .179f, .03f, -.212f}, {.256f, .298f, .246f}, 0xffdd94, 12, 8);
        m.ball({s * .183f, .083f, -.376f}, {.132f, .152f, .095f}, 0x0d2451, 12, 7);
        m.roundBox({s * .183f, .086f, -.472f}, {.088f, .148f * blink, .038f}, .017f, 0x1dffff, Luz);
        m.rod({s * .401f, -.008f, .025f}, {s * .569f, -.008f, .025f}, .241f, .219f, 0x6935df, 12, Pintura);
        m.rod({s * .525f, -.008f, .025f}, {s * .568f, -.008f, .025f}, .238f, .232f, 0xfa44c2, 14, Luz);
        m.rod({s * .574f, -.008f, .025f}, {s * .61f, -.008f, .025f}, .167f, .146f, 0x12204a, 10);
        for (int k = -1; k <= 1; ++k)
            m.box({s * .613f, -.008f, .027f + .071f * k},
                  {.025f, .126f + .063f * sinf(time * 9 + k * 2), .043f}, aqua, Luz);
    }
    // Arco de los cascos y cresta bicolor detrás.
    for (int k = 0; k < 12; k++) {
        auto point = [](int j) {
            return V3{.525f * cosf(PI * j / 12.f), .519f * sinf(PI * j / 12.f), .033f};
        };
        m.rod(point(k), point(k + 1), .072f, .072f, 0x7742fe, 8);
    }
    leaf(m, {0, .33f, .278f}, {-.293f, .675f, .249f}, .139f, 0x25ffef);
    leaf(m, {0, .37f, .208f}, {.024f, .753f, .264f}, .134f, 0xfe41a8);
    leaf(m, {.069f, .31f, .268f}, {.299f, .623f, .218f}, .097f, 0xffaa15);
    // Pico por segmentos, con la punta curvada.
    m.ball({0, -.181f, -.428f}, {.205f, .126f, .221f}, 0xfe6b19, 11, 6);
    m.rod({0, -.118f, -.376f}, {0, -.118f, -.66f}, .219f, .167f, 0xffbe13, 10, Oro);
    m.rod({0, -.118f, -.615f}, {0, -.141f, -.785f}, .176f, .126f, 0xff5824, 10);
    m.rod({0, -.137f, -.771f}, {0, -.293f, -.857f}, .125f, .041f, night, 9);
    for (float s : sides)
        m.ball({.089f * s, -.037f, -.637f}, {.029f, .033f, .035f}, 0x983412, 8, 4);
    m.pose = head;
    m.roundBox({0, .039f, .407f}, {.499f, .216f, .093f}, .037f, night);
    for (int j = -3; j <= 3; j++) {
        float v = .089f + .059f * cosf(time * 10 + j * 1.721f);
        m.box({j * .062f, v * .5f - .039f, .462f}, {.036f, v, .018f}, j % 2 ? 0x1efff2 : 0xff4bbb, Luz);
    }
}
void picoSuit(Mesh& m, float time) {
    m.ball({0, .807f, -.18f}, {.236f, .234f, .138f}, white, 12, 7);
    for (float s : sides) {
        m.rod({0, .983f, -.291f}, {s * .164f, .981f, -.287f}, .033f, .093f, s > 0 ? 0xff3d94 : 0x8549ff, 5);
        m.rod({s * .31f, .958f, 0}, {s * .361f, .978f, 0}, .164f, .138f, 0xffb523, 8);
    }
    m.roundBox({0, .779f, .28f}, {.564f, .61f, .229f}, .066f, 0x4d38cd);
    V3 center = {0, .787f, .389f};
    float beat = .5f + .5f * sinf(time * 9.15f);
    m.rod(center, center + Z * .069f, .249f, .231f, 0xff48af, 14, Luz);
    m.rod(center + Z * .07f, center + Z * .127f, .204f, .17f, night, 14);
    m.rod(center + Z * .128f, center + Z * (.143f + .064f * beat), .116f, .091f + .031f * beat, 0x21fffd, 11,
          Luz);
    for (float s : sides)
        m.rod({s * .109f, .537f, .239f}, {s * .197f, .24f, .562f}, .083f, .029f, s < 0 ? 0xf245a8 : 0xffbe1c,
              5);
}

// Rai domina el salto del tigre. La cinta reacciona al viento y sus brazales desprenden chispas.
void rai(Mesh& m, float time, float blink) {
    Pose head = m.pose;
    constexpr Color fur = 0xff9920;
    for (float s : sides) {
        m.ball({s * .356f, .296f, .016f}, {.199f, .217f, .127f}, night, 11, 7);
        m.ball({s * .365f, .316f, -.062f}, {.136f, .147f, .093f}, fur, 10, 7);
        m.ball({s * .369f, .319f, -.122f}, {.084f, .083f, .043f}, 0xffbd9b, 9, 5);
    }
    m.ball({}, {.486f, .443f, .465f}, fur, 16, 10);
    for (float s : sides) {
        m.ball({s * .313f, -.103f, -.181f}, {.214f, .211f, .198f}, fur, 11, 7);
        m.ball({s * .094f, -.158f, -.399f}, {.183f, .139f, .151f}, cream, 11, 7);
        eye(m, {s * .184f, .003f, -.435f}, .069f, blink);
        m.rod({s * .079f, .104f, -.44f}, {s * .237f, .154f, -.371f}, .025f, .034f, night, 7);
        m.rod({s * .437f, .031f, -.271f}, {s * .268f, -.046f, -.404f}, .047f, 0.f, night, 6);
        m.rod({s * .477f, -.039f, -.292f}, {s * .282f, -.111f, -.398f}, .052f, 0.f, night, 6);
        m.rod({s * .478f, -.158f, -.291f}, {s * .274f, -.179f, -.405f}, .047f, 0.f, night, 6);
        for (int i = 0; i < 2; ++i) {
            m.rod({s * .409f, .09f - i * .154f, .168f}, {s * .137f, -.05f - i * .139f, .453f}, .069f, .014f,
                  night, 6);
        }
        m.rod({0, -.179f, -.551f}, {s * .073f, -.211f, -.54f}, .012f, .008f, night, 6);
    }
    m.ball({0, -.103f, -.541f}, {.079f, .056f, .048f}, night, 10, 6);
    m.rod({0, .19f, -.411f}, {0, .093f, -.474f}, .049f, .002f, night, 6);
    m.rod({0, .182f, 0}, {0, .303f, 0}, .471f, .41f, 0x039186, 18);
    m.rod({0, .216f, 0}, {0, .292f, 0}, .462f, .416f, lagoon, 18, Luz);
    gem(m, {0, .253f, -.47f}, .095f, gold, Oro);
    m.ball({-.144f, .211f, .451f}, {.126f, .107f, .116f}, 0x19ceb9, 9, 6);
    for (float s : sides) {
        V3 p = {-.159f, .201f, .476f};
        for (int j = 1; j <= 6; j++) {
            float u = j / 6.f;
            V3 q = {-.16f - .47f * u + .13f * s * u,
                    .21f - u * (.392f + s * .215f) + .055f * sinf(4 * time - 5 * u) * u, .465f + .459f * u};
            m.quad(p - Y * .057f, p + Y * .057f, q + Y * .057f, q - Y * .057f, s > 0 ? 0x008f97 : lagoon,
                   Luz);
            p = q;
        }
    }
    m.pose = head;
}
void raiSuit(Mesh& m, float time, float stride) {
    for (float s : sides) {
        m.rod({s * .209f, 1.116f, -.143f}, {-s * .12f, .721f, -.286f}, .068f, .047f, cream, 6);
        m.rod({s * .224f, 1.116f, -.149f}, {-s * .106f, .721f, -.311f}, .037f, .034f, night, 6);
    }
    m.cylinder({0, .689f, 0}, .311f, .105f, night, 12);
    m.roundBox({.161f, .682f, -.28f}, {.169f, .135f, .075f}, .037f, gold, Oro);
    // Cola articulada.
    V3 p = {0, .613f, .261f};
    for (int j = 1; j <= 9; j++) {
        float t = j / 9.f;
        V3 q = {t * (.551f + .154f * sinf(time * 3 + t) + .127f * stride), .62f - .267f * sinf(t * 3.79f),
                .29f + t * .47f};
        Color c = j % 3 == 0 || j == 8 ? night : 0xff9b21;
        m.rod(p, q, .072f, .071f, c, 8);
        m.ball(q, {.072f, .072f, .072f}, c, 8, 4);
        p = q;
    }
    m.rod({0, .89f, .224f}, {0, .89f, .319f}, .18f, .18f, cream, 14);
    m.tri({.01f, 1.033f, .326f}, {-.104f, .882f, .326f}, {.083f, .882f, .326f}, 0xf27215, Luz);
    m.tri({.009f, .753f, .326f}, {.106f, .908f, .326f}, {-.051f, .908f, .326f}, 0xf27215, Luz);
}
// El Rey Gelatina presta su cabeza temblona y su corona a quien le gana.
void rey(Mesh& m, float time, float blink) {
    Pose head = m.pose;
    constexpr Color jelly = 0x49d06a, deep = 0x227e46;
    float wobble = .02f * sinf(time * 5.3f);
    m.ball({}, {.5f + wobble, .46f - wobble, .47f}, jelly, 16, 10, Pintura);
    m.ball({0, -.2f, 0}, {.54f - wobble, .27f, .5f}, deep, 14, 7);
    m.ball({0, -.1f, -.2f}, {.38f, .3f, .3f}, 0x8ff0a0, 13, 8);
    for (float s : sides) {
        eye(m, {s * .17f, .03f, -.44f}, .075f, blink);
        m.ball({s * .29f, -.11f, -.38f}, {.06f, .035f, .03f}, 0xff9fb0, 8, 4);
        m.rod({s * .2f, .33f, .05f}, {s * .4f, .64f + .03f * sinf(time * 4 + s), .06f}, .05f, .03f, deep, 6);
        m.ball({s * .4f, .65f + .03f * sinf(time * 4 + s), .06f}, {.08f, .08f, .08f}, gold, 7, 4, Luz);
    }
    smile(m, {0, -.2f, -.47f}, .11f, night);
    m.cylinder({0, .42f, 0}, .3f, .12f, gold, 14, Oro);
    for (int i = 0; i < 6; i++) {
        V3 u = at(fwd(i * TAU / 6) * .25f, .44f);
        m.rod(u, u + Y * .22f, .09f, 0, 0xffd544, 5, Oro);
        m.ball(u + Y * .22f, {.04f, .04f, .04f}, i % 2 ? rose : lagoon, 6, 4, Luz);
    }
    m.pose = head;
}
void reySuit(Mesh& m, float time, float stride) {
    m.cylinder({0, .66f, 0}, .315f, .1f, gold, 14, Oro);
    gem(m, {0, .92f, -.3f}, .1f, rose);
    // Capa corta que ondea al andar.
    float sway = .08f * sinf(time * 3) + .12f * fabsf(stride);
    V3 a{-.24f, 1.1f, .27f}, b{.24f, 1.1f, .27f}, c{.42f, .42f, .44f + sway}, d{-.42f, .42f, .44f + sway};
    m.quad(a, b, c, d, 0xd8243c);
    m.quad(d, c, b, a, 0x8f1430);
    m.rod(a, b, .05f, .05f, gold, 6, Oro);
}
// Nitro lleva casco de carreras con cresta de fuego y dos propulsores a la espalda.
void nitro(Mesh& m, float time, float blink) {
    Pose head = m.pose;
    constexpr Color shell = 0xf2541b;
    m.ball({}, {.5f, .48f, .49f}, shell, 16, 10, Pintura);
    m.ball({0, 0, -.23f}, {.47f, .3f, .34f}, night, 14, 7);
    m.ball({0, 0, -.26f}, {.44f, .26f, .34f}, 0x21365c, 14, 7, Cristal);
    m.roundBox({0, -.3f, -.3f}, {.56f, .16f, .36f}, .07f, cream);
    for (float s : sides) {
        eye(m, {s * .15f, .01f, -.575f}, .06f, blink, 0xffe04a);
        m.ball({s * .46f, -.04f, .02f}, {.07f, .15f, .15f}, gold, 9, 5, Oro);
        // Llamas pintadas en los laterales.
        for (int k = 0; k < 3; k++)
            m.tri({s * .5f, .1f - k * .13f, -.2f}, {s * .46f, .16f - k * .13f, .34f - k * .05f},
                  {s * .5f, -.02f - k * .13f, -.12f}, k == 1 ? 0xffe04a : gold, Luz);
    }
    for (int k = 0; k < 5; k++) {
        float z = -.3f + k * .16f, tall = .2f + .06f * sinf(time * 9 + k * 1.7f);
        m.rod({0, .44f - fabsf(z) * .25f, z}, {0, .46f - fabsf(z) * .25f + tall, z + .1f}, .075f, 0,
              k % 2 ? 0xffe04a : 0xff8a1f, 5, Luz);
    }
    m.pose = head;
}
void nitroSuit(Mesh& m, float time, float stride) {
    m.cylinder({0, .68f, 0}, .312f, .09f, night, 12);
    for (int k = 0; k < 6; k++)
        m.box(at(fwd(k * TAU / 6 + .26f) * .3f, .68f), {.1f, .09f, .1f}, white);
    // Rayo en el pecho.
    m.tri({.02f, 1.02f, -.3f}, {-.13f, .84f, -.31f}, {.03f, .86f, -.31f}, 0xffe04a, Luz);
    m.tri({-.02f, .74f, -.3f}, {.13f, .9f, -.31f}, {-.03f, .88f, -.31f}, 0xffe04a, Luz);
    for (float s : sides) {
        m.rod({s * .15f, 1.06f, .34f}, {s * .15f, .68f, .36f}, .1f, .12f, 0x8f9bb3, 9, Cromo);
        m.rod({s * .15f, 1.06f, .34f}, {s * .15f, 1.14f, .33f}, .1f, .03f, 0xf2541b, 9);
        float flame = .2f + .12f * fabsf(stride) + .05f * sinf(time * 17 + s);
        m.rod({s * .15f, .68f, .36f}, {s * .15f, .68f - flame, .38f}, .09f, 0, 0xffb13a, 6, Luz);
        m.rod({s * .15f, .68f, .36f}, {s * .15f, .68f - flame * .6f, .38f}, .05f, 0, 0xfff3b0, 5, Luz);
    }
}
} // namespace
void heroHead(Mesh& m, int skin, float time) {
    auto keep = m.pose;
    float blink = fmodf(time + .21f * skin, 4.19f) < .101f ? .21f : 1.f;
    switch (skin) {
        case 8:
            pipo(m, time, blink);
            break;
        case 9:
            vera(m, time, blink);
            break;
        case 10:
            onix(m, time, blink);
            break;
        case 11:
            luma(m, time, blink);
            break;
        case 12:
            pico(m, time, blink);
            break;
        case 13:
            rai(m, time, blink);
            break;
        case 14:
            rey(m, time, blink);
            break;
        case 15:
            nitro(m, time, blink);
            break;
    }
    m.pose = keep;
}
void heroSuit(Mesh& m, int skin, float time, float stride) {
    auto keep = m.pose;
    switch (skin) {
        case 8:
            pipoSuit(m, time);
            break;
        case 9:
            veraSuit(m, time);
            break;
        case 10:
            onixSuit(m, time, stride);
            break;
        case 11:
            lumaSuit(m, time, stride);
            break;
        case 12:
            picoSuit(m, time);
            break;
        case 13:
            raiSuit(m, time, stride);
            break;
        case 14:
            reySuit(m, time, stride);
            break;
        case 15:
            nitroSuit(m, time, stride);
            break;
    }
    m.pose = keep;
}
void heroWrist(Mesh& m, int skin, float time) {
    if (skin == 13) {
        m.cylinder({}, .153f, .142f, night, 9);
        m.cylinder({}, .162f, .088f, gold, 9, Oro);
        for (int i = 0; i < 5; i++) {
            float a = time * 7.7f + i * TAU / 5;
            V3 p = at(fwd(a) * .194f, .044f * sinf(a * 3));
            m.rod(p, p + Y * .068f, .018f, .004f, lagoon, 5, Luz);
        }
    } else {
        m.cylinder({}, .122f, .073f, skin == 9 || skin == 11 ? gold : outfitList[skin].trim, 9, Luz);
    }
}
} // namespace isla
