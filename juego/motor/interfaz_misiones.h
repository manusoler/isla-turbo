// Indicadores e iconos de la aventura. Se incluyen en interfaz.cpp junto al resto de Paint.
void Paint::monster(float x, float y, float r, int type) {
    Color color = monsterColor[type];
    for (float a : {-1.f, 1.f}) {
        if (type == 0) {
            line({x + a * r * .28f, y - r * .42f}, {x + a * r * .57f, y - r * .91f}, r * .122f, color, 255,
                 false);
            disk(x + a * r * .57f, y - r * .91f, r * .167f, lemon);
        } else if (type == 1) {
            tri({x, y}, {x + a * r * 1.16f, y - r * .67f}, {x + a * r * .86f, y + .223f * r}, 0xdb80ff);
        } else {
            tri({x + .28f * r * a, y - .49f * r}, {x + .696f * r * a, y - 1.039f * r},
                {x + .773f * r * a, y - .33f * r}, 0xffedc1);
        }
    }
    if (type == 2)
        round(x, y + r * .063f, r * 1.63f, r * 1.52f, r * .378f, color);
    else
        disk(x, y + r * .074f, r * .815f, color);
    for (int k = 0; k < (type == 1 ? 1 : 2); k++) {
        float xx = x + (type == 1 ? 0 : k ? r * .277f : -r * .277f);
        disk(xx, y - .066f * r, r * (type == 1 ? .423f : .243f), white);
        disk(xx, y - .035f * r, r * (type == 1 ? .225f : .137f), navy);
        disk(xx - .043f * r, y - .12f * r, .051f * r, white);
    }
    arc(x, y + .231f * r, r * .255f, r * .092f, 2.38f, 3.913f, navy, 255, 8);
}
void Paint::huntHud() {
    auto& h = g.hunt;
    auto& q = g.save.quest;
    Goal goal = g.goal();
    char str[100];
    if (g.adventure() && g.trial.kind == Event::None) {
        float x = cx, y = s.T + 63;
        float w = std::min(s.R - s.L - 457.f, 478.f);
        round(x, y + 5, w, 75, 35, edge, 85);
        round(x, y, w, 75, 35, navy, 231);
        hot(Act::HuntMap, x, y, w, 82);
        int color = goal.valid() && goal.kind < 3 ? goal.kind : 0;
        while (color < 2 && q.done(color) && goal.kind >= 3)
            color++;
        bool scored = h.streakTime > 0 && h.lastType >= 0;
        if (scored)
            color = h.lastType;
        monster(x - w * .5f + 44, y, 24, color);
        if (!scored && (goal.kind >= 3 || !goal.valid()) && q.rounds() > 0)
            std::snprintf(str, sizeof(str), "Ronda %d   %d/3", q.rounds() + 1, q.doneCount());
        else if (!scored && (goal.kind >= 3 || !goal.valid()))
            std::snprintf(str, sizeof(str), "Misiones   %d/3", q.stars());
        else
            std::snprintf(str, sizeof(str), "%s   %d/%d", names[color], q.progress(color), q.need(color));
        text(x - 74, y, str, 26, white, 197);
        line({x + 43, y - 17}, {x + 43, y + 17}, 2, ice, 107, false);
        if (goal.valid()) {
            V delta = goal.p - g.location();
            navigation(x + 75, y, delta.dir() - g.camYaw, 18, lemon);
            if (goal.kind >= 3)
                icon(goal.kind == 3 ? Act::SeekLaser : Act::SeekSword, x + 117, y, 22,
                     goal.kind == 3 ? aqua : violet);
            else
                monster(x + 117, y, 18, goal.kind);
            std::snprintf(str, sizeof(str), "%d m", int(delta.len() + .5f));
            text(x + 181, y, str, 25, white, 83);
        }
    }
    if (g.adventure()) {
        // Solo una baliza para no tapar el paisaje ni distraer en el circuito.
        if (g.trial.kind == Event::None && goal.valid() && goal.kind >= 3 &&
            (goal.p - g.location()).len() < 55) {
            V p;
            if (g.camera.project(at(goal.p, 2.984f + .095f * sinf(g.time * 3)), p, s) && p.x > s.L + 211 &&
                p.x < s.R - 228 && p.z > s.T + 122 && p.z < s.B - 147 &&
                !(fabsf(p.x - cx) < 195 && p.z < s.T + 199 && (!q.owned || h.noticeTime > 0))) {
                Color c = goal.kind == 3 ? aqua : violet;
                disk(p.x, p.z, 27, navy, 239);
                arc(p.x, p.z, 27, 3, 0, TAU, c);
                tri({p.x - 11, p.z + 26}, {p.x + 11, p.z + 26}, {p.x, p.z + 38}, c);
                icon(goal.kind == 3 ? Act::SeekLaser : Act::SeekSword, p.x, p.z, 18, c);
            }
        }
        if (g.armed()) {
            round(s.L + 111, s.T + 263, 141, 44, 21, navy, 220);
            for (int i = 0; i < 3; i++) {
                float xx = s.L + 69 + 42 * i, yy = s.T + 264;
                Color fill = i < h.shields ? (h.shieldTime > 0 ? lemon : aqua) : 0x41607b;
                for (float a : {-1.f, 1.f})
                    disk(xx + a * 6, yy - 5, 8, fill);
                tri({xx - 13.6f, yy - 3}, {xx + 13.6f, yy - 3}, {xx, yy + 13}, fill);
            }
            if (h.hit > 0)
                arc(s.L + 111, s.T + 260, 39 + 30 * (1 - h.hit / .36f), 4, 0, TAU, aqua,
                    int(210 * h.hit / .36f));
            bool laser = q.equipped == Weapon::Laser;
            Color accent = laser ? aqua : violet;
            if (h.target >= 0 && h.target < int(h.enemies.size())) {
                auto& e = h.enemies[h.target];
                V p;
                if (e.alive() && g.camera.project(at(e.p, e.type == 1 ? 1.52f : .958f), p, s) &&
                    p.z > s.T + 114 && p.z < s.B - 74) {
                    float radius = std::clamp(s.h * 1.19f / (e.p - g.camera.p.flat()).len(), 27.f, 98.f);
                    for (int i = 0; i < 4; i++) {
                        float a = i * PI * .5f;
                        arc(p.x, p.z, radius, 6, a - .306f, a + .306f, navy, 218, 8);
                        arc(p.x, p.z, radius, 3, a - .306f, a + .306f, accent, 255, 8);
                    }
                    if (e.full > 1) {
                        for (int k = 0; k < e.full; k++) {
                            float xx = p.x + (k - (e.full - 1) * .5f) * 24;
                            round(xx, p.z - radius - 12, 22, 11, 4, navy);
                            if (k < e.hp)
                                round(xx, p.z - radius - 12, 18, 7, 3, lemon);
                        }
                    }
                }
            }
            bool held = g.down(Act::Attack);
            float bx = s.R - 131, by = s.B - 129 + (held ? 6 : 0);
            hot(Act::Attack, bx, by, 198, 198);
            disk(bx, by + 7, 93, edge, 126);
            disk(bx, by, 91, white);
            disk(bx, by, 87, laser ? 0x058db6 : 0x9d3d9c);
            disk(bx, by - 3, 81, laser ? (held ? 0x00b8dd : 0x16ddf5) : (held ? 0xff61b9 : 0xff9bdb));
            icon(laser ? Act::SeekLaser : Act::SeekSword, bx, by - 22, 43, navy, accent);
            text(bx, by + 38, laser ? "Láser" : "Espada", 31, navy, 135);
            if (h.delay > 0)
                arc(bx, by, 86, 7, 0, TAU * h.delay / (laser ? .435f : .586f), lemon, 247, 40);
            if (q.owned == 3) {
                float sx = bx - 166, sy = s.B - 116;
                hot(Act::Swap, sx, sy, 121, 127);
                disk(sx, sy + 5, 57, navy, 139);
                disk(sx, sy, 57, white, 237);
                disk(sx, sy, 53, g.down(Act::Swap) ? 0x355684 : navy);
                icon(laser ? Act::SeekSword : Act::SeekLaser, sx, sy - 10, 23, laser ? violet : aqua);
                text(sx, sy + 24, "Cambiar", 18, white, 87);
            }
            if (h.streak > 1 && h.streakTime > 0) {
                std::snprintf(str, sizeof(str), "¡Combo  x%d!", h.streak);
                round(s.L + 111, s.T + 321, 167, 47, 22, navy, 227);
                text(s.L + 111, s.T + 321, str, 25, lemon, 142);
            }
        }
    }
    if ((g.lap < 0 || g.racing()) && h.noticeTime > 0) {
        float w = std::clamp(width(h.notice.c_str(), 31) + 63, 236.f, 604.f);
        float ny = s.T + (g.racing() ? 206 : 146);
        round(cx, ny, w, 64, 28, navy, 242);
        text(cx, ny - 1, h.notice.c_str(), 31, h.noticeColor, w - 39);
    } else if (g.adventure() && goal.valid() && goal.kind >= 3 && !q.owned) {
        float dist = (goal.p - g.location()).len();
        if (g.walking || dist < 11) {
            string msg = g.walking ? (goal.kind == 3 ? "Camina hasta el láser" : "Camina hasta la espada")
                                   : "Baja para coger un arma";
            float w = width(msg.c_str(), 25) + 47;
            round(cx, s.T + 134, w, 49, 23, navy, 207);
            text(cx, s.T + 133, msg.c_str(), 25, white, w - 26);
        }
    }
}
void Paint::missions() {
    float x = cx + 285, mx = cx - 217;
    auto& q = g.save.quest;
    char str[80];
    minimap(mx, cy - 43, 527, true);
    pill(Act::MapTab, mx - 137, cy + 275, 241, 72, "Estrellas", white, ice, navy, true, 29);
    round(mx + 128, cy + 280, 249, 72, 29, edge, 125);
    round(mx + 128, cy + 275, 249, 72, 29, white, 255, ice);
    hot(Act::ToggleEnemies, mx + 128, cy + 275, 250, 81);
    text(mx + 112, cy + 275, "Monstruos", 23, navy, 116);
    round(mx + 207, cy + 275, 64, 35, 18, q.enabled ? 0x10c385 : 0x8094ac);
    disk(mx + 207 + (q.enabled ? 15 : -15), cy + 275, 13, white);
    // El interruptor incluye un monstruo que sigue visible con la aventura desactivada.
    monster(mx + 30, cy + 275, 16, 1);
    round(x, cy + 3, 420, 634, 42, navy, 246);
    if (q.rounds() > 0) {
        // Con la primera ronda superada se muestra la ronda en curso.
        text(x - 78, cy - 261, "Misiones", 44, white, 220);
        round(x + 118, cy - 261, 138, 44, 21, lemon);
        string label = "Ronda " + std::to_string(q.rounds() + 1);
        text(x + 118, cy - 262, label.c_str(), 24, navy, 116);
    } else
        text(x - 21, cy - 261, "Misiones", 48, white, 266);
    for (int i = 0; i < 3; i++) {
        float y = cy - 168 + i * 96;
        bool done = q.done(i);
        Color c = monsterColor[i];
        if (g.hunt.guide == i)
            round(x, y, 385, 89, 25, c);
        round(x, y, 379, 83, 23, done ? 0x155257 : 0x24446c);
        monster(x - 146, y, 30, i);
        std::snprintf(str, sizeof(str), "%s   %d/%d", names[i], q.progress(i), q.need(i));
        text(x + 9, y - 14, str, 26, white, 213);
        text(x + 9, y + 15, upgrades[i], 22, q.complete(i) ? lemon : 0xbce7ff, 225);
        if (done)
            check(x + 151, y, 23, green);
        else
            arrow(x + 151, y, PI * .5f, 14, c, .414f);
        if (q.enabled)
            hot(Act(int(Act::Green) + i), x, y, 382, 89);
    }
    for (int i = 0; i < 2; i++) {
        float xx = x + (i ? 98 : -98), y = cy + 119;
        bool has = q.has(i ? Weapon::Sword : Weapon::Laser);
        Color c = i ? violet : aqua;
        Act a = i ? Act::SeekSword : Act::SeekLaser;
        if (g.hunt.guide == i + 3 || (has && int(q.equipped) == i + 1))
            round(xx, y, 183, 83, 24, c);
        round(xx, y, 177, 77, 21, 0x20385a);
        icon(a, xx - 53, y, 23, c);
        text(xx + 22, y - 12, i ? "Espada" : "Láser", 24, white, 105);
        text(xx + 22, y + 15, has ? (int(q.equipped) == i + 1 ? "En uso" : "Elegir") : "Buscar", 20, c, 108);
        if (q.enabled)
            hot(a, xx, y, 180, 83);
    }
    text(x, cy + 192,
         !q.enabled       ? "Monstruos desactivados"
         : q.rounds() > 0 ? "Cada ronda trae monstruos más rápidos"
         : q.stars() == 3 ? "¡Has ganado el traje de oro!"
         : !q.owned       ? "Busca un arma a pie"
                          : "Toca una misión para seguirla",
         23, ice, 371);
    pill(Act::Play, x, cy + 260, 350, 77, "Seguir", 0xffeb51, 0xffba12, navy, true, 36);
}
void Paint::portrait(int i, float x, float y, float side) {
    // Las coordenadas entre 2 y 3 se refieren a la textura de retratos, con el origen abajo.
    constexpr float border = 2.f / (192.f * 4.f);
    float u = 2.f + (i % 4) * .25f + border, v = (i / 4 + 1) * .25f - border;
    float r = u + .25f - 2 * border, b = v - .25f + 2 * border;
    float d = side * .5f;
    quad(point({x - d, y - d}, white, 255, u, v), point({x + d, y - d}, white, 255, r, v),
         point({x + d, y + d}, white, 255, r, b), point({x - d, y + d}, white, 255, u, b));
}
void Paint::lock(float x, float y, float r, Color color, Color bg) {
    arc(x, y - .15f * r, .514f * r, .184f * r, -PI * .5f, PI * .5f, color);
    round(x, y + .304f * r, 1.473f * r, 1.049f * r, .173f * r, color);
    disk(x, y + .244f * r, .158f * r, bg);
}
void Paint::wardrobe() {
    WardrobeLayout layout(s);
    const auto k = g.outfitIndex;
    const auto& current = outfitList[k];
    const float h = layout.height;
    const float x = layout.stage, y = layout.mid + h * .5f - 81;
    const float stage = layout.plinthWidth;
    const float dy = layout.mid - h * .134f;
    float dx = std::min(stage * .5f - 51.f, 254.f);
    circleButton(Act::CarPrev, x - dx, dy, 43, false);
    circleButton(Act::CarNext, x + dx, dy, 43, false);
    float card = std::min(stage, 552.f);
    round(x, y + 5, card, 164, 37, edge, 110);
    round(x, y, card, 164, 37, navy, 246);
    text(x, y - 48, current.name, 37, white, card - 40);
    text(x, y - 11, current.role, 23, current.accent, card - 46);
    if (g.unlocked(k)) {
        pill(Act::Wear, x, y + 39, std::min(294.f, card - 81), 59,
             k == g.save.quest.skin ? "Listo" : "Elegir", 0xffed51, 0xffb719, navy, true, 31);
    } else {
        float span = card - 79;
        lock(x - span * .5f + 7, y + 28, 16, lemon, navy);
        text(x - span * .5f + 33, y + 28, g.requirement(k).c_str(), 24, white, span - 119, 255, 0);
        int score = g.outfitProgress(k), total = current.target;
        auto status = std::to_string(score) + " / " + std::to_string(total);
        text(x + span * .5f, y + 28, status.c_str(), 24, lemon, 83, 255, 1);
        round(x, y + 57, span, 11, 6, 0x405e7e);
        float fill = span * score / total;
        if (fill > 0)
            round(x - (span - fill) * .5f, y + 57, fill, 11, 6, current.accent);
    }
    const float book = layout.album, bw = layout.bookWidth;
    round(book, layout.mid + 5, bw, h, 40, edge, 120);
    round(book, layout.mid, bw, h, 40, 0x173b60, 251, navy);
    float top = layout.mid - h * .5f;
    for (int page = 0; page < 2; page++) {
        int first = page ? classicCount : 0;
        int n = (page ? outfitCount - classicCount : classicCount);
        int cols = n / 2, score = 0;
        for (int j = 0; j < n; ++j)
            score += g.unlocked(first + j);
        float start = top + page * h * .5f;
        float xx = book - bw * .5f + 31;
        Color titleColor = page ? lemon : cyan;
        text(xx, start + 29, page ? "Héroes" : "Clásicos", 27, titleColor, 200, 255, 0);
        auto count = std::to_string(score) + " / " + std::to_string(n);
        text(book + bw * .5f - 32, start + 29, count.c_str(), 25, white, 96, 255, 1);
        float stride = (bw - 32) / cols, row = (h * .5f - 58) * .5f;
        for (int j = 0; j < n; ++j) {
            int i = first + j;
            bool selected = i == k, unlocked = g.unlocked(i), equipped = g.save.quest.skin == i;
            float ax = book + (j % cols - (cols - 1) * .5f) * stride;
            float ay = start + 50 + (j / cols + .5f) * row;
            float cw = stride - 11, ch = row - 11;
            hot(portraitAction(i), ax, ay, stride - 2, row - 2);
            if (g.down(portraitAction(i)))
                ay += 3;
            round(ax, ay + 3, cw + 1, ch + 1, 19, edge, 186);
            if (selected)
                round(ax, ay, cw + 9, ch + 9, 22, lemon);
            const auto& entry = outfitList[i];
            Color accent = entry.accent;
            Color a = blend(slate, accent, selected ? .84f : unlocked ? .61f : .35f);
            Color b = blend(navy, accent, selected ? .66f : unlocked ? .38f : .18f);
            round(ax, ay, cw, ch, 18, a, 255, b);
            portrait(i, ax, ay - 9, ch * .872f);
            float lineY = ay + ch * .5f - 14;
            round(ax, lineY, cw, 28, 13, selected ? lemon : edge, selected ? 255 : 234);
            text(ax, lineY, entry.name, 20, selected ? navy : white, cw - 12);
            float statusX = ax + cw * .5f - 14, statusY = ay - ch * .5f + 14;
            if (!unlocked) {
                disk(statusX, statusY, 15, navy, 242);
                lock(statusX, statusY, 11.8f, white, navy);
            } else if (equipped) {
                disk(statusX, statusY, 16, white);
                disk(statusX, statusY, 14, green);
                check(statusX, statusY, 15, white);
            }
        }
    }
}
