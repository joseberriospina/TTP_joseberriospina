#ifndef INTERCAMBIO_CIUDADES_H
#define INTERCAMBIO_CIUDADES_H

#include "cache_tramos.h"
#include <random>

struct CandidatoCiudades{
    int inicio = 0, fin = 0;
    string origen;
};

vector<CandidatoCiudades> muestrear_ciudades(
    const vector<int> &tour, const vector<vector<int>> &vecinos,
    int cantidad, int geograficas, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo);

class IntercambioCiudadesConDistancias{
public:
    IntercambioCiudadesConDistancias(const Instancia &instancia, vector<int> &tour,
                                    DistanciasRuta &distancias, int inicio, int fin);
    ~IntercambioCiudadesConDistancias() noexcept;
    IntercambioCiudadesConDistancias(const IntercambioCiudadesConDistancias &) = delete;
    IntercambioCiudadesConDistancias &operator=(const IntercambioCiudadesConDistancias &) = delete;
    void confirmar() noexcept;
private:
    vector<int> &tour_;
    DistanciasRuta &distancias_;
    int inicio_, fin_;
    int posiciones_[4]{};
    double anteriores_[4]{};
    bool activa_ = false;
};

bool evaluar_ciudades_con_tramos(
    const Instancia &instancia, const vector<int> &tour, const vector<long long> &pesos,
    long long ganancia, const DistanciasRuta &distancias, const CacheTramos &cache,
    int inicio, int fin, chrono::steady_clock::time_point limite,
    bool controlarTiempo, Evaluacion &salida);

#endif
