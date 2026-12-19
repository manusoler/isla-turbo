#include "juego.h"
namespace isla {
constexpr V studio{33.52f, 112};
void Game::view(float dt) {
    camera.aspect = screen.w / screen.h;
    camera.guard = 0;
    camera.offset = 0;
    if (mode == Mode::Home || mode == Mode::Garage || mode == Mode::Shop) {
        bool home = mode == Mode::Home;
        if (!home && outfits) {
            WardrobeLayout layout(screen);
            camera.p = at(studio + V{0, 6.11f}, 2.367f);
            camera.aim = at(studio, 1.17f);
            camera.offset = layout.stage * 2.f / screen.w - 1.f;
            camera.fov = 2 * atanf(.375f * screen.h / 720.f * 578.f / layout.height) / DEG;
            return;
        }
        float offset = home ? std::min(camera.aspect, 2.23f) * 1.084f : 0;
        float zoom = (camera.aspect < 1.6f ? 1.12f : 1.f);
        float ty = save.type == 0 ? 1.414f : 1.55f;
        V focus = studio - V{offset, 0};
        camera.p = at(focus + V{.431f * sinf(time * .174f), (home ? 6.972f : 7.622f) * zoom},
                      (home ? 2.447f : 2.989f) + .078f * cosf(time * .416f));
        camera.aim = at(focus, home ? ty : ty - .483f);
        camera.fov = home ? 43.4f : 45.7f;
        if (mode == Mode::Shop) {
            // El coche a la izquierda y el escaparate a la derecha, como en el vestuario.
            WardrobeLayout layout(screen);
            camera.offset = layout.stage * 2.f / screen.w - 1.f;
            camera.fov = 52;
        }
        return;
    }
    V p = location();
    if (!walking && lookTimer == 0 && !down(Act::Look)) {
        camYaw = lerpAngle(camYaw, yaw, dt <= 0 ? 1 : follow(6.582f, dt));
    }
    float mag = walking ? 0 : fabsf(speed);
    float r = walking ? 6.22f : 8.716f + mag * .094f;
    if (save.overhead)
        r *= walking ? 1.39f : 1.55f;
    float focusY = (walking ? 1.046f : 1.059f) + level(p);
    V dir = fwd(camYaw);
    float tilt = save.overhead ? 1.016f : walking ? .391f : .343f + sat(mag / 18) * .048f;
    // Acercar y elevar la cámara si un edificio corta la línea de visión.
    float required = 0;
    for (int k = 1; k <= 28; k++) {
        float x = r * k / 28.f;
        V q = p - dir * x;
        if (!land.town.clear(q, .275f)) {
            for (int i : land.town.around(q)) {
                auto& b = land.town.items[i];
                if (b.push(q, .275f).len2() <= 0 || b.height <= focusY)
                    continue;
                // Los postes delgados no deberían producir cambios bruscos de cámara.
                if (b.round && b.radius < 1.015f)
                    continue;
                float above = atan2f(b.height + .707f - focusY, std::max(.062f, x - .32f));
                float closer = acosf(sat((x - .378f) / r));
                required = std::max(required, std::min(above, closer));
            }
        }
        if (required > 1.41f)
            break;
    }
    if (walking) {
        V d = car - child;
        float back = -dot(d, dir), side = fabsf(dot(d, dir.right()));
        if (back > .313f && back < 5.55f && side < 2.1f) {
            required =
                std::max(required, atan2f(1.483f, std::max(.101f, back - 1.355f)) * smooth(2.1f - side));
        }
    }
    float target = std::min(1.434f, std::max(required, tilt));
    camTilt = dt <= 0 ? target : mix(camTilt, target, follow(camTilt < target ? 17.42f : 4.65f, dt));
    camTilt = std::max(camTilt, required - .216f);
    V3 focus = at(p, focusY);
    camera.subject = focus;
    camera.guard = walking ? .229f : .287f;
    camera.p = focus + at(dir * (-cosf(camTilt) * r), sinf(camTilt) * r);
    float angle = camTilt - (walking ? .061f : .126f - .06f * smooth((camTilt - .411f) / .46f));
    camera.aim = camera.p + at(dir * (cosf(angle) * r), -sinf(angle) * r);
    if (shake > 0)
        camera.p += Y * (sinf(time * 61) * shake);
    camera.fov = (walking ? 54.5f : 54.21f + mag * .298f) + (camera.aspect < 1.44f ? 4.7f : 0);
}
static void carModel(Mesh& m, Mesh& sh, V pos, float yaw, float height, CarModel model, float roll,
                     float pitch) {
    m.pose = Pose{at(pos, height)}.yaw(yaw).roll(roll).pitch(pitch);
    vehicle(m, model);
    sh.pose = Pose{at(pos + V{.203f, -.187f}, .204f)}.yaw(yaw);
    sh.ground({}, 3.386f, 5.879f, 0x0b1231, Sombra);
    sh.ground({-.038f, .009f, .041f}, 2.754f, 4.981f, 0x0a1224, Sombra);
    sh.pose = {};
    m.pose = {};
}
// Adorno del techo comprado en la tienda. Se dibuja en el espacio del coche.
static void topperModel(Mesh& m, int topper, int type, float time) {
    if (topper) {
        m.pose = m.pose.moved({0, type == 0 ? 1.42f : 1.96f, .25f});
        m.rod({0, -.2f, 0}, {0, .12f, 0}, .04f, .04f, 0x30384c, 5);
        if (topper == 1) {
            m.pose = m.pose.moved({0, .42f, 0}).yaw(time * 2.4f);
            star(m, .34f);
        } else if (topper == 2) {
            m.pose = m.pose.moved({0, .12f, 0}).yaw(time * 1.6f);
            m.tri({.05f, .82f, 0}, {-.24f, .34f, 0}, {.06f, .4f, 0}, 0xffe04a, Luz);
            m.tri({-.05f, 0, 0}, {.24f, .48f, 0}, {-.06f, .42f, 0}, 0xffe04a, Luz);
        } else {
            m.cylinder({0, .2f, 0}, .3f, .14f, 0xffc21a, 12, Oro);
            for (int k = 0; k < 6; k++) {
                V3 u = at(fwd(k * TAU / 6) * .25f, .25f);
                m.rod(u, u + Y * .24f, .09f, 0, 0xffd544, 5, Oro);
                m.ball(u + Y * .24f, {.04f, .04f, .04f}, k % 2 ? 0xff4b6a : aqua, 6, 4, Luz);
            }
        }
    }
    m.pose = {};
}
void Game::decorate() {
    auto& m = mobile;
    // Noria, globos, pájaros y el surtidor del centro.
    if ((camera.p.flat() - ferris).len() < 218) {
        m.pose = Pose{at(ferris, 18.55f)}.yaw(wheelYaw);
        wheelPark(m, time);
    }
    for (int j = 0; j < 3; j++) {
        V p = j == 0 ? V{14, 40} : j == 1 ? V{-121, 100} : V{148, -118};
        m.pose =
            Pose{at(p + V{11 * sinf(time * .05f + j), 13 * sinf(time * .077f - j)}, j == 0 ? 21.f : 34.f)};
        balloon(m, time + j * 1.584f, j == 0 ? 0xff594c : j == 1 ? 0x2d98fe : 0xff9b0f);
    }
    m.pose = {};
    for (int i = 0; i < 16; i++) {
        float a = i * TAU / 16;
        float phase = time * .74f + .313f * i - floorf(time * .74f + .313f * i);
        float h = 6.371f + phase * (6 - 9.264f * phase);
        m.ball(at(fwd(a) * (phase * 2.7f), h), {.136f, .221f, .136f}, 0xb8ffff, 5, 3, Luz);
    }
    for (int i = 0; i < 15; i++) {
        float a = time * .091f + i * .108f + i / 5 * 2.016f;
        m.pose =
            Pose{at(fwd(a) * (129 + i % 3 * 13.f), 25.f + 5.f * sinf(time * .68f + i))}.yaw(a + PI * .5f);
        for (float s : {-1.f, 1.f})
            m.tri({0, 0, .563f}, {s * 1.738f, .571f * sinf(time * 4.4f + i), -.31f}, {0, 0, -.331f}, white,
                  Luz);
    }
    m.pose = Pose{at(track, 5.11f + .297f * sinf(time * 2))}.yaw(time);
    star(m, 3.54f);
    m.pose = {};
}
void Game::draw() {
    mobile.clear();
    shadows.clear();
    ui.points.clear();
    auto& m = mobile;
    bool showroom = mode == Mode::Home || mode == Mode::Garage || mode == Mode::Shop;
    if (mode == Mode::Garage && outfits) {
        m.pose = Pose{at(studio, .095f)};
        m.cylinder({}, 1.38f, .17f, 0x153768, 36);
        m.cylinder(Y * .096f, 1.307f, .044f, outfitList[outfitIndex].accent, 36, Luz);
        m.cylinder(Y * .131f, 1.233f, .031f, 0x2d5895, 36);
        m.pose = m.pose.moved(Y * .149f).yaw(PI - .295f + displayYaw + .22f * sinf(time * .916f));
        walker(m, time * 3, .088f, time, paint(), outfitIndex);
        shadows.ground(at(studio, .248f), 1.57f, 1.1f, 0x131638, Sombra);
    } else if (showroom) {
        float a = -2.398f + displayYaw + .151f * sinf(time * .443f);
        carModel(m, shadows, studio, a, .015f,
                 {save.type, paint(), .275f, 0, false, false, false, save.more.worn[1]}, 0, 0);
        m.pose = Pose{at(studio, .015f)}.yaw(a);
        topperModel(m, save.more.worn[3], save.type, time);
    } else {
        carModel(m, shadows, car, yaw, carHeight,
                 {save.type, paint(), steer * .426f, spin, brakeLamp, speed < -.15f, false, save.more.worn[1]}, roll,
                 pitch + tilt);
        m.pose = Pose{at(car, carHeight)}.yaw(yaw).roll(roll).pitch(pitch + tilt);
        topperModel(m, save.more.worn[3], save.type, time);
        if (walking) {
            m.pose = Pose{at(child, level(child) + rampHeight(child))}.yaw(childYaw);
            Weapon weapon = armed() ? save.quest.equipped : Weapon::None;
            walker(m, phase, run, time, paint(), save.quest.skin, weapon, hunt.swing,
                   save.quest.complete(weapon == Weapon::Laser ? 0 : 1));
            shadows.ground(at(child + V{.214f, -.225f}, .213f), 1.568f, 1.687f, 0x11112b, Sombra);
            shadows.ground(at(child, .22f), 1.014f, 1.039f, 0x19142f, Sombra);
        }
        if (busy())
            for (auto& t : traffic) {
                float d = (t.p - location()).len();
                if (d > 139)
                    continue;
                carModel(m, shadows, t.p, t.yaw, .017f + rampHeight(t.p),
                         {t.type, t.paint, 0, t.wheel, t.speed < t.cruise - 1.3f, false, d > 19}, 0, 0);
            }
        for (int i = 0; i < Nstars; i++) {
            if (save.stars & (1u << i))
                continue;
            V p = prizes[i];
            float distance = (location() - p).len();
            if (distance > 92)
                continue;
            float a = time * 2.733f + i * 1.79f;
            float elev = 1.612f + .192f * sinf(a);
            float face = -(camera.p.flat() - p).dir();
            m.pose = Pose{at(p, elev)}.yaw(wrap(PI - face) + sinf(a * .681f) * .818f).roll(.109f * cosf(a));
            star(m, 1.066f);
            shadows.ground(at(p, .216f), 2.02f, 1.109f, 0x733311, Sombra);
            for (int j = 0; j < 3; j++) {
                float b = a + j * TAU / 3, r = sq(sinf(b * .657f)) * .136f;
                V3 point{1.124f * sinf(b), 1.117f * cosf(b), .016f};
                m.tri(point - X * (r * .4f), point + X * (r * .4f), point + Y * r, 0xfffec4, Luz);
                m.tri(point - X * (r * .4f), point + X * (r * .4f), point - Y * r, 0xfffec4, Luz);
                m.tri(point - Y * (r * .3f), point + Y * (r * .3f), point + X * r, 0xfffec4, Luz);
                m.tri(point - Y * (r * .3f), point + Y * (r * .3f), point - X * r, 0xfffec4, Luz);
            }
        }
        if (lap >= 0 && mode != Mode::Finish) {
            V t = lap == NCHECK ? V{-108.1f, 50} : checks[lap];
            float a = lap == NCHECK ? PI * .5f : checkAngle(lap);
            m.pose = Pose{at(t)}.yaw(a);
            for (float s : {-1.f, 1.f}) {
                m.rod({s * 7, .1f, 0}, {s * 7, 4.107f, 0}, .231f, .138f, 0x00ffca, 8, Luz);
                m.ball({s * 7, 4.307f, 0}, {.489f, .489f, .489f}, 0xffffbf, 8, 4, Luz);
            }
            for (int i = 0; i < 12; i++) {
                float a0 = PI * i / 12, a1 = PI * (i + 1) / 12;
                V3 u{cosf(a0) * 7, 4.12f + sinf(a0) * 2.693f, 0};
                V3 v{cosf(a1) * 7, 4.12f + sinf(a1) * 2.693f, 0};
                m.rod(u, v, .142f, .142f, i % 2 ? white : 0x00ffb1, 6, Luz, false);
            }
            m.ground({0, .186f, 0}, 14, .307f, 0x1bffc9, Luz);
            for (int i = 0; i < 3; i++) {
                V3 center{0, .211f, 2.113f * i + 1.045f};
                Color c = i == int(time * 4) % 3 ? white : 0x12ffcc;
                for (float s : {-1.f, 1.f})
                    m.quad(center, center + V3{2.114f * s, 0, .911f}, center + V3{2.114f * s, 0, 1.472f},
                           center + Z * .561f, c, Luz);
            }
        }
        V ghostAt;
        float ghostYaw = 0;
        if (mode != Mode::Finish && ghost(ghostAt, ghostYaw)) {
            // Coche fantasma: flota, no choca y lleva el color de la medalla que representa.
            int target = medal();
            Color tone = blend(target < 3 ? medalColors[target + 1] : 0x8ff3ff, white, .35f);
            m.pose = Pose{at(ghostAt, .42f + .09f * sinf(time * 3.1f))}.yaw(ghostYaw);
            vehicle(m, {0, tone, 0, time * 9, false, false, true});
            m.pose = Pose{at(ghostAt, 3.25f + .15f * sinf(time * 3.1f))}.yaw(time * 2);
            star(m, .5f);
            m.pose = {};
        }
        if (racing() && mode != Mode::Result) {
            constexpr Color tones[rivalCount] = {0xff5ab0, 0x35d07f, 0xb577ff};
            for (int i = 0; i < rivalCount; i++) {
                auto& rival = trial.rivals[i];
                carModel(m, shadows, rival.p, rival.yaw, .017f,
                         {i % 2, tones[i], 0, trial.clock * 30, false, false, false}, 0, 0);
            }
        }
        drawTrial();
        if (adventure())
            drawHunt();
        for (auto& f : fx) {
            float size = f.size * sat(f.life * 4);
            m.pose = Pose{f.p}.yaw(f.spin * f.life * 3).roll(f.spin + time * 5);
            if (f.dust)
                m.ball({}, {size * 1.521f, size * 1.284f, size * 1.415f}, f.col, 6, 3);
            else
                m.box({}, {size * 1.2f, size * 2.267f, size * .264f}, f.col, Luz);
        }
    }
    decorate();
    interface();
}
} // namespace isla
