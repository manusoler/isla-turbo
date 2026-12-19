#pragma once
// Pruebas de la versión 2.3: rampas, carrera, taxi, jefe y variantes de monstruos.
static void checkStunts() {
    Game g;
    g.init();
    g.save.traffic = false;
    g.save.quest.enabled = false;
    for (int i = 0; i < rampCount; i++) {
        V p = ramps[i].p, along = ramps[i].alongX ? V{1, 0} : V{0, 1};
        check(toRoad(p) < .5f && !onCircuit(p), "las rampas están centradas en una calle");
        for (float u : {-12.f, -4.f, 0.f, 4.f, 12.f})
            for (float v : {-5.f, 0.f, 5.f})
                check(g.land.town.clear(p + along * u + along.right() * v, 1.2f), "rampa sin obstáculos");
        for (auto star : prizes)
            check((star - p).len() > 9, "ninguna estrella queda dentro de una rampa");
        check(rampHeight(p) > rampTop - .01f && rampHeight(p + along * (rampLength + .1f)) == 0,
              "perfil de la rampa");
    }
    tap(g, Act::Play);
    float highest = 0;
    for (int i = 0; i < rampCount; i++) {
        V along = ramps[i].alongX ? V{1, 0} : V{0, 1};
        // Despacio no cuenta: hay que llegar con carrerilla.
        const float ahead = ramps[i].alongX ? PI * .5f : PI; // fwd(PI) apunta a +Z.
        g.reset(ramps[i].p - along * 5, ahead);
        press(g, Act::Go);
        tick(g, 2.5f);
        release(g, Act::Go);
        check(!(g.save.more.jumps & (1 << i)), "un salto sin carrerilla no cuenta");
        g.save.fast = i % 2;
        if (i < 3)
            g.reset(ramps[i].p - along * 45, ahead);
        else
            g.reset(ramps[i].p + along * 45, wrap(ahead + PI));
        press(g, Act::Go);
        bool flew = false;
        for (int k = 0; k < 60 * 7; k++) {
            g.step(1 / 60.f);
            flew |= g.flying;
            highest = std::max(highest, g.carHeight);
            if (k % 40 == 0) {
                g.draw();
                checkGeometry(g);
            }
        }
        release(g, Act::Go);
        check(flew && !g.flying && (g.save.more.jumps & (1 << i)), "salto con carrerilla en los dos sentidos");
        check(g.jumps() == i + 1 && g.unlocked(15) == (i == rampCount - 1), "progreso del traje Nitro");
        tick(g, 1);
        check(fabsf(g.carHeight - level(g.car)) < .05f, "el coche vuelve al suelo");
    }
    check(g.dirty, "los saltos se guardan");
    Extras copy;
    copy.restore(0, g.save.more.bits(0));
    check(copy.jumps == g.save.more.jumps, "saltos recuperados");
    INFO("Rampas: %d saltos en los dos sentidos, altura máxima %.2f m.", rampCount, highest);
}
// Carrera sin tocar el volante: la ayuda del circuito sigue el carril.
static int raceBot(int cup, bool fast, float& seconds, bool inside = false) {
    Game g;
    g.init();
    g.save.fast = fast;
    g.save.more.cup = cup;
    tap(g, Act::Games);
    tap(g, Act::Race);
    check(g.mode == Mode::Play && g.racing() && g.trial.level == std::min(cup, 2), "empezar la carrera");
    V grid = g.car;
    press(g, Act::Go);
    tick(g, 2.5f);
    check((g.car - grid).len() < .01f && g.racePlace() == rivalCount + 1, "nadie sale antes del semáforo");
    int k = 0;
    for (; k < 60 * 200 && g.mode == Mode::Play; k++) {
        if (inside) {
            // Trazada interior, como en la prueba de la medalla de oro.
            V ahead = g.car + fwd(g.yaw) * 7, q = trackNormal(ahead);
            V target = ahead - q + q.unit() * 14.6f;
            float turn = wrap((target - g.car).dir() - g.yaw);
            bool left = turn < -.03f, right = turn > .03f;
            if (left != g.down(Act::Left))
                left ? press(g, Act::Left, 1) : release(g, Act::Left, 1);
            if (right != g.down(Act::Right))
                right ? press(g, Act::Right, 2) : release(g, Act::Right, 2);
        }
        g.step(1 / 60.f);
        if (k % 90 == 0) {
            g.draw();
            checkGeometry(g);
            int place = g.racePlace();
            check(place >= 1 && place <= rivalCount + 1, "puesto válido");
        }
    }
    g.cancel();
    check(g.mode == Mode::Result && g.outcome.kind == Event::Race && g.lap < 0, "la carrera termina en el resultado");
    seconds = k / 60.f - .5f;
    int place = g.outcome.big[0] - '0';
    check(g.outcome.win == (place == 1), "solo gana el primero");
    check(g.save.more.cup == (place == 1 ? std::max(cup, std::min(cup, 2) + 1) : cup), "copa ganada");
    g.draw();
    checkGeometry(g);
    tap(g, Act::Retry);
    check(g.racing() && g.trial.done == 0 && g.trial.rest > 0, "repetir la carrera");
    tap(g, Act::Pause);
    tap(g, Act::QuitTrack);
    check(!g.racing() && g.lap < 0 && g.mode == Mode::Play, "salir de la carrera");
    return place;
}
static void checkRace() {
    int place[3][2];
    float times[2] = {};
    for (int cup = 0; cup < 3; cup++)
        for (int fast = 0; fast < 2; fast++)
            place[cup][fast] = raceBot(cup, fast, times[fast]);
    INFO("Dos vueltas sin girar: %.1f s en modo tranquilo y %.1f s en modo rápido.", times[0], times[1]);
    INFO("Carrera sin girar (tranquilo/rápido): bronce %d.º/%d.º, plata %d.º/%d.º, oro %d.º/%d.º.", place[0][0],
         place[0][1], place[1][0], place[1][1], place[2][0], place[2][1]);
    check(place[0][0] == 1, "la copa de bronce se gana en modo tranquilo");
    check(place[1][0] == 2 && place[1][1] == 1, "la plata pide buena trazada o el modo rápido");
    check(place[2][0] == 4 && place[2][1] == 2, "el oro no se gana sin tocar el volante");
    float silver = 0, gold = 0;
    check(raceBot(1, false, silver, true) == 1, "plata en modo tranquilo con trazada interior");
    check(raceBot(2, true, gold, true) == 1, "oro en modo rápido con trazada interior");
    INFO("Con trazada interior: plata en %.1f s (tranquilo) y oro en %.1f s (rápido).", silver, gold);
}
static void checkTaxi() {
    Game g;
    g.init();
    g.save.traffic = false;
    tap(g, Act::Games);
    tap(g, Act::Taxi);
    auto& t = g.trial;
    check(g.mode == Mode::Play && t.kind == Event::Taxi && !t.aboard && t.left == 60, "empezar el taxi");
    check(g.taxiStops.size() > 40, "paradas repartidas por la isla");
    for (auto p : g.taxiStops)
        check(g.land.town.clear(p, .9f) && toRoad(p) > ROAD + 1 && toRoad(p) < ROAD + 4 && !onCircuit(p),
              "las paradas están en la acera");
    g.draw();
    checkGeometry(g);
    float longest = 0;
    int trips = 0;
    for (; trips < 5; trips++) {
        V stop = t.stop;
        check((stop - g.car).len() > 30, "la recogida no está pegada al coche");
        // Pasar a toda velocidad no recoge: hay que frenar junto a la parada.
        g.reset(stop);
        g.speed = 12;
        g.updateTrial(.01f);
        check(!t.aboard, "hay que frenar para recoger");
        g.reset(stop + V{3, 3});
        tick(g, .1f);
        check(t.aboard && (t.stop - stop).len() > 60, "recoger y recibir un destino lejano");
        longest = std::max(longest, (t.stop - stop).len());
        g.draw();
        checkGeometry(g);
        float before = t.left;
        g.reset(t.stop);
        tick(g, .1f);
        check(!t.aboard && t.done == trips + 1 && (t.left > before + 7 || t.left > 98), "entregar suma tiempo");
    }
    check(t.left <= 99, "el reloj tiene tope");
    tick(g, 100, 30);
    check(g.mode == Mode::Result && g.outcome.win && g.save.more.taxiBest == 5, "récord del taxi");
    g.draw();
    checkGeometry(g);
    tap(g, Act::Retry);
    check(g.trial.kind == Event::Taxi && g.trial.done == 0, "repetir el taxi");
    tick(g, 61, 30);
    check(g.mode == Mode::Result && !g.outcome.win && g.save.more.taxiBest == 5, "sin pasajeros no hay récord");
    tap(g, Act::QuitTrack);
    check(g.trial.kind == Event::None && g.mode == Mode::Play, "salir del taxi");
    INFO("Taxi: %zu paradas, 5 viajes, destino más lejano a %.0f m.", g.taxiStops.size(), longest);
}
// Jefe con un jugador que se aparta del aro rojo y ataca cuando el jefe descansa.
static int bossBot(int wins, bool dodge, Weapon weapon, float& seconds) {
    Game g;
    g.init();
    auto& q = g.save.quest;
    q.owned = 3;
    q.equipped = weapon;
    q.count = {5, 10, 7};
    g.save.more.bossWins = wins;
    tap(g, Act::Games);
    tap(g, Act::Boss);
    check(g.mode == Mode::Play && g.trial.kind == Event::Boss && g.walking, "empezar el jefe");
    auto& b = g.trial.boss;
    int full = b.hp;
    press(g, Act::Attack, 5);
    int k = 0;
    for (; k < 30 * 400 && g.mode == Mode::Play; k++) {
        int before = b.hp, phase = b.phase;
        if (dodge && b.phase == Boss::Jump) {
            V away = (g.child - b.to).len() > .1f ? (g.child - b.to).unit() : V{1, 0};
            g.child = b.to + away * 6;
        } else if (dodge && b.phase == Boss::Tired) {
            V side = (g.child - b.p).len() > .1f ? (g.child - b.p).unit() : V{1, 0};
            g.child = b.p + side * 3.6f;
        }
        g.step(1 / 30.f);
        check(b.hp == before || phase == Boss::Tired, "el jefe solo recibe daño cuando descansa");
        if (k % 100 == 0) {
            g.draw();
            checkGeometry(g);
        }
    }
    seconds = k / 30.f;
    check(g.mode == Mode::Result && g.outcome.kind == Event::Boss, "el combate termina");
    check(g.hunt.enemies.size() == 80 && g.trial.kind == Event::None, "vuelven los monstruos del paseo");
    g.draw();
    checkGeometry(g);
    if (g.outcome.win)
        check(g.save.more.bossWins == std::min(wins + 1, 15) && g.unlocked(14), "premio del jefe");
    else
        check(g.save.more.bossWins == wins, "perder no quita nada");
    return g.outcome.win ? full : 0;
}
static void checkBoss() {
    Game g;
    g.init();
    tap(g, Act::Games);
    tap(g, Act::Boss);
    check(g.mode == Mode::Games && g.hintTime > 0, "el jefe pide un arma");
    g.save.quest.owned = 1;
    g.interface();
    tap(g, Act::Boss);
    check(g.mode == Mode::Games && g.hint == "Completa antes las tres misiones", "el jefe pide las misiones");
    g.draw();
    checkGeometry(g);
    float seconds = 0, first = 0, hard = 0;
    check(bossBot(0, false, Weapon::Laser, seconds) == 0, "sin esquivar se pierde");
    int hp = bossBot(0, true, Weapon::Laser, first);
    check(hp == 30, "primera victoria con láser");
    check(bossBot(0, true, Weapon::Sword, seconds) == 30, "primera victoria con espada");
    int harder = bossBot(8, true, Weapon::Laser, hard);
    check(harder == 94 && hard > first, "el jefe vuelve más fuerte");
    INFO("Jefe: %d puntos en %.0f s la primera vez, %d puntos en %.0f s tras ocho victorias.", hp, first, harder,
         hard);
}
static void checkVariants() {
    Game g;
    g.init();
    auto& q = g.save.quest;
    for (auto& e : g.hunt.enemies)
        check(e.kind == Enemy::Normal, "sin variantes en la primera ronda");
    q.owned = 3;
    q.equipped = Weapon::Sword;
    q.count = {5, 10, 7};
    g.setupEnemies();
    int kinds[5] = {};
    for (auto& e : g.hunt.enemies) {
        kinds[e.kind]++;
        check(e.kind == Enemy::Normal || e.kind == (e.type == 0 ? Enemy::Runner : e.type == 1 ? Enemy::Flyer : Enemy::Big),
              "cada color tiene su variante");
    }
    check(kinds[Enemy::Runner] > 2 && kinds[Enemy::Flyer] > 2 && kinds[Enemy::Big] > 2 && kinds[0] > 40,
          "variantes tras la primera ronda");
    tap(g, Act::Play);
    tap(g, Act::Door);
    // Volador: la espada no llega; el láser sí.
    g.child = {30, 118};
    Enemy flyer = dummy(1, {30, 114.5f});
    flyer.kind = Enemy::Flyer;
    flyer.lift = 2.1f;
    flyer.retreat = 5;
    g.hunt.enemies = {flyer};
    g.interface();
    tap(g, Act::Attack);
    tick(g, .1f);
    check(g.hunt.enemies[0].alive() && q.count[1] == 10, "la espada no alcanza al volador");
    g.draw();
    checkGeometry(g);
    tick(g, 1);
    g.hunt.enemies = {flyer};
    tap(g, Act::Swap);
    tap(g, Act::Attack);
    tap(g, Act::Attack);
    tick(g, .6f);
    tap(g, Act::Attack);
    tick(g, .6f);
    tap(g, Act::Attack);
    check(!g.hunt.enemies[0].alive() && q.count[1] == 11, "el láser derriba al volador");
    // Gordo: tres golpes y se parte en dos pequeños que también cuentan.
    tick(g, 1);
    Enemy big = dummy(2, {30, 113});
    big.kind = Enemy::Big;
    big.hp = big.full = 3;
    g.hunt.enemies = {big};
    for (int k = 0; k < 4 && g.hunt.enemies[0].alive(); k++) {
        tap(g, Act::Attack);
        tick(g, .6f);
    }
    tick(g, .2f);
    int minis = 0;
    for (auto& e : g.hunt.enemies)
        minis += e.alive() && e.kind == Enemy::Mini && e.once;
    check(q.count[2] == 8 && minis == 2 && g.hunt.enemies.size() == 3, "el gordo se parte en dos");
    g.draw();
    checkGeometry(g);
    for (int k = 0; k < 40 && minis; k++) {
        tap(g, Act::Attack);
        tick(g, .5f);
        minis = 0;
        for (auto& e : g.hunt.enemies)
            minis += e.alive();
    }
    check(!minis && q.count[2] == 10, "los pequeños cuentan y no reaparecen");
    tick(g, 20);
    for (auto& e : g.hunt.enemies)
        check(!e.alive() || !e.once, "los pequeños no vuelven");
    // Veloz: a pie se escapa, con el coche se le atrapa.
    Enemy runner = dummy(0, {30, 108});
    runner.kind = Enemy::Runner;
    g.hunt.enemies = {runner};
    g.hunt.shields = 3;
    tick(g, 1.5f);
    check((g.hunt.enemies[0].p - g.child).len() > 13 && g.hunt.shields == 3, "el veloz huye a pie y no ataca");
    check(!g.goal().valid() || g.goal().kind >= 3, "a pie no se guía hacia un veloz");
    g.walking = false;
    g.reset({30, 60}, PI); // Hacia +Z, donde espera el veloz.
    runner.p = runner.home = {30, 86};
    g.hunt.enemies = {runner};
    g.interface();
    press(g, Act::Go);
    int before = q.count[0];
    for (int k = 0; k < 60 * 12 && g.hunt.enemies[0].alive(); k++) {
        g.step(1 / 60.f);
    }
    release(g, Act::Go);
    check(!g.hunt.enemies[0].alive() && q.count[0] == before + 1 && g.hunt.notice == "¡Atrapado!",
          "atrapar al veloz con el coche");
    INFO("Monstruos nuevos: %d veloces, %d voladores y %d gordos entre los 80 de la isla.", kinds[Enemy::Runner],
         kinds[Enemy::Flyer], kinds[Enemy::Big]);
}
static void checkPhase2() {
    Extras a, b;
    a.waveBest = 9, a.dailyCount = 700, a.dailyDay = 20441, a.taxiBest = 37, a.bossWins = 11, a.cup = 3, a.jumps = 0x2d;
    b.restore(0, a.bits(0));
    check(b.waveBest == 9 && b.dailyCount == 700 && b.dailyDay == 20441 && b.taxiBest == 37 && b.bossWins == 11 &&
              b.cup == 3 && b.jumps == 0x2d,
          "guardado de la versión 2.3");
    Extras old;
    old.restore(0, (uint64_t(0xE1) << 56) | 7 | (uint64_t(33) << 6) | (uint64_t(20000) << 16));
    check(old.waveBest == 7 && old.dailyCount == 33 && old.dailyDay == 20000 && !old.taxiBest && !old.bossWins &&
              !old.cup && !old.jumps,
          "una partida de la 2.2 se lee sin premios nuevos");
    checkStunts();
    checkRace();
    checkTaxi();
    checkBoss();
    checkVariants();
}
