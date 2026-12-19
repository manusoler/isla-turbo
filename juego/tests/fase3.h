#pragma once
// Pruebas de la versión 2.4: monedas, tienda, cofres con llave e Isla Nevada.
static vector<bool> walkable(const Game& g) {
    // La misma inundación de la prueba de accesibilidad, para un personaje de radio 0,55 m.
    constexpr int n = 721;
    vector<bool> seen(n * n);
    std::queue<int> q;
    q.push(360 * n + 360 + 24);
    seen[q.front()] = true;
    while (!q.empty()) {
        int code = q.front();
        q.pop();
        for (int i : {-n, n, -1, 1}) {
            int k = code + i;
            if (k < 0 || k >= n * n || seen[k])
                continue;
            V p{.5f * (k % n - 360), .5f * (k / n - 360)};
            if (!g.land.town.clear(p, .55f))
                continue;
            seen[k] = true;
            q.push(k);
        }
    }
    return seen;
}
static bool sameSpots(const array<V, Nstars>& a, const array<V, Nstars>& b) {
    for (int i = 0; i < Nstars; i++)
        if ((a[i] - b[i]).len() > .001f)
            return false;
    return true;
}
static bool onFoot(const vector<bool>& seen, V p) {
    return seen[int(roundf(p.x * 2) + 360) + (int(roundf(p.z * 2)) + 360) * 721];
}
static void checkShop() {
    Extras a, b;
    a.coins = 12345, a.owned = 0b101101001011, a.worn = {1, 0, 3, 1}, a.chests = 0b101, a.keys = 2, a.keysTaken = 0b11111;
    a.island = 1, a.stars2 = 0xabcdef;
    b.restore(1, a.bits(1));
    b.restore(2, a.bits(2));
    check(b.coins == 12345 && b.owned == a.owned && b.worn == a.worn && b.chests == 5 && b.keys == 2 &&
              b.keysTaken == 31 && b.island == 1 && b.stars2 == 0xabcdef,
          "guardado de la versión 2.4");
    a.owned = 0;
    a.keys = 7;
    b = Extras();
    b.restore(1, a.bits(1));
    check(b.worn == array<int, groupCount>{} && b.keys == 3, "no se lleva puesto lo que no se ha comprado");
    Game g;
    g.init();
    auto& more = g.save.more;
    check(more.coins == 0 && more.owned == 0, "la tienda empieza vacía");
    tap(g, Act::Play);
    g.reset(prizes[0]);
    tick(g, .1f);
    check(more.coins == 3 && g.stars() == 1, "una estrella da tres monedas");
    tap(g, Act::Door);
    g.child = {30, 118};
    g.save.quest.owned = 3;
    g.save.quest.equipped = Weapon::Laser;
    g.hunt.enemies = {dummy(0, {30, 112})};
    g.interface();
    tap(g, Act::Attack);
    check(more.coins == 4, "un monstruo da una moneda");
    g.draw();
    checkGeometry(g);
    checkButtons(g, "botones del paseo con monedas");
    g.pause();
    tap(g, Act::Garage);
    checkButtons(g, "garaje con tienda");
    tap(g, Act::Shop);
    check(g.mode == Mode::Shop, "abrir la tienda");
    checkButtons(g, "escaparate");
    g.draw();
    checkGeometry(g);
    tap(g, Act(int(Act::Item0) + 6));
    check(!more.owned && more.coins == 4 && g.hint == "Te faltan 16 monedas", "sin monedas no se compra");
    more.coins = 100;
    g.interface();
    tap(g, Act(int(Act::Item0) + 6));
    check(more.owned == (1 << 6) && more.coins == 80 && more.worn[2] == 1, "comprar y estrenar la bocina de pato");
    tap(g, Act(int(Act::Item0) + 6));
    check(more.worn[2] == 0 && more.coins == 80, "tocar lo puesto lo quita");
    tap(g, Act(int(Act::Item0) + 6));
    tap(g, Act(int(Act::Item0) + 4));
    check(more.worn[2] == 1 && more.worn[1] == 2 && more.coins == 40, "ruedas de neón");
    tap(g, Act::Back);
    check(g.mode == Mode::Garage, "de la tienda al garaje");
    tap(g, Act::Back);
    check(g.mode == Mode::Pause, "el garaje recuerda de dónde se vino");
    more.coins = 1000;
    constexpr int sizes[][6] = {{800, 480, 0, 0, 0, 0},       {1280, 720, 0, 0, 0, 0}, {2340, 1080, 99, 11, 0, 0},
                                {2048, 1536, 0, 0, 0, 0},     {2760, 1080, 89, 0, 0, 0},
                                {1920, 1080, 120, 0, 28, 44}, {1080, 720, 0, 0, 12, 16}};
    for (const auto& sz : sizes) {
        Screen s;
        s.size(sz[0], sz[1], sz[2], sz[3], sz[4], sz[5]);
        g.resize(s);
        g.switchMode(Mode::Garage);
        g.outfits = false;
        g.interface();
        checkButtons(g, "garaje con tienda en todos los formatos");
        tap(g, Act::Shop);
        checkButtons(g, "escaparate en todos los formatos");
        g.draw();
        checkGeometry(g);
        g.switchMode(Mode::Play);
        g.draw();
        checkGeometry(g);
        g.switchMode(Mode::Map);
        checkButtons(g, "mapa con ferry");
        g.draw();
        checkGeometry(g);
    }
    g.switchMode(Mode::Garage);
    tap(g, Act::Shop);
    int spent = 0;
    for (int i = 0; i < itemCount; i++) {
        if (more.owned & (1 << i))
            continue;
        spent += shopItems[i].price;
        tap(g, Act(int(Act::Item0) + i));
        check((more.owned & (1 << i)) && more.worn[i / 3] == i % 3 + 1, "comprar cada artículo");
        g.step(.05f);
        g.draw();
        checkGeometry(g);
    }
    check(more.owned == 4095 && more.coins == 1000 - spent, "toda la tienda comprada");
    tap(g, Act::Back);
    tap(g, Act::Back);
    tap(g, Act::Play);
    // Estela y adorno en marcha, y la bocina elegida.
    g.walking = false;
    g.reset();
    g.interface();
    press(g, Act::Go);
    tick(g, 3);
    release(g, Act::Go);
    g.draw();
    checkGeometry(g);
    Game loaded;
    loaded.init(g.save.bits(), g.save.quest.bits(), {more.bits(0), more.bits(1), more.bits(2), more.bits(3)});
    check(loaded.save.more.owned == 4095 && loaded.save.more.worn == more.worn && loaded.save.more.coins == more.coins,
          "la tienda se conserva al reiniciar");
    INFO("Tienda: %d artículos por %d monedas, compras, puesto y quitado en 7 formatos de pantalla.", itemCount,
         spent + shopItems[6].price + shopItems[4].price);
}
static void checkChests() {
    Game g;
    g.init();
    auto seen = walkable(g);
    auto& more = g.save.more;
    for (int i = 0; i < chestCount; i++)
        for (V p : {g.keySpots[i], g.chestSpots[i]}) {
            check(g.land.town.clear(p, 1.5f) && onFoot(seen, p) && !onCircuit(p), "llaves y cofres accesibles a pie");
            check(toRoad(p) > ROAD + 8 && p.len() > 39, "los tesoros están lejos de la calzada y de la plaza");
            int near = 0;
            for (int j = 0; j < chestCount; j++)
                near += int((g.keySpots[j] - p).len() < 25) + int((g.chestSpots[j] - p).len() < 25);
            check(near == 1, "tesoros repartidos por la isla");
        }
    tap(g, Act::Play);
    // En coche no se coge nada.
    g.reset(g.keySpots[0]);
    tick(g, .2f);
    check(!more.keysTaken, "las llaves no se cogen desde el coche");
    tap(g, Act::Door);
    g.car = start; // El coche aparcado encima de la llave empujaría al personaje.
    g.child = g.chestSpots[0];
    tick(g, .2f);
    check(!more.chests && g.hunt.notice == "Necesitas una llave", "un cofre pide una llave");
    g.draw();
    checkGeometry(g);
    g.child = g.keySpots[0];
    tick(g, .2f);
    check(more.keys == 1 && more.keysTaken == 1, "coger una llave");
    g.child = g.chestSpots[3];
    tick(g, .2f);
    check(more.keys == 0 && more.chests == 8 && more.coins == 40, "cualquier llave abre cualquier cofre");
    g.draw();
    checkGeometry(g);
    Game loaded;
    loaded.init(g.save.bits(), g.save.quest.bits(), {more.bits(0), more.bits(1), more.bits(2), more.bits(3)});
    check(loaded.save.more.chests == 8 && loaded.save.more.keysTaken == 1 && loaded.save.more.coins == 40 &&
              (loaded.keySpots[2] - g.keySpots[2]).len() < .001f && (loaded.chestSpots[5] - g.chestSpots[5]).len() < .001f,
          "los cofres se conservan y están siempre en el mismo sitio");
    for (int i = 1; i < chestCount; i++) {
        g.child = g.keySpots[i];
        tick(g, .2f);
    }
    for (int i = 0; i < chestCount; i++) {
        g.child = g.chestSpots[i];
        tick(g, .2f);
    }
    check(more.chests == 63 && more.keys == 0 && more.coins == 5 * 40 + 140, "premio por abrir los seis cofres");
    tap(g, Act::Map);
    g.draw();
    checkGeometry(g);
    INFO("Cofres: 6 llaves y 6 cofres accesibles a pie, %d monedas en total.", more.coins);
}
static float brakeDistance(Game& g) {
    g.walking = false;
    g.reset({30, 100}, 0);
    g.speed = 13;
    g.interface();
    V from = g.car;
    press(g, Act::Brake);
    for (int i = 0; i < 300 && g.speed > .05f; i++)
        g.step(1 / 60.f);
    release(g, Act::Brake);
    return (g.car - from).len();
}
static void checkFerry() {
    Game g;
    g.init();
    g.save.traffic = false;
    auto& more = g.save.more;
    tap(g, Act::Play);
    float dry = brakeDistance(g);
    tap(g, Act::Map);
    tap(g, Act::Ferry);
    check(more.island == 0 && g.mode == Mode::Map && g.hintTime > 0, "el ferry pide doce estrellas");
    g.draw();
    checkGeometry(g);
    g.save.stars = 0b111000111000111000111000u;
    g.save.quest.peak = 12;
    g.switchMode(Mode::Map);
    tap(g, Act::Ferry);
    check(more.island == 1 && g.snowy() && g.mode == Mode::Play && g.landChanged && g.land.theme == 1,
          "viajar a Isla Nevada");
    check(g.save.stars == 0 && more.stars2 == (0b111000111000111000111000u), "cada isla guarda sus estrellas");
    auto seen = walkable(g);
    int moved = 0;
    for (int i = 0; i < Nstars; i++) {
        V p = prizes[i];
        check(g.land.town.clear(p, 1.3f) && onFoot(seen, p) && !onCircuit(p), "estrella de Isla Nevada accesible");
        check(rampHeight(p) == 0 && fabsf(p.x) < 170 && fabsf(p.z) < 170, "estrella dentro de la isla");
        for (int j = 0; j < i; j++)
            check((prizes[j] - p).len() > 19, "estrellas de Isla Nevada separadas");
        bool same = false;
        for (auto old : homePrizes)
            same |= (old - p).len() < 8;
        moved += !same;
    }
    check(moved == Nstars, "las estrellas de Isla Nevada están en sitios nuevos");
    g.draw();
    checkGeometry(g);
    float icy = brakeDistance(g);
    check(icy > dry * 1.5f, "en la nieve se frena más tarde");
    g.reset(prizes[5]);
    tick(g, .1f);
    check(g.stars() == 1 && more.stars2 != g.save.stars, "recoger una estrella en Isla Nevada");
    // Los retos siguen funcionando en la otra isla.
    g.pause();
    tap(g, Act::Games);
    tap(g, Act::Taxi);
    check(g.trial.kind == Event::Taxi && g.taxiStops.size() > 40, "taxi en Isla Nevada");
    tick(g, 1);
    g.draw();
    checkGeometry(g);
    Game loaded;
    loaded.init(g.save.bits(), g.save.quest.bits(), {more.bits(0), more.bits(1), more.bits(2), more.bits(3)});
    check(loaded.snowy() && loaded.land.theme == 1 && loaded.stars() == 1 && loaded.save.more.stars2 == more.stars2,
          "la partida se reanuda en Isla Nevada");
    array<V, Nstars> snow = prizes;
    loaded.switchMode(Mode::Map);
    check(available(loaded, Act::Ferry), "ferry de vuelta");
    tap(loaded, Act::Ferry);
    check(!loaded.snowy() && sameSpots(prizes, homePrizes) && loaded.stars() == 12 && loaded.save.more.stars2 == g.save.stars,
          "volver a Isla Turbo con sus estrellas");
    loaded.draw();
    checkGeometry(loaded);
    tap(loaded, Act::Pause);
    tap(loaded, Act::Map);
    tap(loaded, Act::Ferry);
    check(loaded.snowy() && sameSpots(prizes, snow), "Isla Nevada reparte siempre las mismas estrellas");
    Game home;
    home.init();
    check(sameSpots(prizes, homePrizes) && !home.snowy(), "una partida nueva empieza en Isla Turbo");
    INFO("Isla Nevada: 24 estrellas nuevas accesibles; frenada de %.1f m en seco y %.1f m en la nieve.", dry, icy);
}
static void checkPhase3() {
    checkShop();
    checkChests();
    checkFerry();
}
