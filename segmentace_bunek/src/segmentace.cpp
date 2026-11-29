// #####################################################################
//  segmentace.cpp - ROZPOZNÁNÍ BUNĚK V JEDNOM SNÍMKU
// #####################################################################
//  Pomocné funkce (rozmaz, logaritmuj, otsuPrah, ...) jsou "static":
//  jsou vidět jen v tomto souboru. Navenek modul nabízí jen segmentuj().
// #####################################################################
#include "segmentace.h"
#include "parametry.h"
#include <queue>
#include <cmath>
#include <algorithm>
#include <array>

// ---------------------------------------------------------------------
//  1) Rozmazání (průměrovací filtr)
//  Každý pixel nahradí průměrem čtverce (2r+1)x(2r+1) kolem sebe.
//  Malé r = potlačení šumu, velké r = průměrný jas okolí.
//
//  Zrychlení: součet přes čtverec = součet přes řádek, pak přes sloupec.
//  Místo (2r+1)^2 sčítání na pixel stačí 2*(2r+1).
// ---------------------------------------------------------------------
static Obrazek rozmaz(const Obrazek& img, int r)
{
    int W = img.sirka(), H = img.vyska();
    // mezivýsledek: součty ve vodorovném směru
    // (typ int, ne unsigned char: součet až 31 x 31 x 255 = 245 055
    //  by se do 1 bajtu nevešel a "přetekl" by)
    std::vector<int> radky(W * H);

    // krok 1: vodorovné součty
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
        {
            int suma = 0;
            for (int dx = -r; dx <= r; dx++)
            {
                int xx = x + dx;
                if (xx >= 0 && xx < W) suma += img(xx, y);
            }
            radky[indexPixelu(x, y, W)] = suma;
        }

    // krok 2: svislé součty mezivýsledku a vydělení počtem pixelů
    //  Výsledek se zapisuje do NOVÉHO obrázku "out", vstup "img" se
    //  nemění. Stejný princip jako dvě časové vrstvy u, u_new v advekci:
    //  kdyby se psalo přímo do vstupu, už přepsané (rozmazané) pixely
    //  by ovlivnily výpočet svých sousedů.
    Obrazek out = img;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
        {
            int suma = 0;
            for (int dy = -r; dy <= r; dy++)
            {
                int yy = y + dy;
                if (yy >= 0 && yy < H) suma += radky[indexPixelu(x, yy, W)];
            }
            // počet sečtených pixelů (u okraje obrázku je čtverec oříznutý)
            int nx = std::min(x + r, W - 1) - std::max(x - r, 0) + 1;
            int ny = std::min(y + r, H - 1) - std::max(y - r, 0) + 1;
            out(x, y) = static_cast<unsigned char>(suma / (nx * ny));   // průměr 0..255
        }
    return out;
}

// ---------------------------------------------------------------------
//  2) Logaritmická transformace jasu
//  Roztáhne tmavé hodnoty, stlačí světlé -> Otsu nepřehlédne
//  slabě svítící jádra. Používá se jen pro výpočet prahu.
// ---------------------------------------------------------------------
static Obrazek logaritmuj(const Obrazek& img)
{
    Obrazek out = img;
    // std::transform(začátek, konec, kam_zapsat, lambda): na každý pixel
    // zavolá lambdu a výsledek zapíše (tady zpět do stejného pole)
    std::transform(out.pixely().begin(), out.pixely().end(), out.pixely().begin(),
                   [](unsigned char v)
                   {
                       return static_cast<unsigned char>(255.0 * std::log(1.0 + v) / std::log(256.0));
                   });
    return out;
}

