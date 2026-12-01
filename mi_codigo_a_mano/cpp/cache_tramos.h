#ifndef CACHE_TRAMOS_H
#define CACHE_TRAMOS_H

#include "evaluacion.h"

// Esta cache pertenece a UN tour, UNA mochila y UNA instancia inmutables.
// Se prepara antes de las reversiones temporales de una misma iteracion.
// El elemento p de un prefijo contiene exactamente la suma de los arcos 0..p-1.
struct CacheTramos{
    vector<long long> cargaAntes;
    vector<double> distanciaAntes;
    vector<double> tiempoAntes;
    vector<double> tiempoTramo;
    Evaluacion evaluacion;
};

// Usa las mismas formulas y el mismo orden que evaluar_recorrido_con_distancias.
// La cache de distancias debe pertenecer al tour original y a la misma instancia.
// Devuelve false sin modificar salida si vence el plazo. Tampoco publica una
// preparacion incompleta cuando hay una excepcion.
bool preparar_cache_tramos(const Instancia &instancia, const vector<int> &tour,
                          const vector<long long> &pesos, long long gananciaObjetos,
                          const DistanciasRuta &distancias,
                          chrono::steady_clock::time_point limite, bool controlarTiempo,
                          CacheTramos &salida);

// El tour y sus distancias YA tienen aplicada la reversion [inicio,fin].
// Los pesos y la ganancia deben ser los mismos de la preparacion. La cache
// conserva el tour original, no el candidato. No usar con otra mochila.
// Reutiliza el prefijo exacto, recalcula inicio-1..fin y agrega cada termino
// del sufijo por separado. No agrupa sumas ni utiliza diferencias de tiempos.
// No modifica tour, pesos, distancias ni cache. Resultado se publica al terminar.
bool evaluar_2opt_con_tramos(const Instancia &instancia, const vector<int> &tour,
                            const vector<long long> &pesos, long long gananciaObjetos,
                            const DistanciasRuta &distancias, const CacheTramos &cache,
                            int inicio, int fin, chrono::steady_clock::time_point limite,
                            bool controlarTiempo, Evaluacion &resultado);

// El tour y sus distancias YA tienen aplicada la reubicacion. Destino es la
// posicion final despues de extraer la ciudad, sin mover el deposito.
// La cache pertenece al tour original y a esta misma mochila e instancia.
// Reutiliza el prefijo exacto, recalcula min(origen,destino)-1..max(origen,destino)
// y agrega cada termino del sufijo en su orden original, sin agrupar sumas.
// No modifica entradas. Una interrupcion o excepcion conserva resultado.
bool evaluar_reubicacion_con_tramos(const Instancia &instancia, const vector<int> &tour,
                                   const vector<long long> &pesos, long long gananciaObjetos,
                                   const DistanciasRuta &distancias, const CacheTramos &cache,
                                   int origen, int destino, chrono::steady_clock::time_point limite,
                                   bool controlarTiempo, Evaluacion &resultado);

#endif
