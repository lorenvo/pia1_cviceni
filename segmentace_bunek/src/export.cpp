// #####################################################################
//  export.cpp - UKLÁDÁNÍ TABULEK (CSV, oddělovač ;)
// #####################################################################
//  CSV = textová tabulka: jeden řádek souboru = jeden řádek tabulky,
//  sloupce oddělené středníkem (Excel v české verzi čárku bere jako
//  desetinnou čárku, středník jako oddělovač sloupců).
//  std::ofstream = soubor otevřený pro zápis; zapisuje se stejně jako
//  do std::cout operátorem <<. Soubor se sám zavře na konci funkce.
// #####################################################################
#include "export.h"
#include <fstream>
#include <iostream>

// ---------------------------------------------------------------------
//  Kontrola, že se soubor podařilo otevřít pro zápis
//  (např. neexistující složka nebo chybějící oprávnění)
// ---------------------------------------------------------------------
static bool jeOtevreny(const std::ofstream& soubor, const std::string& cesta)
{
    if (!soubor.is_open())
    {
        std::cerr << "Chyba: soubor nelze otevrit pro zapis: " << cesta << "\n";
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------
//  Buňky a vzdálenosti sousedů
// ---------------------------------------------------------------------
void ulozCSV(const std::vector<Bunka>& bunky, const std::vector<Dvojice>& dvojice,
             const std::string& slozka)
{
    // seznam buněk
    const std::string cesta1 = slozka + "bunky.csv";
    std::ofstream f1(cesta1);
    if (!jeOtevreny(f1, cesta1)) return;
    f1 << "id;stred_x;stred_y;plocha_px\n";
    for (const auto& b : bunky) f1 << b.id << ";" << b.sx << ";" << b.sy << ";" << b.plocha << "\n";

    // seznam sousedních dvojic
    const std::string cesta2 = slozka + "vzdalenosti.csv";
    std::ofstream f2(cesta2);
    if (!jeOtevreny(f2, cesta2)) return;
    f2 << "id_1;id_2;vzdalenost_px\n";
    for (const auto& d : dvojice) f2 << bunky[d.a].id << ";" << bunky[d.b].id << ";" << d.d << "\n";
}

// ---------------------------------------------------------------------
//  Trajektorie simulace
//    <nazev>_trajektorie.csv - jedna řádka = jedna buňka v jednom snímku
//    <nazev>_souhrn.csv      - jedna řádka = jedna buňka + statistika pohybu
// ---------------------------------------------------------------------
void ulozTrajektorie(const std::vector<Trajektorie>& traj, const std::string& slozka,
                     const std::string& nazev)
{
    const std::string cesta1 = slozka + nazev + "_trajektorie.csv";
    std::ofstream f1(cesta1);
    if (!jeOtevreny(f1, cesta1)) return;
    f1 << "id_bunky;snimek;x;y\n";
    for (const auto& tr : traj)
        for (const auto& p : tr.body)
            f1 << tr.id << ";" << p.t << ";" << p.x << ";" << p.y << "\n";

    const std::string cesta2 = slozka + nazev + "_souhrn.csv";
    std::ofstream f2(cesta2);
    if (!jeOtevreny(f2, cesta2)) return;
    f2 << "id_bunky;draha_px;posunuti_px;rychlost_px_za_snimek;primost\n";
    for (const auto& tr : traj)
    {
        Statistika s = spocitejStatistiku(tr);
        f2 << tr.id << ";" << s.draha << ";" << s.posunuti << ";"
           << s.rychlost << ";" << s.primost << "\n";
    }
}
