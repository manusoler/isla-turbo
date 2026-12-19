#pragma once
static bool available(const Game& g, Act key) {
    for (auto& btn : g.buttons)
        if (btn.act == key)
            return true;
    return false;
}
static Enemy dummy(int type, V p) {
    Enemy target;
    target.type = type;
    target.home = target.p = p;
    target.hp = target.life();
    return target;
}
static void checkAdventure(Screen screen) {
    Game g;
    g.init();
    g.resize(screen);
    auto& q = g.save.quest;
    check(q.enabled && q.owned == 0 && q.stars() == 0 && g.unlocked(0), "inicio de las misiones");
    tap(g, Act::Wardrobe);
    for (int k = 0; k < outfitCount; k++) {
        g.draw();
        checkGeometry(g);
        check(g.outfitIndex == k && available(g, Act::Wear) == (k == 0), "restricción de los trajes");
        tap(g, Act::CarNext);
    }
    tap(g, Act::OutfitsTab);
    check(!g.outfits, "vestuario al garaje");
    tap(g, Act::OutfitsTab);
    tap(g, Act::Back);
    tap(g, Act::Play);
    check(g.hunt.enemies.size() == 80, "población de monstruos");
    check(g.goal().kind == 3 && g.goal().index == 0, "pista para encontrar el láser");
    for (auto& e : g.hunt.enemies)
        check(e.alive() && g.land.town.clear(e.p, .72f), "aparición válida");
    check(!available(g, Act::Attack), "sin armas en coche");
    tap(g, Act::HuntMap);
    check(g.mode == Mode::Map && g.hunt.map, "mapa de misiones");
    tap(g, Act::SeekSword);
    check(g.mode == Mode::Play && g.goal().kind == 4, "buscar la espada");
    tap(g, Act::HuntMap);
    tap(g, Act::SeekLaser);
    check(g.goal().kind == 3, "buscar la pistola");
    tap(g, Act::Door);
    check(g.walking && !g.armed(), "se necesita recoger un arma");
    auto stick = g.walkCenter * g.screen.px;
    auto drag = [&](V axis) {
        auto p = stick + axis * (91 * g.screen.px);
        g.touch(2, 12, p.x, p.z);
    };
    g.touch(0, 12, stick.x, stick.z);
    drag({0, -1});
    tick(g, 1.1f, 30);
    g.draw();
    check(g.armed() && q.owned == 1 && q.equipped == Weapon::Laser && available(g, Act::Attack),
          "recogida automática a pie");
    check(!available(g, Act::Swap), "sin cambio antes de la espada");
    press(g, Act::Attack, 9);
    drag({.382f, -.924f});
    tick(g, 4.35f, 30);
    g.touch(1, 12, stick.x, stick.z);
    g.draw();
    checkGeometry(g);
    release(g, Act::Attack, 9);
    check(q.owned == 3 && q.equipped == Weapon::Sword && available(g, Act::Swap),
          "se pueden encontrar ambas armas caminando desde la salida");
    check(q.count[0] + q.count[1] + q.count[2] > 0, "caminar y disparar con dos dedos");
    INFO("Paseo %d × %d con dos armas. Enemigos derrotados en la primera calle: %d verdes, %d morados, %d "
         "naranjas.",
         screen.width, screen.height, q.count[0], q.count[1], q.count[2]);
    tap(g, Act::Swap);
    check(q.equipped == Weapon::Laser, "selector de armas");
    tap(g, Act::HuntMap);
    tap(g, Act::Purple);
    check(g.goal().kind == 1, "seguir misión de los morados");
    tap(g, Act::Door);
    g.draw();
    check(!available(g, Act::Attack) && !available(g, Act::Swap) && !g.armed(),
          "sin controles de ataque al regresar al coche");
    auto before = q.count;
    int weapons = q.owned;
    g.perform(Act::Attack);
    press(g, Act::Go);
    tick(g, 4.f);
    g.cancel();
    check(before == q.count && weapons == q.owned, "los atropellos no cuentan");
    tap(g, Act::HuntMap);
    tap(g, Act::ToggleEnemies);
    tap(g, Act::Play);
    tap(g, Act::Door);
    g.draw();
    check(!g.armed() && !g.adventure() && !available(g, Act::HuntMap), "paseo sin enemigos");
    tap(g, Act::Map);
    tap(g, Act::MapTab);
    tap(g, Act::ToggleEnemies);
    tap(g, Act::Play);
    check(g.armed(), "reactivar misiones");
    g.pause();
    tap(g, Act::Games);
    tap(g, Act::Track);
    tick(g, .5f);
    tap(g, Act::Door);
    g.draw();
    check(!g.armed() && !available(g, Act::Attack) && !g.adventure(), "modo circuito independiente");
}
static void earning() {
    Game g;
    g.init();
    g.save.traffic = false;
    auto& q = g.save.quest;
    tap(g, Act::Play);
    tap(g, Act::Door);
    g.child = {30, 118};
    q.owned = 3;
    q.equipped = Weapon::Laser;
    g.interface();
    auto& monsters = g.hunt.enemies;
    // Un disparo espontáneo antes del siguiente fotograma y reaparición de un rival.
    monsters = {dummy(0, {30, 113})};
    tap(g, Act::Attack);
    check(!monsters[0].alive() && q.count[0] == 1, "primer disparo");
    tick(g, 8);
    check(!monsters[0].alive(), "tiempo de reaparición mínimo");
    tick(g, 9);
    check(monsters[0].alive() && g.land.town.clear(monsters[0].p, .7f), "reaparición en terreno libre");
    check(!g.clearRay({-8, 0}, {8, 0}), "la fuente bloquea los disparos");
    auto shoot = [&](int type, float distance) {
        monsters = {dummy(type, {30, 118 - distance})};
        tap(g, Act::Attack);
        tick(g, .61f, 30);
        g.interface();
    };
    for (int i = 1; i <= 4; i++)
        shoot(0, 6);
    check(q.complete(0) && q.count[0] == 5 && g.unlocked(3), "misión verde, disparo doble y Dragón");
    monsters = {dummy(1, {28, 112}), dummy(1, {31, 111})};
    tap(g, Act::Attack);
    check(!monsters[0].alive() && !monsters[1].alive() && q.count[1] == 2, "doble disparo a dos objetivos");
    tick(g, .644f);
    tap(g, Act::Swap);
    shoot(2, 5.6f);
    check(monsters[0].alive() && !q.count[2], "alcance inicial limitado de espada");
    for (int i = 2; i < 10; i++)
        shoot(1, 2.4f);
    check(q.complete(1) && q.count[1] == 10 && g.unlocked(4), "misión morada, espada gigante y Maga lunar");
    shoot(2, 5.6f);
    check(!monsters[0].alive() && q.count[2] == 1, "mayor alcance de la espada");
    for (int i = 1; i < 7; i++)
        shoot(2, 2.9f);
    check(q.complete(2) && q.count[2] == 7 && g.unlocked(5) && g.unlocked(7),
          "misión naranja, Robot y Piloto de oro");
    V p = g.child;
    g.walkStick = {0, -1};
    tick(g, 1);
    g.walkStick = {};
    check((p - g.child).len() > 6.8f, "botas de velocidad");
    g.hunt.enemies = {dummy(0, g.child + V{1.33f, 0})};
    tick(g, .02f);
    check(g.hunt.shields == 2 && g.hunt.shieldTime > 0, "escudo contra monstruos");
    g.hunt.enemies.clear();
    tick(g, 5);
    check(g.hunt.shields == 3, "recarga del escudo");
    for (auto p : prizes) {
        g.child = p;
        g.rewards(0);
    }
    tap(g, Act::Map);
    tap(g, Act::Another);
    check(g.unlocked(1) && g.unlocked(6) && g.stars() == 0,
          "Panda y Tiburón permanecen al reiniciar estrellas");
    tap(g, Act::Pause);
    tap(g, Act::Games);
    tap(g, Act::Track);
    press(g, Act::Go);
    tick(g, 24, 30);
    check(g.mode == Mode::Finish && g.unlocked(2), "premio del circuito");
    tap(g, Act::QuitTrack);
    tap(g, Act::Pause);
    tap(g, Act::Garage);
    tap(g, Act::OutfitsTab);
    tap(g, Act::CarPrev);
    check(g.outfitIndex == outfitCount - 1, "carrusel de trajes circular");
    tap(g, portraitAction(7));
    tap(g, Act::Wear);
    check(g.save.quest.skin == 7 && g.mode == Mode::Pause, "equipar el traje elegido");
    Game loaded;
    loaded.init(g.save.bits(), q.bits());
    check(loaded.save.bits() == g.save.bits() && loaded.save.quest.bits() == q.bits(),
          "recuperar la aventura después de reiniciar");
    // Los catorce trajes de la aventura. Rey Gelatina y Nitro se ganan en los retos.
    for (int i = 0; i < 14; i++)
        check(loaded.unlocked(i), "faltan trajes tras recuperar la partida");
    check(!loaded.unlocked(14) && !loaded.unlocked(15), "los trajes de los retos empiezan cerrados");
    loaded.save.more.bossWins = 1;
    loaded.save.more.jumps = (1 << rampCount) - 1;
    check(loaded.unlocked(14) && loaded.unlocked(15), "trajes del jefe y de las rampas");
    // Probar la misma partida con cada traje. Las mejoras deben funcionar tras cambiar
    // de personaje a pie, incluso después de subir y volver a bajar del coche.
    tap(loaded, Act::Play);
    auto& outfit = loaded.save.quest;
    for (int i = 0; i < outfitCount; ++i) {
        tap(loaded, Act::Door);
        tap(loaded, Act::Pause);
        tap(loaded, Act::Wardrobe);
        tap(loaded, portraitAction(i));
        tap(loaded, Act::Wear);
        tap(loaded, Act::Play);
        check(loaded.walking && loaded.armed() && outfit.skin == i && outfit.stars() == 3,
              "cambiar de personaje a pie conserva las armas y las mejoras");
        loaded.child = {30, 118};
        for (auto weapon : {Weapon::Laser, Weapon::Sword}) {
            if (outfit.equipped != weapon)
                tap(loaded, Act::Swap);
            int before = outfit.count[2];
            loaded.hunt.enemies = {dummy(2, {30, 112.4f})};
            tap(loaded, Act::Attack);
            // Un naranja necesita el láser doble o la espada gigante desde esta distancia.
            check(outfit.count[2] == before + 1 && !loaded.hunt.enemies[0].alive(),
                  "las dos armas mejoradas funcionan con cada traje");
            for (int frame = 0; frame < 5; ++frame) {
                tick(loaded, .133f, 30);
                loaded.draw();
                checkGeometry(loaded);
            }
        }
        tap(loaded, Act::Door);
        check(!loaded.walking && !available(loaded, Act::Attack) && outfit.skin == i,
              "al volver al coche se conserva el traje y se ocultan las armas");
    }
    INFO("Los %d trajes conservan las mejoras y pueden usar el láser doble y la espada gigante.",
         outfitCount);
    Game old;
    old.init(g.save.bits(), 0);
    check(old.save.best == g.save.best && old.save.quest.enabled && !old.save.quest.owned,
          "compatibilidad de guardado de la versión anterior");
    INFO("Misiones completas, mejoras activas y %d personajes disponibles tras recuperar la partida.",
         outfitCount);
}

