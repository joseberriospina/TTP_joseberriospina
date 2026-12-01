#include "tresopt.h"
#include <algorithm>
#include <set>
#include <tuple>
#include <cmath>
#include <stdexcept>
#include <numeric>

bool tresopt_valido(int n, const CandidatoTresopt &c){
    if(c.inicio < 1 || c.fin >= n || c.medio - c.inicio + 1 < 2 ||
       c.fin - c.medio < 2 || c.inicio + n - 1 - c.fin < 2 ||
       c.patron < 0 || c.patron > 3) return false;
    // La rotacion de un bloque de 2 o 3 ciudades ya se estudio como Or-opt.
    return c.patron != 1 || (c.medio - c.inicio + 1 >= 4 && c.fin - c.medio >= 4);
}

vector<int> indices_tresopt(const CandidatoTresopt &c){
    vector<int> orden;
    orden.reserve(c.fin - c.inicio + 1);
    auto bloque = [&](int a, int b, bool inverso){
        if(inverso) for(int p = b; p >= a; p--) orden.push_back(p);
        else for(int p = a; p <= b; p++) orden.push_back(p);
    };
    if(c.patron == 0){ bloque(c.inicio,c.medio,true); bloque(c.medio+1,c.fin,true); }
    if(c.patron == 1){ bloque(c.medio+1,c.fin,false); bloque(c.inicio,c.medio,false); }
    if(c.patron == 2){ bloque(c.medio+1,c.fin,false); bloque(c.inicio,c.medio,true); }
    if(c.patron == 3){ bloque(c.medio+1,c.fin,true); bloque(c.inicio,c.medio,false); }
    return orden;
}

array<pair<int,int>, 3> aristas_tresopt(const vector<int> &tour,
                                      const CandidatoTresopt &c, bool quitar){
    int n = (int)tour.size();
    if(!tresopt_valido(n,c) || tour[0] != 0) throw runtime_error("Tresopt invalido.");
    auto e = [&](int a, int b){ return minmax(tour[a],tour[b]); };
    array<pair<int,int>,3> viejas{e(c.inicio-1,c.inicio), e(c.medio,c.medio+1), e(c.fin,(c.fin+1)%n)};
    int primeroB = c.inicio, ultimoB = c.medio, primeroC = c.medio+1, ultimoC = c.fin;
    if(c.patron == 0){ swap(primeroB,ultimoB); swap(primeroC,ultimoC); }
    if(c.patron == 2) swap(primeroB,ultimoB);
    if(c.patron == 3) swap(primeroC,ultimoC);
    if(c.patron != 0){ swap(primeroB,primeroC); swap(ultimoB,ultimoC); }
    array<pair<int,int>,3> nuevas{e(c.inicio-1,primeroB), e(ultimoB,primeroC), e(ultimoC,(c.fin+1)%n)};
    sort(viejas.begin(),viejas.end()); sort(nuevas.begin(),nuevas.end());
    for(const auto &a : viejas) if(find(nuevas.begin(),nuevas.end(),a) != nuevas.end())
        throw runtime_error("La reconexion no cambia tres aristas distintas.");
    return quitar ? viejas : nuevas;
}

bool activar_tresopt(double segundos, double segundosMejor, double espera){
    if(!isfinite(segundos) || !isfinite(segundosMejor) || !isfinite(espera) ||
       segundos < 0 || segundosMejor < 0 || espera < 0 || segundosMejor > segundos)
        throw runtime_error("Reloj de estancamiento invalido.");
    return espera == 0 || segundos - segundosMejor >= espera;
}

