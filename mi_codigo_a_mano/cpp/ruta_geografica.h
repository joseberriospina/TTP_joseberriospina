#ifndef RUTA_GEOGRAFICA_H
#define RUTA_GEOGRAFICA_H

#include "vecindarios.h"

// La cercania propone movimientos. Su calidad se decide con el TTP completo.
// Si vence el plazo durante la preparacion, no se entrega un indice parcial.
vector<vector<int>> vecinos_geograficos(const vector<Ciudad> &ciudades, int k,
                                      chrono::steady_clock::time_point limite,
                                      bool controlarTiempo);
vector<CandidatoRuta> muestrear_ruta_geografica(const vector<int> &tour,
                                      const vector<vector<int>> &vecinos,
                                      int cantidad, int cuotaGeografica, mt19937 &azar,
                                      chrono::steady_clock::time_point limite,
                                      bool controlarTiempo);

#endif
