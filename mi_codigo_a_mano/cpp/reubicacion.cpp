#include "reubicacion.h"
#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>

vector<CandidatoReubicacion> muestrear_reubicaciones(
    int n, int cantidad, int longitudLocal, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo){
    if(n < 2 || cantidad < 0 || longitudLocal < 0)
        throw runtime_error("Parametros invalidos para muestrear reubicaciones.");
    vector<CandidatoReubicacion> candidatos;
    auto vencido = [&](){ return controlarTiempo && chrono::steady_clock::now() >= limite; };
    if(cantidad == 0 || n == 2 || vencido()) return candidatos;
    long long total = (long long)(n - 2) * (n - 2);
    int objetivo = (int)min<long long>(cantidad, total);
    candidatos.reserve(min(objetivo, 4096));
    unsigned long long pasos = 0;
    auto revisar_plazo = [&](){ return pasos++ % 128 == 0 && vencido(); };
    if(total <= cantidad){
        for(int origen = 1; origen < n; origen++){
            for(int destino = 1; destino < n; destino++){
                if(revisar_plazo()) return candidatos;
                if(destino != origen && destino != origen - 1)
                    candidatos.push_back({origen, destino, "exhaustivo"});
            }
        }
        return candidatos;
    }
    set<pair<int, int>> usados;
    auto agregar = [&](int origen, int destino, const string &procedencia){
        if(destino < 1 || destino >= n || destino == origen || destino == origen - 1) return;
        if(usados.insert({origen, destino}).second)
            candidatos.push_back({origen, destino, procedencia});
    };
    int alcance = min(longitudLocal, n - 2);
    long long locales = alcance == 0 ? 0 :
        2LL * alcance * (n - 1) - (long long)alcance * (alcance + 1) - (n - 2);
    int objetivoLocal = (int)min<long long>((objetivo + 1LL) / 2, locales);
    uniform_int_distribution<int> posicion(1, n - 1);
    if(objetivoLocal > 0){
        uniform_int_distribution<int> salto(1, alcance), direccion(0, 1);
        unsigned long long intentos = 0, maxIntentos = 128ULL * objetivoLocal;
        while((int)candidatos.size() < objetivoLocal && intentos++ < maxIntentos){
            if(revisar_plazo()) return candidatos;
            int origen = posicion(azar), distanciaLocal = salto(azar);
            long long destino = (long long)origen + (direccion(azar) ? distanciaLocal : -distanciaLocal);
            if(destino >= 1 && destino < n) agregar(origen, (int)destino, "local");
        }
        // Completar por enumeracion evita gastar sorteos cuando casi no quedan pares.
        for(int saltoLocal = 1; saltoLocal <= alcance && (int)candidatos.size() < objetivoLocal; saltoLocal++){
            for(int origen = 1; origen < n && (int)candidatos.size() < objetivoLocal; origen++){
                if(revisar_plazo()) return candidatos;
                long long adelante = (long long)origen + saltoLocal;
                if(adelante < n) agregar(origen, (int)adelante, "local");
                if((int)candidatos.size() < objetivoLocal && saltoLocal > 1 && origen - saltoLocal >= 1)
                    agregar(origen, origen - saltoLocal, "local");
            }
        }
    }
    unsigned long long intentos = 0, maxIntentos = 128ULL * (objetivo - candidatos.size());
    while((int)candidatos.size() < objetivo && intentos++ < maxIntentos){
        if(revisar_plazo()) return candidatos;
        int origen = posicion(azar), destino = posicion(azar);
        agregar(origen, destino, "global");
    }
    for(int origen = 1; origen < n && (int)candidatos.size() < objetivo; origen++){
        for(int destino = 1; destino < n && (int)candidatos.size() < objetivo; destino++){
            if(revisar_plazo()) return candidatos;
            agregar(origen, destino, "global");
        }
    }
    return candidatos;
}