vector<CandidatoTresopt> muestrear_tresopt(const vector<int> &tour,
    const vector<vector<int>> &vecinos, int cantidad, int geograficas, mt19937 &azar,
    chrono::steady_clock::time_point limite, bool controlarTiempo,
    const string &generador, EstadisticasMuestreoTresopt *estadisticas,
    const map<pair<int,int>,long long> *frecuencias){
    EstadisticasMuestreoTresopt local;
    auto &cuentas = estadisticas ? *estadisticas : local;
    if(generador != "una_arista" && generador != "dos_aristas" && generador != "mezcla_50" &&
       generador != "patrones_equilibrados" && generador != "frecuencia")
        throw runtime_error("Generador tresopt invalido.");
    if(cantidad < 0 || geograficas < 0 || geograficas > cantidad)
        throw runtime_error("Cuotas tresopt invalidas.");
    bool mezcla = generador == "mezcla_50";
    bool equilibrado = generador == "patrones_equilibrados";
    bool frecuencia = generador == "frecuencia";
    bool dirigido = generador == "dos_aristas" || equilibrado || frecuencia;
    if(mezcla && (cantidad % 2 != 0 || geograficas % 2 != 0))
        throw runtime_error("La mezcla requiere cuotas pares para repartir mitades iguales.");
    vector<CandidatoTresopt> salida;
    auto vencido = [&](){ return controlarTiempo && chrono::steady_clock::now() >= limite; };
    int n = (int)tour.size();
    if(cantidad == 0 || n < 6 || vencido()) return salida;
    vector<int> posiciones(n,-1);
    for(int p = 0; p < n; p++){
        if(p % 128 == 0 && vencido()) return {};
        if(tour[p] < 0 || tour[p] >= n || posiciones[tour[p]] != -1)
            throw runtime_error("Tour invalido al muestrear tresopt.");
        posiciones[tour[p]] = p;
    }
    if(tour[0] != 0 || (geograficas > 0 && (int)vecinos.size() != n))
        throw runtime_error("Deposito o vecinos invalidos para tresopt.");
    set<tuple<int,int,int,int>> usados;
    auto agregar = [&](CandidatoTresopt c, bool geografico){
        if(!tresopt_valido(n,c)) return;
        auto nuevas = aristas_tresopt(tour,c,false);
        if(geografico){
            if(!dirigido){
                bool cerca = false;
                for(auto a : nuevas)
                    cerca = cerca || find(vecinos[a.first].begin(),vecinos[a.first].end(),a.second) != vecinos[a.first].end() ||
                        find(vecinos[a.second].begin(),vecinos[a.second].end(),a.first) != vecinos[a.second].end();
                if(!cerca) return;
            }
            else{
                int cercanas = 0;
                for(auto a : nuevas)
                    cercanas += find(vecinos[a.first].begin(),vecinos[a.first].end(),a.second) != vecinos[a.first].end() ||
                        find(vecinos[a.second].begin(),vecinos[a.second].end(),a.first) != vecinos[a.second].end();
                if(cercanas < 2) return;
            }
        }
        if(usados.insert({c.inicio,c.medio,c.fin,c.patron}).second){
            c.origen = geografico ? "geografico" : "global";
            if(mezcla) c.origen += dirigido ? "_dirigido" : "_original";
            if(dirigido) cuentas.generadosDirigidos++;
            else cuentas.generadosOriginales++;
            cuentas.generadosPatron[c.patron]++;
            salida.push_back(c);
            if(geografico) cuentas.generadosGeograficos++;
            else cuentas.generadosGlobales++;
        }
    };
    uniform_int_distribution<int> posicion(0,n-1), patron(0,3), lado(0,1);
    auto proponer = [&](bool geografico, int patronFijo = -1){
        if(geografico) cuentas.intentosGeograficos++; else cuentas.intentosGlobales++;
        array<int,3> cortes{posicion(azar),posicion(azar),posicion(azar)};
        if(geografico){
            const auto &lista = vecinos[tour[cortes[0]]];
            if(lista.empty()) return;
            uniform_int_distribution<int> elegir(0,(int)lista.size()-1);
            int ciudad = lista[elegir(azar)];
            if(ciudad < 0 || ciudad >= n) throw runtime_error("Vecina invalida para tresopt.");
            cortes[1] = (posiciones[ciudad] + n - lado(azar)) % n;
        }
        sort(cortes.begin(),cortes.end());
        agregar({cortes[0]+1,cortes[1],cortes[2],patronFijo < 0 ? patron(azar) : patronFijo,""},geografico);
    };
    // Cada arista nueva indica corte y extremo: 0 es la ciudad antes del corte,
    // 1 la siguiente. Dos vecinos de un corte central fijan los otros dos cortes.
    const int extremos[4][3][4] = {
        {{0,0,1,0},{0,1,2,0},{1,1,2,1}},
        {{0,0,1,1},{2,0,0,1},{1,0,2,1}},
        {{0,0,1,1},{2,0,1,0},{0,1,2,1}},
        {{0,0,2,0},{1,1,0,1},{1,0,2,1}}
    };
    uniform_int_distribution<int> central(0,2);
    auto elegirVecina = [&](int origen, const vector<int> &lista){
        uniform_int_distribution<int> elegir(0,(int)lista.size()-1);
        int primera = lista[elegir(azar)];
        if(!frecuencia) return primera;
        int segunda = lista[elegir(azar)];
        auto cuenta = [&](int ciudad){
            if(ciudad < 0 || ciudad >= n) throw runtime_error("Vecina dirigida invalida.");
            if(!frecuencias) return 0LL;
            auto encontrada = frecuencias->find(minmax(origen,ciudad));
            if(encontrada == frecuencias->end()) return 0LL;
            if(encontrada->second < 0) throw runtime_error("Frecuencia de arista negativa.");
            return encontrada->second;
        };
        long long a = cuenta(primera), b = cuenta(segunda);
        if(a == b) return lado(azar) ? primera : segunda;
        return a < b ? primera : segunda;
    };
    auto proponerDirigido = [&](int patronFijo = -1){
        cuentas.intentosGeograficos++;
        int p = patronFijo < 0 ? patron(azar) : patronFijo, fijo = central(azar);
        array<int,3> cortes{-1,-1,-1};
        cortes[fijo] = posicion(azar);
        for(int arista = 0; arista < 3; arista++){
            const int *e = extremos[p][arista];
            int otro, extremoFijo, extremoOtro;
            if(e[0] == fijo){ otro=e[2]; extremoFijo=e[1]; extremoOtro=e[3]; }
            else if(e[2] == fijo){ otro=e[0]; extremoFijo=e[3]; extremoOtro=e[1]; }
            else continue;
            int origen = tour[(cortes[fijo]+extremoFijo)%n];
            const auto &lista = vecinos[origen];
            if(lista.empty()) return;
            int ciudad = elegirVecina(origen,lista);
            if(ciudad < 0 || ciudad >= n) throw runtime_error("Vecina dirigida invalida.");
            cortes[otro] = (posiciones[ciudad]-extremoOtro+n)%n;
        }
        // No se ordenan los cortes: hacerlo cambiaria las conexiones construidas.
        if(cortes[0] >= cortes[1] || cortes[1] >= cortes[2]) return;
        agregar({cortes[0]+1,cortes[1],cortes[2],p,""},true);
    };
    array<int,4> cupos{}, cuposGeograficos{};
    array<int,4> ordenPatrones{0,1,2,3};
    if(equilibrado){
        shuffle(ordenPatrones.begin(),ordenPatrones.end(),azar);
        cupos.fill(cantidad/4); cuposGeograficos.fill(geograficas/4);
        for(int i = 0; i < cantidad%4; i++) cupos[ordenPatrones[i]]++;
        for(int i = 0; i < geograficas%4; i++) cuposGeograficos[ordenPatrones[i]]++;
    }
    if(n <= 10){
        long long globalesInicio = cuentas.generadosGlobales;
        long long originalesInicio = cuentas.generadosOriginales;
        long long dirigidosInicio = cuentas.generadosDirigidos;
        auto patronesInicio = cuentas.generadosPatron;
        auto cerrarEnumeracion = [&](){
            if(equilibrado){
                array<int,4> tomados{};
                vector<CandidatoTresopt> limitada;
                limitada.reserve(min(cantidad,(int)salida.size()));
                for(const auto &c : salida) if(tomados[c.patron] < cupos[c.patron]){
                    limitada.push_back(c); tomados[c.patron]++;
                }
                salida = move(limitada);
            }
            else if((int)salida.size() > cantidad) salida.resize(cantidad);
            cuentas.generadosGlobales = globalesInicio + (long long)salida.size();
            cuentas.generadosOriginales = originalesInicio;
            cuentas.generadosDirigidos = dirigidosInicio;
            cuentas.generadosPatron = patronesInicio;
            for(size_t k = 0; k < salida.size(); k++){
                bool grupoDirigido = mezcla ? k % 2 == 1 : dirigido;
                salida[k].origen = "global";
                if(mezcla) salida[k].origen += grupoDirigido ? "_dirigido" : "_original";
                cuentas.generadosPatron[salida[k].patron]++;
                if(grupoDirigido) cuentas.generadosDirigidos++;
                else cuentas.generadosOriginales++;
            }
            if(equilibrado){
                for(int p = 0; p < 4; p++)
                    cuentas.rellenoGlobal += min<long long>(cuposGeograficos[p],cuentas.generadosPatron[p]-patronesInicio[p]);
            }
            else cuentas.rellenoGlobal += min<long long>(geograficas,salida.size());
        };
        for(int i = 1; i < n; i++) for(int j = i+1; j < n; j++)
            for(int k = j+2; k < n; k++) for(int p = 0; p < 4; p++){
                if(vencido()){ cerrarEnumeracion(); return salida; }
                cuentas.intentosGlobales++;
                agregar({i,j,k,p,""},false);
            }
        shuffle(salida.begin(),salida.end(),azar);
        cerrarEnumeracion();
        return salida;
    }
    if(equilibrado){
        for(int p : ordenPatrones){
            if(vencido()) break;
            int inicioGrupo = (int)salida.size();
            for(long long intento = 0; intento < 128LL * cuposGeograficos[p] &&
                (int)salida.size() < inicioGrupo + cuposGeograficos[p]; intento++){
                if(intento % 64 == 0 && vencido()) return salida;
                proponerDirigido(p);
            }
            int faltantes = max(0,inicioGrupo + cuposGeograficos[p] - (int)salida.size());
            long long globalesAntes = cuentas.generadosGlobales;
            for(long long intento = 0; intento < 128LL * cupos[p] &&
                (int)salida.size() < inicioGrupo + cupos[p]; intento++){
                if(intento % 64 == 0 && vencido()) break;
                proponer(false,p);
            }
            cuentas.rellenoGlobal += min<long long>(faltantes,cuentas.generadosGlobales-globalesAntes);
        }
        return salida;
    }
    if(mezcla){
        // Un conjunto comun evita repetir una reconexion entre las dos mitades.
        uniform_int_distribution<int> primero(0,1);
        bool dirigidoPrimero = primero(azar) != 0;
        for(int grupo = 0; grupo < 2; grupo++){
            if(vencido()) break;
            dirigido = grupo == 0 ? dirigidoPrimero : !dirigidoPrimero;
            int inicioGrupo = (int)salida.size(), mitad = cantidad/2, geoMitad = geograficas/2;
            for(long long intento = 0; intento < 128LL * geoMitad &&
                (int)salida.size() < inicioGrupo + geoMitad; intento++){
                if(intento % 64 == 0 && vencido()) return salida;
                if(dirigido) proponerDirigido(); else proponer(true);
            }
            int faltantes = max(0,inicioGrupo + geoMitad - (int)salida.size());
            long long globalesAntes = cuentas.generadosGlobales;
            for(long long intento = 0; intento < 128LL * mitad &&
                (int)salida.size() < inicioGrupo + mitad; intento++){
                if(intento % 64 == 0 && vencido()) break;
                proponer(false);
            }
            cuentas.rellenoGlobal += min<long long>(faltantes,cuentas.generadosGlobales-globalesAntes);
        }
        return salida;
    }
    for(long long intento = 0; intento < 128LL * geograficas && (int)salida.size() < geograficas; intento++){
        if(intento % 64 == 0 && vencido()) return salida;
        if(dirigido) proponerDirigido(); else proponer(true);
    }
    int faltantesGeograficos = max(0,geograficas-(int)salida.size());
    long long globalesAntes = cuentas.generadosGlobales;
    for(long long intento = 0; intento < 128LL * cantidad && (int)salida.size() < cantidad; intento++){
        if(intento % 64 == 0 && vencido()) break;
        proponer(false);
    }
    cuentas.rellenoGlobal += min<long long>(faltantesGeograficos,cuentas.generadosGlobales-globalesAntes);
    return salida;
}

