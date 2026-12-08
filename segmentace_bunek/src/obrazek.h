// #####################################################################
//  obrazek.h - TŘÍDY OBRÁZKŮ (Obrazek, ObrazekRGB), NAČÍTÁNÍ A UKLÁDÁNÍ
// #####################################################################
#pragma once
#include <string>
#include <vector>
#include <cstddef>   // size_t

// ---------------------------------------------------------------------
//  VOLBA DATOVÝCH TYPŮ
//    unsigned char  - jas pixelu: 1 bajt, rozsah 0-255 = přesně rozsah jasu
//    int            - souřadnice, rozměry, součty jasů (víc než 255);
//                     souřadnice mohou být záporné (soused vlevo od
//                     okraje má x - 1 = -1), proto NE size_t
//    size_t         - velikosti a indexy do kontejnerů (typ, který vrací
//                     .size()); je bez znaménka: u size_t je 0 - 1 =
//                     18 446 744 073 709 551 615, ne -1!
//    double         - těžiště, polohy a rychlosti v simulaci: 15 platných
//                     číslic (float má jen 7 -> rychleji roste
//                     zaokrouhlovací chyba)
//  Převody mezi typy jsou v kódu vždy výslovně (static_cast<...>).
//
//  ULOŽENÍ V PAMĚTI A CACHE
//    Pixely jsou uložené po řádcích v jednom souvislém poli:
//        index = y * sirka + x
//    Cykly proto procházejí obrázek "for (y) { for (x) }" - pixely jdou
//    v paměti těsně za sebou. Procesor si paměť načítá do rychlé cache
//    po celých blocích, takže sousední pixely už má připravené.
//    Opačné pořadí cyklů (nejdřív x, pak y) by skákalo v paměti o celý
//    řádek a bylo by výrazně pomalejší.
// ---------------------------------------------------------------------

// ---------------------------------------------------------------------
//  2D OBRÁZEK V 1D POLI
//    Obrázek je dvourozměrný, ale je uložený v JEDNOM poli po řádcích
//    (nejdřív celý řádek 0, pak řádek 1, ...). Pixel (x, y) má index
//        y * sirka + x      (přeskočím y celých řádků a posunu se o x)
//    Proč ne std::vector<std::vector<unsigned char>> (pole řádků)?
//      - 1D pole = jeden souvislý blok paměti a jediná alokace,
//      - pole řádků = každý řádek zvlášť jinde v paměti -> pomalejší
//        a hůř využívá cache.
//    Opačný převod: x = index % sirka, y = index / sirka
//    Sousedé v 1D poli: vlevo index - 1, vpravo index + 1,
//                       nahoru index - sirka, dolů index + sirka
// ---------------------------------------------------------------------

// Převod souřadnic (x, y) na index do 1D pole uloženého po řádcích.
// constexpr = překladač ji umí vyhodnotit už při překladu; je to stejně
// rychlé, jako kdyby vzorec byl napsaný přímo na místě použití.
constexpr int indexPixelu(int x, int y, int sirka) { return y * sirka + x; }

// ---------------------------------------------------------------------
//  TŘÍDY OBRÁZKŮ (lekce 6-7, podle vzoru třídy Matrix)
//    - data (rozměry a pixely) jsou PRIVATE: zvenku nejdou změnit,
//      takže vždy platí "počet pixelů = šířka * výška",
//    - rozměry se čtou přes gettery sirka(), vyska(),
//    - pixel se čte/zapisuje přes přetížený operátor: img(x, y),
//    - krátké metody jsou definované přímo ve třídě (jsou pak "inline"
//      = stejně rychlé jako přímý přístup k poli); delší metody
//      (konstruktor, nacti, uloz) jsou v obrazek.cpp jako Obrazek::...
// ---------------------------------------------------------------------

// Šedotónový obrázek: 1 bajt na pixel (0 = černá, 255 = bílá).
class Obrazek
{
public:
    // --- konstruktory ---
    Obrazek() = default;                                       // prázdný obrázek 0 x 0
    Obrazek(int sirka, int vyska, unsigned char hodnota = 0);  // vyplněný hodnotou

    // --- přístup k pixelu přes souřadnice: img(x, y) ---
    //  index je int (souřadnice), vector chce size_t -> výslovný převod
    unsigned char& operator()(int x, int y)       { return px_[static_cast<size_t>(indexPixelu(x, y, sirka_))]; }  // čtení i zápis
    unsigned char  operator()(int x, int y) const { return px_[static_cast<size_t>(indexPixelu(x, y, sirka_))]; }  // jen čtení

    // --- přístup k pixelu přes index do 1D pole: img[i] ---
    unsigned char& operator[](size_t i)       { return px_[i]; }
    unsigned char  operator[](size_t i) const { return px_[i]; }

    // --- iterátory: obrázek jde projít jako kontejner ---
    //  for (auto& v : img) { ... }   nebo   std::transform(img.begin(), img.end(), ...)
    //  (vrací iterátory vnitřního vektoru; samotný vektor zůstává private)
    std::vector<unsigned char>::iterator       begin()       { return px_.begin(); }
    std::vector<unsigned char>::iterator       end()         { return px_.end(); }
    std::vector<unsigned char>::const_iterator begin() const { return px_.begin(); }
    std::vector<unsigned char>::const_iterator end()   const { return px_.end(); }

    // --- gettery ---
    int sirka() const { return sirka_; }
    int vyska() const { return vyska_; }
    size_t pocetPixelu() const { return px_.size(); }

    // --- načtení a uložení ---
    bool nacti(const std::string& cesta);        // JPG/PNG -> šedotón; false = chyba
    bool uloz(const std::string& cesta) const;   // PNG; false = chyba

private:
    int sirka_ = 0, vyska_ = 0;                  // podtržítko = členská proměnná
    std::vector<unsigned char> px_;
};

// Barevný obrázek: 3 bajty na pixel (R, G, B)
class ObrazekRGB
{
public:
    ObrazekRGB() = default;
    ObrazekRGB(int sirka, int vyska);            // černý obrázek

    // Převod šedotónu na barvu: R = G = B = jas * jasProcent / 100
    // (jasProcent < 100 obrázek ztmaví, aby barevné čáry víc vynikly).
    // explicit = převod se nestane "potichu" (např. při předání Obrazku
    // do funkce, která chce ObrazekRGB) - musí se napsat výslovně.
    explicit ObrazekRGB(const Obrazek& sedy, int jasProcent = 100);

    // Obarví pixel (x, y); pixely mimo obrázek se ignorují
    void nastav(int x, int y, unsigned char r, unsigned char g, unsigned char b)
    {
        if (x < 0 || y < 0 || x >= sirka_ || y >= vyska_) return;  // mimo obrázek
        size_t i = 3 * static_cast<size_t>(indexPixelu(x, y, sirka_));   // 3 bajty na pixel
        px_[i] = r; px_[i + 1] = g; px_[i + 2] = b;
    }

    int sirka() const { return sirka_; }
    int vyska() const { return vyska_; }

    bool uloz(const std::string& cesta) const;   // PNG; false = chyba

private:
    int sirka_ = 0, vyska_ = 0;
    std::vector<unsigned char> px_;
};
