#ifndef SOLUCION_INICIAL_H
#define SOLUCION_INICIAL_H

#include "evaluacion.h"
#include <ostream>

struct ResultadoEmpaque{
    Solucion solucion;
    double alpha = 5;
    int planesProbados = 0;
    // Cuenta recorridos evaluados, incluidos mochila vacia y contraste final de cada plan.
    unsigned long long evaluaciones = 0;
    // Cuenta intentos de bloque, incluso cuando ningun objeto cabe y se reutiliza la evaluacion.
    unsigned long long bloquesProbados = 0;
    unsigned long long bloquesSinObjetos = 0;
    int orientacionesProbadas = 1;
    string orientacionElegida = "original";
};

vector<double> distancia_restante(const Instancia &instancia, const vector<int> &tour);
Solucion empacar(const Instancia &instancia, const vector<int> &tour,
                const vector<double> &restante, double alpha, int tamanoBloque,
                ostream *registro = nullptr, int plan = 0,
                unsigned long long *evaluaciones = nullptr,
                unsigned long long *bloquesProbados = nullptr,
                unsigned long long *bloquesSinObjetos = nullptr);
ResultadoEmpaque pack_iterative(const Instancia &instancia, const vector<int> &tour,
                               int rondas = 20, ostream *registro = nullptr);
ResultadoEmpaque pack_ambas_orientaciones(const Instancia &instancia, const vector<int> &tour,
                                         int rondas = 20, ostream *registro = nullptr);

#endif