TresoptConDistancias::TresoptConDistancias(const Instancia &instancia, vector<int> &tour,
    DistanciasRuta &distancias, const CandidatoTresopt &c) : tour_(tour),distancias_(distancias),inicio_(c.inicio),fin_(c.fin){
    int n = (int)tour.size();
    if(!tresopt_valido(n,c) || tour[0] != 0 || instancia.ciudades.size() != tour.size() ||
       distancias.tramos.size() != tour.size()) throw runtime_error("Tresopt o distancias invalidas.");
    aristas_tresopt(tour,c,false);
    anteriores_.assign(tour.begin()+inicio_,tour.begin()+fin_+1);
    tramosAnteriores_.assign(distancias.tramos.begin()+inicio_-1,distancias.tramos.begin()+fin_+1);
    vector<int> orden = indices_tresopt(c), nuevos;
    nuevos.reserve(orden.size());
    for(int p : orden) nuevos.push_back(tour[p]);
    vector<double> tramos;
    tramos.reserve(orden.size()+1);
    auto indice = [&](int p){ return p < inicio_ || p > fin_ ? p : orden[p-inicio_]; };
    for(int p = inicio_-1; p <= fin_; p++){
        int a = indice(p), b = indice((p+1)%n);
        if(abs(a-b) == 1) tramos.push_back(distancias.tramos[min(a,b)]);
        else if(min(a,b) == 0 && max(a,b) == n-1) tramos.push_back(distancias.tramos[n-1]);
        else tramos.push_back(distancia(instancia.ciudades[tour[a]],instancia.ciudades[tour[b]]));
    }
    copy(nuevos.begin(),nuevos.end(),tour.begin()+inicio_);
    copy(tramos.begin(),tramos.end(),distancias.tramos.begin()+inicio_-1);
    activa_ = true;
}

TresoptConDistancias::~TresoptConDistancias() noexcept{
    if(!activa_) return;
    copy(anteriores_.begin(),anteriores_.end(),tour_.begin()+inicio_);
    copy(tramosAnteriores_.begin(),tramosAnteriores_.end(),distancias_.tramos.begin()+inicio_-1);
}

void TresoptConDistancias::confirmar() noexcept{ activa_ = false; }
