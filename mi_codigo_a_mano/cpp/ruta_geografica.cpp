#include "ruta_geografica.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <queue>
#include <set>
#include <stdexcept>

__extension__ typedef unsigned __int128 EnteroGrande;

static EnteroGrande cuadrado_eje(double a, double b){
    long long diferencia = (long long)a - (long long)b;
    unsigned long long magnitud = diferencia < 0 ? (unsigned long long)(-diferencia)
                                                 : (unsigned long long)diferencia;
    return (EnteroGrande)magnitud * magnitud;
}

static EnteroGrande distancia_cuadrada(const Ciudad &a, const Ciudad &b){
    return cuadrado_eje(a.x, b.x) + cuadrado_eje(a.y, b.y);
}

// Cada mitad queda ordenada alrededor de su mediana. No se guarda una matriz n*n.
struct IndiceGeografico{
    const vector<Ciudad> &ciudades;
    vector<int> orden;
    chrono::steady_clock::time_point limite;
    bool controlarTiempo, interrumpido = false;
    unsigned long long pasos = 0;

    bool vencido(){
        if(interrumpido) return true;
        if(controlarTiempo && pasos++ % 128 == 0 && chrono::steady_clock::now() >= limite)
            interrumpido = true;
        return interrumpido;
    }

    void construir(int primero, int ultimo, int eje){
        if(primero >= ultimo || vencido()) return;
        int medio = primero + (ultimo - primero) / 2;
        auto menor = [&](int a, int b){
            double x = eje == 0 ? ciudades[a].x : ciudades[a].y;
            double y = eje == 0 ? ciudades[b].x : ciudades[b].y;
            return x < y || (x == y && a < b);
        };
        nth_element(orden.begin() + primero, orden.begin() + medio, orden.begin() + ultimo, menor);
        construir(primero, medio, 1 - eje);
        construir(medio + 1, ultimo, 1 - eje);
    }

    void buscar(int ciudad, int k, int primero, int ultimo, int eje,
                priority_queue<pair<EnteroGrande, int>> &cercanos){
        if(primero >= ultimo || vencido()) return;
        int medio = primero + (ultimo - primero) / 2;
        int otra = orden[medio];
        if(otra != ciudad){
            pair<EnteroGrande, int> candidato = {distancia_cuadrada(ciudades[ciudad], ciudades[otra]), otra};
            if((int)cercanos.size() < k) cercanos.push(candidato);
            else if(candidato < cercanos.top()){
                cercanos.pop();
                cercanos.push(candidato);
            }
        }
        double origen = eje == 0 ? ciudades[ciudad].x : ciudades[ciudad].y;
        double corte = eje == 0 ? ciudades[otra].x : ciudades[otra].y;
        bool izquierdaPrimero = origen <= corte;
        if(izquierdaPrimero) buscar(ciudad, k, primero, medio, 1 - eje, cercanos);
        else buscar(ciudad, k, medio + 1, ultimo, 1 - eje, cercanos);
        // Se incluyen los empates: la otra mitad puede contener un indice menor.
        if((int)cercanos.size() < k || cuadrado_eje(origen, corte) <= cercanos.top().first){
            if(izquierdaPrimero) buscar(ciudad, k, medio + 1, ultimo, 1 - eje, cercanos);
            else buscar(ciudad, k, primero, medio, 1 - eje, cercanos);
        }
    }
};

vector<vector<int>> vecinos_geograficos(const vector<Ciudad> &ciudades, int k,
                                      chrono::steady_clock::time_point limite,
                                      bool controlarTiempo){
    if(k < 0) throw runtime_error("La cantidad de vecinos geograficos no puede ser negativa.");
    auto vencido = [&](){ return controlarTiempo && chrono::steady_clock::now() >= limite; };
    if(vencido()) return {};
    int n = (int)ciudades.size();
    for(int i = 0; i < n; i++){
        if(i % 128 == 0 && vencido()) return {};
        for(double coordenada: {ciudades[i].x, ciudades[i].y})
            if(!isfinite(coordenada) || trunc(coordenada) != coordenada || fabs(coordenada) > 1e12)
                throw runtime_error("El indice geografico requiere coordenadas enteras de magnitud <= 10^12.");
    }
    k = min(k, max(0, n - 1));
    vector<vector<int>> vecinos(n);
    if(k == 0) return vencido() ? vector<vector<int>>{} : vecinos;
    IndiceGeografico indice{ciudades, vector<int>(n), limite, controlarTiempo};
    iota(indice.orden.begin(), indice.orden.end(), 0);
    indice.construir(0, n, 0);
    if(indice.interrumpido || vencido()) return {};
    for(int ciudad = 0; ciudad < n; ciudad++){
        priority_queue<pair<EnteroGrande, int>> cercanos;
        indice.buscar(ciudad, k, 0, n, 0, cercanos);
        if(indice.interrumpido || vencido()) return {};
        vecinos[ciudad].resize(k);
        for(int i = k - 1; i >= 0; i--){
            vecinos[ciudad][i] = cercanos.top().second;
            cercanos.pop();
        }
    }
    return vencido() ? vector<vector<int>>{} : vecinos;
}

