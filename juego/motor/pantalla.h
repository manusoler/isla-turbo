#pragma once
#include "base.h"
namespace isla {
// Coordenadas de pantalla en unidades virtuales. La escala se ajusta al dispositivo.
struct Screen {
    float w = 1280, h = 720, px = 1, L = 0, R = 1280, T = 0, B = 720;
    int width = 1280, height = 720;
    void size(int wn, int hn, int left = 0, int right = 0, int top = 0, int bottom = 0) {
        width = std::max(wn, 1);
        height = std::max(hn, 1);
        px = std::max(.01f, std::min(height / 720.f, (width - left - right) / 1066.f));
        w = width / px;
        h = height / px;
        L = left / px;
        R = w - right / px;
        T = top / px;
        B = h - bottom / px;
    }
};
struct WardrobeLayout {
    float width, center, stage, album, bookWidth, plinthWidth, height, mid;
    explicit WardrobeLayout(Screen s) {
        width = std::min(s.R - s.L - 46.f, 1400.f);
        center = (s.L + s.R) * .5f;
        bookWidth = width * .51f;
        plinthWidth = width * .472f;
        stage = center - width * .5f + plinthWidth * .5f;
        album = center + width * .5f - bookWidth * .5f;
        height = std::min(s.B - s.T - 142.f, 580.f);
        mid = (s.T + s.B) * .5f + 46;
    }
};
struct Pixel {
    float x, y;
    uint32_t color;
    float u, v;
};
struct Canvas {
    vector<Pixel> points;
};
} // namespace isla
