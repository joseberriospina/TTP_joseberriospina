#include "cache_tramos.h"
#include <cmath>
#include <limits>
#include <stdexcept>

static bool vencido(chrono::steady_clock::time_point limite, bool controlarTiempo){
    return controlarTiempo && chrono::steady_clock::now() >= limite;
}

static int comprobar_dimensiones(const Instancia &instancia, const vector<int> &tour,
                                 const vector<long long> &pesos,
                                 const DistanciasRuta &distancias){
    if(tour.size() < 2 || tour.size() > (size_t)numeric_limits<int>::max() ||
       tour.size() != instancia.ciudades.size() || pesos.size() != tour.size() ||
       distancias.tramos.size() != tour.size())
        throw runtime_error("Dimensiones incompatibles para reutilizar tiempos de tramos.");
    return (int)tour.size();
}

bool preparar_cache_tramos(const Instancia &instancia, const vector<int> &tour,
                          const vector<long long> &pesos, long long gananciaObjetos,
                          const DistanciasRuta &distancias,
                          chrono::steady_clock::time_point limite, bool controlarTiempo,
                          CacheTramos &salida){
    if(vencido(limite, controlarTiempo)) return false;
    int n = comprobar_dimensiones(instancia, tour, pesos, distancias);
    if(tour[0] != 0)
        throw runtime_error("El tour debe comenzar en el deposito al preparar tramos.");
    CacheTramos cache;
    cache.cargaAntes.resize(tour.size() + 1);
    cache.distanciaAntes.resize(tour.size() + 1);
    cache.tiempoAntes.resize(tour.size() + 1);
    cache.tiempoTramo.resize(n);
    vector<bool> visitadas(n, false);
    cache.evaluacion.gananciaObjetos = gananciaObjetos;
    double perdida = (instancia.velocidadMaxima - instancia.velocidadMinima) / instancia.capacidad;
    for(int p = 0; p < n; p++){
        if(p % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        int ciudad = tour[p];
        if(ciudad < 0 || ciudad >= n || visitadas[ciudad])
            throw runtime_error("Ciudad repetida o fuera de rango al preparar tiempos de tramos.");
        visitadas[ciudad] = true;
        // Los pesos vienen de un empaque factible, por lo que son no negativos.
        // Comprobar antes de sumar evita un desbordamiento en entradas invalidas.
        if(pesos[ciudad] < 0 || pesos[ciudad] > instancia.capacidad - cache.evaluacion.peso)
            throw runtime_error("Peso fuera de capacidad al preparar tiempos de tramos.");
        cache.evaluacion.peso += pesos[ciudad];
        double velocidad = velocidad_con_carga(instancia, cache.evaluacion.peso, perdida);
        double tramo = distancias.tramos[p];
        if(!isfinite(tramo) || tramo < 0)
            throw runtime_error("Distancia guardada invalida al preparar tiempos de tramos.");
        double tiempo = tramo / velocidad;
        cache.evaluacion.distancia += tramo;
        cache.evaluacion.tiempo += tiempo;
        cache.tiempoTramo[p] = tiempo;
        cache.cargaAntes[p + 1] = cache.evaluacion.peso;
        cache.distanciaAntes[p + 1] = cache.evaluacion.distancia;
        cache.tiempoAntes[p + 1] = cache.evaluacion.tiempo;
    }
    cache.evaluacion.gananciaNeta = gananciaObjetos - instancia.renta * cache.evaluacion.tiempo;
    if(!isfinite(cache.evaluacion.gananciaNeta) || !isfinite(cache.evaluacion.tiempo))
        throw runtime_error("Tiempo u objetivo fuera del rango numerico al preparar tramos.");
    if(vencido(limite, controlarTiempo)) return false;
    salida = move(cache);
    return true;
}

bool evaluar_2opt_con_tramos(const Instancia &instancia, const vector<int> &tour,
                            const vector<long long> &pesos, long long gananciaObjetos,
                            const DistanciasRuta &distancias, const CacheTramos &cache,
                            int inicio, int fin, chrono::steady_clock::time_point limite,
                            bool controlarTiempo, Evaluacion &salida){
    if(vencido(limite, controlarTiempo)) return false;
    int n = comprobar_dimensiones(instancia, tour, pesos, distancias);
    if(inicio < 1 || fin <= inicio || fin >= n || tour[0] != 0 ||
       cache.cargaAntes.size() != tour.size() + 1 ||
       cache.distanciaAntes.size() != tour.size() + 1 ||
       cache.tiempoAntes.size() != tour.size() + 1 ||
       cache.tiempoTramo.size() != tour.size() ||
       gananciaObjetos != cache.evaluacion.gananciaObjetos)
        throw runtime_error("Segmento o cache incompatibles para evaluar 2opt por tramos.");
    int primero = inicio - 1;
    Evaluacion resultado;
    resultado.gananciaObjetos = gananciaObjetos;
    resultado.peso = cache.cargaAntes[primero];
    resultado.distancia = cache.distanciaAntes[primero];
    resultado.tiempo = cache.tiempoAntes[primero];
    double perdida = (instancia.velocidadMaxima - instancia.velocidadMinima) / instancia.capacidad;
    for(int p = primero; p <= fin; p++){
        if(p % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        int ciudad = tour[p];
        if(ciudad < 0 || ciudad >= n)
            throw runtime_error("Ciudad fuera de rango al evaluar 2opt por tramos.");
        if(pesos[ciudad] < 0 || pesos[ciudad] > instancia.capacidad - resultado.peso)
            throw runtime_error("Peso fuera de capacidad al evaluar 2opt por tramos.");
        resultado.peso += pesos[ciudad];
        double velocidad = velocidad_con_carga(instancia, resultado.peso, perdida);
        double tramo = distancias.tramos[p];
        if(!isfinite(tramo) || tramo < 0)
            throw runtime_error("Distancia guardada invalida al evaluar 2opt por tramos.");
        resultado.distancia += tramo;
        resultado.tiempo += tramo / velocidad;
    }
    // Revertir las mismas ciudades conserva exactamente su peso entero total.
    if(resultado.peso != cache.cargaAntes[fin + 1])
        throw runtime_error("La cache de tramos no corresponde a esta reversion y mochila.");
    for(int p = fin + 1; p < n; p++){
        if(p % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        // Mismo orden de adiciones que el evaluador completo. Sumar el sufijo
        // en un bloque cambiaria el redondeo y podria modificar los desempates.
        resultado.distancia += distancias.tramos[p];
        resultado.tiempo += cache.tiempoTramo[p];
    }
    resultado.peso = cache.evaluacion.peso;
    resultado.gananciaNeta = gananciaObjetos - instancia.renta * resultado.tiempo;
    if(!isfinite(resultado.gananciaNeta) || !isfinite(resultado.tiempo))
        throw runtime_error("Tiempo u objetivo fuera del rango numerico al evaluar 2opt.");
    if(vencido(limite, controlarTiempo)) return false;
    salida = resultado;
    return true;
}

bool evaluar_reubicacion_con_tramos(const Instancia &instancia, const vector<int> &tour,
                                   const vector<long long> &pesos, long long gananciaObjetos,
                                   const DistanciasRuta &distancias, const CacheTramos &cache,
                                   int origen, int destino, chrono::steady_clock::time_point limite,
                                   bool controlarTiempo, Evaluacion &salida){
    if(vencido(limite, controlarTiempo)) return false;
    int n = comprobar_dimensiones(instancia, tour, pesos, distancias);
    if(origen < 1 || destino < 1 || origen >= n || destino >= n || origen == destino ||
       tour[0] != 0 || cache.cargaAntes.size() != tour.size() + 1 ||
       cache.distanciaAntes.size() != tour.size() + 1 ||
       cache.tiempoAntes.size() != tour.size() + 1 ||
       cache.tiempoTramo.size() != tour.size() ||
       gananciaObjetos != cache.evaluacion.gananciaObjetos)
        throw runtime_error("Movimiento o cache incompatibles para evaluar reubicacion por tramos.");
    int primero = (origen < destino ? origen : destino) - 1;
    int ultimo = origen > destino ? origen : destino;
    Evaluacion resultado;
    resultado.gananciaObjetos = gananciaObjetos;
    resultado.peso = cache.cargaAntes[primero];
    resultado.distancia = cache.distanciaAntes[primero];
    resultado.tiempo = cache.tiempoAntes[primero];
    double perdida = (instancia.velocidadMaxima - instancia.velocidadMinima) / instancia.capacidad;
    for(int p = primero; p <= ultimo; p++){
        if(p % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        int ciudad = tour[p];
        if(ciudad < 0 || ciudad >= n)
            throw runtime_error("Ciudad fuera de rango al evaluar reubicacion por tramos.");
        if(pesos[ciudad] < 0 || pesos[ciudad] > instancia.capacidad - resultado.peso)
            throw runtime_error("Peso fuera de capacidad al evaluar reubicacion por tramos.");
        resultado.peso += pesos[ciudad];
        double velocidad = velocidad_con_carga(instancia, resultado.peso, perdida);
        double tramo = distancias.tramos[p];
        if(!isfinite(tramo) || tramo < 0)
            throw runtime_error("Distancia guardada invalida al evaluar reubicacion por tramos.");
        resultado.distancia += tramo;
        resultado.tiempo += tramo / velocidad;
    }
    // Extraer e insertar conserva las ciudades del intervalo y su peso total.
    // Despues de el, cada arco vuelve a transportar la misma carga original.
    if(resultado.peso != cache.cargaAntes[ultimo + 1])
        throw runtime_error("La cache de tramos no corresponde a esta reubicacion y mochila.");
    for(int p = ultimo + 1; p < n; p++){
        if(p % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        resultado.distancia += distancias.tramos[p];
        resultado.tiempo += cache.tiempoTramo[p];
    }
    resultado.peso = cache.evaluacion.peso;
    resultado.gananciaNeta = gananciaObjetos - instancia.renta * resultado.tiempo;
    if(!isfinite(resultado.gananciaNeta) || !isfinite(resultado.tiempo))
        throw runtime_error("Tiempo u objetivo fuera del rango numerico al evaluar reubicacion.");
    if(vencido(limite, controlarTiempo)) return false;
    salida = resultado;
    return true;
}
