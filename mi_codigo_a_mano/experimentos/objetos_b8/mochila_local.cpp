#include "objetos_rl.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <stdexcept>

namespace {
struct PlazoMuestreoVencido{};

bool vencido(chrono::steady_clock::time_point limite, bool controlar){
    return controlar && chrono::steady_clock::now() >= limite;
}

using Rango = pair<double, int>; // Menor clave = mejor; el heap expulsa el peor.
void guardar_frontera(vector<Rango> &frontera, Rango valor, int limite = LIMITE_FRONTERA_MOCHILA){
    if(frontera.size() < (size_t)limite){
        frontera.push_back(valor);
        push_heap(frontera.begin(), frontera.end());
    }
    else if(valor < frontera.front()){
        pop_heap(frontera.begin(), frontera.end());
        frontera.back() = valor;
        push_heap(frontera.begin(), frontera.end());
    }
}

struct Propuesta{
    int retirar = -1, agregar = -1;
    long double score = 0;
};
bool mejor_primero(const Propuesta &a, const Propuesta &b){
    if(a.score != b.score) return a.score > b.score;
    return make_pair(a.retirar, a.agregar) < make_pair(b.retirar, b.agregar);
}
void guardar_par_global(vector<Propuesta> &pares, const Propuesta &valor){
    // Con mejor_primero como comparador, la raiz del heap es el PEOR par.
    if(pares.size() < LIMITE_PARES_MOCHILA){
        pares.push_back(valor);
        push_heap(pares.begin(), pares.end(), mejor_primero);
    }
    else if(mejor_primero(valor, pares.front())){
        pop_heap(pares.begin(), pares.end(), mejor_primero);
        pares.back() = valor;
        push_heap(pares.begin(), pares.end(), mejor_primero);
    }
}
int mitad_superior(int cantidad){ return cantidad / 2 + cantidad % 2; }
}