vector<CandidatoReubicacion> muestrear_reubicaciones_geograficas(
    const vector<int> &tour, const vector<vector<int>> &vecinos,
    int cantidad, int cuotaGeografica, int longitudLocal, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo){
    if(cantidad < 0 || cuotaGeografica < 0 || cuotaGeografica > cantidad ||
       longitudLocal < 0 || tour.size() > (size_t)numeric_limits<int>::max())
        throw runtime_error("Cuota de reubicacion geografica invalida.");
    int n = (int)tour.size();
    long long total = n < 2 ? 0 : (long long)(n - 2) * (n - 2);
    if(cuotaGeografica == 0 || total <= cantidad)
        return muestrear_reubicaciones(n, cantidad, longitudLocal, azar, limite, controlarTiempo);
    if((int)vecinos.size() != n)
        throw runtime_error("El indice geografico no contiene todas las ciudades.");
    auto vencido = [&](){ return controlarTiempo && chrono::steady_clock::now() >= limite; };
    unsigned long long pasos = 0;
    auto revisar_plazo = [&](){ return pasos++ % 128 == 0 && vencido(); };
    vector<int> posiciones(n, -1);
    for(int i = 0; i < n; i++){
        if(revisar_plazo()) return {};
        int ciudad = tour[i];
        if(ciudad < 0 || ciudad >= n || posiciones[ciudad] != -1)
            throw runtime_error("La reubicacion geografica requiere un tour valido.");
        posiciones[ciudad] = i;
    }
    if(tour[0] != 0)
        throw runtime_error("El tour debe mantener el deposito en la primera posicion.");
    vector<CandidatoReubicacion> candidatos;
    candidatos.reserve(min(cantidad, 4096));
    set<pair<int, int>> usados;
    auto agregar = [&](int origen, int destino, const string &procedencia){
        if(destino < 1 || destino >= n || destino == origen || destino == origen - 1) return;
        if(usados.insert({origen, destino}).second)
            candidatos.push_back({origen, destino, procedencia});
    };
    uniform_int_distribution<int> posicion(1, n - 1), lado(0, 1);
    unsigned long long maxIntentos = 128ULL * cuotaGeografica;
    for(unsigned long long intento = 0;
        intento < maxIntentos && (int)candidatos.size() < cuotaGeografica; intento++){
        if(revisar_plazo()) return candidatos;
        int origen = posicion(azar), ciudad = tour[origen];
        if(vecinos[ciudad].empty()) continue;
        uniform_int_distribution<int> vecinoAleatorio(0, (int)vecinos[ciudad].size() - 1);
        int vecina = vecinos[ciudad][vecinoAleatorio(azar)];
        if(vecina < 0 || vecina >= n || vecina == ciudad)
            throw runtime_error("El indice geografico contiene un vecino invalido.");
        int posicionVecina = posiciones[vecina];
        // Tras extraer el origen, una vecina posterior retrocede una posicion.
        int orientacion = lado(azar);
        int destino = posicionVecina == 0 && orientacion == 0 ? n - 1 :
            posicionVecina - (origen < posicionVecina) + orientacion;
        agregar(origen, destino, "geografico");
    }
    int faltantes = cantidad - (int)candidatos.size();
    auto complemento = muestrear_reubicaciones(n, faltantes, longitudLocal, azar, limite, controlarTiempo);
    for(const auto &c: complemento){
        if(revisar_plazo()) return candidatos;
        agregar(c.origen, c.destino, c.origenMuestra);
    }
    // Los pares que coinciden entre cuotas se reemplazan primero por sorteos globales.
    maxIntentos = 128ULL * (cantidad - candidatos.size());
    for(unsigned long long intento = 0;
        intento < maxIntentos && (int)candidatos.size() < cantidad; intento++){
        if(revisar_plazo()) return candidatos;
        int origen = posicion(azar), destino = posicion(azar);
        agregar(origen, destino, "global");
    }
    // La enumeracion final evita un bucle aleatorio abierto cuando casi no quedan pares.
    for(int origen = 1; origen < n && (int)candidatos.size() < cantidad; origen++){
        for(int destino = 1; destino < n && (int)candidatos.size() < cantidad; destino++){
            if(revisar_plazo()) return candidatos;
            agregar(origen, destino, "global");
        }
    }
    return candidatos;
}