vector<CandidatoRuta> muestrear_ruta_geografica(const vector<int> &tour,
                                      const vector<vector<int>> &vecinos,
                                      int cantidad, int cuotaGeografica, mt19937 &azar,
                                      chrono::steady_clock::time_point limite,
                                      bool controlarTiempo){
    if(cantidad < 0 || cuotaGeografica < 0 || cuotaGeografica > cantidad)
        throw runtime_error("Cuota de muestreo geografico invalida.");
    int n = (int)tour.size();
    long long total = (long long)(n - 1) * (n - 2) / 2;
    if(cuotaGeografica == 0 || total <= cantidad)
        return muestrear_ruta(n, cantidad, 0, 32, azar, limite, controlarTiempo);
    if((int)vecinos.size() != n)
        throw runtime_error("El indice geografico no contiene todas las ciudades.");
    vector<int> posiciones(n, -1);
    for(int i = 0; i < n; i++){
        if(controlarTiempo && i % 128 == 0 && chrono::steady_clock::now() >= limite) return {};
        int ciudad = tour[i];
        if(ciudad < 0 || ciudad >= n || posiciones[ciudad] != -1)
            throw runtime_error("El muestreo geografico requiere un tour valido.");
        posiciones[ciudad] = i;
    }
    if(n < 2 || tour[0] != 0) throw runtime_error("El tour debe mantener el deposito en la primera posicion.");
    vector<CandidatoRuta> candidatos;
    set<pair<int, int>> usados;
    uniform_int_distribution<int> ciudadAleatoria(0, n - 1), orientacion(0, 1);
    unsigned long long maxIntentos = 128ULL * cuotaGeografica;
    for(unsigned long long intento = 0; intento < maxIntentos && (int)candidatos.size() < cuotaGeografica; intento++){
        if(controlarTiempo && intento % 128 == 0 && chrono::steady_clock::now() >= limite) return candidatos;
        int ciudad = ciudadAleatoria(azar);
        if(vecinos[ciudad].empty()) continue;
        uniform_int_distribution<int> vecinoAleatorio(0, (int)vecinos[ciudad].size() - 1);
        int vecina = vecinos[ciudad][vecinoAleatorio(azar)];
        if(vecina < 0 || vecina >= n || vecina == ciudad)
            throw runtime_error("El indice geografico contiene un vecino invalido.");
        int primero = min(posiciones[ciudad], posiciones[vecina]);
        int ultimo = max(posiciones[ciudad], posiciones[vecina]);
        int inicio, fin;
        if(orientacion(azar) == 0){ inicio = primero + 1; fin = ultimo; }
        else{ inicio = primero; fin = ultimo - 1; }
        if(inicio < 1 || inicio >= fin || fin >= n) continue;
        if(usados.insert({inicio, fin}).second) candidatos.push_back({inicio, fin, "geografico"});
    }
    // La cuota global conserva movimientos que no dependen de la geometria.
    uniform_int_distribution<int> posicion(1, n - 1);
    unsigned long long intentos = 0;
    while((int)candidatos.size() < cantidad){
        if(controlarTiempo && intentos++ % 128 == 0 && chrono::steady_clock::now() >= limite) return candidatos;
        int inicio = posicion(azar), fin = posicion(azar);
        if(inicio == fin) continue;
        if(inicio > fin) swap(inicio, fin);
        if(usados.insert({inicio, fin}).second) candidatos.push_back({inicio, fin, "global"});
    }
    return candidatos;
}
