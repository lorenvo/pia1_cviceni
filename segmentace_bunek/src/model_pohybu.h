// #####################################################################
//  model_pohybu.h - MODELY POHYBU BUNĚK (DĚDIČNOST, lekce 8)
// #####################################################################
//  Stejný princip jako úloha Tvar -> Kruh, Čtverec:
//
//      ModelPohybu              abstraktní (obecná) třída - "co umí
//        |                      každý model": udělat krok
//        +-- BrownuvPohyb       konkrétní model 1
//        +-- PerzistentniPohyb  konkrétní model 2
//
//  Simulace pracuje jen s ModelPohybu& a volá model.krok(...). Který
//  krok se opravdu provede, se rozhodne až za běhu podle skutečného
//  typu objektu (POLYMORFISMUS, díky slovu virtual). Nový model =
//  nová odvozená třída, simulaci není potřeba měnit.
//
//  Vzorce obou modelů viz simulace.h.
// #####################################################################
#pragma once
#include "vektor2d.h"
#include <cmath>

// =====================================================================
//  Abstraktní třída - nedá se z ní vytvořit objekt (má čistě
//  virtuální metodu "= 0"), slouží jen jako společný základ.
// =====================================================================
class ModelPohybu
{
public:
    ModelPohybu(double S, double P) : S_(S), P_(P) {}

    // virtuální destruktor: při mazání přes ukazatel na ModelPohybu
    // se zavolá i destruktor odvozené třídy
    virtual ~ModelPohybu() = default;

    // Počáteční rychlost buňky (stejná pro všechny modely -> není virtual)
    //   nahodny = vektor dvou čísel z N(0,1)
    Vektor2D pocatecniRychlost(const Vektor2D& nahodny) const { return sigma() * nahodny; }

    // O kolik se buňka posune v jednom kroku [px]. Může změnit rychlost.
    // "= 0" -> čistě virtuální: každá odvozená třída ji MUSÍ napsat.
    virtual Vektor2D krok(Vektor2D& rychlost, const Vektor2D& nahodny) const = 0;

protected:
    // protected = vidí jen tato třída a třídy z ní odvozené
    double sigma() const { return S_ / std::sqrt(2.0); }   // rozptyl rychlosti na osu

    double S_;      // typická rychlost [px/snímek]
    double P_;      // perzistence [snímky]
};

// =====================================================================
//  Brownův pohyb: každý krok úplně náhodný, bez paměti
// =====================================================================
class BrownuvPohyb : public ModelPohybu
{
public:
    BrownuvPohyb(double S, double P);
    Vektor2D krok(Vektor2D& rychlost, const Vektor2D& nahodny) const override;

private:
    double krokBrown_;      // velikost kroku na osu = sqrt(2D)
};

// =====================================================================
//  Perzistentní náhodná procházka: nová rychlost = část staré
//  rychlosti + náhodná změna
// =====================================================================
class PerzistentniPohyb : public ModelPohybu
{
public:
    PerzistentniPohyb(double S, double P);
    Vektor2D krok(Vektor2D& rychlost, const Vektor2D& nahodny) const override;

private:
    double alfa_;           // "paměť" rychlosti (0 až 1)
    double sumRychlosti_;   // síla náhodné změny rychlosti
};
