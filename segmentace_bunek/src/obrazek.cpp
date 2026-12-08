// #####################################################################
//  obrazek.cpp - NAČÍTÁNÍ A UKLÁDÁNÍ OBRÁZKŮ
// #####################################################################
//  Knihovny stb_image (načtení JPG/PNG) a stb_image_write (uložení PNG).
//  #define ..._IMPLEMENTATION smí být jen v JEDNOM .cpp souboru celého
//  projektu - jinak by linker hlásil, že funkce jsou definované dvakrát.
// #####################################################################
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "obrazek.h"
#include <iostream>

// ---------------------------------------------------------------------
//  Konstruktory - vytvoří obrázek daných rozměrů
//  ": sirka_(sirka), ..." = inicializační seznam (nastaví členy dřív,
//  než se spustí tělo konstruktoru)
// ---------------------------------------------------------------------
Obrazek::Obrazek(int sirka, int vyska, unsigned char hodnota)
    : sirka_(sirka), vyska_(vyska),
      px_(static_cast<size_t>(sirka) * static_cast<size_t>(vyska), hodnota)
{
}

ObrazekRGB::ObrazekRGB(int sirka, int vyska)
    : sirka_(sirka), vyska_(vyska),
      px_(3 * static_cast<size_t>(sirka) * static_cast<size_t>(vyska), 0)
{
}

// ---------------------------------------------------------------------
//  Převod šedotónu na RGB
//  ": ObrazekRGB(sedy.sirka(), sedy.vyska())" = DELEGUJÍCÍ konstruktor:
//  nejdřív se zavolá konstruktor výše (vytvoří černý obrázek správné
//  velikosti), pak tělo jen doplní jas. Kód pro alokaci tak není dvakrát.
// ---------------------------------------------------------------------
ObrazekRGB::ObrazekRGB(const Obrazek& sedy, int jasProcent)
    : ObrazekRGB(sedy.sirka(), sedy.vyska())
{
    for (size_t i = 0; i < sedy.pocetPixelu(); i++)
        px_[3 * i] = px_[3 * i + 1] = px_[3 * i + 2] =
            static_cast<unsigned char>(sedy[i] * jasProcent / 100);   // int -> 0..255
}

// ---------------------------------------------------------------------
//  Načtení snímku
//  stb_image načte JPG/PNG a rovnou ho převede na šedotón (1 kanál)
//
//  UKAZATEL vs. VECTOR:
//    stbi_load vrací ukazatel (unsigned char*) = adresu paměti, kterou
//    knihovna alokovala. Tuto paměť musíme sami uvolnit (stbi_image_free),
//    jinak by zůstala obsazená (memory leak).
//    Proto data hned zkopírujeme do std::vector - ten si paměť spravuje
//    sám a uvolní ji automaticky, když obrázek zanikne.
//  Rozměry se načtou nejdřív do lokálních w, h a do členů se zapíšou až
//  po úspěšném načtení -> při chybě zůstane obrázek beze změny.
//  Metoda třídy má přístup k private členům (sirka_, vyska_, px_).
// ---------------------------------------------------------------------
bool Obrazek::nacti(const std::string& cesta)
{
    int w = 0, h = 0, kanaly = 0;
    unsigned char* data = stbi_load(cesta.c_str(), &w, &h, &kanaly, 1);
    if (!data) return false;                               // soubor nenalezen / nečitelný
    sirka_ = w;
    vyska_ = h;
    px_.assign(data, data + static_cast<size_t>(w) * static_cast<size_t>(h));  // kopie do vektoru
    stbi_image_free(data);                                 // uvolnění paměti knihovny
    return true;
}

// ---------------------------------------------------------------------
//  Uložení PNG
//  poslední parametr stbi_write_png = počet bajtů na řádek;
//  stbi_write_png vrací 0, když se zápis nepovede -> vypíšeme chybu.
//  (Míru komprese PNG lze nastavit proměnnou stbi_write_png_compression_level;
//   vyzkoušeli jsme ji snížit, ale program to nezrychlilo -> výchozí hodnota.)
// ---------------------------------------------------------------------
bool Obrazek::uloz(const std::string& cesta) const
{
    if (!stbi_write_png(cesta.c_str(), sirka_, vyska_, 1, px_.data(), sirka_))
    {
        std::cerr << "Chyba: obrazek nelze ulozit: " << cesta << "\n";
        return false;
    }
    return true;
}

bool ObrazekRGB::uloz(const std::string& cesta) const
{
    if (!stbi_write_png(cesta.c_str(), sirka_, vyska_, 3, px_.data(), 3 * sirka_))
    {
        std::cerr << "Chyba: obrazek nelze ulozit: " << cesta << "\n";
        return false;
    }
    return true;
}
