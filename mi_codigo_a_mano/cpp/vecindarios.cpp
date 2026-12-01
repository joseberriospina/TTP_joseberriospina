#include "vecindarios.h"
#include <algorithm>
#include <set>

vector<CandidatoRuta> muestrear_ruta(int n, int cantidad, int cantidadLocal,
                                   int longitudLocal, mt19937 &azar,
                                   chrono::steady_clock::time_point limite,
                                   bool controlarTiempo){
    vector<CandidatoRuta> candidatos;
    long long total = (long long)(n - 1) * (n - 2) / 2;
    if(total <= cantidad){
        for(int inicio = 1; inicio < n - 1; inicio++){
            for(int fin = inicio + 1; fin < n; fin++){
                if(controlarTiempo && candidatos.size() % 128 == 0 && chrono::steady_clock::now() >= limite)
                    return candidatos;
                candidatos.push_back({inicio, fin, "exhaustivo"});
            }
        }
        return candidatos;
    }
    set<pair<int, int>> usados;
    int largoMaximo = min(longitudLocal, n - 1);
    long long totalLocales = (long long)(largoMaximo - 1) * (2LL * n - largoMaximo - 2) / 2;
    int objetivoLocal = (int)min<long long>(cantidadLocal, totalLocales);
    unsigned long long intentosLocales = 0;
    unsigned long long maxIntentosLocales = 128ULL * objetivoLocal;
    if(objetivoLocal > 0){
        uniform_int_distribution<int> longitud(2, largoMaximo);
        while((int)candidatos.size() < objetivoLocal && intentosLocales < maxIntentosLocales){
            if(controlarTiempo && intentosLocales % 128 == 0 && chrono::steady_clock::now() >= limite)
                return candidatos;
            intentosLocales++;
            int largo = longitud(azar);
            uniform_int_distribution<int> posicionLocal(1, n - largo);
            int inicio = posicionLocal(azar), fin = inicio + largo - 1;
            if(usados.insert({inicio, fin}).second) candidatos.push_back({inicio, fin, "local"});
        }
        // Si el espacio corto esta casi agotado, completamos sin repetir sorteos.
        for(int largo = 2; largo <= largoMaximo && (int)candidatos.size() < objetivoLocal; largo++){
            for(int inicio = 1; inicio <= n - largo && (int)candidatos.size() < objetivoLocal; inicio++){
                if(controlarTiempo && intentosLocales++ % 128 == 0 && chrono::steady_clock::now() >= limite)
                    return candidatos;
                int fin = inicio + largo - 1;
                if(usados.insert({inicio, fin}).second) candidatos.push_back({inicio, fin, "local"});
            }
        }
    }
    uniform_int_distribution<int> posicion(1, n - 1);
    unsigned long long intentos = 0;
    while((int)candidatos.size() < cantidad){
        if(controlarTiempo && intentos++ % 128 == 0 && chrono::steady_clock::now() >= limite)
            return candidatos;
        int inicio = posicion(azar);
        int fin = posicion(azar);
        if(inicio == fin) continue;
        if(inicio > fin) swap(inicio, fin);
        pair<int, int> par = {inicio, fin};
        if(usados.insert(par).second) candidatos.push_back({inicio, fin, "global"});
    }
    return candidatos;
}

vector<int> muestrear_items(const Instancia &instancia, const Solucion &actual,
                           long long pesoActual, int cantidad, bool soloFactibles,
                           mt19937 &azar, chrono::steady_clock::time_point limite,
                           bool controlarTiempo){
    vector<int> candidatos;
    int m = (int)instancia.items.size();
    if(soloFactibles){
        vector<int> factibles;
        for(int i = 0; i < m; i++){
            if(controlarTiempo && i % 128 == 0 && chrono::steady_clock::now() >= limite)
                return candidatos;
            if(actual.seleccionados[i] || instancia.items[i].peso <= instancia.capacidad - pesoActual)
                factibles.push_back(i);
        }
        if((int)factibles.size() <= cantidad) return factibles;
        unsigned long long intentos = 0;
        while((int)candidatos.size() < cantidad){
            if(controlarTiempo && intentos++ % 128 == 0 && chrono::steady_clock::now() >= limite)
                return candidatos;
            uniform_int_distribution<int> elegir(0, (int)factibles.size() - 1);
            int posicion = elegir(azar);
            candidatos.push_back(factibles[posicion]);
            factibles[posicion] = factibles.back();
            factibles.pop_back();
        }
        return candidatos;
    }
    if(m <= cantidad){
        for(int i = 0; i < m; i++){
            if(controlarTiempo && i % 128 == 0 && chrono::steady_clock::now() >= limite)
                return candidatos;
            candidatos.push_back(i);
        }
        return candidatos;
    }
    uniform_int_distribution<int> elegir(0, m - 1);
    set<int> usados;
    unsigned long long intentos = 0;
    while((int)candidatos.size() < cantidad){
        if(controlarTiempo && intentos++ % 128 == 0 && chrono::steady_clock::now() >= limite)
            return candidatos;
        int item = elegir(azar);
        if(usados.insert(item).second) candidatos.push_back(item);
    }
    return candidatos;
}
