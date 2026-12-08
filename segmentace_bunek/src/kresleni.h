// #####################################################################
//  kresleni.h - KRESLENÍ DO OBRÁZKŮ
// #####################################################################
//  Všechny funkce kreslí přes ObrazekRGB::nastav(), která pixely mimo
//  obrázek ignoruje -> kreslit se smí i kousek přes okraj.
//  (Převod šedotónu na RGB dělá konstruktor ObrazekRGB(Obrazek, jas).)
// #####################################################################
#pragma once
#include "obrazek.h"
#include "simulace.h"
#include <vector>

// Obrysy buněk (zeleně): pixel buňky, jehož soused má jiné ID
void kresliObrysy(ObrazekRGB& img, const std::vector<int>& stitky);

// Úsečka z (x0, y0) do (x1, y1) - Bresenhamův algoritmus
void kresliCaru(ObrazekRGB& img, int x0, int y0, int x1, int y1,
                unsigned char r, unsigned char g, unsigned char b);

// Křížek s ramenem "vel" px (značka těžiště / konce trajektorie),
// výchozí barva červená
void kresliKrizek(ObrazekRGB& img, int x, int y, int vel,
                  unsigned char r = 255, unsigned char g = 0, unsigned char b = 0);

// Kóta - celé číslo vykreslené vlastním fontem 3x5 px (žlutě);
// (x, y) = levý horní roh, meritko = zvětšení (1 = 3x5 px na číslici)
void kresliCislo(ObrazekRGB& img, int x, int y, int cislo, int meritko);

// Barva trajektorie podle jejího ID (paleta 12 barev, cyklicky);
// výsledek se vrací přes reference r, g, b
void barvaTrajektorie(int id, unsigned char& r, unsigned char& g, unsigned char& b);

// Trajektorie jako lomená čára; kreslí jen úseky v čase tOd..tDo
// (celá dráha: 0..SIM_SNIMKU-1, "ocásek" v animaci: t-DELKA_OCASKU..t)
void kresliTrajektorii(ObrazekRGB& img, const Trajektorie& tr, int tOd, int tDo);