bool scores_objetos_local(const Instancia &instancia, const Solucion &actual,
                              long long pesoActual, vector<double> &scores,
                              chrono::steady_clock::time_point limite,
                              bool controlarTiempo){
    scores.clear();
    if(vencido(limite, controlarTiempo)) return false;
    if(instancia.ciudades.size() > (size_t)numeric_limits<int>::max() ||
       instancia.items.size() > (size_t)numeric_limits<int>::max())
        throw invalid_argument("La cantidad de ciudades u objetos excede los indices internos.");
    int n = (int)instancia.ciudades.size(), m = (int)instancia.items.size();
    if(n < 2 || actual.tour.size() != (size_t)n || actual.tour[0] != 0 ||
       actual.seleccionados.size() != (size_t)m || instancia.capacidad <= 0 ||
       !isfinite(instancia.velocidadMinima) || !isfinite(instancia.velocidadMaxima) ||
       instancia.velocidadMinima <= 0 || instancia.velocidadMaxima < instancia.velocidadMinima ||
       !isfinite(instancia.renta) || instancia.renta < 0)
        throw invalid_argument("Estado o parametros fisicos invalidos para muestreo marginal.");
    vector<int> posiciones(n, -1);
    vector<long long> pesos(n, 0);
    for(int p = 0; p < n; p++){
        if(p % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        int ciudad = actual.tour[p];
        if(ciudad < 0 || ciudad >= n || posiciones[ciudad] != -1)
            throw invalid_argument("Tour invalido para muestreo marginal.");
        posiciones[ciudad] = p;
    }
    long long peso = 0;
    for(int i = 0; i < m; i++){
        if(i % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        const Item &item = instancia.items[i];
        if(item.ciudad < 0 || item.ciudad >= n || item.peso < 0)
            throw invalid_argument("Objeto invalido para muestreo marginal.");
        if(actual.seleccionados[i]){
            if(item.peso > instancia.capacidad - peso)
                throw invalid_argument("La solucion actual excede la capacidad.");
            peso += item.peso;
            pesos[item.ciudad] += item.peso;
        }
    }
    if(peso != pesoActual)
        throw invalid_argument("El peso actual difiere de su seleccion de objetos.");
    vector<long double> sufijos(n + 1, 0);
    const double perdida = (instancia.velocidadMaxima - instancia.velocidadMinima) / instancia.capacidad;
    const long double coeficiente = ((long double)instancia.velocidadMaxima - instancia.velocidadMinima) / instancia.capacidad;
    long long carga = 0;
    for(int p = 0; p < n; p++){
        if(p % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        int ciudad = actual.tour[p];
        carga += pesos[ciudad]; // Se recoge antes de salir, incluido el regreso.
        long double velocidad = velocidad_con_carga(instancia, carga, perdida);
        double tramo = distancia(instancia.ciudades[ciudad], instancia.ciudades[actual.tour[(p + 1) % n]]);
        sufijos[p] = (long double)instancia.renta * coeficiente * tramo / velocidad / velocidad;
        if(!isfinite(sufijos[p])) throw runtime_error("Coeficiente marginal no representable.");
    }
    for(int p = n - 1; p >= 0; p--){
        if(p % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        sufijos[p] += sufijos[p + 1];
    }
    vector<double> calculados(m);
    for(int i = 0; i < m; i++){
        if(i % 128 == 0 && vencido(limite, controlarTiempo)) return false;
        const Item &item = instancia.items[i];
        long double valor = (long double)item.ganancia - item.peso * sufijos[posiciones[item.ciudad]];
        if(!isfinite(valor) || fabs(valor) > numeric_limits<double>::max())
            throw runtime_error("Beneficio marginal no representable.");
        calculados[i] = (double)valor;
    }
    if(vencido(limite, controlarTiempo)) return false;
    scores.swap(calculados);
    return true;
}

vector<CandidatoMochila> muestrear_mochila_aprendida(
    const Instancia &instancia, const Solucion &actual, long long pesoActual,
    int muestrasItems, int muestrasIntercambios, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo){
    objetosRL.limpiar();
    if(muestrasItems < 0 || muestrasIntercambios < 0)
        throw invalid_argument("Las cuotas de mochila deben ser no negativas.");
    vector<CandidatoMochila> salida;
    if(muestrasItems == 0 && muestrasIntercambios == 0) return salida;
    vector<double> scores;
    if(!scores_objetos_local(instancia, actual, pesoActual, scores, limite, controlarTiempo)) return salida;
    vector<int> seleccionados, noSeleccionados, elegibles;
    vector<Rango> retiros, adicionesFactibles;
    const long long libre = instancia.capacidad - pesoActual;
    int m = (int)instancia.items.size();
    for(int i = 0; i < m; i++){
        if(i % 128 == 0 && vencido(limite, controlarTiempo)) return salida;
        if(actual.seleccionados[i]){
            seleccionados.push_back(i);
            guardar_frontera(retiros, {scores[i], i});
            elegibles.push_back(i);
        }
        else{
            noSeleccionados.push_back(i);
            if(instancia.items[i].peso <= libre){
                elegibles.push_back(i);
                guardar_frontera(adicionesFactibles, {-scores[i], i});
            }
        }
    }
    if(vencido(limite, controlarTiempo)) return salida;
    vector<bool> usadosItems(m, false);
    if(muestrasItems > 0 && !elegibles.empty()){
        vector<Propuesta> frontera;
        for(const auto &r : retiros) frontera.push_back({r.second, -1, -(long double)scores[r.second]});
        for(const auto &r : adicionesFactibles) frontera.push_back({-1, r.second, scores[r.second]});
        sort(frontera.begin(), frontera.end(), mejor_primero);
        int objetivo = min(muestrasItems, (int)elegibles.size());
        int dirigidos = min(mitad_superior(objetivo), (int)frontera.size());
        for(int i = 0; i < dirigidos; i++){
            if(vencido(limite, controlarTiempo)) return salida;
            const auto &p = frontera[i];
            usadosItems[p.retirar >= 0 ? p.retirar : p.agregar] = true;
            salida.push_back({p.retirar, p.agregar, "marginal"});
        }
        size_t libres = 0;
        for(size_t i = 0; i < elegibles.size(); i++){
            if(i % 128 == 0 && vencido(limite, controlarTiempo)) return salida;
            if(!usadosItems[elegibles[i]]) elegibles[libres++] = elegibles[i];
        }
        elegibles.resize(libres);
        for(int i = dirigidos; i < objetivo; i++){
            if(vencido(limite, controlarTiempo)) return salida;
            uniform_int_distribution<size_t> elegir(0, elegibles.size() - 1);
            size_t p = elegir(azar);
            int id = elegibles[p];
            salida.push_back({actual.seleccionados[id] ? id : -1, actual.seleccionados[id] ? -1 : id, "aleatorio"});
            elegibles[p] = elegibles.back(); elegibles.pop_back();
        }
    }
    objetosRL.proponer(salida,elegibles,scores,actual);
    if(muestrasIntercambios == 0 || seleccionados.empty() || noSeleccionados.empty() ||
       vencido(limite, controlarTiempo)) return salida;
    // No se filtran los retiros por D. Se recorren TODOS por peso liberado,
    // manteniendo las mejores K adiciones factibles del prefijo correspondiente.
    // Cada no seleccionado entra al heap una sola vez y solo se guardan B pares.
    unsigned long long comparaciones = 0;
    try{
        auto porPeso = [&](int a, int b){
            if(controlarTiempo && comparaciones++ % 128 == 0 && vencido(limite, true))
                throw PlazoMuestreoVencido{};
            if(instancia.items[a].peso != instancia.items[b].peso)
                return instancia.items[a].peso < instancia.items[b].peso;
            return a < b;
        };
        sort(noSeleccionados.begin(), noSeleccionados.end(), porPeso);
        sort(seleccionados.begin(), seleccionados.end(), porPeso);
    }catch(const PlazoMuestreoVencido &){ return salida; }
    vector<Propuesta> pares;
    vector<Rango> adicionesFactiblesRetiro;
    size_t incorporados = 0;
    for(int retirar : seleccionados){
        if(vencido(limite, controlarTiempo)) return salida;
        // libre + pesoRetirado <= capacidad: no puede desbordar long long.
        long long umbral = libre + instancia.items[retirar].peso;
        while(incorporados < noSeleccionados.size() &&
              instancia.items[noSeleccionados[incorporados]].peso <= umbral){
            if(incorporados % 128 == 0 && vencido(limite, controlarTiempo)) return salida;
            int id = noSeleccionados[incorporados++];
            guardar_frontera(adicionesFactiblesRetiro, {-scores[id], id}, ADICIONES_POR_RETIRO_MOCHILA);
        }
        for(const auto &a : adicionesFactiblesRetiro){
            if(vencido(limite, controlarTiempo)) return salida;
            guardar_par_global(pares, {retirar, a.second, (long double)scores[a.second] - scores[retirar]});
        }
    }
    sort(pares.begin(), pares.end(), mejor_primero);
    set<pair<int,int>> usadosPares;
    auto agregar = [&](const Propuesta &p, const string &origen){
        if(!usadosPares.insert({p.retirar, p.agregar}).second) return false;
        salida.push_back({p.retirar, p.agregar, origen});
        return true;
    };
    long long totalPares = (long long)seleccionados.size() * (long long)noSeleccionados.size();
    int objetivo = (int)min<long long>(muestrasIntercambios, totalPares);
    int dirigidos = min(mitad_superior(objetivo), (int)pares.size());
    for(int i = 0; i < dirigidos; i++){
        if(vencido(limite, controlarTiempo)) return salida;
        agregar(pares[i], "marginal");
    }
    uniform_int_distribution<size_t> retiro(0, seleccionados.size() - 1), adicion(0, noSeleccionados.size() - 1);
    unsigned long long maxIntentos = 128ULL * (unsigned long long)objetivo;
    for(unsigned long long intento = 0; intento < maxIntentos && (int)usadosPares.size() < objetivo; intento++){
        if(intento % 128 == 0 && vencido(limite, controlarTiempo)) return salida;
        int r = seleccionados[retiro(azar)], a = noSeleccionados[adicion(azar)];
        if(instancia.items[a].peso <= libre + instancia.items[r].peso)
            agregar({r, a, 0}, "aleatorio");
    }
    for(const auto &p : pares){
        if((int)usadosPares.size() >= objetivo || vencido(limite, controlarTiempo)) break;
        agregar(p, "marginal");
    }
    return salida;
}


