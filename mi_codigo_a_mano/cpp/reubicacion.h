#ifndef REUBICACION_H
#define REUBICACION_H

#include "evaluacion.h"
#include <random>

struct CandidatoReubicacion{
    int origen = 0, destino = 0;
    string origenMuestra;
};

// Destino es la posicion final de la ciudad DESPUES de extraerla del origen.
// El deposito queda en 0. Se omite destino == origen-1 porque el mismo tour
// aparece al trasladar la ciudad adyacente hacia adelante. Hay (n-2)^2 pares.
// La mitad superior de la cuota es local, si existen suficientes pares locales.
// Longitud local 0 desactiva esa parte. El resto se completa con pares globales.
// Un plazo vencido permite devolver una muestra parcial, sin pares repetidos.
vector<CandidatoReubicacion> muestrear_reubicaciones(
    int n, int cantidad, int longitudLocal, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo);

// Una parte inserta la ciudad antes o despues de un vecino geografico.
// Antes del deposito significa la ultima posicion, justo antes del regreso.
// Vecinos usa indices de ciudad, no posiciones del tour. El resto conserva
// propuestas locales y globales. Cuota geografica 0 delega sin sorteos extra.
vector<CandidatoReubicacion> muestrear_reubicaciones_geograficas(
    const vector<int> &tour, const vector<vector<int>> &vecinos,
    int cantidad, int cuotaGeografica, int longitudLocal, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo);

// Requiere un tour valido y distancias coherentes de la misma instancia.
// Acepta ambas direcciones, incluso el traslado adyacente que el muestreo omite.
// Rota el segmento y recalcula solo sus tres arcos de frontera, incluido el
// regreso al deposito. No copia vectores. Memoria O(1), tiempo O(|destino-origen|).
// Las tres distancias nuevas se calculan antes de modificar tour o cache.
// No modificar externamente esos vectores mientras exista la guarda.
class ReubicacionConDistancias{
public:
    ReubicacionConDistancias(const Instancia &instancia, vector<int> &tour,
                            DistanciasRuta &distancias, int origen, int destino);
    ~ReubicacionConDistancias() noexcept;
    ReubicacionConDistancias(const ReubicacionConDistancias &) = delete;
    ReubicacionConDistancias &operator=(const ReubicacionConDistancias &) = delete;
    ReubicacionConDistancias(ReubicacionConDistancias &&) = delete;
    ReubicacionConDistancias &operator=(ReubicacionConDistancias &&) = delete;
    void confirmar() noexcept;
private:
    vector<int> &tour_;
    DistanciasRuta &distancias_;
    int origen_, destino_;
    int posiciones_[3]{};
    double anteriores_[3]{};
    bool activa_ = false;
};

#endif