// ---------------------------------------------------------------------
//  3) Otsuova metoda - automatický práh
//  Vyzkouší všechny prahy 0-255 a vybere ten, při kterém se skupiny
//  "pozadí" a "buňky" nejvíce liší (max. mezitřídní rozptyl).
// ---------------------------------------------------------------------
static int otsuPrah(const Obrazek& img)
{
    // histogram: kolik pixelů má jas 0, 1, ..., 255
    std::vector<double> hist(256, 0);
    for (unsigned char v : img.pixely()) hist[v]++;

    double N = static_cast<double>(img.pocetPixelu());
    double sumaVse = 0;
    for (int i = 0; i < 256; i++) sumaVse += i * hist[i];

    // hledání prahu s největším rozptylem mezi třídami
    double w0 = 0, suma0 = 0, nejlepsi = 0;
    int prah = 0;
    for (int t = 0; t < 256; t++)
    {
        w0 += hist[t];                 // počet pixelů v třídě "pozadí"
        if (w0 == 0) continue;
        double w1 = N - w0;            // počet pixelů v třídě "buňka"
        if (w1 == 0) break;
        suma0 += t * hist[t];
        double m0 = suma0 / w0;                 // střední jas pozadí
        double m1 = (sumaVse - suma0) / w1;     // střední jas buněk
        double rozptyl = w0 * w1 * (m0 - m1) * (m0 - m1); // rozptyl mezi třídami
        if (rozptyl > nejlepsi) { nejlepsi = rozptyl; prah = t; }
    }
    return prah;
}

// ---------------------------------------------------------------------
//  4) Prahování -> binární maska (255 = buňka, 0 = pozadí)
//  Pixel je buňka, když splní OBĚ podmínky:
//    a) je světlejší než globální práh (Otsu)   -> není to pozadí
//    b) je světlejší než průměr svého okolí + C -> oddělí dotýkající
//       se jádra (mezera mezi nimi je tmavší než okolí)
// ---------------------------------------------------------------------
static Obrazek prahuj(const Obrazek& img, const Obrazek& lokalniPrumer, int prah, int C)
{
    Obrazek maska = img;
    // std::transform se DVĚMA vstupy: bere zároveň pixel snímku (v)
    // a pixel lokálního průměru (prumer) a výsledek zapíše do masky.
    // [prah, C] = lambda si "zachytí" (zkopíruje) proměnné prah a C
    // z okolní funkce, jinak by je uvnitř neviděla.
    std::transform(img.pixely().begin(), img.pixely().end(),
                   lokalniPrumer.pixely().begin(),
                   maska.pixely().begin(),
                   [prah, C](unsigned char v, unsigned char prumer) -> unsigned char
                   {
                       return (v > prah && v > prumer + C) ? 255 : 0;
                   });
    return maska;
}

// ---------------------------------------------------------------------
//  5) Vyplnění děr
//  Tmavá jadérka vytvoří v masce díry. Pozadí "zaplavíme" od okraje
//  obrázku; černé pixely, kam se záplava nedostala, jsou díry uvnitř
//  buňky -> přebarvíme je na bílou.
// ---------------------------------------------------------------------
static void vyplnDiry(Obrazek& maska)
{
    int W = maska.sirka(), H = maska.vyska();
    std::vector<bool> venku(W * H, false);    // true = vnější pozadí

    // start záplavy: všechny pixely na okraji obrázku
    std::queue<int> fronta;
    for (int x = 0; x < W; x++)                    // horní a dolní okraj
    {
        fronta.push(indexPixelu(x, 0, W));
        fronta.push(indexPixelu(x, H - 1, W));
    }
    for (int y = 0; y < H; y++)                    // levý a pravý okraj
    {
        fronta.push(indexPixelu(0, y, W));
        fronta.push(indexPixelu(W - 1, y, W));
    }

    // šíření záplavy po černých pixelech (BFS)
    while (!fronta.empty())
    {
        int p = fronta.front(); fronta.pop();
        if (venku[p] || maska[p] == 255) continue;   // navštívený nebo bílý -> dál ne
        venku[p] = true;
        int x = p % W, y = p / W;
        if (x > 0)     fronta.push(p - 1);   // vlevo
        if (x < W - 1) fronta.push(p + 1);   // vpravo
        if (y > 0)     fronta.push(p - W);   // nahoru (o celý řádek zpět)
        if (y < H - 1) fronta.push(p + W);   // dolů (o celý řádek dál)
    }

    // co nebylo zaplaveno, patří buňce (včetně děr)
    for (int i = 0; i < W * H; i++)
        if (!venku[i]) maska[i] = 255;
}

