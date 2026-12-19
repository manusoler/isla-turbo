#include "audio.h"
#include "egl.h"
#include <memory>
#include <string>
using namespace isla;
// Reproducción determinista. Toda la partida utiliza los mismos eventos táctiles que el APK.
namespace {
constexpr int fps = 30;
struct Demo {
    Game g;
    Screen screen;
    bool video, preview;
    Render renderer;
    std::unique_ptr<DisplayTest> test;
    int frame = 0;
    FILE* pcm = nullptr;
    Demo(bool movie, bool stills) : video(movie), preview(stills) {
        screen.size(1280, 720);
        g.init();
        g.resize(screen);
        g.audio = gameSound();
        if (video || preview) {
            test.reset(new DisplayTest(screen.width, screen.height, 4));
            g.resetGraphics(renderer);
            test->bind();
        }
        if (video)
            pcm = std::fopen("build/demo.pcm", "wb");
    }
    ~Demo() {
        if (pcm)
            std::fclose(pcm);
    }
    V button(Act a) {
        for (auto& btn : g.buttons)
            if (btn.act == a)
                return btn.pos * screen.px;
        INFO("No existe el botón %d, fotograma %d", int(a), frame);
        std::exit(1);
    }
    void down(Act a, int id = 0) {
        auto p = button(a);
        g.touch(0, id, p.x, p.z);
    }
    void up(Act a, int id = 0) {
        auto p = button(a);
        g.touch(1, id, p.x, p.z);
    }
    void tap(Act a) {
        down(a);
        advance(.15f);
        up(a);
    }
    // Los aros blancos señalan dónde se han simulado los toques en el vídeo.
    void showFingers() {
        auto p = [](V v, Color c, int a) { return Pixel{v.x, v.z, pack(c, a), -1.f, -1.f}; };
        for (const Finger& f : g.fingers) {
            if (f.id < 0)
                continue;
            auto ring = [&](float r0, float r1, Color col, int alpha) {
                for (int i = 0; i < 36; i++) {
                    V a = fwd(TAU * i / 36.f), b = fwd(TAU * (i + 1) / 36.f);
                    Pixel w = p(f.pos + a * r0, col, alpha), x = p(f.pos + b * r0, col, alpha);
                    Pixel y = p(f.pos + b * r1, col, alpha), z = p(f.pos + a * r1, col, alpha);
                    g.ui.points.insert(g.ui.points.end(), {w, x, y, w, y, z});
                }
            };
            ring(0, 20, white, 72);
            ring(17, 26, ink, 133);
            ring(19, 24, white, 250);
        }
    }
    void advance(float dur) {
        int n = int(roundf(fps * dur));
        for (int i = 0; i < n; i++, frame++) {
            g.step(1.f / fps);
            bool still = preview && frame % 15 == 0;
            if (still || video) {
                g.draw();
                showFingers();
                renderer.frame(g.camera, screen, g.mobile, g.shadows, g.ui, g.time);
                if (video)
                    test->capture(nullptr);
                if (still)
                    test->capture(("build/demo/" + std::to_string(frame) + ".png").c_str());
            }
            if (!still && !video)
                g.interface();
            if (frame % 15 == 0) {
                V p = g.location();
                INFO("%4d %5.2fs | %6.2f %6.2f  %6.1f°    %5.2f m/s    cámara %5.1f°  %2d estrellas %d / %d "
                     "%d %d  arma %d",
                     frame, frame / float(fps), p.x, p.z, g.yaw / DEG, g.speed, g.camTilt / DEG, g.stars(),
                     int(g.mode), g.save.quest.count[0], g.save.quest.count[1], g.save.quest.count[2],
                     int(g.save.quest.equipped));
            }
            if (pcm) {
                int16_t block[24000 / fps];
                mixer.produce(block, 24000 / fps);
                if (std::fwrite(block, sizeof(int16_t), 24000 / fps, pcm) != 24000 / fps)
                    std::exit(2);
            }
        }
    }
    void move(V direction, float duration) {
        V p = g.walkCenter * screen.px, target = p + direction * (89 * screen.px);
        g.touch(0, 7, p.x, p.z);
        g.touch(2, 7, target.x, target.z);
        advance(duration);
        g.touch(1, 7, target.x, target.z);
    }
    void sequence() {
        advance(1.11f);
        tap(Act::Wardrobe);
        advance(.591f);
        for (int i : {8, 9, 10, 11, 12, 13}) {
            tap(portraitAction(i));
            advance(1.33f);
        }
        tap(Act::Back);
        advance(.531f);
        tap(Act::Play);
        advance(.67f);
        tap(Act::Door);
        advance(.64f);
        move({0, -1}, 1.13f);
        advance(1.206f);
        down(Act::Attack, 2);
        advance(1.123f);
        move({.382f, -.924f}, 1.095f);
        up(Act::Attack, 2);
        move({.382f, -.924f}, 3.173f);
        advance(.74f);
        down(Act::Attack, 2);
        move({-.62f, -.783f}, 1.536f);
        advance(.52f);
        up(Act::Attack, 2);
        tap(Act::Swap);
        advance(.37f);
        down(Act::Attack, 2);
        advance(1.148f);
        up(Act::Attack, 2);
        tap(Act::HuntMap);
        advance(1.912f);
        tap(Act::Play);
        advance(.334f);
        tap(Act::Door);
        advance(.555f);
        down(Act::Go);
        advance(.932f);
        down(Act::Horn, 2);
        advance(.17f);
        up(Act::Horn, 2);
        advance(.798f);
        up(Act::Go);
        advance(1.643f);
        tap(Act::Door);
        advance(.536f);
        down(Act::Attack, 2);
        advance(3.21f);
        up(Act::Attack, 2);
        advance(.825f);
        tap(Act::Pause);
        advance(.385f);
        tap(Act::Wardrobe);
        advance(.59f);
        tap(portraitAction(9));
        advance(1.31f);
        // Girar a Vera para mostrar el libro que lleva a la espalda.
        V mid{WardrobeLayout(screen).stage - 128, 317};
        g.touch(0, 6, mid.x, mid.z);
        for (int j = 1; j <= 24; j++) {
            g.touch(2, 6, mid.x + j * 17.f, mid.z);
            advance(1.f / 30);
        }
        g.touch(1, 6, mid.x + 408, mid.z);
        advance(.65f);
        tap(portraitAction(12));
        advance(1.16f);
        if (!g.unlocked(12) || !g.unlocked(9) || !g.unlocked(8)) {
            INFO("ERROR: no se obtuvieron los tres héroes de la partida");
            std::exit(2);
        }
        tap(Act::Wear);
        if (g.save.quest.skin != 12)
            std::exit(3);
        advance(.476f);
        tap(Act::Play);
        advance(.813f);
        down(Act::Attack, 2);
        advance(.939f);
        up(Act::Attack, 2);
        advance(.438f);
        tap(Act::Door);
        advance(.35f);
        tap(Act::Pause);
        advance(.382f);
        tap(Act::Games);
        tap(Act::Track);
        advance(.38f);
        down(Act::Go);
        advance(5.43f);
        up(Act::Go);
        advance(.5f);
        INFO("Fotogramas: %d", frame);
    }
};
} // namespace
int main(int argc, char** argv) {
    Demo sim(argc > 1 && !strcmp(argv[1], "video"), argc > 1 && !strcmp(argv[1], "fotos"));
    sim.sequence();
}
