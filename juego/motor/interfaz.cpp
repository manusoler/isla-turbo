#include "juego.h"
#include <cstdio>

namespace isla {
namespace {
constexpr Color navy = 0x102541, edge = 0x0b1c34, blue = 0x127cea, cyan = 0x3ee5ef, lemon = 0xffdc32,
                orange = 0xff841b, green = 0x12d59a, slate = 0x26456d, ice = 0xe6f8ff;
struct Paint {
    Game& g;
    Canvas& out;
    Screen s;
    float cx, cy;
    Paint(Game& source)
        : g(source), out(source.ui), s(source.screen), cx((s.L + s.R) * .5f), cy((s.T + s.B) * .5f) {}
    void hot(Act a, float x, float y, float w, float h) {
        g.buttons.push_back({a, {x, y}, {w * .5f, h * .5f}});
    }
    Pixel point(V p, Color c, int a = 255, float u = -1, float v = -1) {
        return {p.x, p.z, pack(c, a), u, v};
    }
    void tri(Pixel a, Pixel b, Pixel c) {
        out.points.push_back(a);
        out.points.push_back(b);
        out.points.push_back(c);
    }
    void tri(V a, V b, V c, Color col, int alpha = 255) {
        tri(point(a, col, alpha), point(b, col, alpha), point(c, col, alpha));
    }
    void quad(Pixel a, Pixel b, Pixel c, Pixel d) {
        tri(a, b, c);
        tri(a, c, d);
    }
    void rect(float x, float y, float w, float h, Color c, int alpha = 255) {
        float l = x - w * .5f, t = y - h * .5f, r = x + w * .5f, b = y + h * .5f;
        quad(point({l, t}, c, alpha), point({r, t}, c, alpha), point({r, b}, c, alpha),
             point({l, b}, c, alpha));
    }
    void gradient(float x, float y, float w, float h, Color c, int a, int b, bool horizontal = false) {
        float l = x - w * .5f, t = y - h * .5f, r = x + w * .5f, d = y + h * .5f;
        quad(point({l, t}, c, a), point({r, t}, c, horizontal ? b : a), point({r, d}, c, b),
             point({l, d}, c, horizontal ? a : b));
    }
    void disk(float x, float y, float r, Color c, int alpha = 255, int n = 0) {
        if (!n)
            n = std::clamp(int(r * .58f + 13), 12, 72);
        Pixel o = point({x, y}, c, alpha), prev = point({x + r, y}, c, alpha);
        for (int i = 1; i <= n; i++) {
            float a = TAU * i / n;
            auto next = point({x + cosf(a) * r, y + sinf(a) * r}, c, alpha);
            tri(o, prev, next);
            prev = next;
        }
    }
    void arc(float x, float y, float r, float w, float start, float end, Color c, int alpha = 255,
             int n = 30) {
        V p{x, y}, u = fwd(start);
        for (int i = 1; i <= n; i++) {
            V v = fwd(mix(start, end, float(i) / n));
            quad(point(p + u * (r - w * .5f), c, alpha), point(p + v * (r - w * .5f), c, alpha),
                 point(p + v * (r + w * .5f), c, alpha), point(p + u * (r + w * .5f), c, alpha));
            u = v;
        }
    }
    void line(V a, V b, float w, Color c, int alpha = 255, bool caps = true) {
        V v = (b - a).unit().right() * (w * .5f);
        quad(point(a + v, c, alpha), point(b + v, c, alpha), point(b - v, c, alpha), point(a - v, c, alpha));
        if (caps) {
            disk(a.x, a.z, w * .5f, c, alpha, 12);
            disk(b.x, b.z, w * .5f, c, alpha, 12);
        }
    }
    void round(float x, float y, float w, float h, float r, Color c, int alpha = 255, Color below = 0) {
        r = std::min({w * .5f, h * .5f, r});
        if (!below)
            below = c;
        auto pix = [&](V a) {
            return point(a, c == below ? c : blend(c, below, sat((a.z - y) / h + .5f)), alpha);
        };
        auto center = pix({x, y});
        int n = std::clamp(int(r * .28f + 4), 4, 16);
        auto prev = pix({x - w * .5f + r, y - h * .5f});
        for (int j = 0; j < 4; j++) {
            V origin{x + (j == 0 || j == 1 ? 1 : -1) * (w * .5f - r),
                     y + (j == 1 || j == 2 ? 1 : -1) * (h * .5f - r)};
            for (int i = 0; i <= n; i++) {
                V a = origin + fwd((j + float(i) / n) * PI * .5f) * r;
                auto next = pix(a);
                tri(center, prev, next);
                prev = next;
            }
        }
    }
    void sprite(const Glyph& gl, float x, float y, float w, float h, Color c, Color bottom, int alpha = 255,
                float tilt = 0) {
        float u = gl.x / 2048.f, v = gl.y / 1024.f, r = (gl.x + gl.w) / 2048.f, b = (gl.y + gl.h) / 1024.f;
        quad(point({x + tilt, y}, c, alpha, u, v), point({x + w + tilt, y}, c, alpha, r, v),
             point({x + w, y + h}, bottom, alpha, r, b), point({x, y + h}, bottom, alpha, u, b));
    }
    float width(const char* txt, float size) {
        float total = 0;
        while (*txt)
            total += glyph[letter(txt)].adv;
        return total * size / 72.f;
    }
    void text(float x, float y, const char* txt, float size, Color c, float maxW = 2000, int alpha = 255,
              float align = .5f) {
        float w = width(txt, size);
        if (w <= 0)
            return;
        size *= std::min(1.f, maxW / w);
        float k = size / 72.f;
        x -= std::min(maxW, w) * align;
        y += size * .361f;
        while (*txt) {
            auto& gl = glyph[letter(txt)];
            sprite(gl, x + gl.l * k, y + gl.t * k, gl.w * k, gl.h * k, c, c, alpha);
            x += gl.adv * k;
        }
    }
    void star2(float x, float y, float radius, Color color, float rot = 0) {
        for (int j = 0; j < 10; j++) {
            auto point = [&](int i) {
                return V{x, y} + fwd(rot + i * TAU / 10) * (radius * (i % 2 ? .542f : 1));
            };
            tri({x, y}, point(j), point(j + 1), color);
        }
    }
    void arrow(float x, float y, float angle, float size, Color color, float weight = .34f) {
        V top = V{x, y} + fwd(angle) * (size * .45f), b = fwd(angle).right() * (size * .782f),
          end = top - fwd(angle) * (size * .811f);
        line(end - b, top, size * weight, color);
        line(end + b, top, size * weight, color);
    }
    void navigation(float x, float y, float angle, float r, Color c) {
        V p{x, y}, d = fwd(angle), l = d.right();
        V a = p + d * r, b = p - d * (r * .727f);
        tri(a, b - l * (.731f * r), p - d * (r * .415f), c);
        tri(a, b + l * (.731f * r), p - d * (r * .415f), c);
    }
    void check(float x, float y, float r, Color c) {
        line({x - .56f * r, y - .014f * r}, {x - .121f * r, y + r * .427f}, r * .258f, c);
        line({x - .121f * r, y + r * .427f}, {x + r * .601f, y - r * .411f}, r * .258f, c);
    }
    void icon(Act act, float x, float y, float r, Color color = white, Color bg = navy);
    void circleButton(Act a, float x, float y, float r, bool dark = true);
    void pill(Act a, float x, float y, float w, float h, const char* label, Color bg, Color bottom, Color fg,
              bool symbol = true, float size = 32);
    void minimap(float x, float y, float width, bool full);
    void logo(float x, float y, float size);
    void monster(float x, float y, float r, int type);
    void portrait(int i, float x, float y, float side);
    void lock(float x, float y, float r, Color color, Color bg);
    void huntHud();
    void medal(float x, float y, float r, int level);
    void gem(float x, float y, float r, Color c);
    void trialBar();
    void coin(float x, float y, float r);
    void shop();
    void games();
    void result();
    void missions();
    void wardrobe();
    void home();
    void garage();
    void play();
    void pause();
    void map();
    void finish();
};
void Paint::icon(Act act, float x, float y, float r, Color color, Color bg) {
    auto pt = [&](float a, float b) { return V{x + a * r, y + b * r}; };
    auto ln = [&](float a, float b, float c, float d, float k) { line(pt(a, b), pt(c, d), r * k, color); };
    auto box = [&](float a, float b, float w, float h, float corner, Color c) {
        round(x + a * r, y + b * r, w * r, h * r, corner * r, c);
    };
    switch (act) {
        case Act::SeekLaser:
            box(-.165f, -.187f, 1.492f, .632f, .169f, color);
            box(.771f, -.209f, .423f, .488f, .088f, color);
            ln(-.315f, .042f, -.526f, .68f, .44f);
            box(-.248f, -.592f, .541f, .226f, .078f, color);
            box(-.199f, -.204f, .828f, .159f, .067f, bg);
            break;
        case Act::SeekSword:
            ln(-.772f, .771f, .653f, -.666f, .266f);
            ln(-.711f, .029f, -.033f, .719f, .213f);
            tri(pt(.414f, -.889f), pt(.89f, -.892f), pt(.899f, -.412f), color);
            ln(-.149f, .157f, .671f, -.657f, .414f);
            ln(-.128f, .131f, .63f, -.636f, .08f);
            break;
        case Act::Wardrobe:
        case Act::OutfitsTab:
            if (act == Act::OutfitsTab && g.outfits) {
                icon(Act::Garage, x, y, r, color, bg);
                break;
            }
            disk(x, y - .391f * r, .393f * r, color);
            box(0, .492f, 1.523f, .717f, .336f, color);
            break;
        case Act::Wear:
            if (g.unlocked(g.outfitIndex)) {
                check(x, y, r, color);
                break;
            }
            lock(x, y, r, color, bg);
            break;
        case Act::MapTab:
            if (g.hunt.map)
                star2(x, y, r, orange);
            else
                monster(x, y, r, 1);
            break;
        case Act::Home:
            tri(pt(-.92f, -.062f), pt(0, -.911f), pt(.92f, -.062f), color);
            box(0, .248f, 1.336f, 1.077f, .137f, color);
            box(0, .515f, .42f, .62f, .063f, bg);
            break;
        case Act::Play:
            tri(pt(-.527f, -.79f), pt(.824f, 0), pt(-.527f, .79f), color);
            break;
        case Act::Pause:
            for (float i : {-1.f, 1.f})
                box(i * .365f, 0, .457f, 1.479f, .114f, color);
            break;
        case Act::Back:
            ln(-.589f, -.589f, .589f, .589f, .263f);
            ln(.589f, -.589f, -.589f, .589f, .263f);
            break;
        case Act::Map:
            for (int i = -1; i <= 1; i++)
                box(i * .621f, i == 0 ? -.112f : .112f, .515f, 1.396f, .059f, color);
            break;
        case Act::Cam:
            box(0, .086f, 1.847f, 1.233f, .205f, color);
            box(0, -.496f, .867f, .488f, .128f, color);
            disk(x, y + .077f * r, r * .469f, bg);
            disk(x, y + .077f * r, r * .287f, color);
            break;
        case Act::Sound:
            box(-.576f, 0, .555f, .788f, .062f, color);
            tri(pt(-.777f, 0), pt(.047f, -.818f), pt(.047f, .818f), color);
            box(-.38f, 0, .583f, .79f, .064f, color);
            if (g.save.sound) {
                for (float t : {.421f, .806f})
                    arc(x, y, r * t, r * .149f, .707f, 2.434f, color, 255, 17);
            } else {
                ln(.312f, -.286f, .888f, .286f, .163f);
                ln(.888f, -.286f, .312f, .286f, .163f);
            }
            break;
        case Act::Door:
            if (!g.walking) {
                disk(x + .111f * r, y - .758f * r, .242f * r, color);
                ln(.035f, -.36f, -.126f, .173f, .288f);
                ln(-.127f, .174f, .207f, .426f, .19f);
                ln(.207f, .426f, .292f, .839f, .19f);
                ln(-.135f, .124f, -.332f, .584f, .185f);
                ln(-.332f, .584f, -.701f, .814f, .185f);
                ln(.016f, -.276f, .353f, .076f, .165f);
                ln(.353f, .076f, .677f, .118f, .165f);
                ln(-.056f, -.316f, -.475f, -.186f, .158f);
                ln(-.475f, -.186f, -.634f, .128f, .158f);
                break;
            }
            [[fallthrough]];
        case Act::Traffic:
        case Act::Garage:
            box(0, .259f, 1.927f, .798f, .226f, color);
            box(0, -.195f, 1.453f, .976f, .345f, color);
            box(0, -.294f, 1.081f, .433f, .123f, bg);
            for (float i : {-1.f, 1.f}) {
                box(i * .638f, .631f, .355f, .512f, .107f, color);
                disk(x + i * .595f * r, y + .269f * r, r * .151f, bg);
            }
            break;
        case Act::Speed:
            arc(x, y + .218f * r, .791f * r, .213f * r, -1.991f, 1.991f, color);
            disk(x, y + .218f * r, .196f * r, color);
            ln(0, .229f, g.save.fast ? .443f : -.321f, -.181f, .171f);
            break;
        case Act::Games:
            box(0, -.3f, 1.12f, 1.02f, .34f, color);
            arc(x - .6f * r, y - .38f * r, .3f * r, .15f * r, PI, TAU, color, 255, 10);
            arc(x + .6f * r, y - .38f * r, .3f * r, .15f * r, 0, PI, color, 255, 10);
            box(0, .42f, .24f, .5f, .05f, color);
            box(0, .76f, .92f, .22f, .09f, color);
            break;
        case Act::Shop:
            disk(x, y, r, color);
            disk(x, y, r * .72f, bg);
            star2(x, y, r * .5f, color);
            break;
        case Act::Ferry:
            // Barco: casco, cabina y chimenea.
            tri(pt(-1.05f, .1f), pt(1.05f, .1f), pt(.7f, .75f), color);
            tri(pt(-1.05f, .1f), pt(.7f, .75f), pt(-.7f, .75f), color);
            box(-.1f, -.25f, .95f, .5f, .1f, color);
            box(.15f, -.75f, .26f, .5f, .06f, color);
            break;
        case Act::Race:
            // Bandera a cuadros.
            ln(-.72f, -.9f, -.72f, .95f, .16f);
            for (int k = 0; k < 6; k++)
                box(-.38f + (k % 3) * .46f, -.62f + (k / 3) * .46f, .46f, .46f, .02f, (k + k / 3) % 2 ? bg : color);
            break;
        case Act::Taxi:
            // Coche de frente con el cartel en el techo.
            box(0, -.72f, .5f, .3f, .08f, color);
            box(0, -.28f, 1.1f, .62f, .2f, color);
            box(0, .28f, 1.7f, .7f, .2f, color);
            box(0, -.26f, .8f, .34f, .1f, bg);
            for (int i : {-1, 1}) {
                box(i * .6f, .78f, .34f, .36f, .1f, color);
                disk(x + i * .55f * r, y + .28f * r, r * .13f, bg);
            }
            break;
        case Act::Boss:
            // Corona.
            tri(pt(-.95f, .55f), pt(-.95f, -.55f), pt(-.4f, .1f), color);
            tri(pt(.95f, .55f), pt(.95f, -.55f), pt(.4f, .1f), color);
            tri(pt(-.45f, .55f), pt(0, -.8f), pt(.45f, .55f), color);
            box(0, .5f, 1.9f, .5f, .1f, color);
            for (int i = -1; i <= 1; i++)
                disk(x + i * .95f * r, y - (i ? .6f : .86f) * r, r * .15f, color);
            break;
        case Act::ReturnToRoad:
        case Act::Another:
        case Act::Retry:
        case Act::Replay:
            arc(x, y, .668f * r, .232f * r, -1.18f, 4.562f, color);
            tri(pt(-.941f, -.92f), pt(-.379f, -.024f), pt(-1.159f, -.089f), color);
            break;
        case Act::Horn:
            disk(x - .681f * r, y + .21f * r, .307f * r, color);
            box(-.269f, .185f, .558f, .196f, .061f, color);
            tri(pt(-.367f, .161f), pt(.47f, -.423f), pt(.47f, .679f), color);
            ln(.465f, -.442f, .465f, .69f, .144f);
            ln(.72f, -.238f, .924f, -.416f, .145f);
            ln(.782f, .12f, 1.046f, .079f, .14f);
            ln(.706f, .445f, .924f, .568f, .132f);
            break;
        case Act::QuitTrack:
            ln(-.799f, .638f, -.125f, -.682f, .182f);
            ln(.799f, .638f, .125f, -.682f, .182f);
            ln(0, .282f, 0, .57f, .158f);
            ln(0, -.317f, 0, -.194f, .127f);
            break;
        case Act::Track:
            ln(-.666f, -.823f, -.666f, .867f, .163f);
            box(.105f, -.299f, 1.424f, 1.053f, .036f, color);
            for (int j = 0; j < 3; j++)
                for (int i = 0; i < 4; i++)
                    if ((i + j) % 2 == 0)
                        rect(x + (.355f * i - .424f) * r, y + (.347f * j - .646f) * r, .359f * r, .356f * r,
                             bg);
            break;
        case Act::Left:
        case Act::CarPrev:
            arrow(x - r * .054f, y, -PI * .5f, r * .956f, color, .466f);
            break;
        case Act::Right:
        case Act::CarNext:
            arrow(x + r * .054f, y, PI * .5f, r * .956f, color, .466f);
            break;
        case Act::Go:
        case Act::Brake:
            arrow(x, y, act == Act::Go ? 0 : PI, r * .95f, color, .379f);
            break;
        default:
            break;
    }
}
void Paint::circleButton(Act a, float x, float y, float r, bool dark) {
    bool pressed = g.down(a);
    hot(a, x, y, 2 * r + 16, 2 * r + 17);
    Color color = dark ? navy : white, bg = dark ? white : navy;
    if (pressed) {
        r *= .927f;
        color = blue;
        bg = white;
        y += 3;
    }
    disk(x, y + 5, r + 1, edge, 113);
    disk(x, y, r + 1, white, 211);
    disk(x, y, r - 2, color, dark ? 229 : 255);
    icon(a, x, y, r * .605f, bg, color);
}
void Paint::pill(Act a, float x, float y, float w, float h, const char* label, Color bg, Color bottom,
                 Color fg, bool symbol, float size) {
    hot(a, x, y, w + 6, h + 9);
    bool active = g.down(a);
    float rad = h * .407f;
    if (active)
        y += 4;
    round(x, y + (active ? 3 : 9), w + 4, h + 1, rad, edge, 100);
    round(x, y + (active ? 1 : 6), w, h, rad, tint(bottom, .745f));
    round(x, y, w, h, rad, bg, 255, bottom);
    if (fg == navy)
        round(x, y - h * .413f, w - h * .63f, h * .058f, h * .03f, white, 101);
    float max = w - (symbol ? h * .969f : w * .16f);
    float tw = std::min(max, width(label, size));
    if (symbol)
        icon(a, x - tw * .5f - h * .106f, y, h * .295f, fg, bottom);
    text(x + (symbol ? h * .296f : 0), y - 1, label, size, fg, max);
}
void Paint::logo(float x, float y, float size) {
    float scale = size / 745.f, tilt = 40.f * scale;
    // Bandera a cuadros y trazos de velocidad, detrás del rótulo.
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            float side = 32 * scale;
            float xx = x + (131.f + 32 * i - 6 * j) * scale,
                  yy = y + (-146.f + 32 * j + 4 * sinf(i * 2.f)) * scale;
            auto c = (i + j) % 2 == 0 ? white : navy;
            quad(point({xx, yy}, c), point({xx + side, yy}, c), point({xx + side - 6 * scale, yy + side}, c),
                 point({xx - 6 * scale, yy + side}, c));
        }
    for (int j = 0; j < 3; j++) {
        float w = 136.f - j * 21.f;
        round(x - (253 - j * 16) * scale, y - (82 - j * 39) * scale, w * scale, 22 * scale, 10 * scale,
              j ? lemon : white);
    }
    for (int layer = 0; layer < 4; layer++)
        for (int i = 0; i < 2; i++) {
            auto gl = title[i + (layer == 3 ? 2 : 0)];
            float k = scale * (i == 0 ? .837f : 1.04f);
            float w = k * gl.w, h = k * gl.h;
            float yy = y + (i == 0 ? -160.f : -24.f) * scale;
            float xx = x - w * .5f + (i == 0 ? -49 : -17) * scale;
            Color top = layer == 3 ? (i == 0 ? white : 0xfff879) : layer == 1 ? 0x1686c5 : edge;
            Color lo = layer == 3 ? (i == 0 ? 0xcff4ff : 0xff9406) : top;
            float step = layer == 0 ? 24 : layer == 1 ? 16 : 0;
            sprite(gl, xx - step * .246f * scale, yy + step * scale, w, h, top, lo, 255, tilt);
        }
    star2(x + 288 * scale, y - 137 * scale, 55 * scale, edge, .319f);
    star2(x + 288 * scale, y - 137 * scale, 44 * scale, lemon, .319f);
    star2(x + 282 * scale, y - 146 * scale, 13 * scale, white, .319f);
}
void Paint::home() {
    float w = s.R - s.L;
    float x = s.L + std::min(w * .254f, 450.f);
    float y = cy;
    gradient(s.w * .315f, cy, s.w * .63f, s.h, 0x093369, 105, 0, true);
    logo(x, y - 142, std::min(w * .438f, 714.f));
    pill(Act::Play, x, y + 107, 345, 99, "Jugar", 0xffed57, 0xffb819, navy, true, 54);
    pill(Act::Garage, x - 158, y + 224, 150, 74, "Garaje", white, 0xd4f1ff, navy, true, 25);
    pill(Act::Wardrobe, x, y + 224, 150, 74, "Trajes", white, 0xd4f1ff, navy, true, 25);
    pill(Act::Games, x + 158, y + 224, 150, 74, "Retos", 0xffed57, 0xffb819, navy, true, 25);
    circleButton(Act::Sound, s.R - 68, s.T + 62, 39);
}
void Paint::garage() {
    gradient(cx, s.T + 87, s.w, 190, edge, 94, 0);
    gradient(cx, s.B - 131, s.w, 277, edge, 0, 131);
    round(cx, s.T + 64, 312, 71, 35, navy, 217);
    text(cx, s.T + 63, g.outfits ? "Vestuario" : "Garaje", 43, white, 268);
    pill(Act::OutfitsTab, s.L + 134, s.T + 66, 199, 70, g.outfits ? "Coches" : "Trajes", white, ice, navy,
         true, 29);
    circleButton(Act::Back, s.R - 65, s.T + 65, 39);
    if (!g.outfits)
        pill(Act::Shop, s.L + 134, s.T + 152, 199, 66, "Tienda", 0xffed57, 0xffbb1a, navy, true, 28);
    if (g.outfits) {
        wardrobe();
        return;
    }
    float d = std::min(486.f, (s.R - s.L) * .387f);
    circleButton(Act::CarPrev, cx - d, cy - 26, 55, false);
    circleButton(Act::CarNext, cx + d, cy - 26, 55, false);
    float y = s.B - 88;
    round(cx, y + 5, 566, 98, 50, edge, 132);
    round(cx, y, 566, 98, 50, navy, 242);
    for (int i = 0; i < NPAINT; i++) {
        float x = cx + (i - (NPAINT - 1) * .5f) * 66;
        bool selected = i == g.save.color, open = g.paintUnlocked(i);
        if (selected)
            disk(x, y, 32, white);
        float r = selected ? 28 : 26;
        if (i == rainbowPaint) {
            // Seis gajos de colores para la pintura que cambia sola.
            for (int k = 0; k < 6; k++)
                tri({x, y}, V{x, y} + fwd(k * TAU / 6) * r, V{x, y} + fwd((k + 1) * TAU / 6) * r,
                    rainbow(k / 6.f), open ? 255 : 120);
        } else
            disk(x, y, r, paints[i], open ? 255 : 120);
        if (!open) {
            disk(x, y, 15, navy, 235);
            lock(x, y, 10, white, navy);
        } else if (selected)
            check(x, y, 24, i == rainbowPaint ? navy : white);
        hot(Act(int(Act::Color0) + i), x, y, 64, 95);
    }
    if (g.hintTime > 0) {
        float w = width(g.hint.c_str(), 25) + 56;
        round(cx, y - 84, w, 52, 24, navy, 240);
        text(cx, y - 85, g.hint.c_str(), 25, lemon, w - 30);
    }
    float tx = std::min((s.R - s.L) * .367f, 463.f);
    round(cx - tx, y, 205, 61, 29, navy, 220);
    text(cx - tx, y, cars[g.save.type], 31, white, 175);
    pill(Act::Back, cx + tx, y, 199, 74, "Listo", 0xffed4b, 0xffb611, navy, false, 35);
}
void Paint::minimap(float x, float y, float w, bool full) {
    float k = w / 398;
    auto project = [&](V p) { return V{x, y} + p * k; };
    auto road = [&](V a, V b) { line(project(a), project(b), k * 13.9f, 0xfef9e2, 255, false); };
    round(x, y + 5, w + 8, w + 8, w * .155f, edge, 110);
    round(x, y, w + 7, w + 7, w * .145f, white);
    round(x, y, w, w, w * .146f, 0x1e99be);
    round(x, y, w * .943f, w * .943f, w * .118f, 0x60d6e1);
    round(x, y, w * .905f, w * .905f, w * .097f, 0xffda8c);
    round(x, y, w * .827f, w * .827f, w * .085f, 0x63c48a);
    for (int i = 0; i < 6; i++) {
        float a = i * 60.f - 150;
        road({-156, a}, {156, a});
        road({a, -156}, {a, 156});
    }
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++) {
            if ((i <= 1 && j >= 3) || (i == 2 && j == 2) || (i >= 3 && j >= 3) || (i == 0 && j == 1) ||
                (i == 3 && j == 0))
                continue;
            V p = project({60.f * i - 120, 60.f * j - 120});
            round(p.x, p.z, k * 39, k * 39, k * 5, 0xeb9c72);
            if (full)
                for (int a : {-1, 1})
                    for (int b : {-1, 1})
                        round(p.x + 9.75f * a * k, p.z + 9.75f * b * k, 15 * k, 15 * k, 2.4f * k, 0xffc299);
        }
    V t = project(track);
    round(t.x, t.z, 105 * k, 105 * k, 3 * k, 0x52bf89);
    round(t.x, t.z, 94 * k, 94 * k, 27 * k, navy);
    round(t.x, t.z, 67 * k, 67 * k, 13 * k, 0x63c48a);
    disk(x, y, k * 11, 0x2189cc);
    V f = project(ferris);
    disk(f.x, f.z, k * 13, 0xff7648);
    disk(f.x, f.z, k * 8, white);
    disk(f.x, f.z, k * 5, lemon);
    if (full) {
        icon(Act::Track, t.x, t.z, k * 13, navy, white);
        if (g.hunt.map && g.adventure()) {
            for (auto& e : g.hunt.enemies)
                if (e.alive()) {
                    V p = project(e.p);
                    bool highlight = g.hunt.guide == e.type;
                    disk(p.x, p.z, highlight ? 9 : 6.7f, highlight ? white : navy);
                    disk(p.x, p.z, highlight ? 6.6f : 4.9f, monsterColor[e.type]);
                }
            for (auto& d : pickups)
                if (!g.save.quest.has(d.item)) {
                    bool laser = d.item == Weapon::Laser;
                    V q = project(d.p);
                    Color c = laser ? aqua : violet;
                    disk(q.x, q.z, 17, c);
                    disk(q.x, q.z, 14.5f, navy);
                    icon(laser ? Act::SeekLaser : Act::SeekSword, q.x, q.z, 10.6f, c);
                }
        }
        if (!g.hunt.map)
            for (int j = 0; j < Nstars; j++) {
                if (g.save.stars & (1u << j))
                    continue;
                V p = project(prizes[j]);
                star2(p.x, p.z, k * 11.7f, 0x8e5c15);
                star2(p.x, p.z, k * 8.6f, lemon);
            }
    }
    if (!full && g.adventure()) {
        Goal dest = g.goal();
        if (dest.valid()) {
            V p = project(dest.p);
            Color c = dest.kind == 3 ? aqua : dest.kind == 4 ? violet : monsterColor[dest.kind];
            disk(p.x, p.z, 8, navy);
            disk(p.x, p.z, 5.25f, c);
        }
    }
    if (g.lap >= 0) {
        V q = project(g.lap == NCHECK ? V{-108.1f, 50} : checks[g.lap]);
        disk(q.x, q.z, full ? 13 : 7, white);
        disk(q.x, q.z, full ? 9 : 5, blue);
    }
    if (full && !g.hunt.map)
        for (int i = 0; i < chestCount; i++) {
            if (!(g.save.more.chests & (1 << i))) {
                V q = project(g.chestSpots[i]);
                round(q.x, q.z, 22, 17, 4, navy);
                round(q.x, q.z, 17, 12, 3, 0xb06a2c);
                round(q.x, q.z, 5, 12, 1, 0xffc21a);
            }
            if (!(g.save.more.keysTaken & (1 << i))) {
                V q = project(g.keySpots[i]);
                disk(q.x, q.z, 9, navy);
                disk(q.x, q.z - 2, 5, 0xffc21a);
                round(q.x, q.z + 4, 3, 8, 1, 0xffc21a);
            }
        }
    // Rampas en las que aún no se ha saltado.
    for (int i = 0; i < rampCount; i++)
        if (!(g.save.more.jumps & (1 << i))) {
            V q = project(ramps[i].p);
            float r = full ? 11 : 6;
            tri({q.x - r, q.z + r * .7f}, {q.x + r, q.z + r * .7f}, {q.x, q.z - r}, navy);
            tri({q.x - r * .62f, q.z + r * .45f}, {q.x + r * .62f, q.z + r * .45f}, {q.x, q.z - r * .6f}, 0xff8a1f);
        }
    V mark;
    if (g.beacon(mark)) {
        V q = project(mark);
        Color c = g.trial.kind == Event::Taxi && g.trial.aboard ? 0x4dffa6 : lemon;
        disk(q.x, q.z, full ? 14 : 8, navy);
        disk(q.x, q.z, full ? 10 : 5.5f, c);
    }
    if (g.racing())
        for (auto& rival : g.trial.rivals) {
            V q = project(rival.p);
            disk(q.x, q.z, full ? 9 : 5, navy);
            disk(q.x, q.z, full ? 6 : 3.4f, 0xff5ab0);
        }
    if (g.walking) {
        V q = project(g.car);
        disk(q.x, q.z, full ? 16 : 7, navy);
        if (full)
            icon(Act::Garage, q.x, q.z, 12, white, navy);
    }
    V p = project(g.location());
    float r = full ? 19 : 14;
    navigation(p.x, p.z, g.camYaw, r + 5, navy);
    navigation(p.x, p.z, g.camYaw, r + 2, white);
    navigation(p.x, p.z, g.camYaw, r, 0xff382c);
}
#include "interfaz_misiones.h"
static string tiempo(int tick) {
    char label[32];
    std::snprintf(label, sizeof(label), "%d:%02d,%02d", tick / 6000, tick / 100 % 60, tick % 100);
    return label;
}
#include "interfaz_retos.h"
void Paint::play() {
    float x = s.L + 111, y = s.T + 110;
    minimap(x, y, 158, false);
    hot(Act::Map, x, y, 185, 185);
    char str[45];
    std::snprintf(str, sizeof(str), "%d / %d", g.stars(), Nstars);
    round(x, y + 98, 147, 51, 24, navy, 225);
    star2(x - 43, y + 98, 21 + g.pop * 12, orange, -.131f);
    star2(x - 43, y + 97, 18 + g.pop * 12, lemon, -.131f);
    text(x + 16, y + 98, str, 26, white, 88);
    std::snprintf(str, sizeof(str), "%d", g.save.more.coins);
    round(x + 138, y + 98, 112, 51, 24, navy, 225);
    coin(x + 108, y + 98, 15 + g.coinPop * 9);
    text(x + 152, y + 98, str, 24, g.coinPop > 0 ? lemon : white, 60);
    circleButton(Act::Pause, s.R - 69, s.T + 68, 42);
    circleButton(Act::Cam, s.R - 172, s.T + 68, 39);
    if (g.lap >= 0) {
        round(cx, s.T + 61, 327, 68, 31, navy, 228);
        if (g.racing()) {
            // Carrera: vuelta y puesto en lugar de puertas y cronómetro.
            int place = g.racePlace();
            std::snprintf(str, sizeof(str), "Vuelta %d/%d", std::min(g.trial.done + 1, raceLaps), raceLaps);
            icon(Act::Race, cx - 122, s.T + 61, 20, white, navy);
            text(cx - 36, s.T + 61, str, 26, cyan, 128);
            line({cx + 40, s.T + 42}, {cx + 40, s.T + 80}, 2, white, 88, false);
            std::snprintf(str, sizeof(str), "%d.º", place);
            text(cx + 98, s.T + 61, str, 36, place == 1 ? lemon : white, 90);
        } else {
            std::snprintf(str, sizeof(str), "%d / %d", g.lap, NCHECK);
            icon(Act::Track, cx - 122, s.T + 61, 22, white, navy);
            text(cx - 52, s.T + 61, str, 29, cyan, 89);
            line({cx + 9, s.T + 42}, {cx + 9, s.T + 80}, 2, white, 88, false);
            text(cx + 84, s.T + 61, tiempo(int(g.lapTime * 100)).c_str(), 29, white, 119);
        }
        V target = g.lap < NCHECK ? checks[g.lap] : V{-108.1f, 50};
        float a = (target - g.location()).dir() - g.camYaw;
        disk(cx, s.T + 131, 31, navy, 204);
        navigation(cx, s.T + 131, a, 22, lemon);
        if (g.gateFx > 0) {
            float d = 1 - g.gateFx / .359f;
            arc(cx, s.T + 131, 33 + 21 * d, 4, 0, TAU, cyan, int(251 * (1 - d)));
        }
        // Tiempo del fantasma: la siguiente medalla o, con el oro ganado, tu récord.
        int rival = g.medal();
        if (!g.racing()) {
            round(cx + 121, s.T + 131, 150, 46, 22, navy, 204);
            if (rival < 3)
                medal(cx + 72, s.T + 134, 15, rival + 1);
            else
                star2(cx + 72, s.T + 131, 14, cyan);
            text(cx + 137, s.T + 131, tiempo(g.ghostTicks()).c_str(), 22, white, 92);
        } else if (g.trial.rest > 0) {
            // Semáforo de salida.
            int n = std::max(1, int(ceilf(g.trial.rest)));
            float beat = g.trial.rest - floorf(g.trial.rest);
            disk(cx, cy - 40, 92 + 14 * beat, navy, 225);
            std::snprintf(str, sizeof(str), "%d", n);
            text(cx, cy - 40, str, 110, lemon, 150);
        } else if (g.trial.clock < 1) {
            disk(cx, cy - 40, 104, 0x0f9e62, int(230 * (1 - g.trial.clock)));
            text(cx, cy - 40, "¡YA!", 74, white, 180, int(255 * (1 - g.trial.clock)));
        }
    }
    if (!g.walking) {
        for (int i = 0; i < 2; i++) {
            Act a = i ? Act::Right : Act::Left;
            bool press = g.down(a);
            float bx = s.L + 113 + i * 159, by = s.B - 117 + (press ? 5 : 0);
            hot(a, bx, by, 158, 196);
            round(bx, by + 7, 143, 134, 41, edge, 125);
            round(bx, by, 143, 134, 41, white, 202);
            round(bx, by, 136, 127, 38, press ? 0x1584ec : 0x264668, 244, press ? 0x0d68da : navy);
            icon(a, bx, by - 1, 39);
        }
        circleButton(Act::Horn, s.L + 108, s.B - 265, 47);
        for (int i = 0; i < 2; i++) {
            Act a = i ? Act::Go : Act::Brake;
            bool press = g.down(a);
            float h = i ? 176 : 135, w = i ? 146 : 127;
            float bx = s.R - (i ? 112 : 271), by = s.B - (i ? 138 : 117) + (press ? 6 : 0);
            hot(a, bx, by, w + 17, h + 34);
            Color top = i ? 0x31efac : 0xff7857, low = i ? 0x00b782 : 0xed3d47;
            if (press) {
                top = low;
                low = tint(low, .85f);
            }
            round(bx, by + (press ? 5 : 10), w + 3, h, 42, edge, 124);
            round(bx, by + (press ? 3 : 7), w, h, 42, tint(low, .689f));
            round(bx, by, w, h, 42, white, 244);
            round(bx, by, w - 7, h - 7, 39, top, 255, low);
            round(bx, by - h * .427f, w * .572f, 4, 2, white, 128);
            if (i) {
                icon(a, bx, by - 31, 39, white);
                icon(a, bx, by - 2, 39, white);
            } else
                icon(a, bx, by - 14, 38, white);
            text(bx, by + (i ? 47 : 32), i ? "GAS" : "FRENO", i ? 26 : 21, white, w - 22);
        }
        pill(Act::Door, s.R - 145, s.B - 304, 196, 76, "Bajar", white, 0xd4f1ff, navy, true, 32);
        round(cx, s.B - 65, 164, 64, 32, navy, 193);
        int kph = int(fabsf(g.speed) * 3.6f + .5f);
        std::snprintf(str, sizeof(str), "%02d", kph);
        text(cx - 29, s.B - 66, str, 41, white, 61);
        text(cx + 34, s.B - 64, g.speed < -.15f ? "ATRÁS" : "km/h", 20, g.speed < -.15f ? lemon : ice, 64);
    } else {
        if (!g.down(Act::Walk))
            g.walkCenter = {s.L + 164, s.B - 157};
        V p = g.walkCenter, k = p + g.walkStick * 74;
        disk(p.x, p.z, 118, edge, 92);
        disk(p.x, p.z, 113, navy, 155);
        arc(p.x, p.z, 110, 4, 0, TAU, white, 214, 56);
        for (int i = 0; i < 4; i++) {
            float a = i * PI * .5f;
            V o = p + fwd(a) * 86;
            arrow(o.x, o.z, a, 13, white, .419f);
        }
        disk(k.x, k.z + 5, 53, navy, 132);
        disk(k.x, k.z, 52, white);
        disk(k.x, k.z, 44, 0x32b5fa);
        bool near = (g.child - g.car).len() < 5.3f;
        if (!g.arena())
            pill(Act::Door, s.R - (g.armed() ? 145 : 169), s.B - (g.armed() ? 303 : 119), g.armed() ? 196 : 251,
             g.armed() ? 76 : 109, near ? "Subir" : "Volver", 0xffed57, 0xffbb1a, navy, true,
             g.armed() ? 31 : 39);
        V o;
        float dist = (g.child - g.car).len();
        bool visible = g.camera.project(at(g.car, 3.151f), o, s) && o.x > s.L + 68 && o.x < s.R - 68 &&
                       o.z > s.T + 95 && o.z < s.B - 259;
        if (g.arena()) {
        } else if (!near && !visible) {
            float a = (g.car - g.child).dir() - g.camYaw;
            round(cx, s.B - 63, 219, 66, 37, navy, 224);
            navigation(cx - 73, s.B - 63, a, 22, lemon);
            icon(Act::Garage, cx - 17, s.B - 63, 22, white, navy);
            std::snprintf(str, sizeof(str), "%d m", int(dist + .5f));
            text(cx + 51, s.B - 63, str, 26, white, 85);
        } else if (visible) {
            float j = 5 * sinf(g.time * 3);
            disk(o.x, o.z + j, 28, navy, 237);
            icon(Act::Garage, o.x, o.z + j, 18, lemon, navy);
            tri({o.x - 11, o.z + 21 + j}, {o.x + 11, o.z + 21 + j}, {o.x, o.z + 41 + j}, navy);
            hot(Act::Door, o.x, o.z + j, 78, 79);
        }
    }
    if (g.trial.kind != Event::None)
        trialBar();
    huntHud();
    if (g.celebration > 0) {
        float y = s.T + 191;
        round(cx, y, 465, 79, 38, navy, 239);
        text(cx, y, "¡Todas las estrellas!", 37, lemon, 401);
    }
    if (g.prizeTime > 0 && g.lap < 0) {
        float ease = smooth(std::min(g.prizeTime, 3.35f - g.prizeTime) / .23f);
        float x = s.R - 147 + 294 * (1 - ease), y = s.T + 226;
        int k = g.prizeOutfit;
        auto entry = outfitList[k];
        round(x, y + 5, 255, 86, 32, edge, 110);
        round(x, y, 255, 86, 32, navy, 246);
        disk(x - 84, y, 35, entry.accent);
        portrait(k, x - 84, y - 2, 70);
        text(x + 34, y - 17, "¡Nuevo traje!", 22, lemon, 151);
        text(x + 34, y + 13, entry.name, 27, white, 147);
    }
}
void Paint::pause() {
    rect(s.w * .5f, s.h * .5f, s.w, s.h, 0x071933, 151);
    float y = cy;
    round(cx, y + 10, 765, 614, 53, edge, 137);
    round(cx, y, 765, 614, 53, 0x1e4368, 255, 0x102741);
    text(cx, y - 241, "Pausa", 54, white);
    circleButton(Act::Home, cx - 314, y - 241, 33);
    circleButton(Act::Back, cx + 314, y - 241, 33);
    pill(Act::Play, cx - 119, y - 129, 381, 93, "Seguir", 0xffee56, 0xffbe18, navy, true, 45);
    pill(Act::Wardrobe, cx + 202, y - 129, 213, 93, "Trajes", white, ice, navy, true, 32);
    if (g.prizeTime > 0) {
        disk(cx + 294, y - 165, 30, lemon);
        portrait(g.prizeOutfit, cx + 294, y - 166, 54);
    }
    pill(Act::Garage, cx - 161, y - 16, 295, 75, "Garaje", white, ice, navy);
    if (g.lap >= 0 || g.trial.kind != Event::None)
        pill(Act::QuitTrack, cx + 161, y - 16, 295, 75, "Paseo libre", white, ice, navy);
    else
        pill(Act::Games, cx + 161, y - 16, 295, 75, "Retos", 0xffee56, 0xffbe18, navy);
    pill(Act::Map, cx - 161, y + 81, 295, 75, "Mapa", white, ice, navy);
    pill(Act::ReturnToRoad, cx + 161, y + 81, 295, 75, "Recolocar", white, ice, navy);
    for (int i = 0; i < 3; i++) {
        float x = cx + (i - 1) * 213.f;
        Act act = i == 0 ? Act::Sound : i == 1 ? Act::Traffic : Act::Speed;
        bool on = i == 0 ? g.save.sound : i == 1 ? g.save.traffic : g.save.fast;
        round(x, y + 210, 197, 107, 27, on ? 0x14586a : slate);
        icon(act, x - 39, y + 193, 23, white, on ? 0x14586a : slate);
        round(x + 34, y + 193, 72, 37, 18, on ? green : 0x637b93);
        disk(x + 34 + (on ? 17 : -17), y + 193, 14, white);
        text(x, y + 237, i == 0 ? "Sonido" : i == 1 ? "Tráfico" : "Modo rápido", 25, white, 161);
        hot(act, x, y + 210, 201, 115);
    }
}
void Paint::map() {
    rect(s.w * .5f, s.h * .5f, s.w, s.h, 0x071b36, 197);
    if (g.hunt.map && g.lap < 0) {
        missions();
        circleButton(Act::Back, s.R - 55, s.T + 57, 35);
        return;
    }
    float x = cx - 177;
    minimap(x, cy, 613, true);
    circleButton(Act::Back, s.R - 67, s.T + 68, 39);
    x = cx + 319;
    text(x, cy - 188, islandNames[g.save.more.island], 58, white, 341);
    {
        auto& more = g.save.more;
        char info[60];
        std::snprintf(info, sizeof(info), "Cofres %d/%d   ·   Llaves %d", __builtin_popcount(more.chests), chestCount,
                      more.keys);
        text(x, cy - 146, info, 21, ice, 330);
    }
    if (g.lap < 0)
        pill(Act::MapTab, x, cy + 283, 292, 64, "Misiones", white, ice, navy, true, 29);
    char str[50];
    std::snprintf(str, sizeof(str), "%d de %d", g.stars(), Nstars);
    star2(x - 91, cy - 102, 28, lemon, .23f);
    text(x + 27, cy - 102, str, 36, white, 172);
    if (g.stars() == Nstars) {
        pill(Act::Another, x, cy - 26, 305, 56, "Más estrellas", cyan, 0x68ddec, navy, true, 26);
    } else if (g.save.best) {
        string label = "Récord  " + tiempo(g.save.best);
        text(x, cy - 29, label.c_str(), 29, cyan, 319);
    }
    if (g.lap >= 0 || g.trial.kind != Event::None)
        pill(Act::QuitTrack, x, cy + 63, 308, 83, "Paseo libre", white, ice, navy);
    else if (g.ferryOpen())
        pill(Act::Ferry, x, cy + 63, 308, 83, g.snowy() ? "A Isla Turbo" : "A Isla Nevada", 0x8ff3ff, 0x4fc3f0, navy,
             true, 30);
    else {
        // El ferry se abre con doce estrellas a la vez.
        pill(Act::Ferry, x, cy + 63, 308, 83, "Ferry: 12 estrellas", 0x8094ac, 0x637b93, white, true, 26);
        disk(x + 132, cy + 36, 19, navy);
        lock(x + 132, cy + 36, 11, white, navy);
    }
    if (g.hintTime > 0) {
        float hw = width(g.hint.c_str(), 24) + 50;
        round(x, cy + 1, hw, 50, 24, navy, 245);
        text(x, cy, g.hint.c_str(), 24, lemon, hw - 26);
    }
    pill(Act::Play, x, cy + 183, 308, 90, "Seguir", 0xffeb51, 0xffba12, navy, true, 39);
}
void Paint::finish() {
    rect(s.w * .5f, s.h * .5f, s.w, s.h, 0x081937, 122);
    round(cx, cy + 10, 711, 478, 54, edge, 124);
    round(cx, cy, 711, 478, 54, 0x1c4b77, 255, navy);
    for (int i = -1; i <= 1; i++) {
        float x = cx + i * 104, y = cy - 232 + 23 * abs(i);
        star2(x, y, i ? 55 : 76, orange, i * .221f);
        star2(x, y - 5, i ? 49 : 69, lemon, i * .221f);
    }
    text(cx, cy - 111, "¡Vuelta completa!", 57, white, 589);
    text(cx, cy - 22, tiempo(int(g.lapTime * 100 + .5f)).c_str(), 76, lemon, 524);
    string label = g.firstLap ? "¡Nuevo récord!   ·   Has ganado a Astro"
                   : g.record ? "¡Nuevo récord!"
                              : "Récord  " + tiempo(g.save.best);
    text(cx, cy + 40, label.c_str(), 27, cyan, 589);
    // Medalla conseguida y tiempo que pide la siguiente.
    int m = g.medal();
    string goal = g.medalWon == 3  ? string("¡Medalla de oro y pintura de oro para tu coche!")
                  : g.medalWon > 0 ? "¡Medalla de " + string(g.medalWon == 2 ? "plata" : "bronce") + "!   " +
                                         medalNames[m + 1] + ": menos de " + tiempo(medalTicks[m])
                  : m < 3          ? string(medalNames[m + 1]) + ": menos de " + tiempo(medalTicks[m])
                                   : string("Tienes el oro. ¡Gana a tu fantasma!");
    float tw = std::min(560.f, width(goal.c_str(), 24));
    medal(cx - tw * .5f - 22, cy + 84, 17, m);
    text(cx + 16, cy + 82, goal.c_str(), 24, white, 560);
    pill(Act::QuitTrack, cx - 161, cy + 160, 291, 76, "Paseo libre", white, ice, navy);
    pill(Act::Replay, cx + 161, cy + 160, 291, 76, "Otra vuelta", 0xffeb51, 0xffb813, navy);
}
} // namespace
void Game::interface() {
    buttons.clear();
    ui.points.clear();
    Paint p(*this);
    switch (mode) {
        case Mode::Home:
            p.home();
            break;
        case Mode::Garage:
            p.garage();
            break;
        case Mode::Play:
            p.play();
            break;
        case Mode::Pause:
            p.pause();
            break;
        case Mode::Map:
            p.map();
            break;
        case Mode::Finish:
            p.finish();
            break;
        case Mode::Games:
            p.games();
            break;
        case Mode::Shop:
            p.shop();
            break;
        case Mode::Result:
            p.result();
            break;
    }
}
} // namespace isla
