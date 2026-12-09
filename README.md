# Segmentace a simulace pohybu buněčných jader

Semestrální projekt z předmětu **Programování inženýrských aplikací I (PIA I)**, ČVUT FS.

**Autoři:** Adéla Fučíková, Vojtěch Lorenc

Zadání: *Zpracování obrazu – segmentace či trasování buněk v buněčné biologii.*
Ve snímku z fluorescenčního mikroskopu program najde jednotlivá buněčná jádra, změří jejich polohu,
velikost a vzdálenosti k sousedům a následně nasimuluje pohyb nalezených buněk dvěma modely –
Brownovým pohybem a biologicky odpovídající perzistentní náhodnou procházkou.

Program je napsaný v C++17 bez externích knihoven pro zpracování obrazu – jediná použitá knihovna
je [stb](https://github.com/nothings/stb) pro načtení JPG/PNG a uložení PNG.

**Pseudokód programu:** [Pseudokod_segmentace_bunek_final.pdf](Pseudokod_segmentace_bunek_final.pdf) – vstupy a výstupy, hlavní algoritmy, modely pohybu a členění kódu.

| Vstupní snímek | Nalezené buňky (obrysy) | Vzdálenosti k sousedům |
|---|---|---|
| ![vstup](segmentace_bunek/data/input/mikroskop_bunky.jpg) | ![obrysy](segmentace_bunek/data/output/2_obrysy.png) | ![vzdalenosti](segmentace_bunek/data/output/3_vzdalenosti.png) |

| Simulace – Brownův pohyb | Simulace – perzistentní pohyb |
|---|---|
| ![brown](segmentace_bunek/data/output/4_drahy_brown.png) | ![perzistentni](segmentace_bunek/data/output/4_drahy_perzistentni.png) |
| ![animace brown](segmentace_bunek/data/output/simulace_brown.gif) | ![animace perzistentni](segmentace_bunek/data/output/simulace_perzistentni.gif) |

Videa ve vyšší kvalitě: [simulace_brown.mp4](segmentace_bunek/data/output/simulace_brown.mp4), [simulace_perzistentni.mp4](segmentace_bunek/data/output/simulace_perzistentni.mp4)

---

## Sestavení a spuštění

Požadavky: překladač C++17 (`g++` nebo `clang++`), `cmake` ≥ 3.16.

```bash
sudo apt install -y g++ cmake          # Ubuntu
cd segmentace_bunek                    # složka projektu
cmake -S . -B build                    # jednou: připraví sestavení do složky build/
cmake --build build -j                 # po každé změně kódu (přeloží jen změněné soubory)
./build/segmentace                     # spuštění
```

Ladicí verze (pro debugger `gdb`): `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug`

### Argumenty příkazové řádky

```bash
./build/segmentace                                 # výchozí snímek -> data/output/
./build/segmentace jiny_snimek.jpg                 # jiný vstupní snímek
./build/segmentace jiny_snimek.jpg vysledky/       # jiný snímek i výstupní složka
./build/segmentace --help                          # nápověda
```

Návratový kód: `0` = úspěch, `1` = chyba (snímek nelze načíst, nenalezena žádná buňka, špatné argumenty).

---

## Vstupy a výstupy

Všechny cesty v tomto oddílu jsou uvedené relativně ke složce `segmentace_bunek/`.

**Vstup:** šedotónový (nebo barevný – převede se) snímek JPG/PNG s fluorescenčně značenými jádry,
výchozí `data/input/mikroskop_bunky.jpg` (608 × 592 px).

**Výstupy** (složka `data/output/`):

| Soubor | Obsah |
|---|---|
| `1_maska.png` | binární maska: bílá = buňka, černá = pozadí |
| `2_obrysy.png` | původní snímek se zelenými obrysy nalezených buněk |
| `3_vzdalenosti.png` | těžiště (červené křížky), spojnice sousedů (modře) a jejich vzdálenost v px (žlutě) |
| `bunky.csv` | `id; stred_x; stred_y; plocha_px` pro každou buňku |
| `vzdalenosti.csv` | `id_1; id_2; vzdalenost_px` pro každou dvojici sousedů |
| `4_drahy_<model>.png` | celé dráhy všech buněk v simulaci |
| `animace_<model>/f000.png …` | jednotlivé snímky simulace s „ocásky“ posledních poloh |
| `<model>_trajektorie.csv` | `id_bunky; snimek; x; y` – poloha každé buňky v každém snímku |
| `<model>_souhrn.csv` | `id_bunky; draha_px; posunuti_px; rychlost_px_za_snimek; primost` |

`<model>` je `brown` nebo `perzistentni`. CSV soubory používají oddělovač `;` (otevřou se přímo v Excelu/Numbers).
Jednotlivé snímky animace nejsou v gitu (dají se kdykoli znovu vygenerovat); v gitu jsou z nich složená
videa `simulace_<model>.mp4` a `simulace_<model>.gif` (10 snímků/s). Vytvoří je program `ffmpeg`:

```bash
ffmpeg -framerate 10 -i data/output/animace_brown/f%03d.png -c:v libx264 -crf 23 -pix_fmt yuv420p data/output/simulace_brown.mp4
```

---

## Struktura projektu

```
pia1_cviceni/
├── README.md                          tento soubor
├── Pseudokod_segmentace_bunek_final.pdf   pseudokód programu (podklad k prezentaci)
└── segmentace_bunek/                  složka projektu
    ├── CMakeLists.txt                 návod pro sestavení
    ├── .gitignore                     co se nenahrává do gitu (build/, animace)
    ├── .vscode/tasks.json             sestavení a spuštění z VSCodia
    ├── external/stb/                  knihovna stb (načtení/uložení obrázků)
    ├── data/
    │   ├── input/                     vstupní snímek
    │   └── output/                    výsledky (vytvoří program)
    └── src/
        ├── main.cpp                   řízení výpočtu: argumenty, A) analýza snímku, B) simulace
        ├── parametry.h                všechny nastavitelné konstanty na jednom místě
        ├── obrazek.h/.cpp             třídy Obrazek a ObrazekRGB, načítání a ukládání
        ├── segmentace.h/.cpp          rozpoznání buněk v jednom snímku
        ├── sousede.h/.cpp             nejbližší sousedé a jejich vzdálenosti
        ├── vektor2d.h                 2D vektor s přetíženými operátory
        ├── model_pohybu.h/.cpp        ModelPohybu -> BrownuvPohyb, PerzistentniPohyb
        ├── simulace.h/.cpp            simulace pohybu, vykreslení snímků, statistika
        ├── kresleni.h/.cpp            obrysy, úsečky, křížky, číslice, trajektorie
        └── export.h/.cpp              CSV tabulky
```

Závislosti modulů:

```
main ──► simulace ──► model_pohybu ──► vektor2d
  │          │
  │          └──────► segmentace ──► obrazek
  ├──► sousede ───────────┘
  ├──► kresleni
  └──► export
```

---

## Použité algoritmy

### A) Segmentace snímku (`segmentace.cpp`)

1. **Rozmazání (průměrovací filtr)** – každý pixel se nahradí průměrem čtverce (2r+1)×(2r+1).
   Malé okno (r = 1) potlačí šum, velké okno (r = 15) dá průměrný jas okolí.
   Implementováno separabilně (nejdřív řádky, pak sloupce): 2·(2r+1) místo (2r+1)² operací na pixel.
2. **Otsuova metoda** – automatický práh z histogramu: vybere práh s největším mezitřídním rozptylem
   σ² = w₀·w₁·(μ₀ − μ₁)². Počítá se na **logaritmicky transformovaném** jasu, aby několik velmi
   jasných jader nevytáhlo práh tak vysoko, že by se ztratila slabě svítící jádra.
3. **Prahování** – pixel je buňka, když je zároveň (a) jasnější než Otsuův práh a (b) jasnější než
   průměr svého okolí + C (adaptivní práh – oddělí dotýkající se jádra).
4. **Vyplnění děr** – flood fill pozadí od okraje snímku; nezaplavená černá místa (jadérka) se vyplní.
5. **Označení souvislých oblastí** – flood fill (BFS, 4-okolí) přiřadí každé buňce ID; oblasti menší
   než `MIN_PLOCHA` se zahodí jako šum. Těžiště S = [průměr x, průměr y] pixelů buňky.

### Nejbližší sousedé (`sousede.cpp`)

Každá buňka se spojí s `K_SOUSEDU` nejbližšími buňkami (eukleidovská vzdálenost těžišť);
duplicitní dvojice A–B / B–A odstraní `std::set`.

### B) Simulace pohybu (`model_pohybu.cpp`, `simulace.cpp`)

Buňky v kultuře se **nepohybují tepelným (Brownovým) pohybem** – jsou přichycené k podložce a
pohybují se aktivně (aktin, myozin, ATP), přičemž si po určitou dobu drží směr (*perzistence*).
Standardním modelem je **perzistentní náhodná procházka** (Ornsteinův–Uhlenbeckův proces pro rychlost):

```
v(t+1) = α·v(t) + σ·√(1−α²)·ξ        α = e^(−1/P),  σ = S/√2,  ξ ~ N(0,1)
x(t+1) = x(t) + v(t+1)
```

- `S` – typická rychlost buňky [px/snímek], `P` – doba perzistence [snímky].
- Pro srovnání je implementován **Brownův pohyb** se stejným difuzním koeficientem D = S²P/2:
  `x(t+1) = x(t) + √(2D)·ξ`. Buňky se za dlouhou dobu dostanou podobně daleko, ale Brownova dráha
  je klikatá (nízká *přímost* = posunutí / dráha).
- **Odpuzování** (zjednodušená kontaktní inhibice pohybu): buňka = kruh o poloměru r = √(A/π);
  překrývající se buňky se odstrčí po spojnici středů a odrazí se jim rychlost.
- **Odraz od okraje** snímku.
- **Vykreslení** – každá buňka se „vystřihne“ z původního snímku podle masky a vloží na novou polohu.

Výsledek pro výchozí snímek (190 buněk, 60 snímků, S = 2 px/snímek, P = 10 snímků, s odpuzováním):

| model | průměrná dráha | průměrné posunutí | průměrná rychlost | přímost |
|---|---|---|---|---|
| Brownův pohyb | 447 px | 52 px | 7,57 px/snímek | 0,12 |
| perzistentní pohyb | 100 px | 33 px | 1,70 px/snímek | 0,33 |

---

## Parametry (`src/parametry.h`)

| Parametr | Hodnota | Význam |
|---|---|---|
| `ROZMAZANI` | 1 | poloměr rozmazání proti šumu [px] |
| `OKOLI` | 15 | poloměr okolí pro lokální průměr [px] |
| `C_LOKALNI` | 3 | o kolik musí být pixel jasnější než okolí |
| `MIN_PLOCHA` | 80 | menší objekty se považují za šum [px] |
| `K_SOUSEDU` | 2 | počet spojovaných nejbližších sousedů |
| `SIM_SNIMKU` | 60 | počet snímků simulace |
| `SIM_RYCHLOST` | 2.0 | S – typická rychlost buňky [px/snímek] |
| `SIM_PERZISTENCE` | 10.0 | P – doba perzistence [snímky] |
| `SIM_SEED` | 42 | seed generátoru (stejný seed = stejný výsledek) |
| `SIM_ODPUZOVANI` | true | zapnutí odpuzování buněk |
| `SIM_ITERACE_ODPUZOVANI` | 3 | kolikrát se v jednom kroku kontrolují překryvy buněk |
| `SIM_SUM` | 1.5 | směrodatná odchylka šumu pozadí ve snímcích simulace [jas] |
| `DELKA_OCASKU` | 10 | kolik posledních poloh ukazuje „ocásek“ v animaci [snímky] |

Orientačně: při 1 snímku = 10 min a 1 px ≈ 0,65 µm odpovídá S = 2 px/snímek rychlosti ≈ 8 µm/h
a P = 10 snímků perzistenci ≈ 100 min, což jsou řádově hodnoty měřené u buněk v kultuře.

---

## Použité prvky jazyka C++ (podle lekcí PIA I)

| Lekce | Prvek | Kde v kódu |
|---|---|---|
| 1 | argumenty `main(int argc, char* argv[])` | `main.cpp` |
| 2 | datové typy, `static_cast`, přepínač `-Wconversion` | všude, `CMakeLists.txt` |
| 3 | `std::vector`, `std::array`, `size_t`, `reserve()`, reference a ukazatele | `kresleni.cpp`, `sousede.cpp`, `obrazek.cpp` |
| 4 | 2D obrázek v 1D poli (`indexPixelu`), členění do funkcí | `obrazek.h`, `main.cpp` |
| 5 | `std::map`, kontroly vstupů a `std::cerr`, `const auto&` | `main.cpp`, `export.cpp` |
| 6 | třídy, konstruktory (i delegující a `explicit`), `private` data, gettery, iterátory `begin()/end()` | `obrazek.h/.cpp` |
| 7 | přetížení operátorů (`img(x, y)`, `img[i]`, `Vektor2D`) | `obrazek.h`, `vektor2d.h` |
| 8 | dědičnost, `virtual`, `override`, abstraktní třída; CMake | `model_pohybu.h/.cpp`, `CMakeLists.txt` |
| 9 | `std::unique_ptr`, lambdy, `std::transform`, `std::accumulate`, `std::replace_if`, `std::partial_sort`, `std::move` | `main.cpp`, `segmentace.cpp`, `sousede.cpp`, `simulace.cpp` |

---

## Použití AI

Při vývoji byl použit model **Claude (Anthropic)**. **Všechny commity s kódem v tomto repozitáři byly
připraveny s pomocí AI.** Od pull requestu #2 jsou označené řádkem `Co-Authored-By: Claude …` v popisu
commitu; starší commity `113af59`, `5dc5f56` a `80de0d7` toto označení v popisu nemají, přestože také
vznikly s pomocí AI. Každou část kódu autoři prošli a umí ji vysvětlit.

## Zdroje

- N. Otsu: *A Threshold Selection Method from Gray-Level Histograms*. IEEE Transactions on Systems, Man, and Cybernetics **9**(1), 62–66 (1979). doi:[10.1109/TSMC.1979.4310076](https://doi.org/10.1109/TSMC.1979.4310076)
- D. B. Brückner, C. P. Broedersz: *Learning dynamical models of single and collective cell migration: a review*. Reports on Progress in Physics **87**(5), 056601 (2024). doi:[10.1088/1361-6633/ad36d2](https://doi.org/10.1088/1361-6633/ad36d2), preprint [arXiv:2309.00545](https://arxiv.org/abs/2309.00545)
- D. Selmeczi, S. Mosler, P. H. Hagedorn, N. B. Larsen, H. Flyvbjerg: *Cell Motility as Persistent Random Motion: Theories from Experiments*. Biophysical Journal **89**(2), 912–931 (2005). doi:[10.1529/biophysj.105.061150](https://doi.org/10.1529/biophysj.105.061150), [PMC1366641](https://pmc.ncbi.nlm.nih.gov/articles/PMC1366641)
- Knihovna stb: <https://github.com/nothings/stb>
