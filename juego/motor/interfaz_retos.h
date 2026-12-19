// Menú de retos, marcadores de los modos y pantalla de resultado. Se incluye en interfaz.cpp.
void Paint::medal(float x, float y, float r, int level) {
    Color c = medalColors[level];
    for (float a : {-1.f, 1.f})
        quad(point({x + a * r * .12f, y - r * 1.3f}, 0x2f7bf0), point({x + a * r * .62f, y - r * 1.3f}, 0x2f7bf0),
             point({x + a * r * .42f, y - r * .3f}, 0x1558c9), point({x - a * r * .08f, y - r * .3f}, 0x1558c9));
    disk(x, y + r * .16f, r * .86f, tint(c, .7f));
    disk(x, y + r * .16f, r * .7f, c);
    if (level > 0)
        star2(x, y + r * .16f, r * .43f, tint(c, .72f));
    else
        lock(x, y + r * .14f, r * .42f, navy, c);
}
void Paint::gem(float x, float y, float r, Color c) {
    V top{x, y - r}, low{x, y + r}, left{x - r * .72f, y}, right{x + r * .72f, y}, mid{x, y};
    tri(top, left, mid, blend(c, white, .45f));
    tri(top, mid, right, c);
    tri(left, low, mid, tint(c, .8f));
    tri(mid, low, right, tint(c, .62f));
}
// Barra superior de un reto en curso. Sustituye a la de misiones mientras dura.
void Paint::trialBar() {
    auto& t = g.trial;
    if (t.kind == Event::Race)
        return; // La carrera usa el marcador de vueltas.
    float x = cx, y = s.T + 63;
    float w = std::min(s.R - s.L - 457.f, 478.f);
    round(x, y + 5, w, 75, 35, edge, 85);
    round(x, y, w, 75, 35, navy, 231);
    char str[100];
    float left = x - w * .5f;
    if (t.kind == Event::Waves) {
        int alive = 0;
        for (auto& e : g.hunt.enemies)
            alive += e.alive();
        monster(left + 44, y, 24, (t.wave + 2) % 3);
        if (t.rest > 0 && t.wave == 0)
            std::snprintf(str, sizeof(str), "¡Preparado!");
        else if (t.rest > 0)
            std::snprintf(str, sizeof(str), "Oleada %d superada", t.wave);
        else
            std::snprintf(str, sizeof(str), "Oleada %d   ·   Quedan %d", t.wave, alive);
        text(x + 24, y, str, 26, white, w - 120);
        return;
    }
    if (t.kind == Event::Boss) {
        auto& b = t.boss;
        icon(Act::Boss, left + 44, y, 21, lemon, navy);
        float bar = w - 118, bx = x + 30;
        text(bx, y - 17, b.phase == Boss::Tired ? "¡Ataca ahora!" : "Esquiva sus saltos", 22,
             b.phase == Boss::Tired ? 0x8cf5c0 : white, bar);
        round(bx, y + 14, bar, 20, 10, 0x41607b);
        float fill = bar * sat(float(b.hp) / std::max(1, b.full));
        if (fill > 8)
            round(bx - (bar - fill) * .5f, y + 14, fill, 20, 10, b.hurt > 0 ? white : 0x57e06a);
        return;
    }
    V target{};
    bool guided = false;
    if (t.kind == Event::Taxi) {
        icon(Act::Taxi, left + 44, y, 21, t.aboard ? 0x4dffa6 : lemon, navy);
        target = t.stop;
        guided = true;
    } else if (t.task == Task::Gems) {
        gem(left + 44, y, 22, 0x35e8ff);
        float best = 1.e9f;
        for (int i = 0; i < int(t.gems.size()); i++) {
            float d = (t.gems[i] - g.location()).len2();
            if (!(t.taken & (1u << i)) && d < best) {
                best = d;
                target = t.gems[i];
                guided = true;
            }
        }
    } else {
        if (t.task == Task::Colour)
            monster(left + 44, y, 24, t.color);
        else
            icon(t.task == Task::Sword ? Act::SeekSword : Act::SeekLaser, left + 44, y, 22,
                 t.task == Task::Sword ? violet : aqua);
        Goal goal = g.goal();
        if (goal.valid() && goal.kind < 3) {
            target = goal.p;
            guided = true;
        }
    }
    if (t.kind == Event::Taxi)
        std::snprintf(str, sizeof(str), "%d", t.done);
    else
        std::snprintf(str, sizeof(str), "%d / %d", std::min(t.done, t.need), t.need);
    text(left + 122, y, str, 29, white, 92);
    line({left + 178, y - 17}, {left + 178, y + 17}, 2, ice, 107, false);
    // Reloj con un anillo que se vacía. Se pone rojo en los últimos diez segundos.
    float px = left + 214;
    Color clockColor = t.left < 10 ? 0xff6a55 : lemon;
    arc(px, y, 17, 5, 0, TAU, 0x41607b, 255, 24);
    arc(px, y, 17, 5, 0, TAU * sat(t.left / std::max(1.f, t.total)), clockColor, 255, 24);
    std::snprintf(str, sizeof(str), "%d s", std::max(0, int(ceilf(t.left))));
    text(px + 62, y, str, 27, clockColor, 74);
    if (guided) {
        V delta = target - g.location();
        navigation(x + w * .5f - 96, y, delta.dir() - g.camYaw, 18, lemon);
        std::snprintf(str, sizeof(str), "%d m", int(delta.len() + .5f));
        text(x + w * .5f - 46, y, str, 22, white, 62);
    }
}
void Paint::games() {
    rect(s.w * .5f, s.h * .5f, s.w, s.h, 0x071933, 170);
    float w = std::min(s.R - s.L - 30.f, 1010.f), h = std::min(s.B - s.T - 30.f, 620.f);
    round(cx, cy + 10, w, h, 53, edge, 137);
    round(cx, cy, w, h, 53, 0x1e4368, 255, 0x102741);
    float top = cy - h * .5f;
    icon(Act::Games, cx - 104, top + 58, 27, lemon, navy);
    text(cx + 22, top + 58, "Retos", 50, white, 190);
    circleButton(Act::Back, cx + w * .5f - 58, top + 58, 33);
    auto& more = g.save.more;
    struct Card {
        Act act;
        const char* name;
        string first, second;
        Color accent;
        bool locked;
    };
    vector<Card> cards;
    int m = g.medal();
    cards.push_back({Act::Track, "Circuito",
                     g.save.best ? "Récord  " + tiempo(g.save.best) : string("Gana tu primera medalla"),
                     m < 3 ? string(medalNames[m + 1]) + ": menos de " + tiempo(medalTicks[m])
                           : string("¡Tienes todas las medallas!"),
                     0x2f9bff, false});
    bool armed = g.save.quest.owned != 0;
    cards.push_back({Act::Waves, "Oleadas",
                     !armed            ? string("Antes busca un arma a pie")
                     : more.waveBest ? "Récord: " + std::to_string(more.waveBest) +
                                             (more.waveBest == 1 ? " oleada" : " oleadas")
                                       : string("Defiende la plaza"),
                     more.waveBest >= rainbowWave
                         ? string("¡Pintura arcoíris ganada!")
                         : "Pintura arcoíris: supera " + std::to_string(rainbowWave),
                     0xb577ff, !armed});
    bool done = g.dailyDone();
    cards.push_back({Act::Daily, "Reto del día",
                     done ? string("¡Conseguido hoy!") : g.describe(g.plan(g.today)),
                     done ? string("Toca para practicar otro")
                          : "Conseguidos: " + std::to_string(more.dailyCount),
                     0xff922b, false});
    int cup = more.cup;
    cards.push_back({Act::Race, "Carrera",
                     cup >= 3 ? string("¡Tienes las tres copas!") : string("Gana la ") + cupNames[cup],
                     "Dos vueltas contra tres rivales", 0xff5ab0, false});
    cards.push_back({Act::Taxi, "Taxi",
                     more.taxiBest ? "Récord: " + std::to_string(more.taxiBest) +
                                         (more.taxiBest == 1 ? " pasajero" : " pasajeros")
                                   : string("Lleva pasajeros a su parada"),
                     "Cada viaje da más tiempo", 0xffc21a, false});
    bool bossLocked = !armed || g.save.quest.rounds() < 1;
    cards.push_back({Act::Boss, "Jefe",
                     !armed               ? string("Antes busca un arma a pie")
                     : bossLocked         ? string("Completa las tres misiones")
                     : more.bossWins      ? "Victorias: " + std::to_string(more.bossWins)
                                          : string("Reta al Rey Gelatina"),
                     more.bossWins ? "Cada vez vuelve más fuerte" : "Premio: su traje", 0x57c94f, bossLocked});
    int n = int(cards.size()), cols = 3, rows = (n + cols - 1) / cols;
    float areaTop = top + 112, areaH = h - 140;
    float cw = (w - 64) / cols, ch = areaH / rows;
    for (int i = 0; i < n; i++) {
        auto& card = cards[i];
        float x = cx + (i % cols - (cols - 1) * .5f) * cw, y = areaTop + (i / cols + .5f) * ch;
        float bw = cw - 18, bh = std::min(ch - 16, 330.f);
        hot(card.act, x, y, bw, bh);
        if (g.down(card.act))
            y += 4;
        round(x, y + 6, bw, bh, 34, edge, 150);
        round(x, y, bw, bh, 34, blend(slate, card.accent, .3f), 255, blend(navy, card.accent, .14f));
        // Con dos filas las tarjetas son bajas: icono y textos más juntos.
        const bool compact = bh < 280;
        float iy = y - bh * .5f + (compact ? std::min(50.f, bh * .24f) : std::min(74.f, bh * .3f));
        float r = compact ? std::min(36.f, bh * .17f) : std::min(48.f, bh * .2f);
        disk(x, iy, r + 5, white, 235);
        disk(x, iy, r, card.locked ? 0x637b93 : card.accent);
        if (card.locked)
            lock(x, iy, r * .5f, white, 0x637b93);
        else if (card.act == Act::Track && m > 0)
            medal(x, iy + r * .12f, r * .78f, m);
        else if (card.act == Act::Waves)
            monster(x, iy, r * .62f, 1);
        else if (card.act == Act::Race && cup > 0)
            icon(Act::Games, x, iy, r * .52f, medalColors[cup], card.accent);
        else if (card.act == Act::Daily && done)
            check(x, iy, r * .7f, white);
        else if (card.act == Act::Daily)
            gem(x, iy, r * .62f, white);
        else
            icon(card.act, x, iy, r * .56f, white, card.accent);
        float ty = iy + r + (compact ? 27 : 36);
        text(x, ty, card.name, compact ? 30 : 34, white, bw - 30);
        text(x, ty + (compact ? 34 : 42), card.first.c_str(), compact ? 21 : 23, lemon, bw - 28);
        if (bh > 200)
            text(x, ty + (compact ? 62 : 75), card.second.c_str(), compact ? 18 : 20, ice, bw - 28);
    }
    if (g.hintTime > 0) {
        float hw = width(g.hint.c_str(), 26) + 60;
        round(cx, top + 58, hw + 8, 62, 30, lemon);
        round(cx, top + 58, hw, 54, 26, navy);
        text(cx, top + 57, g.hint.c_str(), 26, lemon, hw - 30);
    }
}
void Paint::result() {
    auto& o = g.outcome;
    rect(s.w * .5f, s.h * .5f, s.w, s.h, 0x081937, 122);
    round(cx, cy + 10, 711, 478, 54, edge, 124);
    round(cx, cy, 711, 478, 54, 0x1c4b77, 255, navy);
    for (int i = -1; i <= 1; i++) {
        float x = cx + i * 104, y = cy - 232 + 23 * abs(i);
        if (o.kind == Event::Waves) {
            disk(x, y, i ? 50 : 66, navy);
            monster(x, y, i ? 36 : 48, (i + 4) % 3);
        } else if (o.kind == Event::Boss) {
            disk(x, y, i ? 50 : 66, navy);
            if (i)
                monster(x, y, 36, 0);
            else
                icon(Act::Boss, x, y, 40, o.win ? lemon : 0xb9c9d8, navy);
        } else if (o.kind == Event::Race && !i) {
            disk(x, y, 66, navy);
            icon(Act::Games, x, y + 4, 38, o.win ? medalColors[std::min(g.save.more.cup, 3)] : 0xb9c9d8, navy);
        } else if (o.kind == Event::Taxi && !i) {
            disk(x, y, 66, navy);
            icon(Act::Taxi, x, y, 38, o.win ? lemon : white, navy);
        } else {
            star2(x, y, i ? 55 : 76, orange, i * .221f);
            star2(x, y - 5, i ? 49 : 69, o.win ? lemon : 0xb9c9d8, i * .221f);
        }
    }
    text(cx, cy - 111, o.title.c_str(), 55, white, 589);
    text(cx, cy - 16, o.big.c_str(), 76, lemon, 524);
    text(cx, cy + 62, o.detail.c_str(), 26, cyan, 620);
    pill(Act::QuitTrack, cx - 161, cy + 149, 291, 81, "Paseo libre", white, ice, navy);
    pill(Act::Retry, cx + 161, cy + 149, 291, 81, "Otra vez", 0xffeb51, 0xffb813, navy);
}
