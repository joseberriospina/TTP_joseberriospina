#ifndef VECINDARIOS_H
#define VECINDARIOS_H

#include "evaluacion.h"
#include <random>
#include <string>

struct CandidatoRuta{
    int inicio = 0, fin = 0;
    string origen;
};

vector<CandidatoRuta> muestrear_ruta(int n, int cantidad, int cantidadLocal,
                                   int longitudLocal, mt19937 &azar,
                                   chrono::steady_clock::time_point limite,
                                   bool controlarTiempo);
vector<int> muestrear_items(const Instancia &instancia, const Solucion &actual,
                           long long pesoActual, int cantidad, bool soloFactibles,
                           mt19937 &azar, chrono::steady_clock::time_point limite,
                           bool controlarTiempo);

#endif
