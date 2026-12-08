// #####################################################################
//  simulace.cpp - SIMULACE POHYBU VYSEGMENTOVANÝCH BUNĚK
// #####################################################################
#include "simulace.h"
#include "parametry.h"
#include "vektor2d.h"
#include <random>
#include <cmath>
#include <algorithm>
#include <utility>   // std::move

// Ludolfovo číslo. M_PI z <cmath> není součástí standardu C++ (na
// některých překladačích chybí), proto vlastní konstanta.
static constexpr double PI = 3.14159265358979323846;

// ---------------------------------------------------------------------
//  Odraz od okraje obrázku
//  Když buňka přejde přes okraj, vrátí se o stejný kus zpět
//  a její rychlost v tomto směru se otočí (jako kulečníková koule).
// ---------------------------------------------------------------------
static void odraz(double& poloha, double& rychlost, int rozmer)
{
    if (poloha < 0)          { poloha = -poloha;                     rychlost = -rychlost; }
    if (poloha > rozmer - 1) { poloha = 2.0 * (rozmer - 1) - poloha; rychlost = -rychlost; }
}

// ---------------------------------------------------------------------
//  Odpuzování buněk (zjednodušená kontaktní inhibice pohybu)
//  Buňka = kruh o poloměru r. Když jsou dvě buňky blíž než r1 + r2,
//  překrývají se:
//    - obě se posunou od sebe po spojnici středů, každá o polovinu
//      překryvu -> po posunu se právě dotýkají,
//    - pokud se buňka pohybovala směrem k té druhé, odrazí se
//      (složka rychlosti ve směru srážky se otočí) - buňka po
//      kontaktu změní směr, jako skutečné buňky.
//  Posunutím jedné dvojice může vzniknout překryv jinde, proto se
//  kontrola opakuje SIM_ITERACE_ODPUZOVANI-krát.
// ---------------------------------------------------------------------
static void odpuzovani(std::vector<Vektor2D>& poloha, std::vector<Vektor2D>& rychlost,
                       const std::vector<double>& polomer)
{
    size_t n = poloha.size();
    for (int iterace = 0; iterace < SIM_ITERACE_ODPUZOVANI; iterace++)
        for (size_t i = 0; i < n; i++)
            for (size_t j = i + 1; j < n; j++)       // každá dvojice jednou
            {
                Vektor2D spojnice = poloha[j] - poloha[i];      // od buňky i k buňce j
                double d = spojnice.delka();                    // vzdálenost středů
                double dmin = polomer[i] + polomer[j];          // vzdálenost při dotyku
                if (d >= dmin || d == 0) continue;              // nepřekrývají se

                // jednotkový vektor od buňky i k buňce j
                Vektor2D smer = spojnice / d;

                // posun obou buněk od sebe o polovinu překryvu
                double polovina = (dmin - d) / 2;
                poloha[i] -= smer * polovina;
                poloha[j] += smer * polovina;

                // odraz rychlosti, pokud buňka míří ke druhé (skalární součin > 0)
                double vi = rychlost[i].skalarniSoucin(smer);
                if (vi > 0) rychlost[i] -= 2 * vi * smer;
                double vj = rychlost[j].skalarniSoucin(smer);
                if (vj < 0) rychlost[j] -= 2 * vj * smer;
            }
}

// ---------------------------------------------------------------------
//  1) SIMULACE POHYBU
// ---------------------------------------------------------------------
std::vector<Trajektorie> simulujPohyb(const std::vector<Bunka>& bunky, const ModelPohybu& model,
                                      int sirka, int vyska)
{
    // --- generátor náhodných čísel (pevný seed = simulace jde zopakovat) ---
    std::mt19937 generator(SIM_SEED);
    std::normal_distribution<double> N01(0.0, 1.0);     // normální rozdělení N(0,1)

    // --- start: poloha = těžiště ze segmentace, náhodná počáteční rychlost ---
    //  (indexy buněk jsou size_t - stejný typ jako vrací .size())
    size_t n = bunky.size();
    std::vector<Trajektorie> traj(n);
    std::vector<Vektor2D> rychlost(n);

    // LAMBDA (lekce 9) = malá funkce zapsaná přímo v kódu:
    //   [&]  zachycení: lambda smí používat okolní proměnné (generator,
    //        N01) přes referenci - bez & by pracovala s jejich kopií
    //   ()   nemá parametry
    //   { }  tělo: vrátí náhodný vektor (N(0,1), N(0,1))
    // Složky se v {...} vyhodnotí vždy zleva doprava -> nejdřív x, pak y.
    auto nahodnyVektor = [&]() { return Vektor2D{N01(generator), N01(generator)}; };

    for (size_t i = 0; i < n; i++)
    {
        traj[i].id = bunky[i].id;
        traj[i].body.reserve(static_cast<size_t>(SIM_SNIMKU));   // počet poloh známe předem
        traj[i].body.push_back({0, bunky[i].sx, bunky[i].sy});
        rychlost[i] = model.pocatecniRychlost(nahodnyVektor());
    }

    // --- poloměr buňky = poloměr kruhu se stejnou plochou: r = sqrt(A / pi) ---
    std::vector<double> polomer(n);
    for (size_t i = 0; i < n; i++) polomer[i] = std::sqrt(bunky[i].plocha / PI);

    // --- časové kroky ---
    //  Nové polohy se počítají do zvláštního pole poloha ("nová časová
    //  vrstva", jako u_new v advekci). Do trajektorie se zapíšou až na
    //  konci kroku - během kroku tak všechny buňky vycházejí ze STEJNÉHO
    //  stavu v čase t-1.
    std::vector<Vektor2D> poloha(n);         // nové polohy v aktuálním kroku
    for (int t = 1; t < SIM_SNIMKU; t++)
    {
        // (a) každá buňka udělá krok podle modelu
        for (size_t i = 0; i < n; i++)
        {
            const Bod& p = traj[i].body.back();      // poslední poloha
            // virtuální metoda: zavolá se krok() Brownova NEBO
            // perzistentního modelu podle toho, jaký model dostala simulace
            Vektor2D krok = model.krok(rychlost[i], nahodnyVektor());
            poloha[i] = Vektor2D{p.x, p.y} + krok;
        }

        // (b) překrývající se buňky se odstrčí od sebe
        if (SIM_ODPUZOVANI) odpuzovani(poloha, rychlost, polomer);

        // (c) odraz od okraje a uložení polohy
        for (size_t i = 0; i < n; i++)
        {
            odraz(poloha[i].x, rychlost[i].x, sirka);
            odraz(poloha[i].y, rychlost[i].y, vyska);
            traj[i].body.push_back({t, poloha[i].x, poloha[i].y});
        }
    }

    return traj;
}

