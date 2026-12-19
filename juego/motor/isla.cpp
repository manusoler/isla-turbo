#include "isla.h"
#include "modelos.h"

namespace isla {
constexpr Color tar = 0x5b657a, curb = 0xfffae7, paving = 0xe6d7bd, grass = 0x91cf56, sand = 0xffdc98,
                paint = 0xfff9df, yellow = 0xffcc37, post = 0x324561, redPaint = 0xff4b43, sea = 0x21c8de,
                pool = 0x3cdaed;
constexpr Color walls[] = {0xffbe52, 0xff7965, 0x68dacc, 0xff96ae, 0x78b5f1, 0xa88de3, 0xffe6aa, 0x4ab6c5};
constexpr Color accents[] = {0xf46d25, 0xed3f52, 0x058c90, 0xe74082, 0x2d6eca, 0x7244bd, 0x19ad82, 0xee6f3a};
constexpr Color crowns[] = {0x82c93c, 0x53be51, 0x38b957, 0xa2d83b, 0x2fbc76, 0xffae38};
Mesh& Island::tile(V pos, float size) {
    scenes.push_back({pos, size, {}});
    return scenes.back().mesh;
}
void Island::create() {
    scenes.clear();
    town = Town();
    rng.s = 2649;
    scenes.reserve(100);
    surroundings();
    streets();
    for (int iz = -2; iz <= 2; iz++)
        for (int ix = -2; ix <= 2; ix++)
            if (ix >= 0 || iz <= 0)
                block(ix, iz);
    circuit();
    beach();
    stunts();
    prizes = homePrizes;
    if (theme) {
        scatter();
        frost();
    }
    for (auto p : prizes)
        if (!town.clear(p, 1.3f))
            INFO("Estrella cerca de obstáculo en %.1f, %.1f", p.x, p.z);
}
// Un punto es accesible si hay un pasillo recto y libre hasta el eje de la calle más cercana.
bool Island::reachable(V p) const {
    V q = p;
    float bx = roundf((p.x - 30) / 60) * 60 + 30, bz = roundf((p.z - 30) / 60) * 60 + 30;
    if (fabsf(p.x - bx) < fabsf(p.z - bz))
        q.x = bx;
    else
        q.z = bz;
    if (fabsf(q.x) > 152 || fabsf(q.z) > 152 || onCircuit(q))
        return false;
    int n = std::max(1, int((q - p).len() * 2));
    for (int i = 0; i <= n; i++)
        if (!town.clear(mix(p, q, float(i) / n), .7f))
            return false;
    return true;
}
// Isla Nevada: las 24 estrellas se reparten por aceras, jardines y playas, lejos unas de otras.
void Island::scatter() {
    Random pick;
    pick.s = 90417;
    int found = 0;
    for (float spacing : {40.f, 30.f, 20.f})
        for (int tries = 0; tries < 6000 && found < Nstars; tries++) {
            V p{roundf(pick.range(-166, 166)), roundf(pick.range(-166, 166))};
            if (onCircuit(p) || toRoad(p) < ROAD + 2 || !town.clear(p, 1.7f) || !reachable(p))
                continue;
            if (rampHeight(p) > 0 || (p - start).len() < 15 || p.len() < 36)
                continue;
            bool far = true;
            for (int i = 0; i < found; i++)
                far = far && (prizes[i] - p).len() > spacing;
            for (auto old : homePrizes)
                far = far && (old - p).len() > 9;
            if (far)
                prizes[found++] = p;
        }
    if (found < Nstars)
        INFO("Isla Nevada: solo %d estrellas colocadas", found);
}
// Nieve: se repintan los vértices ya generados según su material y su tono.
void Island::frost() {
    auto blendTo = [](uint32_t c, int r, int g, int b, float k) {
        int cr = c & 255, cg = (c >> 8) & 255, cb = (c >> 16) & 255;
        cr = int(cr + (r - cr) * k), cg = int(cg + (g - cg) * k), cb = int(cb + (b - cb) * k);
        return (c & 0xff000000u) | uint32_t(cr) | (uint32_t(cg) << 8) | (uint32_t(cb) << 16);
    };
    for (auto& s : scenes)
        for (auto& v : s.mesh.vertices) {
            uint32_t c = v.color;
            int mat = c >> 24, r = c & 255, g = (c >> 8) & 255, b = (c >> 16) & 255;
            if (mat == Hierba || mat == Arena)
                c = blendTo(c, 240, 247, 255, .88f);
            else if (mat == Mar)
                c = blendTo(c, 166, 214, 238, .8f);
            else if (mat == Lejano)
                c = blendTo(c, 236, 244, 255, .7f);
            else if (mat == Nube)
                c = blendTo(c, 214, 222, 236, .5f);
            else if (mat == Baldosa)
                c = blendTo(c, 238, 244, 252, .62f); // Aceras y plazas nevadas.
            else if (mat == Asfalto)
                c = blendTo(c, 176, 190, 212, .3f);
            else if ((mat == Mate || mat == Pintura) && v.ny > 100 && v.p.y > 2.2f)
                c = blendTo(c, 244, 249, 255, .9f); // Nieve en tejados, toldos y copas.
            else if ((mat == Mate || mat == Pintura) && g > r + 22 && g > b + 22)
                c = blendTo(c, 226, 242, 240, .6f); // Árboles y setos escarchados.
            else if (mat == Mate && r > 200 && g > 150 && b < 175 && r - b > 70 && v.p.y < .2f)
                c = blendTo(c, 240, 247, 255, .85f); // Arena de la orilla.
            else if (mat != Luz && mat != Texto && mat != Linea)
                c = blendTo(c, 205, 224, 255, .1f);
            v.color = c;
        }
}
void Island::surroundings() {
    auto& m = tile({}, -1);
    m.ground({0, -1.28f, 0}, 1250, 1250, sea, Mar);
    m.box({0, -1.556f, 0}, {360, 3, 360}, 0xdbac7f, Mate, .71f);
    m.ground({0, -.015f, 0}, 359.84f, 359.84f, sand, Arena);
    for (int i = 0; i < 38; i++) {
        float a = i * TAU / 38, dist = rng.range(333, 397), h = rng.range(39, 118);
        V3 p = at(fwd(a) * dist, -9);
        Color base = i % 3 == 0 ? 0x4797aa : 0x5c94bd;
        m.rod(p, p + V3{rng.range(-18, 18), h, rng.range(-19, 19)}, rng.range(68, 124), rng.range(6, 29),
              base, 8, Lejano);
        if (i % 4 == 0)
            m.ball(at(fwd(a) * (dist - 74), 0), {71, h * .337f, 63}, 0x56b69a, 9, 5, Lejano);
    }
    for (int i = 0; i < 39; i++) {
        float a = TAU * i / 39;
        V3 p = at(fwd(a) * rng.range(218, 330), rng.range(51, 146));
        float w = rng.range(1, 2.1f);
        for (int j = -2; j < 3; j++) {
            float s = w * (1 - .18f * std::abs(j));
            m.ball(p + at(fwd(a).right() * (w * j * 12)) + Y * (s * 3),
                   {16 * s, rng.range(6, 12) * s, 14 * s}, 0xfffefa, 9, 6, Nube);
        }
    }
    for (int i = 0; i < 4; i++) {
        auto base = Pose{}.yaw(i * PI * .5f);
        m.pose = base;
        m.box({0, -.31f, -179.63f}, {359.9f, 1.23f, .69f}, 0xe7d9bb);
        for (int j = -18; j < 18; j++) {
            float x = j * 10.f + 5;
            m.box({x, .523f, -179.54f}, {10, .167f, .211f}, paint);
            m.box({x, .946f, -179.54f}, {10, .167f, .231f}, paint);
            for (float q : {-5.f, 0.f})
                m.box({x + q, .622f, -179.54f}, {.258f, 1.077f, .322f}, j % 3 ? post : 0x27acc2);
            if (j % 3 == 0) {
                auto p = base.moved({x, -1.17f, -rng.range(204, 258)}).yaw(rng.range(-2, 2));
                m.pose = p;
                m.belt({-.294f, 2.849f, 7, 0, 1.29f}, {1.081f, 4.27f, 9.3f, 0, 1.86f}, walls[(j + 18) % 8],
                       Mate);
                m.cylinder({0, 6, 0}, .142f, 11.02f, post);
                m.tri({.145f, 2, 0}, {4.92f, 2, 0}, {.145f, 11, 0}, paint);
                m.tri({-.145f, 2, 0}, {-3.57f, 2, 0}, {-.145f, 9.8f, 0}, j % 2 ? redPaint : yellow);
                m.pose = base;
            }
        }
    }
    m.pose = {};
}
void Island::crossing(Mesh& m, V p, float a) {
    auto keep = m.pose;
    m.pose = Pose{at(p)}.yaw(a);
    for (int j = 0; j < 12; j++) {
        m.ground({(j - 5.5f) * 1.12f, .048f, 8.36f}, .576f, 1.836f, paint, Linea);
    }
    m.ground({3.57f, .049f, 10.36f}, 5.71f, .283f, paint, Linea);
    m.pose = keep;
}
void Island::streets() {
    // Calzada continua bajo las manzanas. Las esquinas achaflanadas permiten giros amplios.
    auto& base = tile({}, -1);
    base.ground({0, 0, 0}, 314.6f, 314.6f, tar, Asfalto);
    for (int j = 0; j < 6; j++) {
        auto& m = tile({0, j * 60.f - 150}, 198);
        for (int i = 0; i < 6; i++) {
            V p{i * 60.f - 150, j * 60.f - 150};
            if (i == 1 && j == 4)
                continue;
            for (int k = 0; k < 4; k++) {
                float a = k * PI * .5f;
                V target = p - fwd(a) * 60;
                if (fabsf(target.x) > 151 || fabsf(target.z) > 151) {
                    m.pose = Pose{at(p)}.yaw(a);
                    m.ground({0, .046f, 6.707f}, 14.19f, .17f, curb, Linea);
                    if ((i + j + k) % 2 == 0) {
                        for (int s : {-1, 1}) {
                            m.ground({s * 3.747f, .044f, 13.191f}, .15f, 8, curb, Linea);
                        }
                    }
                    continue;
                }
                bool entry = onCircuit((p + target) * .5f);
                if (!entry)
                    crossing(m, p, a);
                if (k >= 2 || entry)
                    continue;
                m.pose = Pose{at(p)}.yaw(a);
                for (float s : {-1.f, 1.f}) {
                    m.ground({s * 6.69f, .038f, 30}, .137f, 45.43f, curb, Linea);
                    for (int t = 0; t < 14; t++)
                        m.ground({s * 7, .04f, 10.5f + t * 3}, .302f, 2.979f, t % 2 ? 0xf8e8bd : 0xb0bec9,
                                 Linea);
                }
                for (int t = 0; t < 8; t++) {
                    m.ground({0, .04f, 12.5f + t * 5}, .219f, 2.743f, yellow, Linea);
                }
            }
        }
        m.pose = {};
    }
}
void Island::tree(Mesh& m, V p, float h, int type) {
    if (!town.clear(p, .93f))
        return;
    int first = int(m.indices.size());
    town.pole(p, h * .054f, h);
    Pose keep = m.pose;
    m.pose = Pose{at(p, .056f)};
    if (type == 0) {
        palm(m, h, rng.range(0, TAU));
    } else {
        m.rod({}, Y * (h * .646f), h * .059f, h * .032f, 0x96583c, 7, Mate, false, .71f);
        Color col = crowns[rng.pick(type == 3 ? 6 : 5)];
        if (type == 2) {
            for (int i = 0; i < 3; i++)
                m.rod(Y * (h * (.22f + .198f * i)), Y * (h * (.63f + .207f * i)), (.24f - i * .036f) * h,
                      .054f, tint(col, .87f + i * .091f), 8, Mate, true, .75f);
        } else {
            float k = rng.range(.277f, .365f) * h;
            m.ball(Y * (h * .711f), {k, h * .367f, k}, col, 8, 5);
            if (type == 3)
                m.ball(V3{k * .59f, h * .574f, k * .32f}, {k * .774f, k * .787f, k * .7f}, tint(col, .92f), 7,
                       4);
        }
    }
    float radius = h * (type == 0 ? .516f : .373f);
    m.cover(first, at(p, h * .667f), {radius, h * .487f, radius});
    m.pose = keep;
}
void Island::hedge(Mesh& m, V p, float w, float l) {
    town.rect(p, w, l, 1.035f);
    m.roundBox(at(p, .579f), {w, 1, l}, .28f, 0x3db758, Mate, .608f);
    m.roundBox(at(p, 1.079f), {w - .158f, .314f, l - .158f}, .28f, 0x91d343);
}
void Island::lamp(Mesh& m, V p, float rot) {
    if (!town.clear(p, .91f))
        return;
    int first = int(m.indices.size());
    town.pole(p, .198f, 5.6f);
    Pose keep = m.pose;
    m.pose = Pose{at(p)}.yaw(rot);
    m.cylinder({0, .429f, 0}, .231f, .752f, post, 6);
    m.rod({0, .7f, 0}, {0, 5.675f, 0}, .119f, .079f, post, 7);
    m.rod({0, 5.587f, 0}, {0, 6.117f, .67f}, .085f, .088f, post, 6);
    m.box({0, 6.122f, 1.063f}, {.41f, .194f, 1.05f}, post);
    m.box({0, 6.021f, 1.065f}, {.367f, .068f, .924f}, 0xffffcb, Luz);
    m.box({.548f, 4.016f, 0}, {.933f, 1.777f, .044f}, 0xff7159);
    m.pose = m.pose.moved({.546f, 4.273f, .046f}).scaled(.349f);
    star(m, 1);
    m.cover(first, at(p, 3.669f), {.856f, 2.788f, .856f});
    m.pose = keep;
}
void Island::bench(Mesh& m, V p, float a) {
    Pose keep = m.pose;
    m.pose = Pose{at(p, .119f)}.yaw(a);
    for (float side : {-1.f, 1.f}) {
        m.box({side * .9f, .22f, 0}, {.134f, .435f, .648f}, post);
        m.box({side * .9f, .73f, -.351f}, {.097f, .756f, .113f}, post);
    }
    for (int i = 0; i < 3; i++) {
        m.box({0, .497f, .252f * (i - 1)}, {2.47f, .152f, .224f}, 0xdf8245);
        m.box({0, .697f + i * .211f, -.287f}, {2.47f, .178f, .111f}, 0xf59855);
    }
    town.rect(p, fabsf(cosf(a)) > .5f ? 2.45f : .81f, fabsf(cosf(a)) > .5f ? .81f : 2.45f, 1.3f);
    m.pose = keep;
}
void Island::facade(Mesh& m, V center, float w, float l, int floors, int style, int kind) {
    const char* names[] = {"HELADOS", "CINE",  "TALLER",   "CAFÉ", "HOTEL",  "MÚSICA",
                           "FRUTA",   "PIZZA", "JUGUETES", "PAN",  "LIBROS", "MUSEO"};
    float height = 4.8f + floors * 3.481f;
    bool tower = kind == 4 || kind == 11;
    Color wall = walls[style % 8], accent = accents[style % 8];
    if (tower)
        wall = blend(wall, paint, .297f);
    town.rect(center, w, l, height + .52f);
    Pose keep = m.pose, base{at(center)};
    m.pose = base;
    m.box({0, height * .5f, 0}, {w, height, l}, wall, Mate, .83f, false);
    m.box({0, .435f, 0}, {w + .19f, .81f, l + .19f}, 0xa8a3a0, Mate, .65f);
    m.box({0, 4.413f, 0}, {w + .489f, .36f, l + .489f}, paint);
    m.box({0, height, 0}, {w + .641f, .453f, l + .641f}, paint);
    m.box({0, height + .378f, 0}, {w + .371f, .33f, l + .371f}, accent);
    m.box({0, height + .542f, 0}, {w - 1.11f, .115f, l - 1.1f}, 0x9eaec3);
    m.box({-w * .182f, height + 1.653f, -l * .221f}, {w * .332f, 2.214f, l * .252f}, paint, Mate, .791f);
    if (floors > 3) {
        m.cylinder({-w * .182f, height + 4, -l * .221f}, .097f, 5.595f, post, 6);
        m.ball({-w * .182f, height + 6.84f, -l * .221f}, {.258f, .258f, .258f}, 0xff4653, 6, 3, Luz);
    }
    for (int dir = 0; dir < 4; dir++) {
        float width = dir % 2 ? l : w;
        float depth = dir % 2 ? w : l;
        Pose side = base.yaw(dir * PI * .5f).moved({0, 0, depth * .5f});
        m.pose = side;
        int n = (int)std::max(2.f, roundf(width / (tower ? 3.96f : 3.34f)));
        float step = (width - .943f) / n;
        for (int i = 0; i < n; i++) {
            float x = step * (i - (n - 1) * .5f);
            float ww = step * (tower ? .924f : .652f);
            for (int j = 0; j < floors; j++) {
                float elev = 6.301f + 3.48f * j;
                Color window = (rng.pick(8) == 0) ? 0x477497 : 0x32688c;
                if (!tower) {
                    m.face({x, elev, .041f}, ww + .309f, 2.49f, paint);
                    m.face({x, elev, .067f}, ww, 2.207f, window, Cristal);
                    m.face({x, elev, .092f}, .105f, 2.227f, 0xcdedf6);
                    if ((kind == 0 || kind == 3 || kind == 9) && j % 2 == 0) {
                        m.box({x, elev - 1.184f, .254f}, {ww + .395f, .184f, .673f}, paint);
                        m.face({x, elev - .726f, .584f}, ww + .328f, .741f, accent);
                        m.face({x, elev - .362f, .611f}, ww + .353f, .098f, paint);
                    }
                } else {
                    m.face({x, elev, .059f}, ww, 2.759f, window, Cristal);
                    m.face({x, elev + .613f, .082f}, ww, .09f, paint);
                    m.face({x, elev - 1.515f, .041f}, step, .147f, accent);
                }
            }
        }
        m.face({0, 2.104f, .147f}, width - 1.272f, 3.664f, paint);
        m.face({0, 1.947f, .173f}, width - 1.689f, 2.833f, 0x236085, Cristal);
        int pieces = std::max(3, (int)(width / 2.132f));
        for (int j = 0; j < pieces; j++) {
            float x = (width - 1.689f) * (j / float(pieces) - .5f);
            m.face({x, 1.972f, .204f}, .105f, 2.87f, paint);
        }
        m.box({0, 1.743f, .198f}, {2.614f, 3.381f, .171f}, accent);
        m.face({0, 1.695f, .292f}, 2.264f, 3.079f, 0x174368, Cristal);
        m.face({0, 1.715f, .313f}, .081f, 3.133f, paint);
        m.face({0, 1.536f, .332f}, .468f, .124f, paint);
        int first = int(m.indices.size());
        if (tower || kind == 1 || kind == 2) {
            m.box({0, 3.995f, .663f}, {width - .498f, .932f, 1.531f}, accent);
            m.face({0, 4.372f, 1.454f}, width - .682f, .091f, yellow, Luz);
            m.label({0, 3.962f, 1.481f}, names[kind], .546f, width - 1.935f, paint);
            if (kind == 1) {
                for (int s : {-1, 1})
                    for (int j = 0; j < 4; j++)
                        m.face({s * (width * .5f - .832f - j * .613f), 3.955f, 1.46f}, .245f, .245f, yellow,
                               Luz);
            }
        } else {
            int count = (int)(width * .61f) * 2 + 1;
            float size = (width - .819f) / count;
            for (int k = 0; k < count; k++) {
                float x = (k - count * .5f) * size;
                Color co = k % 2 == 0 ? accent : paint;
                m.quad({x, 3.53f, 1.555f}, {x + size, 3.53f, 1.555f}, {x + size, 4.176f, .016f},
                       {x, 4.176f, .016f}, co);
                m.face({x + size * .5f, 3.362f, 1.555f}, size, .352f, co);
            }
            float sign = std::min(width - 1.149f, 8.448f);
            m.box({0, 4.855f, .372f}, {sign, 1.282f, .3f}, accent);
            m.label({0, 4.87f, .549f}, names[kind], .813f, sign - .76f, white);
        }
        m.cover(first, side({0, 4.19f, .81f}),
                dir % 2 ? V3{.81f, 1.31f, width * .5f} : V3{width * .5f, 1.31f, .81f});
    }
    if (tower || kind == 1) {
        m.pose = base;
        m.box({0, height + 2.035f, l * .5f - .364f}, {w - .438f, 3.002f, .52f}, accent);
        m.label({0, height + 2.089f, l * .5f - .068f}, names[kind], 1.908f, w - 1.31f, paint);
        m.pose = base.yaw(PI);
        m.label({0, height + 2.089f, -l * .5f + .662f}, names[kind], 1.908f, w - 1.31f, paint);
    }
    m.pose = keep;
}
void Island::home(Mesh& m, V center, float a, int style) {
    Pose keep = m.pose;
    m.pose = Pose{at(center)}.yaw(a);
    Color wall = walls[style % 8], roof = accents[style % 8];
    bool swap = fabsf(sinf(a)) > .5f;
    town.rect(center, swap ? 12.4f : 14.45f, swap ? 14.45f : 12.4f, 10);
    m.box({0, 3.09f, 0}, {14.45f, 6.18f, 12.4f}, wall, Mate, .824f);
    m.box({0, .647f, 0}, {14.63f, 1.272f, 12.58f}, paint, Mate, .91f);
    for (float side : {-1.f, 1.f}) {
        float x = side * 8.15f, z = 7.21f;
        m.quad({x, 6.08f, z * side}, {x, 6.08f, -z * side}, {0, 10.031f, -z * side}, {0, 10.031f, z * side},
               roof);
        m.tri({-7.259f * side, 6.01f, 6.193f * side}, {7.259f * side, 6.01f, 6.193f * side},
              {0, 10.014f, 6.193f * side}, wall);
        m.box({x, 6, 0}, {.182f, .298f, 14.428f}, paint);
    }
    m.box({3.394f, 9.015f, -2.671f}, {1.415f, 3.269f, 1.516f}, paint);
    m.box({3.394f, 10.665f, -2.671f}, {1.711f, .51f, 1.825f}, roof);
    Pose base = m.pose;
    for (int dir = 0; dir < 4; dir++) {
        m.pose = base.yaw(dir * PI * .5f).moved({0, 0, dir % 2 ? 7.24f : 6.221f});
        for (float s : {-1.f, 1.f}) {
            m.face({s * 4, 3.487f, .03f}, 2.846f, 2.881f, paint);
            m.face({s * 4, 3.487f, .065f}, 2.506f, 2.56f, 0x3f79a6, Cristal);
            m.face({s * 4, 3.487f, .081f}, 2.581f, .109f, paint);
            m.face({s * 4, 3.487f, .101f}, .143f, 2.571f, paint);
            m.box({s * 4, 2.014f, .1f}, {3.256f, .256f, .53f}, roof);
        }
        if (dir == 0) {
            m.box({0, 1.931f, 0}, {2.689f, 3.819f, .325f}, roof);
            m.face({0, 2.635f, .185f}, 1.98f, 1.275f, 0x336282, Cristal);
            m.box({0, 4.018f, .66f}, {3.975f, .275f, 1.813f}, paint);
            m.ball({.861f, 1.468f, .201f}, {.153f, .153f, .153f}, yellow, 6, 4);
        }
    }
    m.pose = keep;
}
void Island::umbrella(Mesh& m, V p, Color col) {
    if (!town.clear(p, 1.1f))
        return;
    int first = int(m.indices.size());
    town.pole(p, .134f, 3.4f);
    m.cylinder(at(p, 1.653f), .078f, 3.41f, paint, 6);
    for (int i = 0; i < 10; i++) {
        auto a = at(p + fwd(i * TAU / 10) * 2.16f, 2.441f),
             b = at(p + fwd((i + 1) * TAU / 10) * 2.16f, 2.441f);
        Color c = i % 2 ? paint : col;
        m.tri(b, a, at(p, 3.467f), c);
        m.tri(a, b, (a + b) * .5f - Y * .396f, c);
    }
    m.cover(first, at(p, 2.251f), {2.154f, 1.302f, 2.154f});
}
void Island::tower(Mesh& m, V p) {
    town.pole(p, 5.1f, 29);
    for (int i = 0; i < 5; i++) {
        m.rod(at(p, i * 4.183f), at(p, (i + 1) * 4.183f), 5.18f - .513f * i, 5.18f - .513f * (i + 1),
              i % 2 ? redPaint : paint, 14);
    }
    m.cylinder(at(p, 21.13f), 3.481f, .47f, post, 16);
    m.cylinder(at(p, 23.01f), 2.33f, 3.447f, 0xffdb50, 16, Luz);
    for (int i = 0; i < 10; i++)
        m.cylinder(at(p + fwd(i * TAU / 10) * 2.353f, 23.01f), .111f, 3.464f, post, 6);
    m.rod(at(p, 24.749f), at(p, 27.935f), 3.24f, .273f, redPaint, 16);
    m.cylinder(at(p, 28.614f), .128f, 1.934f, post);
    m.face(at(p + V{1.221f, 0}, 29.253f), 2.49f, 1.245f, yellow);
}
void Island::fair(Mesh& m) {
    auto keep = m.pose;
    m.pose = Pose{at(ferris)}.yaw(wheelYaw);
    m.roundBox({0, .566f, 0}, {22, 1, 11.67f}, 1, 0xc45ad4);
    m.roundBox({0, 1.173f, 0}, {22.417f, .35f, 11.98f}, 1, paint);
    for (float side : {-1.f, 1.f})
        for (float front : {-1.f, 1.f}) {
            m.rod({side * 9, 1, front * 4.516f}, {0, 18.55f, front * 1.686f}, .711f, .463f, 0x208bec, 10);
        }
    // Tres círculos contiguos para la base girada.
    for (int i = -1; i <= 1; i++)
        town.pole(m.pose({7.f * i, 0, 0}).flat(), 6.48f, 3.825f);
    m.pose = keep;
    for (int j : {-1, 1})
        for (int i = 0; i < 2; i++) {
            V p{60 + j * 15.f, 60 + i * 25.f - 12.5f};
            if (!town.clear(p, 2))
                continue;
            umbrella(m, p, i ? 0x18b7cd : 0xff4a4b);
        }
    for (float z : {42.f, 78.f}) {
        for (float x : {43.f, 77.f})
            tree(m, {x, z}, 8.4f, 0);
        hedge(m, {52, z}, 5.6f, 1.665f);
        hedge(m, {67, z}, 7.8f, 1.665f);
    }
    for (int i = 0; i < 2; i++) {
        V p{40.5f + 39 * i, 60};
        bench(m, p, i ? PI / 2 : -PI / 2);
    }
    Pose q = Pose{at({42.9f, 72.853f}, 0)}.yaw(PI * .5f);
    m.pose = q;
    for (float s : {-1.f, 1.f}) {
        m.cylinder({5.5f * s, 3.14f, 0}, .216f, 6.41f, 0xff6752);
        town.pole(q({5.5f * s, 0, 0}).flat(), .27f, 6.44f);
    }
    m.box({0, 6.11f, 0}, {12, 1.8f, .457f}, 0xff6253);
    m.label({0, 6.11f, .26f}, "FERIA", 1.197f, 9.614f, white);
    m.pose = keep;
}
void Island::plaza(Mesh& m) {
    town.pole({}, 7.19f, 3.49f);
    m.cylinder({0, .49f, 0}, 7.19f, .835f, paint, 32);
    m.cylinder({0, .94f, 0}, 6.756f, .125f, pool, 32, Luz);
    m.cylinder({0, 1.874f, 0}, 1.031f, 2.135f, paint, 12);
    m.rod({0, 2.451f, 0}, {0, 3.189f, 0}, 1.038f, 3.013f, paint, 14);
    m.cylinder({0, 3.22f, 0}, 2.89f, .139f, pool, 14, Luz);
    m.rod({0, 3.22f, 0}, {0, 6.52f, 0}, .462f, .117f, 0x8deffe, 9, Luz);
    for (int i = 0; i < 8; i++) {
        auto v = fwd(i * PI * .25f);
        for (int j = 0; j < 7; j++) {
            auto arc = [&](int n) {
                float t = n / 7.f;
                return at(v * (2.93f + 2.18f * t), 3.22f - .13f * t - 2.22f * t * t);
            };
            m.rod(arc(j), arc(j + 1), .124f, .126f, 0x89f7ff, 5, Luz, false);
        }
        bench(m, v * 17, i * PI * .25f);
        tree(m, fwd(i * PI * .25f + .295f) * 19, rng.range(6, 10), i % 2 ? 0 : 3);
    }
}
void Island::garden(Mesh& m, V p, int type) {
    m.roundBox(at(p, .115f), {38.23f, .093f, 38.23f}, 4.252f, grass, Hierba);
    m.ground(at(p, .176f), 5.31f, 38.44f, paving, Baldosa);
    m.ground(at(p, .18f), 38.37f, 5.08f, paving, Baldosa);
    if (type == 2)
        tower(m, p + V{10, -8});
    else if (type == 1) {
        // Parque de juegos
        V q = p + V{10, -9};
        m.cylinder(at(q, .163f), 7.4f, .061f, sand, 20, Arena);
        for (int i : {-1, 1})
            for (int j : {-1, 1})
                m.cylinder(at(q + V{i * 1.625f, j * 1.6f}, 2.329f), .149f, 4.458f, yellow, 7);
        m.box(at(q, 2.071f), {3.937f, .341f, 3.967f}, 0xff7252);
        m.rod(at(q, 4.558f), at(q, 6.523f), 3.558f, .166f, redPaint, 8);
        m.quad(at(q + V{-.951f, 6.005f}, .266f), at(q + V{.951f, 6.005f}, .266f),
               at(q + V{.951f, 1.893f}, 2.26f), at(q + V{-.951f, 1.893f}, 2.26f), 0x2989f9);
        for (int i : {-1, 1})
            m.rod(at(q + V{i * .979f, 6.005f}, .377f), at(q + V{i * .979f, 1.893f}, 2.34f), .21f, .21f,
                  0x51c4ff, 6);
        town.rect(q, 4, 4, 6);
        town.rect(q + V{0, 4}, 2, 4, 2);
    } else {
        m.cylinder(at(p + V{-10, -10}, .266f), 6.635f, .278f, paint, 16);
        m.cylinder(at(p + V{-10, -10}, .405f), 6.337f, .149f, pool, 16, Luz);
        town.pole(p + V{-10, -10}, 6.62f, 1);
    }
    for (int i = -1; i <= 1; i += 2) {
        bench(m, p + V{i * 4.f, i * 7.f}, i > 0 ? PI / 2 : -PI / 2);
        for (int j : {-1, 1}) {
            for (int k = 0; k < 4; k++) {
                V q = p + V{i * rng.range(6, 17), j * rng.range(6, 17)};
                if ((q - V{116, 109}).len() < 4)
                    continue;
                if (town.clear(q, 2.609f))
                    tree(m, q, rng.range(3.887f, 8.666f), type == 2 ? 0 : 1 + rng.pick(3));
            }
        }
        hedge(m, p + V{i * 12.f, 18}, 9, 1.421f);
    }
}
void Island::block(int ix, int iz) {
    V center{ix * 60.f, iz * 60.f};
    auto& m = tile(center, 36);
    m.roundBox(at(center, .005f), {45.7f, .216f, 45.7f}, 2.822f, curb);
    m.roundBox(at(center, .089f), {45.21f, .069f, 45.21f}, 2.617f, paving, Baldosa);
    for (int i = 0; i < 4; i++) {
        auto base = Pose{at(center)}.yaw(i * .5f * PI);
        m.pose = base;
        m.ground({0, .133f, 21.69f}, 39.08f, .167f, 0xd4c0a3);
    }
    m.pose = {};
    if (ix == 1 && iz == 1)
        fair(m);
    else if (ix == 0 && iz == 0)
        plaza(m);
    else if (ix == 2 && iz == 2)
        garden(m, center, 2);
    else if (ix == 1 && iz == 2)
        garden(m, center, 1);
    else if ((ix == -2 && iz == -1) || (ix == 1 && iz == -2))
        garden(m, center, 0);
    else if ((ix == -1 && iz == -2) || (ix == 2 && iz == 1) || (ix == -2 && iz == 0) ||
             (ix == 0 && iz == 2)) {
        m.ground(at(center, .145f), 37.319f, 38.1f, grass, Hierba);
        m.ground(at(center, .166f), 5.86f, 38.105f, paving, Baldosa);
        m.ground(at(center, .166f), 37.345f, 5.77f, paving, Baldosa);
        for (int i : {-1, 1})
            for (int j : {-1, 1}) {
                home(m, center + V{i * 10.267f, j * 10.119f}, j == 1 ? 0 : PI, rng.pick(8));
                hedge(m, center + V{i * 14.524f, j * 18.147f}, 5.517f, 1.197f);
            }
    } else {
        bool high = (iz <= 0 && abs(ix) <= 1);
        for (int i : {-1, 1})
            for (int j : {-1, 1}) {
                int kind = rng.pick(12), s = rng.pick(8), floors = high ? 3 + rng.pick(6) : 1 + rng.pick(3);
                if (ix == 0 && iz == 1 && i == 1) {
                    kind = j == 1 ? 0 : 3;
                    s = j == 1 ? 3 : 0;
                    floors = j == 1 ? 2 : 3;
                }
                if (ix == 1 && iz == 0 && j == 1) {
                    kind = i == -1 ? 1 : 4;
                    s = i == -1 ? 4 : 2;
                }
                if (ix == 0 && iz == -1 && j == 1) {
                    kind = 4;
                    s = i == 1 ? 7 : 4;
                    floors = i == 1 ? 11 : 7;
                }
                facade(m, center + V{i * 10.312f, j * 10.481f}, rng.range(14.44f, 16.0f),
                       rng.range(13, 15.77f), floors, s, kind);
            }
    }
    for (int i = 0; i < 4; i++) {
        auto base = Pose{at(center)}.yaw(i * .5f * PI);
        V lampPos = base({-12.417f, 0, 21.34f}).flat(), treePos = base({9.11f, 0, 20.44f}).flat();
        if ((ix + iz + i) % 2 == 0 || ix == 1)
            lamp(m, lampPos, i * PI * .5f);
        tree(m, treePos, rng.range(5.916f, 8.788f), iz > 0 || ix == 2 ? 0 : 1 + rng.pick(2));
        if ((i + ix + iz) % 3 == 0)
            tree(m, base({-4.427f, 0, 20.44f}).flat(), rng.range(5, 7.815f), 0);
    }
}
void Island::circuit() {
    auto& m = tile(track, 76);
    m.ground(at(track, .079f), 105.88f, 105.88f, grass, Hierba);
    constexpr int n = 16, seg = 2 * n;
    auto edge = [](int i, float r, float y) {
        int side = (i / seg) % 4;
        int j = i % seg;
        V a = fwd(side * PI * .5f), b = a.right();
        V p = j < n ? a * (20 + r) + b * (-20 + 40.f * j / n)
                    : (a + b) * 20 + fwd((side + (j - n) / float(n)) * PI * .5f) * r;
        return at(track + p, y);
    };
    for (int k = 0; k < 4; k++) {
        m.pose = Pose{at(track)}.yaw(k * PI * .5f);
        m.ground({0, .087f, 49}, 14.19f, 9.98f, tar, Asfalto);
        for (float s : {-1.f, 1.f}) {
            m.ground({s * 6.817f, .097f, 50}, .152f, 6.51f, paint, Linea);
            m.ground({s * 24.67f, .097f, 49.8f}, 9.9f, 3.911f, paving, Baldosa);
        }
        m.pose = {};
    }
    for (int i = 0; i < seg * 4; i++) {
        auto strip = [&](float a, float b, float y, Color c, Material mat) {
            m.quad(edge(i, a, y), edge(i + 1, a, y), edge(i + 1, b, y), edge(i, b, y), c, mat);
        };
        strip(12, 28, .102f, tar, Asfalto);
        for (int s : {-1, 1}) {
            if (s == 1 && abs(i % seg - 8) <= 3)
                continue;
            float k = 20 + s * 7.79f;
            strip(k - .571f, k + .571f, .129f, i % 2 ? paint : redPaint, Linea);
            strip(k - .833f * s - .082f, k - .833f * s + .082f, .141f, paint, Linea);
        }
        if (i % 2 == 0)
            strip(19.888f, 20.112f, .149f, yellow, Linea);
    }
    for (int j = 0; j < 20; j++)
        for (int i = 0; i < 3; i++)
            m.ground({-108.88f + i * .72f, .157f, 43.16f + .722f * j}, .723f, .724f,
                     (i + j) % 2 ? paint : ink, Linea);
    for (float s : {-1.f, 1.f}) {
        V p{-108.126f, 50 + s * 9.161f};
        town.rect(p, 1.66f, 1.301f, 8.48f);
        m.box(at(p, 4.14f), {1.38f, 8.281f, 1.31f}, 0x2868d1);
        m.box(at(p, 1.03f), {1.653f, 2.035f, 1.55f}, yellow);
        m.box(at(p, 5.451f), {1.46f, 1.812f, 1.406f}, redPaint);
    }
    m.box({-108.126f, 8.061f, 50}, {1.664f, 2.78f, 20.069f}, 0x2868d1);
    for (float s : {1.f, -1.f}) {
        m.pose = Pose{{-108.126f, 8.06f, 50}}.yaw(s * PI * .5f);
        m.label({0, 0, .892f}, "TURBO", 1.877f, 9.115f, white);
        for (int i = 0; i < 5; i++)
            for (int j = 0; j < 4; j++)
                for (int k : {-1, 1})
                    m.face({(6.11f + i * .666f) * k, (j - 1.5f) * .662f, .881f}, .667f, .667f,
                           (i + j) % 2 ? white : ink);
        m.pose = {};
    }
    for (int i = 0; i < 4; i++) {
        auto base = Pose{at(track)}.yaw(i * PI * .5f);
        for (int j = 0; j < 4; j++) {
            tree(m, base({47 - j * 3.f, 0, 45 + j * 1.915f}).flat(), rng.range(5, 9), j % 2 ? 0 : 3);
        }
        V p = base({0, 0, 27}).flat();
        if (i % 2)
            hedge(m, p, 1.613f, 24);
        else
            hedge(m, p, 24, 1.613f);
        for (int j = -4; j <= 4; j++) {
            auto t = base({j * 3.771f, 0, 23}).flat();
            umbrella(m, t, j % 2 ? redPaint : 0x237dfd);
        }
    }
    for (int i : {-1, 1})
        for (int j : {-1, 1})
            tree(m, track + V{18.f * i, 18.f * j}, 7.505f, 0);
    m.cylinder(at(track, .098f), 11.921f, .065f, sand, 28, Arena);
    m.cylinder(at(track, .53f), 5.133f, .873f, 0x2d98c4, 24);
    m.cylinder(at(track, 1.054f), 4.829f, .297f, paint, 24);
    town.pole(track, 5.1f, 1.29f);
}
void Island::stunts() {
    for (auto& r : ramps) {
        auto& m = tile(r.p, 14);
        m.pose = Pose{at(r.p, .03f)}.yaw(r.alongX ? PI * .5f : 0);
        const float w = rampWidth - .4f, l = rampLength, h = rampTop;
        for (float s : {-1.f, 1.f}) {
            // Cara inclinada con flechas hacia la cresta y un zócalo lateral.
            m.quad({-w, 0, s * l}, {w, 0, s * l}, {w, h, 0}, {-w, h, 0}, 0xff8a1f, Pintura);
            for (int k = -2; k <= 2; k++) {
                float x = k * 2.5f;
                V3 tip{x, h * .78f + .03f, s * l * .22f}, a{x - .9f, h * .32f + .03f, s * l * .68f},
                    b{x + .9f, h * .32f + .03f, s * l * .68f};
                m.tri(a, b, tip, paint, Linea);
            }
            m.tri({s * w, 0, -l}, {s * w, 0, l}, {s * w, h, 0}, 0xd2691a);
            m.quad({-w, .02f, s * (l + .5f)}, {w, .02f, s * (l + .5f)}, {w, .02f, s * l}, {-w, .02f, s * l},
                   yellow, Linea);
        }
        m.box({0, h + .02f, 0}, {2 * w, .08f, .22f}, paint);
        m.pose = {};
    }
}
void Island::beach() {
    for (int i = 0; i < 4; i++) {
        auto base = Pose{}.yaw(i * PI * .5f);
        auto& m = tile(base({0, 0, 166}).flat(), 185);
        m.pose = base;
        m.ground({0, .036f, 159.4f}, 322.805f, 4.511f, paving, Baldosa);
        m.ground({0, .041f, 157.52f}, 315.118f, .526f, curb, Linea);
        m.ground({0, .042f, 160.51f}, 322.805f, .21f, curb, Linea);
        m.ground({0, .047f, 158.244f}, 314.18f, .155f, 0x42c7b1, Linea);
        m.pose = {};
        for (int k = -5; k <= 5; k++) {
            float x = k * 30.f;
            if (k % 2 == 0) {
                tree(m, base({x, 0, 162.925f}).flat(), rng.range(6, 10), 0);
                tree(m, base({x - 8, 0, 173.82f}).flat(), rng.range(6, 10), 0);
                tree(m, base({x - 14, 0, 166.63f}).flat(), rng.range(5, 8), 0);
                if (k % 4 == 0)
                    bench(m, base({x + 7, 0, 162.29f}).flat(), PI * .5f * i);
            } else {
                for (int l = 0; l < 3; l++) {
                    Color c = walls[rng.pick(8)];
                    float a = x + 8.57f - l * 7.114f;
                    umbrella(m, base({a, 0, 174.414f}).flat(), c);
                    m.pose = base;
                    m.ground({a + 1.052f, .025f, 172.911f}, 1.578f, 3.376f, c);
                    for (float z : {-1.f, 1.f})
                        m.ground({a + 1.052f, .038f, 172.911f + z * 1.258f}, 1.581f, .181f, paint);
                    m.pose = {};
                }
            }
        }
        auto corner = base({169, 0, 169}).flat();
        if (i == 2)
            tower(m, corner);
        else
            tree(m, corner, 10, 0);
    }
}
} // namespace isla
