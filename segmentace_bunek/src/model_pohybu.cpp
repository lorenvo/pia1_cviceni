// #####################################################################
//  model_pohybu.cpp - MODELY POHYBU BUNĚK
// #####################################################################
//  Konstruktor odvozené třídy nejdřív zavolá konstruktor základní
//  třídy: ": ModelPohybu(S, P)" a pak nastaví své vlastní členy.
// #####################################################################
#include "model_pohybu.h"

// ---------------------------------------------------------------------
//  Brownův pohyb
//    D = S^2 * P / 2  (stejný difuzní koeficient jako perzistentní model)
//    krok na osu = sqrt(2D) * N(0,1)
// ---------------------------------------------------------------------
BrownuvPohyb::BrownuvPohyb(double S, double P)
    : ModelPohybu(S, P),
      krokBrown_(std::sqrt(2.0 * (S * S * P / 2.0)))
{
}

Vektor2D BrownuvPohyb::krok(Vektor2D& /*rychlost*/, const Vektor2D& nahodny) const
{
    // rychlost Brownův pohyb nepoužívá (nemá paměť)
    return krokBrown_ * nahodny;
}

// ---------------------------------------------------------------------
//  Perzistentní náhodná procházka
//    alfa = exp(-1 / P)
//    v(t+1) = alfa * v(t) + sigma * sqrt(1 - alfa^2) * N(0,1)
//    krok = v(t+1)
// ---------------------------------------------------------------------
PerzistentniPohyb::PerzistentniPohyb(double S, double P)
    : ModelPohybu(S, P),
      alfa_(std::exp(-1.0 / P)),
      sumRychlosti_(sigma() * std::sqrt(1 - alfa_ * alfa_))
{
}

Vektor2D PerzistentniPohyb::krok(Vektor2D& rychlost, const Vektor2D& nahodny) const
{
    rychlost = alfa_ * rychlost + sumRychlosti_ * nahodny;
    return rychlost;
}
