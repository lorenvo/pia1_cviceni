// #####################################################################
//
//   SEGMENTACE A SIMULACE POHYBU BUNĚČNÝCH JADER
//
// #####################################################################
//
//  SPUŠTĚNÍ
//     ./build/segmentace [vstupni_snimek] [vystupni_slozka]
//     bez argumentů: data/input/mikroskop_bunky.jpg -> data/output/
//     ./build/segmentace --help   vypíše nápovědu
//
//  A) ANALÝZA SNÍMKU
//     Najde jádra buněk, spočítá jejich těžiště a vzdálenosti
//     k nejbližším sousedům.
//       vstup : data/input/mikroskop_bunky.jpg (nebo 1. argument)
//       výstup: data/output/1_maska.png, 2_obrysy.png, 3_vzdalenosti.png,
//               bunky.csv, vzdalenosti.csv
//
//  B) SIMULACE POHYBU
//     Vysegmentované buňky se rozpohybují dvěma modely:
//       - Brownův pohyb (pro srovnání)
//       - perzistentní náhodná procházka (biologicky správný model)
//       výstup: data/output/4_drahy_brown.png, 4_drahy_perzistentni.png,
//               animace_brown/f000.png ..., animace_perzistentni/f000.png ...,
//               brown_trajektorie.csv, brown_souhrn.csv,
//               perzistentni_trajektorie.csv, perzistentni_souhrn.csv
//
//  MODULY (složka src/)
//    parametry.h          všechny nastavitelné konstanty
//    obrazek.h/.cpp       třídy Obrazek a ObrazekRGB, načítání a ukládání
//    vektor2d.h           2D vektor s přetíženými operátory (+, -, *, /)
//    segmentace.h/.cpp    rozpoznání buněk v jednom snímku
//    sousede.h/.cpp       nejbližší sousedé a vzdálenosti
//    model_pohybu.h/.cpp  modely pohybu: ModelPohybu -> BrownuvPohyb, PerzistentniPohyb
//    simulace.h/.cpp      simulace pohybu buněk + statistika pohybu
//    kresleni.h/.cpp      obrysy, čáry, křížky, čísla, trajektorie
//    export.h/.cpp        CSV tabulky
//    main.cpp             tento soubor - řídí celý výpočet
//
// #####################################################################
#include "parametry.h"
#include "obrazek.h"
#include "segmentace.h"
#include "sousede.h"
#include "simulace.h"
#include "kresleni.h"
#include "export.h"

#include <iostream>
#include <string>
#include <map>
#include <memory>      // std::unique_ptr, std::make_unique
#include <numeric>     // std::accumulate
#include <cstdlib>     // EXIT_SUCCESS, EXIT_FAILURE
#include <cstdio>      // snprintf
#include <cmath>       // lround
#include <filesystem>  // vytvoření výstupních složek
#include <system_error> // std::error_code

// #####################################################################
//  POMOCNÉ FUNKCE - každá dělá jednu věc
// #####################################################################

// ---------------------------------------------------------------------
//  Obrázek vzdáleností: spojnice sousedů, křížky v těžištích a kóty
//  (souřadnice jsou double, kreslí se do celých pixelů -> static_cast<int>,
//   který desetinnou část usekne: 2.9 -> 2)
// ---------------------------------------------------------------------
void kresliVzdalenosti(ObrazekRGB& img, const std::vector<Bunka>& bunky,
                       const std::vector<Dvojice>& dvojice)
{
    for (const auto& d : dvojice)              // modré spojnice
        kresliCaru(img, static_cast<int>(bunky[d.a].sx), static_cast<int>(bunky[d.a].sy),
                        static_cast<int>(bunky[d.b].sx), static_cast<int>(bunky[d.b].sy),
                        0, 160, 255);
    for (const auto& b : bunky)                // červené křížky v těžištích
        kresliKrizek(img, static_cast<int>(b.sx), static_cast<int>(b.sy), 3);
    for (const auto& d : dvojice)              // žluté popisky doprostřed úsečky
        kresliCislo(img, static_cast<int>((bunky[d.a].sx + bunky[d.b].sx) / 2 + 2),
                         static_cast<int>((bunky[d.a].sy + bunky[d.b].sy) / 2 + 2),
                         static_cast<int>(std::lround(d.d)), 1);   // vzdálenost zaokrouhlená
}

// ---------------------------------------------------------------------
//  Obrázek celých drah všech buněk přes původní (ztmavený) snímek
// ---------------------------------------------------------------------
void ulozObrazekDrah(const Obrazek& snimek, const std::vector<Trajektorie>& traj,
                     const std::string& cesta)
{
    ObrazekRGB drahy(snimek, 60);              // ztmavený snímek (60 % jasu)
    for (const auto& tr : traj)
    {
        kresliTrajektorii(drahy, tr, 0, SIM_SNIMKU - 1);
        unsigned char r, g, b;
        barvaTrajektorie(tr.id, r, g, b);
        kresliKrizek(drahy, static_cast<int>(tr.body.back().x),       // konec dráhy
                            static_cast<int>(tr.body.back().y), 2, r, g, b);
    }
    drahy.uloz(cesta);
}