static void outfitTests() {
    // Comprobar la lectura de los formatos de 2.0 y 2.1, incluso si hay un traje inválido.
    for (int k = 0; k < 16; ++k) {
        for (int owned = 0; owned < 4; ++owned) {
            for (int peak : {0, 1, 6, 12, 24}) {
                uint64_t legacy = (uint64_t(0x43) << 56) | (uint64_t(k & 7) << 53) | (uint64_t(peak) << 42) |
                                  (uint64_t(owned) << 48) | (uint64_t(owned == 3 ? 1 : owned) << 50) |
                                  (uint64_t(1) << 52) | (uint64_t(16383) << 28) | (uint64_t(2451) << 14) | 5u;
                Adventure a;
                a.restore(legacy);
                check(a.bits() == legacy && a.skin == (k & 7), "lectura exacta de la versión 2.0.1");
                a.skin = k;
                a.enabled = false;
                Adventure b;
                b.restore(a.bits());
                check(b.skin == (k < outfitCount ? k : 0) && b.peak == peak && b.count == a.count &&
                          b.owned == owned && a.equipped == b.equipped && !b.enabled,
                      "trajes y campos de la partida no se solapan");
            }
        }
    }
    Game g;
    g.init();
    auto& q = g.save.quest;
    q.peak = 1;
    q.count = {9, 2, 2};
    q.owned = 1;
    q.equipped = Weapon::Laser;
    check(g.unlocked(8) && !g.unlocked(11) && !g.unlocked(9) && !g.unlocked(10) && !g.unlocked(12) &&
              !g.unlocked(13),
          "objetivos de los nuevos héroes antes de completarlos");
    q.peak = 6;
    q.count[1]++;
    check(g.unlocked(11) && g.unlocked(12) && !g.unlocked(13), "seis estrellas y tres morados");
    q.count[2]++;
    q.owned = 3;
    check(g.unlocked(9) && g.unlocked(10) && g.unlocked(13), "dos armas, tres naranjas y quince monstruos");
    Game old;
    q.peak = 24;
    q.count = {5, 10, 7};
    q.skin = 7;
    g.save.best = 2101;
    old.init(g.save.bits(), q.bits());
    check(old.save.quest.skin == 7 && old.save.quest.count == q.count, "traje clásico tras actualizar");
    old.save.more.bossWins = 1;
    old.save.more.jumps = (1 << rampCount) - 1;
    for (int k = 0; k < outfitCount; k++) {
        check(old.unlocked(k), "premio retroactivo");
        tap(old, Act::Wardrobe);
        tap(old, portraitAction(k));
        check(old.outfitIndex == k && available(old, Act::Wear), "selección directa por retrato");
        tap(old, Act::Wear);
        check(old.save.quest.skin == k && old.mode == Mode::Home, "equipar por retrato");
        Adventure loaded;
        loaded.restore(old.save.quest.bits());
        check(loaded.skin == k && loaded.peak == 24 && loaded.owned == 3, "restauración del vestuario");
    }
    // El traje no se equipa por tocar un candado ni al deslizar para girar un modelo.
    Game fresh;
    fresh.init();
    tap(fresh, Act::Wardrobe);
    for (int k = 1; k < outfitCount; k++) {
        tap(fresh, portraitAction(k));
        check(fresh.outfitIndex == k && !available(fresh, Act::Wear), "vista previa de un traje pendiente");
        fresh.perform(Act::Wear);
        check(fresh.save.quest.skin == 0 && fresh.mode == Mode::Garage, "protección de trajes pendientes");
    }
    tap(fresh, Act::Back);
    tap(fresh, Act::Play);
    fresh.save.quest.enabled = false;
    for (int j = 0; j < 6; ++j) {
        fresh.reset(prizes[j]);
        tick(fresh, .3f);
        if (!j) {
            check(fresh.prizeOutfit == 8 && fresh.prizeTime > 0, "primer premio sin combate");
            tap(fresh, Act::Pause);
            tap(fresh, Act::Wardrobe);
            check(fresh.outfitIndex == 8, "el atajo abre el último premio");
            tap(fresh, Act::Wear);
            tap(fresh, Act::Play);
        }
    }
    check(fresh.unlocked(11) && fresh.save.quest.skin == 8, "Luma y Pipo sin activar monstruos");
    // Al cruzar dos umbrales a la vez se anuncian los dos personajes.
    Game parallel;
    parallel.init();
    parallel.save.quest.count = {10, 2, 2};
    parallel.announced |= 1u << 3;
    parallel.save.quest.count[2]++;
    parallel.announceOutfits(.03f);
    check(parallel.prizeOutfit == 10, "primer aviso de premio doble");
    parallel.announceOutfits(3.5f);
    check(parallel.prizeOutfit == 13, "segundo aviso de premio doble");
    parallel.announceOutfits(3.5f);
    check(parallel.prizeOutfit == -1, "avisos sin repetir");
    INFO("Vestuario: 16 trajes, 320 combinaciones de guardado y actualización desde la 2.0.1 correctos.");
}
static void checkWardrobeGestures() {
    Game g;
    g.init();
    tap(g, Act::Wardrobe);
    constexpr int sizes[][6] = {{800, 480, 0, 0, 0, 0},       {960, 480, 0, 0, 0, 0},
                                {1280, 720, 0, 0, 0, 0},      {2340, 1080, 99, 11, 0, 0},
                                {2340, 1080, 11, 99, 0, 0},   {2048, 1536, 0, 0, 0, 0},
                                {1536, 1536, 0, 0, 0, 0},     {2760, 1080, 89, 0, 0, 0},
                                {1920, 1080, 120, 0, 28, 44}, {1080, 720, 0, 0, 12, 16}};
    for (const auto& sz : sizes) {
        Screen s;
        s.size(sz[0], sz[1], sz[2], sz[3], sz[4], sz[5]);
        g.resize(s);
        for (int k = 0; k < outfitCount; ++k) {
            tap(g, portraitAction(k));
            check(g.outfitIndex == k, "el botón debe seleccionar el retrato que aparece en él");
            auto b = g.buttons;
            for (size_t i = 0; i < b.size(); ++i) {
                auto a = b[i];
                check(a.pos.x - a.half.x >= s.L && a.pos.x + a.half.x <= s.R && a.pos.z - a.half.z >= s.T &&
                          a.pos.z + a.half.z <= s.B,
                      "botón fuera del área segura");
                for (size_t j = 0; j < i; ++j) {
                    auto d = a.pos - b[j].pos;
                    check(fabsf(d.x) >= a.half.x + b[j].half.x || fabsf(d.z) >= a.half.z + b[j].half.z,
                          "zonas táctiles solapadas en el vestuario");
                }
            }
            V mid = V{WardrobeLayout(s).stage, s.h * .47f} * s.px;
            g.touch(0, 0, mid.x, mid.z);
            g.touch(2, 0, mid.x + 198 * s.px, mid.z);
            g.touch(1, 0, mid.x + 198 * s.px, mid.z);
            check(g.mode == Mode::Garage && fabsf(g.displayYaw) > .64f && g.outfitIndex == k &&
                      !g.save.quest.skin,
                  "girar el personaje sin equiparlo");
            g.draw();
            checkGeometry(g);
        }
    }
    INFO("Vestuario: 140 selecciones y giros en 10 configuraciones de pantalla sin solapar los botones.");
}