// ---------------------------------------------------------------------
//  6) Označení buněk (connected components) + těžiště
//  Každá souvislá bílá oblast dostane vlastní ID (flood fill / BFS).
//  Oblasti menší než minPlocha se zahodí jako šum.
//  Těžiště S = [průměr X, průměr Y] všech pixelů buňky.
// ---------------------------------------------------------------------
static std::vector<Bunka> oznacBunky(Obrazek& maska, std::vector<int>& stitky, int minPlocha)
{
    int W = maska.sirka(), H = maska.vyska();
    stitky.assign(W * H, 0);                       // ID buňky pro každý pixel (0 = pozadí)
    std::vector<Bunka> bunky;
    // 4 směry: vpravo, vlevo, dolů, nahoru
    const std::array<int, 4> dx = {1, -1, 0, 0};
    const std::array<int, 4> dy = {0, 0, 1, -1};
    int dalsiID = 1;

    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
        {
            // hledáme bílý pixel, který ještě nepatří žádné buňce
            if (maska(x, y) == 0 || stitky[indexPixelu(x, y, W)] != 0) continue;

            // --- nová buňka -> flood fill celé oblasti ---
            std::vector<int> pixelyBunky;
            std::queue<int> fronta;
            fronta.push(indexPixelu(x, y, W));
            stitky[indexPixelu(x, y, W)] = dalsiID;
            while (!fronta.empty())
            {
                int p = fronta.front(); fronta.pop();
                pixelyBunky.push_back(p);
                int px = p % W, py = p / W;
                for (size_t k = 0; k < dx.size(); k++) // kontrola 4 sousedů
                {
                    int nx = px + dx[k], ny = py + dy[k];
                    if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
                    int q = indexPixelu(nx, ny, W);
                    if (maska[q] == 255 && stitky[q] == 0)
                    {
                        stitky[q] = dalsiID;           // soused patří stejné buňce
                        fronta.push(q);
                    }
                }
            }

            // --- filtr šumu: malé oblasti smazat ---
            if (pixelyBunky.size() < static_cast<size_t>(minPlocha))
            {
                for (int p : pixelyBunky) { stitky[p] = -1; maska[p] = 0; }
                continue;
            }

            // --- uložení buňky + výpočet těžiště ---
            Bunka b;
            b.id = dalsiID++;
            b.plocha = static_cast<int>(pixelyBunky.size());
            for (int p : pixelyBunky) { b.sx += p % W; b.sy += p / W; }
            b.sx /= b.plocha;
            b.sy /= b.plocha;
            bunky.push_back(b);
        }

    // smazaný šum (štítek -1) zpět na pozadí (0):
    // std::replace_if nahradí každý prvek, pro který lambda vrátí true
    std::replace_if(stitky.begin(), stitky.end(), [](int s) { return s < 0; }, 0);
    return bunky;
}

// ---------------------------------------------------------------------
//  CELÁ SEGMENTACE JEDNOHO SNÍMKU (kroky 1 - 6 za sebou)
//  Výsledek používá analýza snímku (A) i simulace pohybu (B).
// ---------------------------------------------------------------------
Segmentace segmentuj(const Obrazek& snimek)
{
    Segmentace s;
    Obrazek hladky = rozmaz(snimek, ROZMAZANI);
    Obrazek okoli  = rozmaz(hladky, OKOLI);                     // lokální průměr jasu
    int prahLog = otsuPrah(logaritmuj(hladky));                 // Otsu v log. škále
    s.prah = static_cast<int>(std::exp(prahLog * std::log(256.0) / 255.0) - 1);  // zpět na jas 0-255
    s.maska = prahuj(hladky, okoli, s.prah, C_LOKALNI);
    vyplnDiry(s.maska);
    s.bunky = oznacBunky(s.maska, s.stitky, MIN_PLOCHA);
    return s;
}
