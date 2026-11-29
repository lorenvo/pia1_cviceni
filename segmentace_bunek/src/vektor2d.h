// #####################################################################
//  vektor2d.h - DVOUROZMĚRNÝ VEKTOR S PŘETÍŽENÝMI OPERÁTORY
// #####################################################################
//  Přetížení operátorů (lekce 7): pro vlastní typ definujeme, co znamená
//  +, -, * nebo /. Výpočty se pak píší jako fyzikální vzorce:
//      poloha += rychlost;
//      Vektor2D n = (b - a) / d;
//  místo dvou řádků zvlášť pro x a pro y.
//
//  Proč struct a ne class s private daty (jako Obrazek)?
//    Vektor je jen dvojice čísel - jakékoli x a y jsou platné, není co
//    chránit. Obrazek naopak musí držet pravidlo "počet pixelů =
//    šířka * výška", proto má data soukromá.
//    (struct = class, jejíž členy jsou standardně public)
// #####################################################################
#pragma once
#include <cmath>

struct Vektor2D
{
    double x = 0, y = 0;

    // --- součet a rozdíl dvou vektorů: (a.x + b.x, a.y + b.y) ---
    Vektor2D operator+(const Vektor2D& b) const { return {x + b.x, y + b.y}; }
    Vektor2D operator-(const Vektor2D& b) const { return {x - b.x, y - b.y}; }

    // --- násobení a dělení číslem: v * k, v / k ---
    Vektor2D operator*(double k) const { return {x * k, y * k}; }
    Vektor2D operator/(double k) const { return {x / k, y / k}; }

    // --- složené přiřazení: mění tento vektor a vrací ho (proto &) ---
    Vektor2D& operator+=(const Vektor2D& b) { x += b.x; y += b.y; return *this; }
    Vektor2D& operator-=(const Vektor2D& b) { x -= b.x; y -= b.y; return *this; }

    // --- délka vektoru |v| = sqrt(x^2 + y^2) ---
    double delka() const { return std::hypot(x, y); }

    // --- skalární součin a . b = a.x * b.x + a.y * b.y ---
    double skalarniSoucin(const Vektor2D& b) const { return x * b.x + y * b.y; }
};

// Násobení číslem zleva (k * v). Nemůže být metodou třídy, protože
// vlevo od * stojí double, ne Vektor2D -> volná funkce mimo třídu.
// inline = funkce definovaná v hlavičce smí být ve více .cpp souborech.
inline Vektor2D operator*(double k, const Vektor2D& v) { return {k * v.x, k * v.y}; }
