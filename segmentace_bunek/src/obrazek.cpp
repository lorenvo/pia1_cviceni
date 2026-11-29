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
//  Načtení snímku
//  stb_image načte JPG/PNG a rovnou ho převede na šedotón (1 kanál)
//
//  UKAZATEL vs. VECTOR:
//    stbi_load vrací ukazatel (unsigned char*) = adresu paměti, kterou
//    knihovna alokovala. Tuto paměť musíme sami uvolnit (stbi_image_free),
//    jinak by zůstala obsazená (memory leak).
//    Proto data hned zkopírujeme do std::vector - ten si paměť spravuje
//    sám a uvolní ji automaticky, když obrázek zanikne.
//  Metoda třídy má přístup k private členům (sirka_, vyska_, px_).
// ---------------------------------------------------------------------
bool Obrazek::nacti(const std::string& cesta)
{
    int kanaly;
    unsigned char* data = stbi_load(cesta.c_str(), &sirka_, &vyska_, &kanaly, 1);
    if (!data) return false;                               // soubor nenalezen
    px_.assign(data, data + sirka_ * vyska_);              // kopie do vektoru (ukazatel + počet = konec dat)
    stbi_image_free(data);                                 // uvolnění paměti knihovny
    return true;
}

// ---------------------------------------------------------------------
//  Uložení PNG
//  poslední parametr stbi_write_png = počet bajtů na řádek;
//  stbi_write_png vrací 0, když se zápis nepovede -> vypíšeme chybu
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