// ---------------------------------------------------------------------
//  Animace: každý snímek simulace s "ocásky" posledních poloh buněk
//  -> slozka/f000.png, f001.png, ...
// ---------------------------------------------------------------------
void ulozAnimaci(const std::vector<Obrazek>& snimky, const std::vector<Trajektorie>& traj,
                 const std::string& slozka)
{
    std::filesystem::create_directories(slozka);
    for (int t = 0; t < SIM_SNIMKU; t++)
    {
        ObrazekRGB snimekRGB(snimky[static_cast<size_t>(t)]);
        for (const auto& tr : traj)
        {
            kresliTrajektorii(snimekRGB, tr, t - DELKA_OCASKU, t);
            unsigned char r, g, b;
            barvaTrajektorie(tr.id, r, g, b);
            const Bod& bod = tr.body[static_cast<size_t>(t)];   // poloha v čase t
            kresliKrizek(snimekRGB, static_cast<int>(bod.x), static_cast<int>(bod.y), 3, r, g, b);
        }
        char jmeno[32];
        std::snprintf(jmeno, sizeof(jmeno), "/f%03d.png", t);
        snimekRGB.uloz(slozka + jmeno);
    }
}

// ---------------------------------------------------------------------
//  Průměrná statistika pohybu všech buněk -> výpis do konzole
// ---------------------------------------------------------------------
void vypisPrumernouStatistiku(const std::vector<Trajektorie>& traj, const std::string& nazev)
{
    if (traj.empty())                        // kontrola vstupu: dělení nulou
    {
        std::cerr << "  " << nazev << ": zadne trajektorie, statistiku nelze spocitat\n";
        return;
    }

    // std::accumulate projde všechny trajektorie a "nasčítá" je:
    //   začne s prázdnou statistikou Statistika{} a pro každou
    //   trajektorii zavolá lambdu (průběžný součet, další trajektorie)
    Statistika soucet = std::accumulate(traj.begin(), traj.end(), Statistika{},
        [](Statistika s, const Trajektorie& tr)
        {
            Statistika st = spocitejStatistiku(tr);
            s.draha    += st.draha;     s.posunuti += st.posunuti;
            s.rychlost += st.rychlost;  s.primost  += st.primost;
            return s;
        });

    double n = static_cast<double>(traj.size());          // počet buněk pro průměr
    std::cout << "  " << nazev << ": prumerna draha " << soucet.draha / n
              << " px, posunuti " << soucet.posunuti / n
              << " px, rychlost " << soucet.rychlost / n
              << " px/snimek, primost " << soucet.primost / n << "\n";
}

// #####################################################################
//  HLAVNÍ ČÁSTI PROGRAMU
// #####################################################################

// =====================================================================
//  A) ANALÝZA SNÍMKU
//  sousedé -> 3 obrázky + 2 tabulky
// =====================================================================
void analyzaSnimku(const Obrazek& snimek, const Segmentace& s, const std::string& vystup)
{
    std::cout << "=== A) ANALYZA SNIMKU ===\n";
    std::cout << "Otsu prah: " << s.prah << "\n";
    std::cout << "Nalezeno bunek: " << s.bunky.size() << "\n";

    std::vector<Dvojice> dvojice = najdiSousedy(s.bunky, K_SOUSEDU);

    // --- výstup 1: binární maska ---
    s.maska.uloz(vystup + "1_maska.png");

    // --- výstup 2: snímek se zelenými obrysy ---
    ObrazekRGB obrysy(snimek);                // šedý snímek -> barevný
    kresliObrysy(obrysy, s.stitky);
    obrysy.uloz(vystup + "2_obrysy.png");

    // --- výstup 3: obrysy + spojnice + středy + kóty ---
    ObrazekRGB kota = obrysy;
    kresliVzdalenosti(kota, s.bunky, dvojice);
    kota.uloz(vystup + "3_vzdalenosti.png");

    // --- výstup 4: tabulky ---
    ulozCSV(s.bunky, dvojice, vystup);
}

