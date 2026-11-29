// #####################################################################
//  sousede.cpp - NEJBLIŽŠÍ SOUSEDÉ A JEJICH VZDÁLENOSTI
// #####################################################################
//  Indexy do vektoru buněk jsou typu size_t (stejný typ vrací .size()).
// #####################################################################
#include "sousede.h"
#include <set>
#include <cmath>
#include <algorithm>

std::vector<Dvojice> najdiSousedy(const std::vector<Bunka>& bunky, size_t k)
{
    std::set<std::pair<size_t, size_t>> uz;    // už uložené dvojice
    std::vector<Dvojice> vysledek;
    size_t n = bunky.size();

    for (size_t i = 0; i < n; i++)
    {
        // vzdálenosti buňky i ke všem ostatním: (vzdálenost, index)
        std::vector<std::pair<double, size_t>> vzd;
        vzd.reserve(n - 1);                    // velikost známe předem -> jedna alokace
        for (size_t j = 0; j < n; j++)
            if (j != i)
                vzd.push_back({std::hypot(bunky[i].sx - bunky[j].sx,
                                          bunky[i].sy - bunky[j].sy), j});
        std::sort(vzd.begin(), vzd.end());     // od nejbližší

        // prvních k = nejbližší sousedé
        for (size_t m = 0; m < k && m < vzd.size(); m++)
        {
            size_t a = std::min(i, vzd[m].second), b = std::max(i, vzd[m].second);
            if (uz.insert({a, b}).second)      // true = dvojice je nová
                vysledek.push_back({a, b, vzd[m].first});
        }
    }
    return vysledek;
}
