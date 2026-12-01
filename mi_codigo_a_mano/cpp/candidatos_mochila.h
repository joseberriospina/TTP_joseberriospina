#ifndef CANDIDATOS_MOCHILA_H
#define CANDIDATOS_MOCHILA_H

#include "evaluacion.h"
#include <random>

// Indices internos de items, no sus IDs externos. Un BitFlip tiene exactamente
// un indice; un intercambio atomico 1/1 tiene los dos. No modifica la solucion.
struct CandidatoMochila{
    int retirar = -1;
    int agregar = -1;
    string origen; // "marginal" o "aleatorio"
};

constexpr int LIMITE_FRONTERA_MOCHILA = 64;
constexpr int ADICIONES_POR_RETIRO_MOCHILA = 4;
constexpr int LIMITE_PARES_MOCHILA = 128;

// D_i = ganancia_i - peso_i * R * c * sum_{arcos desde ciudad_i}(d / v^2),
// usando cargas, velocidades y distancias CEIL_2D del estado actual.
// Es una aproximacion para ordenar propuestas, no una evaluacion del vecino.
// Devuelve false y deja scores vacio si vence el limite; no consume azar.
bool scores_marginales_mochila(const Instancia &instancia, const Solucion &actual,
                              long long pesoActual, vector<double> &scores,
                              chrono::steady_clock::time_point limite,
                              bool controlarTiempo);

// Cuotas independientes. Objetivo: ceil(cuota/2) propuestas dirigidas y el resto
// aleatorias globales factibles. BitFlip agota exactamente los elegibles si caben.
// Swaps: TODOS los retiros; para cada retiro se retienen las mejores K=4
// adiciones que caben DESPUES de ese retiro. Un heap global guarda B=128
// pares por D_agregar-D_retirar, sin materializar seleccionados*K.
// El maximo global del score esta incluido si termina el barrido y hay pares.
// No se garantiza el maximo del objetivo fisico exacto. Se conservan sorteos globales
// con intentos acotados. Si faltan sorteos, rellena desde la frontera con origen
// marginal; en instancias grandes puede devolver menos swaps que los pedidos.
// Todos los no seleccionados participan en swaps, aunque no quepan solos.
// Coste O(n+m log(1+m)+seleccionados*K log(B)+cuotas log(1+cuotas))
// y memoria O(n+m+B+cuotas); nunca enumera el producto de todos los objetos.
// Las propuestas requieren evaluacion exacta y control tabu en busqueda_tabu.
vector<CandidatoMochila> muestrear_mochila_marginal(
    const Instancia &instancia, const Solucion &actual, long long pesoActual,
    int muestrasItems, int muestrasIntercambios, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo);

#endif
