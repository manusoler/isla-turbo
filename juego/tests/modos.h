#pragma once
// Retos de la versión 2.2: rondas, medallas, fantasma, oleadas y reto del día.
static void checkButtons(const Game& g, const char* why) {
    auto& s = g.screen;
    auto& b = g.buttons;
    for (size_t i = 0; i < b.size(); ++i) {
        auto a = b[i];
        check(a.pos.x - a.half.x >= s.L - 1 && a.pos.x + a.half.x <= s.R + 1 && a.pos.z - a.half.z >= s.T - 1 &&
                  a.pos.z + a.half.z <= s.B + 1,
              why);
        for (size_t j = 0; j < i; ++j) {
            auto d = a.pos - b[j].pos;
            check(fabsf(d.x) >= a.half.x + b[j].half.x - 1 || fabsf(d.z) >= a.half.z + b[j].half.z - 1, why);
        }
    }
}
static void checkRounds() {
    check(Adventure::total(0, 1) == 5 && Adventure::total(1, 1) == 10 && Adventure::total(2, 1) == 7,
          "la primera ronda conserva los objetivos originales");
    check(Adventure::total(0, 2) == 13 && Adventure::total(1, 3) == 39, "objetivos acumulados por ronda");
    Game g;
    g.init();
    auto& q = g.save.quest;
    check(q.rounds() == 0 && q.need(0) == 5 && q.need(1) == 10 && q.need(2) == 7, "ronda inicial");
    q.count = {4, 10, 7};
    check(q.rounds() == 0 && q.done(1) && q.done(2) && !q.done(0) && q.doneCount() == 2, "ronda a medias");
    tap(g, Act::Play);
    tap(g, Act::Door);
    g.child = {30, 118};
    q.owned = 3;
    q.equipped = Weapon::Laser;
    g.hunt.enemies = {dummy(0, {30, 112})};
    g.interface();
    tap(g, Act::Attack);
    check(q.rounds() == 1 && q.stars() == 3 && g.unlocked(7), "la primera ronda da el traje de oro");
    check(q.need(0) == 8 && q.need(1) == 13 && q.need(2) == 10 && q.progress(0) == 0, "segunda ronda");
    // Los sobrantes de un color cuentan para la ronda siguiente.
    q.count = {13, 23, 16};
    check(q.rounds() == 1 && q.done(0) && q.done(1) && q.progress(2) == 9, "final de la segunda ronda");
    tick(g, 1);
    g.hunt.enemies = {dummy(2, {30, 112})};
    tap(g, Act::Attack);
    tick(g, .5f);
    tap(g, Act::Attack);
    check(q.rounds() == 2 && g.hunt.notice == "¡Ronda 2 superada!", "aviso al superar una ronda");
    g.draw();
    checkGeometry(g);
    tap(g, Act::HuntMap);
    g.draw();
    checkGeometry(g);
    Adventure copy;
    copy.restore(q.bits());
    check(copy.rounds() == 2 && copy.count == q.count, "las rondas se recuperan con los contadores");
    INFO("Rondas: objetivos crecientes, aviso de ronda y guardado correctos.");
}
static void checkMedals() {
    check(medalFor(0) == 0 && medalFor(3001) == 0 && medalFor(3000) == 1 && medalFor(1951) == 1 &&
              medalFor(1950) == 2 && medalFor(1281) == 2 && medalFor(1280) == 3,
          "umbrales de las medallas");
    Game g;
    g.init();
    g.save.traffic = false;
    check(!g.paintUnlocked(goldPaint) && !g.paintUnlocked(rainbowPaint) && g.paintUnlocked(5),
          "pinturas premio bloqueadas al empezar");
    tap(g, Act::Garage);
    tap(g, Act::Color6);
    check(g.save.color == 0 && g.hintTime > 0 && !g.hint.empty(), "una pintura bloqueada explica cómo ganarla");
    g.draw();
    checkGeometry(g);
    tap(g, Act::Back);
    tap(g, Act::Games);
    check(g.mode == Mode::Games, "menú de retos desde el inicio");
    g.draw();
    checkGeometry(g);
    tap(g, Act::Track);
    check(g.mode == Mode::Play && g.lap == 0, "circuito desde el menú de retos");
    V p;
    float a = 0;
    check(g.ghost(p, a) && (p - V{-110, 50}).len() < .01f && g.ghostTicks() == medalTicks[0],
          "el fantasma sale de la línea al ritmo del bronce");
    press(g, Act::Go);
    for (int i = 0; i < 60 * 40 && g.mode == Mode::Play; i++) {
        g.step(1 / 60.f);
        if (i % 120 == 0) {
            g.draw();
            checkGeometry(g);
        }
    }
    check(g.mode == Mode::Finish && g.medal() == 1 && g.medalWon == 1, "vuelta tranquila: bronce");
    g.draw();
    checkGeometry(g);
    g.lapTime = 500;
    check(g.ghost(p, a) && (p - V{-108.1f, 50}).len() < .02f, "el fantasma termina en la meta");
    tap(g, Act::QuitTrack);
    // Trazada interior con el modo rápido: el oro exige mejorar la ayuda automática.
    g.save.fast = true;
    g.pause();
    tap(g, Act::Games);
    tap(g, Act::Track);
    check(g.ghostTicks() == medalTicks[1], "el fantasma pasa a la medalla siguiente");
    press(g, Act::Go);
    for (int i = 0; i < 60 * 40 && g.mode == Mode::Play; i++) {
        V n = trackNormal(g.car);
        V ahead = g.car + fwd(g.yaw) * 7;
        // Dirigirse a un punto adelantado del carril interior.
        V q = trackNormal(ahead);
        V target = ahead - q + q.unit() * 14.6f;
        float turn = wrap((target - g.car).dir() - g.yaw);
        bool left = turn < -.03f, right = turn > .03f;
        if (left != g.down(Act::Left)) {
            if (left)
                press(g, Act::Left, 1);
            else
                release(g, Act::Left, 1);
        }
        if (right != g.down(Act::Right)) {
            if (right)
                press(g, Act::Right, 2);
            else
                release(g, Act::Right, 2);
        }
        (void)n;
        g.step(1 / 60.f);
    }
    g.cancel();
    INFO("Circuito con trazada interior y modo rápido: %.2f segundos, medalla %s.", g.lapTime,
         medalNames[g.medal()]);
    check(g.mode == Mode::Finish && g.medal() == 3 && g.medalWon == 3 && g.paintUnlocked(goldPaint),
          "el oro es posible con buena trazada");
    g.draw();
    checkGeometry(g);
    tap(g, Act::QuitTrack);
    g.pause();
    tap(g, Act::Garage);
    tap(g, Act::Color6);
    check(g.save.color == goldPaint, "elegir la pintura de oro");
    Game loaded;
    loaded.init(g.save.bits(), g.save.quest.bits());
    check(loaded.save.color == goldPaint && loaded.medal() == 3, "la pintura de oro se conserva");
    Save cheat = g.save;
    cheat.best = 2500;
    cheat.color = rainbowPaint;
    loaded.init(cheat.bits(), 0);
    check(loaded.save.color == 0, "una pintura sin ganar vuelve al rojo");
    INFO("Medallas: bronce, plata y oro, fantasma y pintura de oro correctos.");
}
static int waveBot(Weapon weapon, bool upgraded) {
    Game g;
    g.init();
    auto& q = g.save.quest;
    q.owned = 3;
    q.equipped = weapon;
    if (upgraded)
        q.count = {5, 10, 7};
    tap(g, Act::Games);
    tap(g, Act::Waves);
    press(g, Act::Attack, 5);
    for (int i = 0; i < 30 * 600 && g.mode == Mode::Play; i++) {
        g.step(1 / 30.f);
        if (i % 150 == 0) {
            g.draw();
            checkGeometry(g);
        }
    }
    check(g.mode == Mode::Result, "las oleadas terminan cuando se agota el escudo");
    return g.save.more.waveBest;
}
static void checkWaves() {
    Game g;
    g.init();
    tap(g, Act::Games);
    tap(g, Act::Waves);
    check(g.mode == Mode::Games && !g.arena(), "las oleadas piden un arma");
    auto& q = g.save.quest;
    q.owned = 1;
    q.enabled = false; // Las oleadas funcionan aunque los monstruos del paseo estén apagados.
    g.interface();
    tap(g, Act::Waves);
    check(g.mode == Mode::Play && g.arena() && g.walking && g.armed() && g.adventure(), "inicio de las oleadas");
    check(g.land.town.clear(g.child, .5f) && g.land.town.clear(g.car, 1.2f), "plaza despejada");
    g.draw();
    checkGeometry(g);
    check(!available(g, Act::Door) && available(g, Act::Attack) && !available(g, Act::HuntMap),
          "sin refugio en el coche durante las oleadas");
    g.perform(Act::Door);
    check(g.walking, "el coche no sirve de refugio");
    tick(g, 2.6f);
    check(g.trial.wave == 1 && g.hunt.enemies.size() == 5, "primera oleada");
    for (auto& e : g.hunt.enemies)
        check(e.wave && e.type == 0 && e.alive() && g.land.town.clear(e.p, 1.2f) && (e.p - g.child).len() > 12,
              "aparición de la oleada");
    tick(g, 3);
    g.draw();
    checkGeometry(g);
    int before = q.count[0];
    for (auto& e : g.hunt.enemies)
        g.damage(e, 9);
    check(q.count[0] == before + 5, "los monstruos de las oleadas cuentan para las misiones");
    tick(g, .1f);
    check(g.save.more.waveBest == 1 && g.trial.rest > 0 && g.dirty, "oleada superada y récord");
    tick(g, 3.2f);
    check(g.trial.wave == 2 && g.hunt.enemies.size() == 7, "segunda oleada con más monstruos");
    tick(g, 20);
    for (auto& e : g.hunt.enemies)
        check(!e.alive() || e.respawn <= 0, "sin reapariciones en las oleadas");
    // Sin atacar, los monstruos agotan el escudo y termina la partida.
    tick(g, 60);
    check(g.mode == Mode::Result && g.outcome.kind == Event::Waves && !g.arena(), "fin de las oleadas");
    check(g.hunt.enemies.size() == 80, "vuelven los monstruos del paseo");
    g.draw();
    checkGeometry(g);
    tap(g, Act::Retry);
    check(g.mode == Mode::Play && g.arena() && g.trial.wave == 0, "otra partida de oleadas");
    g.pause();
    check(available(g, Act::QuitTrack) && !available(g, Act::Games), "salir de las oleadas desde la pausa");
    tap(g, Act::QuitTrack);
    check(g.mode == Mode::Play && !g.arena() && !g.walking && g.hunt.enemies.size() == 80,
          "paseo libre tras las oleadas");
    g.save.more.waveBest = rainbowWave;
    check(g.paintUnlocked(rainbowPaint), "pintura arcoíris por superar oleadas");
    int plain = waveBot(Weapon::Laser, false), sword = waveBot(Weapon::Sword, true),
        laser = waveBot(Weapon::Laser, true);
    INFO("Oleadas sin moverse: láser sencillo %d, láser doble %d, espada gigante %d.", plain, laser, sword);
    check(plain >= 2 && sword >= rainbowWave && sword <= 30, "dificultad de las oleadas");
}
static void checkDaily() {
    Game g;
    g.init({}, {}, {}, 20000);
    auto& q = g.save.quest;
    q.owned = 3;
    int kinds[4]{};
    for (int seed = 0; seed < 400; seed++) {
        Trial t = g.plan(seed);
        kinds[int(t.task)]++;
        check(t.kind == Event::Daily && t.need > 0 && t.left > 20 && !g.describe(t).empty(), "plan del reto");
        if (t.task != Task::Gems)
            continue;
        check(t.gems.size() == 8, "ocho gemas");
        for (size_t i = 0; i < t.gems.size(); i++) {
            check(g.land.town.clear(t.gems[i], 2) && !onCircuit(t.gems[i]), "gema accesible en coche");
            V prev = i ? t.gems[i - 1] : V{30, 90};
            check(fabsf((t.gems[i] - prev).len() - 60) < .01f, "gemas en cruces vecinos");
            for (size_t j = 0; j < i; j++)
                check((t.gems[i] - t.gems[j]).len() > 1, "gemas repetidas");
        }
    }
    check(kinds[0] > 40 && kinds[1] > 40 && kinds[2] > 40 && kinds[3] > 40, "variedad de retos");
    q.owned = 0;
    for (int seed = 0; seed < 60; seed++)
        check(g.plan(seed).task == Task::Gems, "sin armas solo se proponen gemas");
    tap(g, Act::Games);
    g.draw();
    checkGeometry(g);
    tap(g, Act::Daily);
    check(g.mode == Mode::Play && g.trial.kind == Event::Daily && g.trial.task == Task::Gems && !g.trial.practice,
          "inicio del reto del día");
    g.draw();
    checkGeometry(g);
    auto gems = g.trial.gems;
    for (size_t i = 0; i < gems.size(); i++) {
        check(g.mode == Mode::Play && g.trial.done == int(i), "progreso de las gemas");
        g.reset(gems[i] + V{3.5f, 0});
        tick(g, .1f);
        g.draw();
        checkGeometry(g);
    }
    check(g.mode == Mode::Result && g.outcome.win && g.save.more.dailyCount == 1 && g.dailyDone() && g.dirty,
          "reto del día conseguido");
    g.draw();
    checkGeometry(g);
    tap(g, Act::Retry);
    check(g.mode == Mode::Play && g.trial.practice, "después del reto del día se puede practicar");
    for (auto p : g.trial.gems) {
        g.reset(p);
        tick(g, .1f);
    }
    check(g.mode == Mode::Result && g.save.more.dailyCount == 1, "la práctica no cuenta dos veces");
    tap(g, Act::Retry);
    tick(g, 79);
    check(g.mode == Mode::Play, "el reloj corre durante el reto");
    tick(g, 1.5f);
    check(g.mode == Mode::Result && !g.outcome.win && g.trial.kind == Event::None, "se acabó el tiempo");
    tap(g, Act::QuitTrack);
    check(g.mode == Mode::Play && g.trial.kind == Event::None, "paseo libre tras el reto");
    // Retos de combate: solo cuentan el color o el arma pedidos.
    q.owned = 3;
    g.trial = {};
    g.trial.kind = Event::Daily;
    g.trial.task = Task::Sword;
    g.trial.need = 2;
    g.trial.left = g.trial.total = 50;
    tap(g, Act::Door);
    g.child = {30, 118};
    q.equipped = Weapon::Laser;
    g.hunt.enemies = {dummy(0, {30, 113}), dummy(0, {31, 116}), dummy(1, {29, 116})};
    g.interface();
    tap(g, Act::Attack);
    check(g.trial.done == 0 && q.count[0] == 1, "el láser no vale en el reto de espada");
    g.draw();
    checkGeometry(g);
    tick(g, .7f);
    tap(g, Act::Swap);
    tap(g, Act::Attack);
    tick(g, .1f);
    check(g.mode == Mode::Result && g.outcome.win, "reto de espada conseguido");
    tap(g, Act::QuitTrack);
    g.trial = {};
    g.trial.kind = Event::Daily;
    g.trial.task = Task::Colour;
    g.trial.color = 1;
    g.trial.need = 1;
    g.trial.left = g.trial.total = 50;
    tap(g, Act::Door);
    g.child = {30, 118};
    g.hunt.enemies = {dummy(0, {30, 115})};
    g.interface();
    tap(g, Act::Attack);
    check(g.trial.done == 0, "otro color no cuenta");
    tick(g, .7f);
    g.hunt.enemies = {dummy(1, {30, 115})};
    tap(g, Act::Attack);
    tick(g, .1f);
    check(g.mode == Mode::Result && g.outcome.win, "reto de color conseguido");
    // El progreso de los retos sobrevive al reinicio y al cambio de día.
    g.save.more.waveBest = 7;
    array<uint64_t, extraWords> words{};
    for (int i = 0; i < extraWords; i++)
        words[i] = g.save.more.bits(i);
    Game loaded;
    loaded.init(g.save.bits(), q.bits(), words, 20000);
    check(loaded.save.more.waveBest == 7 && loaded.save.more.dailyCount == 1 && loaded.dailyDone(),
          "guardado de los retos");
    Game tomorrow;
    tomorrow.init(g.save.bits(), q.bits(), words, 20001);
    check(!tomorrow.dailyDone() && tomorrow.save.more.dailyCount == 1, "reto nuevo al día siguiente");
    Game old;
    old.init(g.save.bits(), q.bits());
    check(old.save.more.waveBest == 0 && old.save.best == g.save.best, "partida de la 2.1.1 sin retos");
    INFO("Reto del día: 400 planes válidos, gemas, combate, práctica y guardado correctos.");
}
static void checkModes() {
    checkRounds();
    checkMedals();
    checkWaves();
    checkDaily();
    Game g;
    g.init();
    constexpr int sizes[][6] = {{800, 480, 0, 0, 0, 0},     {960, 480, 0, 0, 0, 0},       {1280, 720, 0, 0, 0, 0},
                                {2340, 1080, 99, 11, 0, 0}, {2048, 1536, 0, 0, 0, 0},     {2760, 1080, 89, 0, 0, 0},
                                {1920, 1080, 120, 0, 28, 44}, {1080, 720, 0, 0, 12, 16}};
    for (const auto& sz : sizes) {
        Screen s;
        s.size(sz[0], sz[1], sz[2], sz[3], sz[4], sz[5]);
        g.resize(s);
        g.switchMode(Mode::Home);
        checkButtons(g, "botones del inicio");
        tap(g, Act::Garage);
        checkButtons(g, "botones del garaje");
        tap(g, Act::Back);
        tap(g, Act::Games);
        check(g.mode == Mode::Games, "abrir retos");
        checkButtons(g, "tarjetas de retos");
        g.draw();
        checkGeometry(g);
        tap(g, Act::Back);
        check(g.mode == Mode::Home, "cerrar retos");
        g.outcome = {Event::Waves, "¡Nuevo récord!", "12 oleadas", "Récord: 12", true};
        g.switchMode(Mode::Result);
        checkButtons(g, "botones del resultado");
        g.draw();
        checkGeometry(g);
        g.switchMode(Mode::Pause);
        checkButtons(g, "botones de la pausa");
    }
    INFO("Retos: menús correctos en 8 formatos de pantalla.");
}
