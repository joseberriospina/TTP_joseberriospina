#ifndef TRESOPT_H
#define TRESOPT_H

#include "cache_tramos.h"
#include <random>
#include <array>
#include <map>

struct CandidatoTresopt{
    int inicio = 0, medio = 0, fin = 0, patron = 0;
    string origen;
};

struct EstadisticasMuestreoTresopt{
    long long intentosGeograficos = 0, generadosGeograficos = 0;
    long long intentosGlobales = 0, generadosGlobales = 0, rellenoGlobal = 0;
    long long generadosOriginales = 0, generadosDirigidos = 0;
    array<long long,4> generadosPatron{};
};

bool tresopt_valido(int n, const CandidatoTresopt &c);
vector<int> indices_tresopt(const CandidatoTresopt &c);
array<pair<int,int>, 3> aristas_tresopt(const vector<int> &tour,
                                     const CandidatoTresopt &c, bool quitar);
vector<CandidatoTresopt> muestrear_tresopt(const vector<int> &tour,
    const vector<vector<int>> &vecinos, int cantidad, int geograficas, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo,
    const string &generador = "una_arista", EstadisticasMuestreoTresopt *estadisticas = nullptr,
    const map<pair<int,int>,long long> *frecuencias = nullptr);
bool activar_tresopt(double segundos, double segundosMejor, double espera);

class TresoptConDistancias{
public:
    TresoptConDistancias(const Instancia &instancia, vector<int> &tour,
                        DistanciasRuta &distancias, const CandidatoTresopt &c);
    ~TresoptConDistancias() noexcept;
    TresoptConDistancias(const TresoptConDistancias &) = delete;
    TresoptConDistancias &operator=(const TresoptConDistancias &) = delete;
    void confirmar() noexcept;
private:
    vector<int> &tour_;
    DistanciasRuta &distancias_;
    int inicio_, fin_;
    vector<int> anteriores_;
    vector<double> tramosAnteriores_;
    bool activa_ = false;
};

#endif