// =====================================================================
//  B) SIMULACE POHYBU
//  pro každý model: simulace -> snímky -> obrázek drah + animace
//  -> tabulky + průměrná statistika do konzole
// =====================================================================
void simulacePohybu(const Obrazek& snimek, const Segmentace& s, const std::string& vystup)
{
    std::cout << "\n=== B) SIMULACE POHYBU ===\n";
    std::cout << "Snimku: " << SIM_SNIMKU << ", rychlost S = " << SIM_RYCHLOST
              << " px/snimek, perzistence P = " << SIM_PERZISTENCE << " snimku\n";

    // std::map = slovník "klíč -> hodnota": název modelu -> model.
    // Map je seřazená podle klíče: "brown" < "perzistentni".
    //
    // Hodnoty jsou std::unique_ptr<ModelPohybu> (chytrý ukazatel, lekce 9):
    //   - polymorfismus funguje jen přes ukazatel nebo referenci na
    //     základní třídu -> do jedné mapy tak dáme RŮZNÉ odvozené modely,
    //   - unique_ptr objekt "vlastní" a sám ho smaže, když zanikne
    //     (žádné ruční new / delete jako v lekci 8),
    //   - std::make_unique<Typ>(argumenty) vytvoří objekt i ukazatel.
    std::map<std::string, std::unique_ptr<ModelPohybu>> modely;
    modely["brown"]        = std::make_unique<BrownuvPohyb>(SIM_RYCHLOST, SIM_PERZISTENCE);
    modely["perzistentni"] = std::make_unique<PerzistentniPohyb>(SIM_RYCHLOST, SIM_PERZISTENCE);

    for (const auto& dvojice : modely)       // dvojice.first = klíč, .second = hodnota
    {
        const std::string& nazev  = dvojice.first;
        const ModelPohybu& model  = *dvojice.second;   // * = objekt, na který ukazatel ukazuje

        std::vector<Trajektorie> traj = simulujPohyb(s.bunky, model, snimek.sirka(), snimek.vyska());
        std::vector<Obrazek> snimky   = vykresliSimulaci(snimek, s, traj);

        ulozObrazekDrah(snimek, traj, vystup + "4_drahy_" + nazev + ".png");
        ulozAnimaci(snimky, traj, vystup + "animace_" + nazev);
        ulozTrajektorie(traj, vystup, nazev);
        vypisPrumernouStatistiku(traj, nazev);
    }
}

// =====================================================================
//  Nápověda k použití programu (vypíše se při -h / --help nebo chybě)
// =====================================================================
void vypisNapovedu(const char* jmenoProgramu)
{
    std::cout << "Pouziti: " << jmenoProgramu << " [vstupni_snimek] [vystupni_slozka]\n"
              << "  bez argumentu se pouzije:\n"
              << "    vstupni snimek : " << VYCHOZI_VSTUP << "\n"
              << "    vystupni slozka: " << VYCHOZI_VYSTUP << "\n"
              << "  -h, --help   vypise tuto napovedu\n";
}

// =====================================================================
//  main - zpracuje argumenty, načte snímek, segmentuje ho
//  a spustí obě části
//
//  argc = počet argumentů VČETNĚ jména programu
//  argv = pole textů: argv[0] = jméno programu, argv[1] = 1. argument, ...
//  příklad: ./segmentace snimek.jpg vysledky/
//           -> argc = 3, argv[1] = "snimek.jpg", argv[2] = "vysledky/"
// =====================================================================
int main(int argc, char* argv[])
{
    // --- zpracování argumentů příkazové řádky ---
    std::string vstup  = VYCHOZI_VSTUP;
    std::string vystup = VYCHOZI_VYSTUP;

    if (argc > 1)                                   // 1. argument: snímek nebo nápověda
    {
        std::string prvni = argv[1];
        if (prvni == "-h" || prvni == "--help")
        {
            vypisNapovedu(argv[0]);
            return EXIT_SUCCESS;
        }
        vstup = prvni;
    }
    if (argc > 2) vystup = argv[2];                 // 2. argument: výstupní složka
    if (argc > 3)                                   // víc argumentů program nezná
    {
        std::cerr << "Chyba: prilis mnoho argumentu.\n";
        vypisNapovedu(argv[0]);
        return EXIT_FAILURE;
    }
    if (vystup.empty()) vystup = "./";              // prázdný argument = aktuální složka
    else if (vystup.back() != '/') vystup += '/';   // složka musí končit lomítkem

    // vytvoří výstupní složku, pokud chybí; chyba (např. chybí oprávnění)
    // se vrátí v proměnné "chyba" místo výjimky, která by program shodila
    std::error_code chyba;
    std::filesystem::create_directories(vystup, chyba);
    if (chyba)
    {
        std::cerr << "Chyba: vystupni slozku nelze vytvorit: " << vystup
                  << " (" << chyba.message() << ")\n";
        return EXIT_FAILURE;
    }

    // --- načtení a segmentace (společné pro A i B) ---
    Obrazek snimek;
    if (!snimek.nacti(vstup))
    {
        std::cerr << "Chyba: obrazek se nepodarilo nacist: " << vstup << "\n";
        return EXIT_FAILURE;
    }
    std::cout << "Nacteno " << vstup << " (" << snimek.sirka() << " x " << snimek.vyska() << " px)\n";
    Segmentace s = segmentuj(snimek);
    if (s.bunky.empty())                     // kontrola: bez buněk nemá smysl pokračovat
    {
        std::cerr << "Chyba: na snimku nebyla nalezena zadna bunka "
                  << "(zkontrolujte snimek nebo parametry segmentace).\n";
        return EXIT_FAILURE;
    }

    analyzaSnimku(snimek, s, vystup);      // část A
    simulacePohybu(snimek, s, vystup);     // část B

    std::cout << "\nHotovo, vysledky jsou ve slozce " << vystup << std::endl;
    return EXIT_SUCCESS;
}