// ---------------------------------------------------------------------
//  2) VYKRESLENÍ SNÍMKŮ SIMULACE
// ---------------------------------------------------------------------
std::vector<Obrazek> vykresliSimulaci(const Obrazek& snimek, const Segmentace& seg,
                                      const std::vector<Trajektorie>& traj)
{
    int W = snimek.sirka(), H = snimek.vyska();

    // --- a) "záplaty": pixely každé buňky relativně k jejímu těžišti ---
    //        (ID buněk jsou 1, 2, 3, ... -> buňka s ID k má index k-1)
    struct Zaplata { std::vector<int> dx, dy; std::vector<unsigned char> jas; };
    std::vector<Zaplata> zaplaty(seg.bunky.size());
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
        {
            int s = seg.stitky[static_cast<size_t>(indexPixelu(x, y, W))];
            if (s == 0) continue;                        // pozadí
            size_t k = static_cast<size_t>(s - 1);      // index buňky
            const Bunka& b = seg.bunky[k];
            zaplaty[k].dx.push_back(x - static_cast<int>(std::lround(b.sx)));
            zaplaty[k].dy.push_back(y - static_cast<int>(std::lround(b.sy)));
            zaplaty[k].jas.push_back(snimek(x, y));
        }

    // --- b) průměrný jas pozadí (pixely mimo buňky) ---
    double suma = 0;
    int pocet = 0;
    for (size_t i = 0; i < snimek.pocetPixelu(); i++)
        if (seg.stitky[i] == 0) { suma += snimek[i]; pocet++; }
    double pozadi = (pocet > 0) ? suma / pocet : 0.0;   // ochrana před dělením nulou

    // --- c) snímky: pozadí se šumem + buňky na nových polohách ---
    std::mt19937 generator(SIM_SEED + 1);
    std::normal_distribution<double> sum(0.0, SIM_SUM);

    std::vector<Obrazek> snimky;
    snimky.reserve(static_cast<size_t>(SIM_SNIMKU));   // jedna alokace místo opakovaného zvětšování
    for (int t = 0; t < SIM_SNIMKU; t++)
    {
        Obrazek f(W, H);                                 // konstruktor: obrázek W x H
        for (auto& v : f)                                // pozadí + šum (každý pixel)
            v = static_cast<unsigned char>(std::clamp(pozadi + sum(generator), 0.0, 255.0));

        for (size_t k = 0; k < traj.size(); k++)         // každou buňku vložit
        {
            // std::lround vrací long -> převod na int
            const Bod& bod = traj[k].body[static_cast<size_t>(t)];
            int cx = static_cast<int>(std::lround(bod.x));
            int cy = static_cast<int>(std::lround(bod.y));
            const Zaplata& z = zaplaty[k];
            for (size_t p = 0; p < z.jas.size(); p++)
            {
                int x = cx + z.dx[p], y = cy + z.dy[p];
                if (x >= 0 && y >= 0 && x < W && y < H) f(x, y) = z.jas[p];
            }
        }
        // std::move: snímek se do vektoru PŘESUNE (předá se jeho paměť),
        // místo aby se kopírovalo všech W x H pixelů; f už dál nepotřebujeme
        snimky.push_back(std::move(f));
    }
    return snimky;
}

// ---------------------------------------------------------------------
//  3) STATISTIKA POHYBU (význam veličin viz simulace.h)
// ---------------------------------------------------------------------
Statistika spocitejStatistiku(const Trajektorie& tr)
{
    Statistika s;
    if (tr.body.size() < 2) return s;     // méně než 2 polohy = žádný pohyb (vše 0)
    for (size_t i = 1; i < tr.body.size(); i++)
        s.draha += std::hypot(tr.body[i].x - tr.body[i - 1].x, tr.body[i].y - tr.body[i - 1].y);
    s.posunuti = std::hypot(tr.body.back().x - tr.body.front().x,
                            tr.body.back().y - tr.body.front().y);
    // size() - 1 je bezpečné: výše je zaručeno size() >= 2
    // (u size_t by 0 - 1 "přeteklo" na obří kladné číslo)
    s.rychlost = s.draha / static_cast<double>(tr.body.size() - 1);   // dráha / počet kroků
    if (s.draha > 0) s.primost  = s.posunuti / s.draha;
    return s;
}
