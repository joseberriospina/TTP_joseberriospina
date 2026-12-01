#include "intercambio_ciudades.h"
#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>

vector<CandidatoCiudades> muestrear_ciudades(
    const vector<int> &tour, const vector<vector<int>> &vecinos,
    int cantidad, int geograficas, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo){
    if(cantidad < 0 || geograficas < 0 || geograficas > cantidad ||
       tour.size() > (size_t)numeric_limits<int>::max())
        throw runtime_error("Cuotas invalidas para intercambiar ciudades.");
    vector<CandidatoCiudades> salida;
    auto vencido = [&](){ return controlarTiempo && chrono::steady_clock::now() >= limite; };
    if(cantidad == 0 || tour.size() < 5 || vencido()) return salida;
    int n = (int)tour.size();
    vector<int> posiciones(n, -1);
    for(int i = 0; i < n; i++){
        if(i % 128 == 0 && vencido()) return {};
        if(tour[i] < 0 || tour[i] >= n || posiciones[tour[i]] != -1)
            throw runtime_error("Tour invalido para intercambiar ciudades.");
        posiciones[tour[i]] = i;
    }
    if(tour[0] != 0 || (geograficas > 0 && vecinos.size() != tour.size()))
        throw runtime_error("Deposito o indice geografico invalido.");
    long long total = (long long)(n - 3) * (n - 4) / 2;
    int objetivo = (int)min<long long>(cantidad, total);
    salida.reserve(min(objetivo, 4096));
    set<pair<int, int>> usados;
    auto agregar = [&](int a, int b, const string &origen){
        if(a > b) swap(a, b);
        if(a < 1 || b >= n || b - a < 3) return;
        if(usados.insert({a, b}).second) salida.push_back({a, b, origen});
    };
    if(total <= cantidad){
        for(int a = 1; a < n; a++) for(int b = a + 3; b < n; b++){
            if(vencido()) return salida;
            agregar(a, b, "exhaustivo");
        }
        return salida;
    }
    uniform_int_distribution<int> posicion(1, n - 1);
    int objetivoGeo = min(geograficas, objetivo);
    for(unsigned long long intento = 0;
        intento < 128ULL * objetivoGeo && (int)salida.size() < objetivoGeo; intento++){
        if(intento % 128 == 0 && vencido()) return salida;
        int a = posicion(azar);
        const auto &cercanas = vecinos[tour[a]];
        if(cercanas.empty()) continue;
        uniform_int_distribution<int> vecina(0, (int)cercanas.size() - 1);
        int ciudad = cercanas[vecina(azar)];
        if(ciudad < 0 || ciudad >= n) throw runtime_error("Vecina fuera de rango.");
        agregar(a, posiciones[ciudad], "geografico");
    }
    for(unsigned long long intento = 0;
        intento < 128ULL * objetivo && (int)salida.size() < objetivo; intento++){
        if(intento % 128 == 0 && vencido()) return salida;
        agregar(posicion(azar), posicion(azar), "global");
    }
    for(int a = 1; a < n && (int)salida.size() < objetivo; a++)
        for(int b = a + 3; b < n && (int)salida.size() < objetivo; b++){
            if(vencido()) return salida;
            agregar(a, b, "global");
        }
    return salida;
}

IntercambioCiudadesConDistancias::IntercambioCiudadesConDistancias(
    const Instancia &instancia, vector<int> &tour, DistanciasRuta &distancias,
    int inicio, int fin) : tour_(tour), distancias_(distancias), inicio_(inicio), fin_(fin){
    if(inicio_ > fin_) swap(inicio_, fin_);
    int n = (int)tour.size();
    if(tour.size() != instancia.ciudades.size() || distancias.tramos.size() != tour.size() ||
       inicio_ < 1 || fin_ >= n || fin_ - inicio_ < 3 || tour[0] != 0)
        throw runtime_error("Intercambio de ciudades invalido.");
    posiciones_[0] = inicio_ - 1; posiciones_[1] = inicio_;
    posiciones_[2] = fin_ - 1; posiciones_[3] = fin_;
    auto ciudad_nueva = [&](int p){
        if(p == inicio_) return tour[fin_];
        if(p == fin_) return tour[inicio_];
        return tour[p];
    };
    double nuevas[4];
    for(int j = 0; j < 4; j++){
        int p = posiciones_[j];
        int a = ciudad_nueva(p), b = ciudad_nueva((p + 1) % n);
        if(a < 0 || b < 0 || a >= n || b >= n) throw runtime_error("Ciudad fuera de rango.");
        nuevas[j] = distancia(instancia.ciudades[a], instancia.ciudades[b]);
        anteriores_[j] = distancias.tramos[p];
    }
    swap(tour_[inicio_], tour_[fin_]);
    for(int j = 0; j < 4; j++) distancias_.tramos[posiciones_[j]] = nuevas[j];
    activa_ = true;
}

IntercambioCiudadesConDistancias::~IntercambioCiudadesConDistancias() noexcept{
    if(!activa_) return;
    swap(tour_[inicio_], tour_[fin_]);
    for(int j = 0; j < 4; j++) distancias_.tramos[posiciones_[j]] = anteriores_[j];
}

void IntercambioCiudadesConDistancias::confirmar() noexcept{ activa_ = false; }

bool evaluar_ciudades_con_tramos(
    const Instancia &instancia, const vector<int> &tour, const vector<long long> &pesos,
    long long ganancia, const DistanciasRuta &distancias, const CacheTramos &cache,
    int inicio, int fin, chrono::steady_clock::time_point limite,
    bool controlarTiempo, Evaluacion &salida){
    if(inicio > fin) swap(inicio, fin);
    if(fin - inicio < 3) throw runtime_error("El intercambio requiere ciudades separadas por al menos tres posiciones.");
    // El intervalo conserva sus ciudades y peso total, igual que la reubicacion.
    return evaluar_reubicacion_con_tramos(instancia, tour, pesos, ganancia, distancias,
                                          cache, inicio, fin, limite, controlarTiempo, salida);
}