ReubicacionConDistancias::ReubicacionConDistancias(
    const Instancia &instancia, vector<int> &tour, DistanciasRuta &distancias, int origen, int destino)
    : tour_(tour), distancias_(distancias), origen_(origen), destino_(destino){
    if(tour.size() < 2 || tour.size() > (size_t)numeric_limits<int>::max() ||
       tour.size() != instancia.ciudades.size() || distancias.tramos.size() != tour.size() ||
       origen < 1 || destino < 1 || origen >= (int)tour.size() || destino >= (int)tour.size() ||
       origen == destino || tour[0] != 0)
        throw runtime_error("Posiciones o dimensiones invalidas para reubicacion con distancias.");
    int n = (int)tour.size();
    auto medir = [&](int a, int b){
        if(a < 0 || a >= n || b < 0 || b >= n)
            throw runtime_error("Frontera fuera de rango para reubicacion con distancias.");
        return distancia(instancia.ciudades[a], instancia.ciudades[b]);
    };
    double nuevas[3];
    if(origen < destino){
        nuevas[0] = medir(tour[origen - 1], tour[origen + 1]);
        nuevas[1] = medir(tour[destino], tour[origen]);
        nuevas[2] = medir(tour[origen], tour[(destino + 1) % n]);
        posiciones_[0] = origen - 1; posiciones_[1] = origen; posiciones_[2] = destino;
    }
    else{
        nuevas[0] = medir(tour[destino - 1], tour[origen]);
        nuevas[1] = medir(tour[origen], tour[destino]);
        nuevas[2] = medir(tour[origen - 1], tour[(origen + 1) % n]);
        posiciones_[0] = destino - 1; posiciones_[1] = origen - 1; posiciones_[2] = origen;
    }
    for(int k = 0; k < 3; k++) anteriores_[k] = distancias.tramos[posiciones_[k]];
    // Desde aqui solo se rotan enteros y doubles, operaciones que no reservan memoria.
    if(origen < destino){
        rotate(tour.begin() + origen, tour.begin() + origen + 1, tour.begin() + destino + 1);
        rotate(distancias.tramos.begin() + origen, distancias.tramos.begin() + origen + 1,
               distancias.tramos.begin() + destino + 1);
        distancias.tramos[origen - 1] = nuevas[0];
        distancias.tramos[destino - 1] = nuevas[1];
        distancias.tramos[destino] = nuevas[2];
    }
    else{
        rotate(tour.begin() + destino, tour.begin() + origen, tour.begin() + origen + 1);
        rotate(distancias.tramos.begin() + destino, distancias.tramos.begin() + origen,
               distancias.tramos.begin() + origen + 1);
        distancias.tramos[destino - 1] = nuevas[0];
        distancias.tramos[destino] = nuevas[1];
        distancias.tramos[origen] = nuevas[2];
    }
    activa_ = true;
}

ReubicacionConDistancias::~ReubicacionConDistancias() noexcept{
    if(!activa_) return;
    if(origen_ < destino_){
        rotate(tour_.begin() + origen_, tour_.begin() + destino_, tour_.begin() + destino_ + 1);
        rotate(distancias_.tramos.begin() + origen_, distancias_.tramos.begin() + destino_,
               distancias_.tramos.begin() + destino_ + 1);
    }
    else{
        rotate(tour_.begin() + destino_, tour_.begin() + destino_ + 1, tour_.begin() + origen_ + 1);
        rotate(distancias_.tramos.begin() + destino_, distancias_.tramos.begin() + destino_ + 1,
               distancias_.tramos.begin() + origen_ + 1);
    }
    for(int k = 0; k < 3; k++) distancias_.tramos[posiciones_[k]] = anteriores_[k];
}

void ReubicacionConDistancias::confirmar() noexcept{
    activa_ = false;
}
