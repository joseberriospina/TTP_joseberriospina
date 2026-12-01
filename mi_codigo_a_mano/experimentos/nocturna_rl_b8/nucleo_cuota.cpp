#include "../../cpp/checkpoint_io.h"
#include "../../cpp/busqueda_tabu.h"
#include "../../cpp/cache_tramos.h"
#include "../../cpp/vecindarios.h"
#include "../../cpp/ruta_geografica.h"
#include "../../cpp/candidatos_mochila.h"
#include "../../cpp/reubicacion.h"
#include "../../cpp/intercambio_ciudades.h"
#include "../../cpp/tresopt.h"
#include <numeric>
#include <map>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include "objetos_rl.h"

// Canonizar permite reconocer una arista aunque se recorra al reves.
static Aristas ordenar_aristas(int a, int b, int c, int d){
    Aristas aristas;
    aristas.primera = {min(a, b), max(a, b)};
    aristas.segunda = {min(c, d), max(c, d)};
    if(aristas.segunda < aristas.primera) swap(aristas.primera, aristas.segunda);
    return aristas;
}

Aristas aristas_quitadas(const vector<int> &tour, int inicio, int fin){
    int n = (int)tour.size();
    return ordenar_aristas(tour[inicio - 1], tour[inicio], tour[fin], tour[(fin + 1) % n]);
}

Aristas aristas_agregadas(const vector<int> &tour, int inicio, int fin){
    int n = (int)tour.size();
    return ordenar_aristas(tour[inicio - 1], tour[fin], tour[inicio], tour[(fin + 1) % n]);
}

bool ruta_es_tabu(const MemoriaTabu &memoria, Aristas agregadas){
    array<pair<int, int>, 4> nuevas{agregadas.primera, agregadas.segunda, agregadas.tercera, agregadas.cuarta};
    for(const Aristas &entrada : memoria.ruta){
        if(agregadas.tercera.first < 0 && entrada.tercera.first < 0 &&
           agregadas.cuarta.first < 0 && entrada.cuarta.first < 0){
            if(entrada.primera.first >= 0 && entrada.segunda.first >= 0 &&
               entrada.primera == agregadas.primera && entrada.segunda == agregadas.segunda) return true;
            continue;
        }
        array<pair<int, int>, 4> anteriores{entrada.primera, entrada.segunda, entrada.tercera, entrada.cuarta};
        int coincidencias = 0;
        for(const auto &arista : nuevas){
            if(arista.first >= 0 && find(anteriores.begin(), anteriores.end(), arista) != anteriores.end())
                coincidencias++;
        }
        // Un 2-opt conserva la regla del par. Una reubicacion puede retirar tres.
        if(coincidencias >= 2) return true;
    }
    return false;
}

bool ruta_es_tabu(const MemoriaTabu &memoria, Aristas agregadas, bool unaArista){
    if(!unaArista) return ruta_es_tabu(memoria, agregadas);
    array<pair<int, int>, 4> nuevas{agregadas.primera, agregadas.segunda, agregadas.tercera, agregadas.cuarta};
    for(const Aristas &entrada : memoria.ruta){
        array<pair<int, int>, 4> anteriores{entrada.primera, entrada.segunda, entrada.tercera, entrada.cuarta};
        for(const auto &arista : nuevas){
            if(arista.first >= 0 && arista.second > arista.first &&
               find(anteriores.begin(), anteriores.end(), arista) != anteriores.end()) return true;
        }
    }
    return false;
}

static Aristas cambios_reubicacion(const vector<int> &tour, int origen, int destino, bool quitar){
    int n = (int)tour.size();
    if(origen < 1 || destino < 1 || origen >= n || destino >= n || origen == destino)
        throw runtime_error("Posiciones invalidas para atributos de reubicacion.");
    auto arista = [](int a, int b){ return make_pair(min(a, b), max(a, b)); };
    int ciudad = tour[origen], antes = tour[origen - 1], despues = tour[(origen + 1) % n];
    int izquierda = tour[destino < origen ? destino - 1 : destino];
    int derecha = tour[destino < origen ? destino : (destino + 1) % n];
    vector<pair<int, int>> quitadas{arista(antes, ciudad), arista(ciudad, despues), arista(izquierda, derecha)};
    vector<pair<int, int>> agregadas{arista(antes, despues), arista(izquierda, ciudad), arista(ciudad, derecha)};
    const auto &candidatas = quitar ? quitadas : agregadas;
    const auto &otras = quitar ? agregadas : quitadas;
    vector<pair<int, int>> diferencias;
    for(const auto &a : candidatas)
        if(find(otras.begin(), otras.end(), a) == otras.end()) diferencias.push_back(a);
    sort(diferencias.begin(), diferencias.end());
    diferencias.erase(unique(diferencias.begin(), diferencias.end()), diferencias.end());
    Aristas salida;
    if(!diferencias.empty()) salida.primera = diferencias[0];
    if(diferencias.size() > 1) salida.segunda = diferencias[1];
    if(diferencias.size() > 2) salida.tercera = diferencias[2];
    return salida;
}

Aristas aristas_reubicacion_quitadas(const vector<int> &tour, int origen, int destino){
    return cambios_reubicacion(tour, origen, destino, true);
}

Aristas aristas_reubicacion_agregadas(const vector<int> &tour, int origen, int destino){
    return cambios_reubicacion(tour, origen, destino, false);
}

static Aristas cambios_ciudades(const vector<int> &tour, int inicio, int fin, bool quitar){
    if(inicio > fin) swap(inicio, fin);
    int n = (int)tour.size();
    if(inicio < 1 || fin >= n || fin - inicio < 3 || tour[0] != 0)
        throw runtime_error("Atributos invalidos del intercambio de ciudades.");
    auto arista = [](int a, int b){ return make_pair(min(a, b), max(a, b)); };
    auto ciudad_nueva = [&](int p){
        return p == inicio ? tour[fin] : p == fin ? tour[inicio] : tour[p];
    };
    vector<pair<int, int>> viejas, nuevas, diferencias;
    for(int p : {inicio - 1, inicio, fin - 1, fin}){
        viejas.push_back(arista(tour[p], tour[(p + 1) % n]));
        nuevas.push_back(arista(ciudad_nueva(p), ciudad_nueva((p + 1) % n)));
    }
    const auto &a = quitar ? viejas : nuevas;
    const auto &b = quitar ? nuevas : viejas;
    for(const auto &e : a) if(find(b.begin(), b.end(), e) == b.end()) diferencias.push_back(e);
    sort(diferencias.begin(), diferencias.end());
    diferencias.erase(unique(diferencias.begin(), diferencias.end()), diferencias.end());
    if(diferencias.empty()) return ordenar_aristas(tour[0], tour[1], tour[n - 1], tour[0]);
    Aristas salida;
    salida.primera = diferencias[0];
    if(diferencias.size() > 1) salida.segunda = diferencias[1];
    if(diferencias.size() > 2) salida.tercera = diferencias[2];
    if(diferencias.size() > 3) salida.cuarta = diferencias[3];
    return salida;
}

Aristas aristas_ciudades_quitadas(const vector<int> &tour, int inicio, int fin){
    return cambios_ciudades(tour, inicio, fin, true);
}

Aristas aristas_ciudades_agregadas(const vector<int> &tour, int inicio, int fin){
    return cambios_ciudades(tour, inicio, fin, false);
}

bool item_es_tabu(const MemoriaTabu &memoria, int item){
    for(int i = 0; i < (int)memoria.items.size(); i++){
        if(item >= 0 && find(memoria.items[i].begin(),memoria.items[i].end(),item)!=memoria.items[i].end()) return true;
    }
    return false;
}

bool es_admisible(bool tabu, double candidata, double mejorHistorica){
    return !tabu || candidata > mejorHistorica;
}

void avanzar_memorias(MemoriaTabu &memoria, Aristas quitadas, int item,
                     int largoRuta, int largoItems, int segundoItem){
    // Insertamos una entrada EN AMBAS COLAS por iteracion. Una entrada vacia
    // tambien ocupa lugar: asi largo 10 significa las ultimas 10 iteraciones.
    memoria.ruta.push_back(quitadas);
    // Un intercambio ocupa una entrada, con los dos objetos que se modificaron.
    memoria.items.push_back({item, segundoItem});
    while((int)memoria.ruta.size() > largoRuta) memoria.ruta.pop_front();
    while((int)memoria.items.size() > largoItems) memoria.items.pop_front();
}

EventosMemoria eventos_memoria(bool porComponente, int tipoElegido,
                              bool examinadaRuta, bool examinadaItems,
                              bool admisiblesRuta, bool admisiblesItems){
    if(!porComponente) return {true, true, false, false};
    bool mueveRuta = tipoElegido == 1 || tipoElegido == 4 || tipoElegido == 5 || tipoElegido == 6 || tipoElegido == 7;
    bool mueveItems = tipoElegido == 2 || tipoElegido == 3 || tipoElegido == 7;
    bool escapeRuta = !mueveRuta && examinadaRuta && !admisiblesRuta;
    bool escapeItems = !mueveItems && examinadaItems && !admisiblesItems;
    return {mueveRuta || escapeRuta, mueveItems || escapeItems, escapeRuta, escapeItems};
}

void actualizar_memorias(MemoriaTabu &memoria, Aristas quitadas, int item,
                         int largoRuta, int largoItems, int segundoItem,
                         bool avanzarRuta, bool avanzarItems){
    if(avanzarRuta) memoria.ruta.push_back(quitadas);
    if(avanzarItems) memoria.items.push_back({item, segundoItem});
    while((int)memoria.ruta.size() > largoRuta) memoria.ruta.pop_front();
    while((int)memoria.items.size() > largoItems) memoria.items.pop_front();
}

void actualizar_memorias_ids(MemoriaTabu &memoria, Aristas quitadas, const vector<int> &items,
    int largoRuta, int largoItems, bool avanzarRuta, bool avanzarItems){
    if(avanzarRuta) memoria.ruta.push_back(quitadas);
    if(avanzarItems) memoria.items.push_back(items);
    while((int)memoria.ruta.size()>largoRuta) memoria.ruta.pop_front();
    while((int)memoria.items.size()>largoItems) memoria.items.pop_front();
}

void validar_parametros_tabu(const ParametrosTabu &parametros){
    if(parametros.largoListaRuta < 0 || parametros.largoListaItems < 0 ||
       parametros.muestrasRuta < 1 || parametros.muestrasItems < 1 || parametros.muestrasIntercambios < 0 ||
       parametros.muestrasReubicaciones < 0 || parametros.longitudReubicacion < 1 ||
       parametros.periodoTresopt < 1 ||
       (parametros.generadorTresopt != "una_arista" && parametros.generadorTresopt != "dos_aristas" && parametros.generadorTresopt != "mezcla_50" && parametros.generadorTresopt != "patrones_equilibrados" && parametros.generadorTresopt != "frecuencia") ||
       (parametros.generadorTresopt == "mezcla_50" && (parametros.muestrasTresopt % 2 != 0 || parametros.muestrasTresoptGeograficas % 2 != 0)) ||
       parametros.muestrasTresopt < 0 || parametros.muestrasTresoptGeograficas < 0 ||
       parametros.muestrasTresoptGeograficas > parametros.muestrasTresopt ||
       !isfinite(parametros.estancamientoTresopt) || parametros.estancamientoTresopt < 0 ||
       parametros.muestrasCiudades < 0 || parametros.muestrasCiudadesGeograficas < 0 ||
       parametros.muestrasCiudadesGeograficas > parametros.muestrasCiudades ||
       parametros.muestrasReubicacionesGeograficas < 0 ||
       parametros.muestrasReubicacionesGeograficas > parametros.muestrasReubicaciones ||
       parametros.muestrasRutaLocales < 0 || parametros.muestrasRutaLocales > parametros.muestrasRuta ||
       parametros.longitudLocal < 2 ||
       parametros.muestrasRutaGeograficas < 0 || parametros.muestrasRutaGeograficas > parametros.muestrasRuta ||
       parametros.vecinosGeograficos < 1 || parametros.vecinosTresopt < 1 ||
       (parametros.coordinacionObjetos != 0 && parametros.coordinacionObjetos != 2 && parametros.coordinacionObjetos != 4) ||
       parametros.coordinacionRutas < 1 || parametros.coordinacionRutas > 2 ||
       parametros.periodoCoordinacion < 1 || parametros.periodoVecinosTresopt < 1 ||
       (parametros.seleccionCoordinacion != "aleatoria" && parametros.seleccionCoordinacion != "mixta" && parametros.seleccionCoordinacion != "competitivas") ||
       !isfinite(parametros.corteSegundos) || parametros.corteSegundos < 0 ||
       (parametros.corteSegundos > 0 && (parametros.segundos <= 0 || parametros.corteSegundos > parametros.segundos)) ||
       !isfinite(parametros.estancamientoCoordinacion) || parametros.estancamientoCoordinacion < 0 ||
       (parametros.poolCoordinacion != "global" && parametros.poolCoordinacion != "afectados") ||
       parametros.vecinosTresoptOcasionales < 0 ||
       (parametros.vecinosTresoptOcasionales > 0 &&
        (parametros.vecinosTresoptOcasionales <= parametros.vecinosTresopt || parametros.muestrasTresoptGeograficas == 0)) ||
       (parametros.coordinacionObjetos > 0 && parametros.muestrasTresopt == 0) ||
       (parametros.modoHistorial != "ligero" && parametros.modoHistorial != "completo") ||
       (parametros.desempate != "primero" && parametros.desempate != "aleatorio") ||
       (parametros.relojTabu != "global" && parametros.relojTabu != "componente") ||
       (parametros.atributoRuta != "dos_aristas" && parametros.atributoRuta != "una_arista") ||
       !isfinite(parametros.intervaloHistorial) || parametros.intervaloHistorial <= 0 ||
       (parametros.muestrasRutaLocales > 0 && parametros.muestrasRutaGeograficas > 0) ||
       !isfinite(parametros.segundos) || parametros.segundos < 0 || parametros.maxIteraciones < 0 ||
       (parametros.segundos == 0 && parametros.maxIteraciones == 0))
        throw runtime_error("Parametros de busqueda invalidos.");
}

struct RegistroCandidato{
    int tipo = 0, inicio = -1, fin = -1, medio = -1, patron = -1, item = -1, segundoItem = -1;
    bool seleccionPrevia = false, factible = true, evaluado = false;
    bool tabu = false, aspiracion = false, admisible = false;
    double segundos = 0;
    Evaluacion valor;
    string razon, origenMuestra;
    vector<int> cambiosItems;
};

#include "liberacion.h"
#include "../coordinacion_rl/agente.h"
#include "../componentes_coordinacion/intervencion.h"
#include "cartera.h"
#include "supervisor.h"
#include "tareas.h"
#include "censo.h"
static AgenteCensoD20 censoD20;
static ofstream trazaCenso,trazaAplicadosCenso;
static unsigned long long censoAplicados=0;
#include "selector.h"
static desvio_b8::Impulsos selector;
#include "estado_completo.h"

static void escribir_candidatos(ostream &archivo, long long iteracion,
                               const vector<RegistroCandidato> &registros, int elegido,
                               const Instancia &instancia, double actual, double mejor){
    for(int i = 0; i < (int)registros.size(); i++){
        const RegistroCandidato &r = registros[i];
        archivo << iteracion << ',' << i + 1 << ',' << r.segundos << ','
                << (r.tipo == 1 ? "2opt" : r.tipo == 4 ? "reubicacion" : r.tipo == 5 ? "ciudades" : r.tipo == 6 ? "tresopt" : r.tipo == 7 ? "coordinado" : r.tipo == 3 ? "intercambio" : "bitflip") << ','
                << (r.tipo == 1 || r.tipo == 4 || r.tipo == 5 || r.tipo == 6 ? r.inicio + 1 : 0) << ','
                << (r.tipo == 1 || r.tipo == 4 || r.tipo == 5 || r.tipo == 6 ? r.fin + 1 : 0) << ','
                << (r.tipo != 1 && r.tipo != 4 && r.tipo != 5 && r.tipo != 6 && r.tipo != 7 ? instancia.items[r.item].id : 0) << ','
                << r.seleccionPrevia << ',' << r.factible << ',' << r.evaluado << ','
                << r.tabu << ',' << r.aspiracion << ',' << r.admisible << ',' << (i == elegido);
        if(r.evaluado){
            archivo << ',' << r.valor.peso << ',' << r.valor.gananciaObjetos << ','
                    << r.valor.distancia << ',' << r.valor.tiempo << ','
                    << instancia.renta * r.valor.tiempo << ',' << r.valor.gananciaNeta << ','
                    << r.valor.gananciaNeta - actual << ',' << r.valor.gananciaNeta - mejor;
        }
        else archivo << ",,,,,,,,";
        archivo << ',' << r.razon << ',' << r.origenMuestra << ','
                << (r.segundoItem >= 0 ? instancia.items[r.segundoItem].id : 0) << ','
                << (r.tipo == 6 ? r.medio + 1 : 0) << ',' << r.patron << ',';
        for(size_t j=0;j<r.cambiosItems.size();j++) archivo << (j ? "|" : "") << instancia.items[r.cambiosItems[j]].id;
        archivo << '\n';
    }
}

static void escribir_mejora(ostream &archivo, const ResultadoTabu &resultado,
                            const Instancia &instancia, const string &movimiento){
    const Evaluacion &v = resultado.evaluacion;
    archivo << resultado.iteracionMejor << ',' << resultado.segundosMejor << ','
            << resultado.evaluaciones << ',' << v.gananciaNeta << ',' << v.gananciaObjetos << ','
            << v.peso << ',' << v.distancia << ',' << v.tiempo << ','
            << instancia.renta * v.tiempo << ',' << movimiento << '\n';
}

static void escribir_diagnostico(ostream &archivo, const ResultadoTabu &r,
    double segundos, const string &tipo){
    const auto &d=r.diagnostico;
    archivo<<r.iteraciones<<','<<segundos<<','<<tipo<<','<<d.oportunidades<<','<<d.parciales
        <<','<<d.sinConjunto<<','<<d.sinOrdinario<<','<<d.comparables<<','<<d.ganan
        <<','<<d.empatan<<','<<d.pierden<<','<<d.margenSuma<<',';
    if(d.comparables) archivo<<d.margenMin;
    archivo<<',';
    if(d.comparables) archivo<<d.margenMax;
    archivo<<','<<d.rutasMuestreadas<<','<<d.rangoSuma<<','<<d.rangoMin<<','<<d.rangoMax
        <<','<<d.deltaGananciaSuma<<','<<d.deltaPesoSuma<<','<<d.deltaTiempoSuma;
    for(auto n:d.tiposOrdinarios) archivo<<','<<n;
    archivo<<',';
    if(d.ultimoConjunto) archivo<<d.maxConjunto;
    archivo<<',';
    if(d.ultimoOrdinario) archivo<<d.maxOrdinario;
    archivo<<',';
    if(d.ultimoFactible) archivo<<d.maxConjuntoFactible;
    archivo<<'\n';
}

ResultadoTabu buscar_tabu(const Instancia &instancia, const Solucion &inicial,
                         const ParametrosTabu &parametrosEntrada, ostream &progreso,
                         ostream *candidatos, ostream *mejoras, ostream *ciudadesEventos, ostream *tresoptEventos,
                         ostream *coordinadosEventos, ostream *diagnosticoEventos){
    ParametrosTabu parametros=parametrosEntrada;
    validar_parametros_tabu(parametros);
    if(parametros.largoListaRuta!=10 || parametros.largoListaItems!=10) throw runtime_error("Esta base es Fija 10/10");
    if(parametros.coordinacionObjetos) throw runtime_error("Coordinacion excluida de Fija 10/10");
    ControlCheckpointTS *control=control_checkpoint_tabu;
    const EstadoCheckpointTS *entrada=control?control->reanudar:nullptr;
    if(entrada && parametros.segundos<0)throw runtime_error("Presupuesto negativo");
    if(entrada){
        ParametrosTabu a=parametros,b=entrada->parametros;
        a.segundos=b.segundos=0;a.maxIteraciones=b.maxIteraciones=0;
        a.largoListaRuta=b.largoListaRuta=0;a.largoListaItems=b.largoListaItems=0;
        a.modoHistorial=b.modoHistorial="ligero";a.intervaloHistorial=b.intervaloHistorial=1;
        a.corteSegundos=b.corteSegundos=0;a.diagnostico=b.diagnostico=false;
        ostringstream fa(ios::binary),fb(ios::binary);
        checkpoint_io::Escritura ea{fa},eb{fb};ea(a);eb(b);
        if(fa.str()!=fb.str())throw runtime_error("Los operadores o muestras difieren del checkpoint");
        if(parametros.estancamientoTresopt!=0 || parametros.vecinosTresoptOcasionales>0)
            throw runtime_error("La continuacion por trabajo no admite activaciones temporales de operadores");
    }
    long long maxIteraciones=parametros.maxIteraciones;
    if(entrada && control->iteracionesExtra>0){
        if(control->iteracionesExtra>numeric_limits<long long>::max()-entrada->resultado.iteraciones)
            throw runtime_error("Desbordamiento del horizonte diagnostico");
        maxIteraciones=entrada->resultado.iteraciones+control->iteracionesExtra;
    }
    if(entrada && control->iteracionesExtra<=0 && parametros.segundos<=0)throw runtime_error("Falta horizonte adicional diagnostico");
    int largoRutaActivo=entrada?entrada->largoRutaActivo:parametros.largoListaRuta;
    int largoItemsActivo=entrada?entrada->largoItemsActivo:parametros.largoListaItems;
    bool detallado = parametros.modoHistorial == "completo";
    bool porComponente = parametros.relojTabu == "componente";
    bool unaArista = parametros.atributoRuta == "una_arista";
    if(!detallado) candidatos = nullptr;
    if(!parametros.diagnostico) diagnosticoEventos = nullptr;
    auto comienzo = chrono::steady_clock::now();
    double desplazamiento=entrada?entrada->segundos:0;
    auto ahora = [&](){ return desplazamiento+chrono::duration<double>(chrono::steady_clock::now() - comienzo).count(); };
    bool controlarTiempo = parametros.segundos > 0;
    auto limite = chrono::steady_clock::time_point::max();
    if(controlarTiempo){
        double disponible = chrono::duration<double>(limite - comienzo).count();
        if(parametros.segundos < disponible)
            limite = comienzo + chrono::duration_cast<chrono::steady_clock::duration>(
                                  chrono::duration<double>(parametros.segundos));
    }
    Solucion actual = entrada?entrada->actual:inicial;
    auto inicioEvaluacion = chrono::steady_clock::now();
    Evaluacion valorActual = evaluar_solucion(instancia, actual);
    ResultadoTabu resultado;
    if(entrada){
        resultado=entrada->resultado;
        auto misma=[](const Evaluacion&a,const Evaluacion&b){
            auto cerca=[](double x,double y){return abs(x-y)<=1e-6+1e-12*max(abs(x),abs(y));};
            return a.peso==b.peso && a.gananciaObjetos==b.gananciaObjetos && cerca(a.distancia,b.distancia) && cerca(a.tiempo,b.tiempo) && cerca(a.gananciaNeta,b.gananciaNeta);
        };
        if(!misma(valorActual,entrada->valorActual)||!misma(evaluar_solucion(instancia,resultado.mejor),resultado.evaluacion))
            throw runtime_error("Soluciones o evaluaciones de checkpoint inconsistentes");
        if(entrada->actual.tour.size()!=instancia.ciudades.size() || entrada->actual.seleccionados.size()!=instancia.items.size())
            throw runtime_error("Dimensiones de checkpoint diferentes de instancia");
        valorActual=entrada->valorActual;
    }else{
        resultado.segundosEvaluacion = chrono::duration<double>(chrono::steady_clock::now() - inicioEvaluacion).count();
        resultado.mejor = actual;
        resultado.evaluacion = valorActual;
        resultado.evaluaciones = 1;
    }
    if(!entrada && parametros.corteSegundos > 0){
        resultado.corte.mejor = inicial;
        resultado.corte.valor = valorActual;
    }
    MemoriaTabu memoria;
    mt19937 azar(parametros.semilla);
    mt19937 azarDesempates(semilla_desempate(parametros.semilla));
    mt19937 azarCiudades(parametros.semilla ^ 0x85ebca6bU);
    mt19937 azarTresopt(parametros.semilla ^ 0xc2b2ae35U);
    mt19937 azarCoordinacion(parametros.semilla ^ 0x27d4eb2fU);
    map<pair<int,int>,long long> frecuencias;
    if(entrada){
        memoria=entrada->memoria;azar=entrada->azar;azarDesempates=entrada->azarDesempates;
        azarCiudades=entrada->azarCiudades;azarTresopt=entrada->azarTresopt;azarCoordinacion=entrada->azarCoordinacion;
        frecuencias=entrada->frecuencias;
    }
    int n = (int)instancia.ciudades.size();
    DistanciasRuta distancias;
    auto inicioDistancias = chrono::steady_clock::now();
    bool distanciasListas = preparar_distancias_ruta(instancia, actual.tour, limite,
                                                     controlarTiempo, distancias);
    if(entrada){
        if(!entrada->distanciasListas || entrada->distancias.tramos!=distancias.tramos)
            throw runtime_error("Cache de distancias de checkpoint inconsistente");
        distancias=entrada->distancias;distanciasListas=entrada->distanciasListas;
    }else resultado.segundosPreparacionDistancias = chrono::duration<double>(
        chrono::steady_clock::now() - inicioDistancias).count();
    vector<vector<int>> vecinos=entrada?entrada->vecinos:vector<vector<int>>{};
    if(!entrada && (parametros.muestrasRutaGeograficas > 0 || parametros.muestrasReubicacionesGeograficas > 0 || parametros.muestrasCiudadesGeograficas > 0 || parametros.muestrasTresoptGeograficas > 0)){
        auto inicioVecinos = chrono::steady_clock::now();
        vecinos = vecinos_geograficos(instancia.ciudades, parametros.vecinosGeograficos, limite, controlarTiempo);
        resultado.segundosPreparacionVecinos = chrono::duration<double>(chrono::steady_clock::now() - inicioVecinos).count();
    }
    vector<vector<int>> vecinosTresoptAdicionales=entrada?entrada->vecinosTresoptAdicionales:vector<vector<int>>{};
    if(!entrada && parametros.vecinosTresopt!=parametros.vecinosGeograficos && parametros.muestrasTresoptGeograficas>0){
        auto inicioVecinos=chrono::steady_clock::now();
        vecinosTresoptAdicionales=vecinos_geograficos(instancia.ciudades,parametros.vecinosTresopt,limite,controlarTiempo);
        resultado.segundosPreparacionVecinos+=chrono::duration<double>(chrono::steady_clock::now()-inicioVecinos).count();
    }
    const auto &vecinosTresopt=parametros.vecinosTresopt==parametros.vecinosGeograficos ? vecinos : vecinosTresoptAdicionales;
    vector<vector<int>> vecinosOcasionales=entrada?entrada->vecinosOcasionales:vector<vector<int>>{};
    if(!entrada && parametros.vecinosTresoptOcasionales > 0){
        auto inicioVecinos = chrono::steady_clock::now();
        vecinosOcasionales = vecinos_geograficos(instancia.ciudades,
            parametros.vecinosTresoptOcasionales, limite, controlarTiempo);
        resultado.segundosPreparacionVecinos += chrono::duration<double>(
            chrono::steady_clock::now() - inicioVecinos).count();
    }
    auto inicioRegistro = chrono::steady_clock::now();
    double segundosInicioIteracion = entrada?entrada->segundosInicioIteracion:0, segundosMejorInicio = entrada?entrada->segundosMejorInicio:0;
    bool tresoptActivo = entrada?entrada->tresoptActivo:false;
    bool coordinacionActiva = false, vecinosAmpliados = entrada?entrada->vecinosAmpliados:false;
    progreso << setprecision(17);
    progreso << "iteracion,segundos,actual,mejor,movimiento,aspiracion,inicio_posicion,fin_posicion,id_item,"
                "evaluaciones,largo_ruta,largo_items,candidatos_ruta,candidatos_items,evaluaciones_ruta,evaluaciones_items,"
                "tabu_ruta,tabu_items,admisibles_ruta,admisibles_items,inviables,peso,ganancia_objetos,distancia,"
                "tiempo_viaje,costo_alquiler,iteracion_parcial,id_item_2";
    if(!detallado){
        progreso << ",movimientos_ruta,movimientos_items,movimientos_intercambios,aspiraciones,"
                    "empeoramientos,sin_movimiento,mejoras,evaluaciones_interrumpidas,candidatos_intercambios,"
                    "evaluaciones_intercambios,tabu_intercambios,admisibles_intercambios,mejoran_actual,"
                    "igualan_actual,tipo_registro";
    }
    progreso << ",segundos_inicio_iteracion,segundos_mejor_inicio,tresopt_activo,coordinacion_activa,vecinos_tresopt_ampliados,entradas_ruta_no_vacias,entradas_items_no_vacias\n";
    auto escribirProgreso = [&](double segundos, const string &movimiento, bool aspiracion,
                               int inicio, int fin, int item, int segundoItem, const string &tipo){
        progreso << resultado.iteraciones << ',' << segundos << ',' << valorActual.gananciaNeta << ','
                 << resultado.evaluacion.gananciaNeta << ',' << movimiento << ',' << aspiracion << ','
                 << inicio << ',' << fin << ',' << item << ',' << resultado.evaluaciones << ','
                 << largoRutaActivo << ',' << largoItemsActivo << ','
                 << resultado.candidatosRuta << ',' << resultado.candidatosItems << ','
                 << resultado.evaluacionesRuta << ',' << resultado.evaluacionesItems << ','
                 << resultado.tabuRuta << ',' << resultado.tabuItems << ','
                 << resultado.admisiblesRuta << ',' << resultado.admisiblesItems << ',' << resultado.inviables << ','
                 << valorActual.peso << ',' << valorActual.gananciaObjetos << ',' << valorActual.distancia << ','
                 << valorActual.tiempo << ',' << instancia.renta * valorActual.tiempo << ','
                 << resultado.iteracionParcial << ',' << segundoItem;
        if(!detallado){
            long long mejoran = 0, igualan = 0;
            for(const auto &e : resultado.estadisticasMovimientos){
                mejoran += e.mejoranActual;
                igualan += e.igualanActual;
            }
            progreso << ',' << resultado.movimientosRuta << ',' << resultado.movimientosItems << ','
                     << resultado.movimientosIntercambios << ',' << resultado.aspiraciones << ','
                     << resultado.empeoramientos << ',' << resultado.sinMovimiento << ',' << resultado.mejoras << ','
                     << resultado.evaluacionesInterrumpidas << ',' << resultado.candidatosIntercambios << ','
                     << resultado.evaluacionesIntercambios << ',' << resultado.tabuIntercambios << ','
                     << resultado.admisiblesIntercambios << ',' << mejoran << ',' << igualan << ',' << tipo;
        }
        // La ocupacion se observa solo al escribir una muestra del historial ligero.
        int entradasRuta=0, entradasItems=0;
        for(const auto &entrada:memoria.ruta)
            entradasRuta+=entrada.primera.first>=0;
        for(const auto &entrada:memoria.items)
            entradasItems+=any_of(entrada.begin(),entrada.end(),[](int id){return id>=0;});
        progreso << ',' << segundosInicioIteracion << ',' << segundosMejorInicio << ',' << tresoptActivo
                 << ',' << coordinacionActiva << ',' << vecinosAmpliados << ',' << entradasRuta << ',' << entradasItems << '\n';
    };
    escribirProgreso(entrada?entrada->segundos:0, "inicio", false, 0, 0, 0, 0, "inicio");
    if(diagnosticoEventos){
        *diagnosticoEventos<<setprecision(17)
            <<"iteracion,segundos,tipo_registro,oportunidades,parciales,sin_conjunto,sin_ordinario,comparables,ganan,empatan,pierden,"
              "margen_suma,margen_min,margen_max,rutas_muestreadas,rango_suma,rango_min,rango_max,delta_ganancia_suma,delta_peso_suma,delta_tiempo_suma,"
              "tipo_ordinario_1,tipo_ordinario_2,tipo_ordinario_3,tipo_ordinario_4,tipo_ordinario_5,tipo_ordinario_6,"
              "max_conjunto_admisible,max_ordinario_admisible,max_conjunto_factible\n";
        escribir_diagnostico(*diagnosticoEventos,resultado,0,"inicio");
    }
    if(ciudadesEventos)
        *ciudadesEventos << setprecision(17) << "iteracion,segundos,inicio,fin,ciudad_inicio,ciudad_fin,antes,despues,mejor_antes,tabu,aspiracion\n";
    if(tresoptEventos)
        *tresoptEventos << setprecision(17) << "iteracion,segundos,inicio,medio,fin,patron,antes,despues,mejor_antes,tabu,aspiracion,segundos_inicio_iteracion,segundos_mejor_inicio\n";
    if(coordinadosEventos)
        *coordinadosEventos << setprecision(17) << "iteracion,segundos,inicio,medio,fin,patron,ids_cambiados,antes,despues,mejor_antes,tabu,aspiracion,segundos_inicio_iteracion,segundos_mejor_inicio\n";
    double siguienteMuestra = entrada?entrada->siguienteMuestra:parametros.intervaloHistorial;
    string ultimoMovimiento = entrada?entrada->ultimoMovimiento:"inicio";
    bool ultimaAspiracion = entrada?entrada->ultimaAspiracion:false;
    int ultimoInicio=entrada?entrada->ultimoInicio:0, ultimoFin=entrada?entrada->ultimoFin:0, ultimoItem=entrada?entrada->ultimoItem:0, ultimoSegundo=entrada?entrada->ultimoSegundo:0;
    if(candidatos){
        *candidatos << setprecision(17)
                    << "iteracion,orden,segundos,movimiento,inicio_posicion,fin_posicion,id_item,seleccion_previa,"
                       "factible,evaluado,tabu,aspiracion,admisible,seleccionado,peso,ganancia_objetos,distancia,"
                       "tiempo_viaje,costo_alquiler,ganancia_neta,delta_actual,delta_mejor,razon,origen_muestra,id_item_2,corte_medio,patron_tresopt,cambios_items\n";
    }
    if(mejoras){
        *mejoras << setprecision(17) << "iteracion,segundos,evaluaciones,ganancia_neta,ganancia_objetos,peso,"
                                     "distancia,tiempo_viaje,costo_alquiler,movimiento\n";
        escribir_mejora(*mejoras, resultado, instancia, "inicio");
    }
    resultado.segundosRegistro += chrono::duration<double>(chrono::steady_clock::now() - inicioRegistro).count();
    if(entrada){
        if(control->fijarRuta>=0 && control->fijarRuta!=10)throw runtime_error("Base fija: largo de ruta 10");
        if(control->fijarItems>=0 && control->fijarItems!=10)throw runtime_error("Base fija: largo de empaque 10");
        largoRutaActivo=largoItemsActivo=10;
    }
    auto estadoActual=[&](bool){
        EstadoCheckpointTS e;
        e.parametros=parametros;e.actual=actual;e.valorActual=valorActual;e.resultado=resultado;e.memoria=memoria;
        e.azar=azar;e.azarDesempates=azarDesempates;e.azarCiudades=azarCiudades;e.azarTresopt=azarTresopt;e.azarCoordinacion=azarCoordinacion;
        e.frecuencias=frecuencias;e.distancias=distancias;e.vecinos=vecinos;e.vecinosTresoptAdicionales=vecinosTresoptAdicionales;e.vecinosOcasionales=vecinosOcasionales;
        e.largoRutaActivo=largoRutaActivo;e.largoItemsActivo=largoItemsActivo;e.segundos=ahora();
        e.segundosInicioIteracion=segundosInicioIteracion;e.segundosMejorInicio=segundosMejorInicio;e.siguienteMuestra=siguienteMuestra;
        e.distanciasListas=distanciasListas;e.tresoptActivo=tresoptActivo;e.coordinacionActiva=coordinacionActiva;e.vecinosAmpliados=vecinosAmpliados;
        e.ultimoMovimiento=ultimoMovimiento;e.ultimaAspiracion=ultimaAspiracion;e.ultimoInicio=ultimoInicio;e.ultimoFin=ultimoFin;e.ultimoItem=ultimoItem;e.ultimoSegundo=ultimoSegundo;
        return e;
    };
    while(true){
        if(!distanciasListas || (controlarTiempo && chrono::steady_clock::now() >= limite)){
            resultado.motivoFin = "tiempo"; break;
        }
        if(maxIteraciones > 0 && resultado.iteraciones >= maxIteraciones){
            resultado.motivoFin = "iteraciones"; break;
        }
        if(diag.necesita(resultado.iteraciones,ahora())){
            auto pausa=chrono::steady_clock::now();auto foto=estadoActual(false);
            diag.guardar(foto);
            auto coste=chrono::steady_clock::now()-pausa;
            diag.costeObservador+=chrono::duration<double>(coste).count();
            comienzo+=coste;if(controlarTiempo)limite+=coste;
            if(diag.detener){resultado.motivoFin="checkpoint";break;}
        }
        libera.empezar(ahora(),resultado.evaluacion.gananciaNeta);
        long long evaluadasRutaAntes = resultado.evaluacionesRuta;
        long long evaluadasItemsAntes = resultado.evaluacionesItems, inviablesAntes = resultado.inviables;
        long long admisiblesRutaAntes = resultado.admisiblesRuta, admisiblesItemsAntes = resultado.admisiblesItems;
        vector<long long> pesos = pesos_por_ciudad(instancia, actual);
        bool estudiarRuta = true, estudiarItems = true;
        if(parametros.alternarComponentes){
            estudiarRuta = n >= 3;
            estudiarItems = !instancia.items.empty();
            if(estudiarRuta && estudiarItems){
                estudiarRuta = resultado.iteraciones % 2 == 0;
                estudiarItems = !estudiarRuta;
            }
        }
        vector<CandidatoRuta> rutas;
        vector<CandidatoReubicacion> reubicaciones;
        vector<CandidatoCiudades> ciudades;
        vector<CandidatoTresopt> tresopt;
        double inicioDecision = ahora(), mejorDecision = resultado.segundosMejor;
        tareas.preparar();
        bool coordRealizada = false, vecinosEnMuestreo = false;
        bool ampliarEnIteracion = parametros.vecinosTresoptOcasionales > 0 &&
            activar_ocasional(resultado.iteraciones, inicioDecision, mejorDecision,
                parametros.periodoVecinosTresopt, parametros.estancamientoCoordinacion);
        bool activarEnIteracion = parametros.muestrasTresopt > 0 &&
            resultado.iteraciones % parametros.periodoTresopt == 0 &&
            activar_tresopt(inicioDecision, mejorDecision, parametros.estancamientoTresopt);
        int cuotaRuta = parametros.muestrasRuta + (activarEnIteracion ? 0 : parametros.muestrasTresopt);
        int cuotaGeo = parametros.muestrasRutaGeograficas + (activarEnIteracion ? 0 : parametros.muestrasTresoptGeograficas);
        auto inicioMuestreoRuta = chrono::steady_clock::now();
        if(estudiarRuta){
            if(cuotaGeo > 0)
                rutas = muestrear_ruta_geografica(actual.tour, vecinos, cuotaRuta,
                    cuotaGeo, azar, limite, controlarTiempo);
            else
                rutas = muestrear_ruta(n, cuotaRuta,
                    parametros.muestrasRutaLocales, parametros.longitudLocal, azar, limite, controlarTiempo);
            if(parametros.muestrasReubicaciones > 0)
                reubicaciones = muestrear_reubicaciones_geograficas(actual.tour, vecinos,
                    parametros.muestrasReubicaciones, parametros.muestrasReubicacionesGeograficas,
                    parametros.longitudReubicacion, azar, limite, controlarTiempo);
        }
        resultado.segundosMuestreoRuta += chrono::duration<double>(chrono::steady_clock::now() - inicioMuestreoRuta).count();
        if(estudiarRuta && parametros.muestrasCiudades > 0){
            auto comienzoCiudades = chrono::steady_clock::now();
            ciudades = muestrear_ciudades(actual.tour, vecinos, parametros.muestrasCiudades,
                parametros.muestrasCiudadesGeograficas, azarCiudades, limite, controlarTiempo);
            double costo = chrono::duration<double>(chrono::steady_clock::now() - comienzoCiudades).count();
            resultado.segundosMuestreoCiudades += costo;
            resultado.segundosMuestreoRuta += costo;
        }
        if(estudiarRuta && activarEnIteracion){
            auto inicioTresopt = chrono::steady_clock::now();
            EstadisticasMuestreoTresopt cuentas;
            const auto &vecinosElegidos = ampliarEnIteracion ? vecinosOcasionales : vecinosTresopt;
            vecinosEnMuestreo = ampliarEnIteracion;
            tresopt = muestrear_tresopt(actual.tour, vecinosElegidos, parametros.muestrasTresopt,
                parametros.muestrasTresoptGeograficas, azarTresopt, limite, controlarTiempo,
                parametros.generadorTresopt,&cuentas, parametros.generadorTresopt=="frecuencia" ? &frecuencias : nullptr);
            resultado.muestreoTresopt.intentosGeograficos += cuentas.intentosGeograficos;
            resultado.muestreoTresopt.generadosGeograficos += cuentas.generadosGeograficos;
            resultado.muestreoTresopt.intentosGlobales += cuentas.intentosGlobales;
            resultado.muestreoTresopt.generadosGlobales += cuentas.generadosGlobales;
            resultado.muestreoTresopt.rellenoGlobal += cuentas.rellenoGlobal;
            resultado.muestreoTresopt.generadosOriginales += cuentas.generadosOriginales;
            resultado.muestreoTresopt.generadosDirigidos += cuentas.generadosDirigidos;
            for(int patron=0;patron<4;patron++) resultado.muestreoTresopt.generadosPatron[patron]+=cuentas.generadosPatron[patron];
            double costo = chrono::duration<double>(chrono::steady_clock::now() - inicioTresopt).count();
            resultado.segundosMuestreoTresopt += costo;
            resultado.segundosMuestreoRuta += costo;
        }
        vector<CandidatoMochila> items;
        auto inicioMuestreoMochila = chrono::steady_clock::now();
        if(estudiarItems){
            if(!parametros.mochilaMarginal){
                vector<int> simples = muestrear_items(instancia, actual, valorActual.peso,
                    parametros.muestrasItems, parametros.mochilaFactible, azar, limite, controlarTiempo);
                for(int id : simples)
                    items.push_back({actual.seleccionados[id] ? id : -1,
                                     actual.seleccionados[id] ? -1 : id,
                                     parametros.mochilaFactible ? "factible" : "uniforme"});
            }
            if(parametros.mochilaMarginal || parametros.muestrasIntercambios > 0){
                vector<CandidatoMochila> dirigidos = (objetosRL.activo()?muestrear_mochila_aprendida:muestrear_mochila_marginal)(instancia, actual,
                    valorActual.peso, parametros.mochilaMarginal ? parametros.muestrasItems : 0,
                    parametros.muestrasIntercambios, azar, limite, controlarTiempo);
                items.insert(items.end(), dirigidos.begin(), dirigidos.end());
            }
        }
        resultado.segundosMuestreoMochila += chrono::duration<double>(chrono::steady_clock::now() - inicioMuestreoMochila).count();
        // Se prepara una vez para el estado actual. No es otra evaluacion de
        // candidato. Su costo esta dentro del presupuesto y del tiempo de evaluacion.
        CacheTramos cacheTramos;
        if(!rutas.empty() || !reubicaciones.empty() || !ciudades.empty() || !tresopt.empty()){
            auto inicioCacheTramos = chrono::steady_clock::now();
            bool lista = preparar_cache_tramos(instancia, actual.tour, pesos,
                valorActual.gananciaObjetos, distancias, limite, controlarTiempo, cacheTramos);
            double segundosCacheTramos = chrono::duration<double>(
                chrono::steady_clock::now() - inicioCacheTramos).count();
            resultado.segundosPreparacionTramos += segundosCacheTramos;
            resultado.segundosEvaluacion += segundosCacheTramos;
            if(!lista){
                resultado.preparacionesTramosInterrumpidas++;
                resultado.motivoFin = "tiempo";
                break;
            }
            resultado.preparacionesTramos++;
        }
        vector<RegistroCandidato> registros;
        RegistroCandidato ganador;
        vector<RegistroCandidato> propuestasCoordinacion;
        optional<desvio_b8::BancoN> porTipo;
        bool sondear=false;
        if(selector.activo()){
            const double t=ahora();
            selector.cerrar(resultado.iteraciones,resultado.evaluacion.gananciaNeta,valorActual.gananciaNeta);
            selector.observar_progreso(resultado.iteraciones,resultado.evaluacion.gananciaNeta);
            sondear=selector.sondear(resultado.iteraciones+1,t,resultado.segundosMejor,
                                    desplazamiento+parametros.segundos);
            if(sondear) porTipo.emplace();
        }
        int candidatosIteracion = 0;
        int elegido = -1;
        double mejorVecino = -numeric_limits<double>::infinity();
        unsigned long long maximosEmpatados = 0;
        double anterior = valorActual.gananciaNeta, mejorAnterior = resultado.evaluacion.gananciaNeta;
        bool agotado = controlarTiempo && chrono::steady_clock::now() >= limite;
        bool hayOrdinario=false, hayConjunto=false, hayFactible=false;
        double maxOrdinario=0, maxConjunto=0, maxFactible=0;
        int tipoOrdinario=0;
        Evaluacion valorConjunto;
        Evaluacion baseDiagnostico = valorActual;
        vector<int> rangosSeleccionados;
        // Ambos vecindarios parten de la misma solucion. Solo se guarda una iteracion.
        double costoEvaluadorUltimo = 0;
        auto completar = [&](RegistroCandidato &r, long long ganancia){
            auto inicio = chrono::steady_clock::now();
            if(r.tipo == 1){
                r.evaluado = evaluar_2opt_con_tramos(instancia, actual.tour, pesos,
                    ganancia, distancias, cacheTramos, r.inicio, r.fin,
                    limite, controlarTiempo, r.valor);
            }
            else if(r.tipo == 4){
                r.evaluado = evaluar_reubicacion_con_tramos(instancia, actual.tour, pesos,
                    ganancia, distancias, cacheTramos, r.inicio, r.fin,
                    limite, controlarTiempo, r.valor);
            }
            else if(r.tipo == 5 || r.tipo == 6){
                r.evaluado = evaluar_reubicacion_con_tramos(instancia, actual.tour, pesos,
                    ganancia, distancias, cacheTramos, r.inicio, r.fin,
                    limite, controlarTiempo, r.valor);
            }
            else if(controlarTiempo)
                r.evaluado = evaluar_recorrido_con_distancias_hasta(instancia, actual.tour,
                    pesos, ganancia, distancias, limite, r.valor);
            else{
                r.valor = evaluar_recorrido_con_distancias(instancia, actual.tour,
                    pesos, ganancia, distancias);
                r.evaluado = true;
            }
            costoEvaluadorUltimo = chrono::duration<double>(chrono::steady_clock::now() - inicio).count();
            resultado.segundosEvaluacion += costoEvaluadorUltimo;
            if(r.evaluado){
                resultado.evaluaciones++;
                if(r.tipo == 1 || r.tipo == 4 || r.tipo == 5 || r.tipo == 6) resultado.evaluacionesRuta++;
                if(r.tipo == 2 || r.tipo == 3 || r.tipo == 7) resultado.evaluacionesItems++;
                if(r.tipo == 7) resultado.evaluacionesCoordinados++;
                if(r.tipo == 3) resultado.evaluacionesIntercambios++;
                if(r.tipo == 5) resultado.evaluacionesCiudades++;
                if(r.tipo == 6) resultado.evaluacionesTresopt++;
                r.aspiracion = r.tabu && r.valor.gananciaNeta > mejorAnterior;
                r.admisible = es_admisible(r.tabu, r.valor.gananciaNeta, mejorAnterior);
                if(r.admisible){
                    if(r.tipo == 1 || r.tipo == 4 || r.tipo == 5 || r.tipo == 6) resultado.admisiblesRuta++;
                    if(r.tipo == 2 || r.tipo == 3 || r.tipo == 7) resultado.admisiblesItems++;
                    if(r.tipo == 7) resultado.admisiblesCoordinados++;
                    if(r.tipo == 3) resultado.admisiblesIntercambios++;
                    if(r.tipo == 5) resultado.admisiblesCiudades++;
                    if(r.tipo == 6) resultado.admisiblesTresopt++;
                    if(r.valor.gananciaNeta > mejorVecino){
                        elegido = candidatosIteracion;
                        mejorVecino = r.valor.gananciaNeta;
                        maximosEmpatados = 1;
                    }
                    else if(parametros.desempate == "aleatorio" && r.valor.gananciaNeta == mejorVecino){
                        maximosEmpatados++;
                        // Reservoir uniforme entre los maximos EXACTOS vistos hasta ahora.
                        uniform_int_distribution<unsigned long long> elegir(1, maximosEmpatados);
                        if(elegir(azarDesempates) == 1) elegido = candidatosIteracion;
                    }
                }
                if(detallado) r.razon = r.admisible ? (r.aspiracion ? "aspiracion" : "admisible") : "tabu";
            }
            else{
                resultado.evaluacionesInterrumpidas++;
                if(detallado) r.razon = "tiempo";
                agotado = true;
            }
            if(detallado) r.segundos = ahora();
        };
        auto registrarCandidato = [&](const RegistroCandidato &r){
            libera.observar(r,memoria);
            if((coord.habilitado() || cartera.habilitado()) && r.tipo==6 && r.evaluado) propuestasCoordinacion.push_back(r);
            if(parametros.diagnostico && coordRealizada && r.evaluado){
                if(r.tipo==7){
                    if(!hayFactible || r.valor.gananciaNeta>maxFactible){
                        hayFactible=true;maxFactible=r.valor.gananciaNeta;
                    }
                    if(r.admisible && (!hayConjunto || r.valor.gananciaNeta>maxConjunto)){
                        hayConjunto=true;maxConjunto=r.valor.gananciaNeta;valorConjunto=r.valor;
                    }
                }
                else if(r.admisible && (!hayOrdinario || r.valor.gananciaNeta>maxOrdinario)){
                    hayOrdinario=true;maxOrdinario=r.valor.gananciaNeta;tipoOrdinario=r.tipo;
                }
            }
            auto &e = resultado.estadisticasCandidatos[r.tipo - 1];
            e.candidatos++;
            if(r.factible) e.factibles++; else e.rechazosCapacidad++;
            if(r.evaluado) e.evaluados++;
            if(r.factible && !r.evaluado) e.rechazosTiempo++;
            if(r.tabu) e.tabu++;
            if(r.aspiracion) e.aspiraciones++;
            if(r.admisible) e.admisibles++;
            if(sondear && desvio_b8::ordinario(r) && r.evaluado && r.factible && r.admisible && !r.tabu){
                desvio_b8::ofrecer_n(*porTipo,r,candidatosIteracion,static_cast<int>(actual.tour.size()),valorActual.peso);
            }
            if(elegido == candidatosIteracion) ganador = r;
            if(detallado) registros.push_back(r);
            candidatosIteracion++;
        };
        for(const CandidatoRuta &ruta : rutas){
            if(controlarTiempo && chrono::steady_clock::now() >= limite){ agotado = true; break; }
            RegistroCandidato r;
            r.tipo = 1; r.inicio = ruta.inicio; r.fin = ruta.fin;
            if(detallado) r.origenMuestra = ruta.origen;
            r.tabu = ruta_es_tabu(memoria, aristas_agregadas(actual.tour, r.inicio, r.fin), unaArista);
            resultado.candidatosRuta++;
            if(r.tabu) resultado.tabuRuta++;
            {
                Reversion2optConDistancias temporal(instancia, actual.tour, distancias, r.inicio, r.fin);
                completar(r, valorActual.gananciaObjetos);
            }
            registrarCandidato(r);
            if(agotado) break;
        }
        if(!agotado) for(const CandidatoReubicacion &c : reubicaciones){
            if(controlarTiempo && chrono::steady_clock::now() >= limite){ agotado = true; break; }
            RegistroCandidato r;
            r.tipo = 4; r.inicio = c.origen; r.fin = c.destino;
            if(detallado) r.origenMuestra = c.origenMuestra;
            r.tabu = ruta_es_tabu(memoria, aristas_reubicacion_agregadas(actual.tour, c.origen, c.destino), unaArista);
            resultado.candidatosRuta++;
            if(r.tabu) resultado.tabuRuta++;
            {
                ReubicacionConDistancias temporal(instancia, actual.tour, distancias, c.origen, c.destino);
                completar(r, valorActual.gananciaObjetos);
            }
            registrarCandidato(r);
            if(agotado) break;
        }
        if(!agotado) for(const CandidatoCiudades &c : ciudades){
            if(controlarTiempo && chrono::steady_clock::now() >= limite){ agotado = true; break; }
            RegistroCandidato r;
            r.tipo = 5; r.inicio = c.inicio; r.fin = c.fin;
            if(detallado) r.origenMuestra = c.origen;
            r.tabu = ruta_es_tabu(memoria, aristas_ciudades_agregadas(actual.tour, c.inicio, c.fin), unaArista);
            resultado.candidatosRuta++; resultado.candidatosCiudades++;
            if(r.tabu){ resultado.tabuRuta++; resultado.tabuCiudades++; }
            {
                IntercambioCiudadesConDistancias temporal(instancia, actual.tour, distancias, c.inicio, c.fin);
                completar(r, valorActual.gananciaObjetos);
            }
            registrarCandidato(r);
            if(agotado) break;
        }
        if(!agotado) for(const CandidatoTresopt &c : tresopt){
            if(controlarTiempo && chrono::steady_clock::now() >= limite){ agotado = true; break; }
            RegistroCandidato r;
            r.tipo = 6; r.inicio = c.inicio; r.medio = c.medio; r.fin = c.fin; r.patron = c.patron;
            r.origenMuestra = c.origen;
            auto a = aristas_tresopt(actual.tour,c,false);
            Aristas agregadas; agregadas.primera=a[0]; agregadas.segunda=a[1]; agregadas.tercera=a[2];
            r.tabu = ruta_es_tabu(memoria,agregadas,unaArista);
            resultado.candidatosRuta++; resultado.candidatosTresopt++;
            if(r.tabu){ resultado.tabuRuta++; resultado.tabuTresopt++; }
            auto inicioCostoTresopt = chrono::steady_clock::now();
            {
                TresoptConDistancias temporal(instancia,actual.tour,distancias,c);
                completar(r,valorActual.gananciaObjetos);
            }
            // completar ya mide el evaluador. El resto corresponde a preparar y restaurar el movimiento.
            resultado.segundosEvaluacion += chrono::duration<double>(chrono::steady_clock::now() - inicioCostoTresopt).count() - costoEvaluadorUltimo;
            registrarCandidato(r);
            if(agotado) break;
        }
        if(!agotado) for(const CandidatoMochila &candidato : items){
            if(controlarTiempo && chrono::steady_clock::now() >= limite){ agotado = true; break; }
            RegistroCandidato r;
            r.tipo = candidato.retirar >= 0 && candidato.agregar >= 0 ? 3 : 2;
            r.item = candidato.retirar >= 0 ? candidato.retirar : candidato.agregar;
            r.segundoItem = r.tipo == 3 ? candidato.agregar : -1;
            r.seleccionPrevia = actual.seleccionados[r.item];
            if(detallado) r.origenMuestra = candidato.origen;
            r.tabu = item_es_tabu(memoria, r.item) || item_es_tabu(memoria, r.segundoItem);
            resultado.candidatosItems++;
            if(r.tabu) resultado.tabuItems++;
            if(r.tipo == 3){
                resultado.candidatosIntercambios++;
                if(r.tabu) resultado.tabuIntercambios++;
            }
            long long pesoRetirado = candidato.retirar >= 0 ? instancia.items[candidato.retirar].peso : 0;
            long long pesoAgregado = candidato.agregar >= 0 ? instancia.items[candidato.agregar].peso : 0;
            if(pesoAgregado > instancia.capacidad - (valorActual.peso - pesoRetirado)){
                r.factible = false;
                if(detallado){ r.razon = "capacidad"; r.segundos = ahora(); }
                resultado.inviables++;
            }
            else{
                long long ganancia = valorActual.gananciaObjetos;
                // Se evalua el intercambio completo. El estado intermedio no se acepta.
                if(candidato.retirar >= 0){
                    const Item &item = instancia.items[candidato.retirar];
                    pesos[item.ciudad] -= item.peso;
                    ganancia -= item.ganancia;
                }
                if(candidato.agregar >= 0){
                    const Item &item = instancia.items[candidato.agregar];
                    pesos[item.ciudad] += item.peso;
                    ganancia += item.ganancia;
                }
                completar(r, ganancia);
                if(objetosRL.activo()&&r.tipo==2&&r.evaluado)objetosRL.observar(r.item,r.seleccionPrevia,r.valor.gananciaNeta-anterior);
                if(candidato.agregar >= 0) pesos[instancia.items[candidato.agregar].ciudad] -= pesoAgregado;
                if(candidato.retirar >= 0) pesos[instancia.items[candidato.retirar].ciudad] += pesoRetirado;
            }
            registrarCandidato(r);
            if(agotado) break;
        }
        // Si no se alcanzo a examinar ningun candidato, no se crea una iteracion ficticia.
        if(candidatosIteracion == 0 && agotado){ resultado.motivoFin = "tiempo"; break; }
        double umbralCensoAplicacion=elegido>=0?mejorVecino:anterior;
        #include "hook.inc"
        if(ganador.tipo!=7 && ganador.origenMuestra!="censo_adyacente" && libera.decidir(ahora(),resultado.evaluacion.gananciaNeta,anterior,max(0.,ahora()-resultado.segundosMejor),mejorVecino,resultado.iteraciones,agotado)){
            libera.pre(instancia,actual,memoria);
            ganador=libera.candidata;ganador.origenMuestra="liberacion_KP";ganador.aspiracion=true;ganador.admisible=true;
            elegido=candidatosIteracion;mejorVecino=ganador.valor.gananciaNeta;
        }
        optional<Solucion> sombraSelector;
        bool testigoSelector=false;
        #include "aplicar_nocturna.inc"
        bool esGanadorCenso=elegido>=0 && ganador.origenMuestra=="censo_adyacente";
        MemoriaTabu memoriaAntesCenso;vector<int> tourAntesCenso;vector<bool> itemsAntesCenso;
        if(esGanadorCenso){memoriaAntesCenso=memoria;tourAntesCenso=actual.tour;itemsAntesCenso=actual.seleccionados;}
        MemoriaTabu memoriaAntesCoord;
        if(elegido>=0 && ganador.tipo==7)memoriaAntesCoord=memoria;
        Aristas quitadas,agregadasElegidas;
        vector<int> itemsProhibidos;
        int itemProhibido = -1, segundoProhibido = -1, inicio = 0, fin = 0, idExterno = 0, segundoExterno = 0;
        string movimiento = "ninguno";
        int ciudadInicioAnterior = 0, ciudadFinAnterior = 0;
        bool usaAspiracion = false, mejora = false;
        if(elegido >= 0){
            const RegistroCandidato &r = ganador;
            resultado.estadisticasCandidatos[r.tipo - 1].seleccionados++;
            auto &estadistica = resultado.estadisticasMovimientos[r.tipo - 1];
            estadistica.total++;
            if(r.valor.gananciaNeta > anterior) estadistica.mejoranActual++;
            else if(r.valor.gananciaNeta < anterior) estadistica.empeoranActual++;
            else estadistica.igualanActual++;
            if(r.aspiracion) estadistica.aspiraciones++;
            if(r.valor.gananciaNeta > mejorAnterior) estadistica.mejoranHistorico++;
            usaAspiracion = r.aspiracion;
            if(r.tipo == 1 || r.tipo == 4 || r.tipo == 5 || r.tipo == 6){
                if(r.tipo == 1){
                    quitadas = aristas_quitadas(actual.tour, r.inicio, r.fin);
                    if(parametros.generadorTresopt=="frecuencia") agregadasElegidas=aristas_agregadas(actual.tour,r.inicio,r.fin);
                    Reversion2optConDistancias permanente(instancia, actual.tour, distancias, r.inicio, r.fin);
                    permanente.confirmar();
                    movimiento = "2opt";
                }
                else if(r.tipo == 4){
                    quitadas = aristas_reubicacion_quitadas(actual.tour, r.inicio, r.fin);
                    if(parametros.generadorTresopt=="frecuencia") agregadasElegidas=aristas_reubicacion_agregadas(actual.tour,r.inicio,r.fin);
                    ReubicacionConDistancias permanente(instancia, actual.tour, distancias, r.inicio, r.fin);
                    permanente.confirmar();
                    movimiento = "reubicacion";
                }
                else if(r.tipo == 5){
                    ciudadInicioAnterior = actual.tour[r.inicio] + 1;
                    ciudadFinAnterior = actual.tour[r.fin] + 1;
                    quitadas = aristas_ciudades_quitadas(actual.tour, r.inicio, r.fin);
                    if(parametros.generadorTresopt=="frecuencia") agregadasElegidas=aristas_ciudades_agregadas(actual.tour,r.inicio,r.fin);
                    IntercambioCiudadesConDistancias permanente(instancia, actual.tour, distancias, r.inicio, r.fin);
                    permanente.confirmar();
                    movimiento = "ciudades";
                    resultado.movimientosCiudades++;
                }
                else{
                    CandidatoTresopt c{r.inicio,r.medio,r.fin,r.patron,""};
                    if(parametros.generadorTresopt=="frecuencia"){
                        auto nuevas=aristas_tresopt(actual.tour,c,false);
                        agregadasElegidas.primera=nuevas[0];agregadasElegidas.segunda=nuevas[1];agregadasElegidas.tercera=nuevas[2];
                    }
                    auto a = aristas_tresopt(actual.tour,c,true);
                    quitadas.primera=a[0]; quitadas.segunda=a[1]; quitadas.tercera=a[2];
                    TresoptConDistancias permanente(instancia,actual.tour,distancias,c);
                    permanente.confirmar();
                    movimiento = "tresopt";resultado.movimientosTresopt++;
                }
                resultado.movimientosRuta++;
                inicio = r.inicio + 1; fin = r.fin + 1;
            }
            else if(r.tipo==7){
                if(!interv.soloKP){
                CandidatoTresopt c{r.inicio,r.medio,r.fin,r.patron,""};
                auto ar=aristas_tresopt(actual.tour,c,true);
                quitadas.primera=ar[0];quitadas.segunda=ar[1];quitadas.tercera=ar[2];
                TresoptConDistancias permanente(instancia,actual.tour,distancias,c);permanente.confirmar();
                }
                for(int id:r.cambiosItems) actual.seleccionados[id]=!actual.seleccionados[id];
                itemsProhibidos=r.cambiosItems;inicio=r.inicio+1;fin=r.fin+1;
                movimiento=interv.soloKP?"kp_multiple_diagnostico":"coordinado";
                resultado.movimientosItems++;
                if(!interv.soloKP){resultado.movimientosRuta++;resultado.movimientosCoordinados++;}
            }
            else{
                actual.seleccionados[r.item] = !actual.seleccionados[r.item];
                itemProhibido = r.item; idExterno = instancia.items[r.item].id;
                resultado.movimientosItems++; movimiento = "bitflip";
                if(r.tipo == 3){
                    actual.seleccionados[r.segundoItem] = !actual.seleccionados[r.segundoItem];
                    segundoProhibido = r.segundoItem;
                    segundoExterno = instancia.items[r.segundoItem].id;
                    resultado.movimientosIntercambios++;
                    movimiento = "intercambio";
                }
            }
            if(parametros.generadorTresopt=="frecuencia"){
                for(auto arista:{agregadasElegidas.primera,agregadasElegidas.segunda,agregadasElegidas.tercera,agregadasElegidas.cuarta})
                    if(arista.first>=0 && arista.second>arista.first) frecuencias[arista]++;
            }
            if(r.valor.gananciaNeta < anterior) resultado.empeoramientos++;
            if(usaAspiracion) resultado.aspiraciones++;
            if(sombraSelector){
                if(actual.tour!=sombraSelector->tour||actual.seleccionados!=sombraSelector->seleccionados)
                    throw runtime_error("SelectorB8 transicion aplicada distinta");
                if(testigoSelector) ::guardar(selector.salida/"desvio_aplicado.txt",instancia,actual);
            }
            valorActual = r.valor; // Es la evaluacion completa del movimiento que se aplica.
            if(valorActual.gananciaNeta > mejorAnterior){
                resultado.mejor = actual;
                resultado.evaluacion = valorActual;
                resultado.mejoras++; mejora = true;
                resultado.iteracionMejor = resultado.iteraciones + 1;
                resultado.segundosMejor = ahora();
            }
        }
        else{
            resultado.sinMovimiento++;
            resultado.estadisticasMovimientos[7].total++;
        }
        int tipoElegido = elegido >= 0 ? ganador.tipo : 0;
        if(parametros.diagnostico && coordRealizada){
            auto &d=resultado.diagnostico;
            if(agotado) d.parciales++;
            else{
                d.oportunidades++;
                d.ultimoConjunto=hayConjunto;d.ultimoOrdinario=hayOrdinario;d.ultimoFactible=hayFactible;
                d.maxConjunto=maxConjunto;d.maxOrdinario=maxOrdinario;d.maxConjuntoFactible=maxFactible;
                if(!hayConjunto) d.sinConjunto++;
                else if(!hayOrdinario) d.sinOrdinario++;
                if(hayConjunto){
                    d.deltaGananciaSuma+=(long double)valorConjunto.gananciaObjetos-baseDiagnostico.gananciaObjetos;
                    d.deltaPesoSuma+=(long double)valorConjunto.peso-baseDiagnostico.peso;
                    d.deltaTiempoSuma+=(long double)valorConjunto.tiempo-baseDiagnostico.tiempo;
                }
                if(hayOrdinario) d.tiposOrdinarios[tipoOrdinario-1]++;
                if(hayConjunto && hayOrdinario){
                    double margen=maxConjunto-maxOrdinario;
                    if(d.comparables==0) d.margenMin=d.margenMax=margen;
                    else{d.margenMin=min(d.margenMin,margen);d.margenMax=max(d.margenMax,margen);}
                    d.comparables++;d.margenSuma+=margen;
                    d.ganan+=margen>0;d.empatan+=margen==0;d.pierden+=margen<0;
                }
                for(int rango:rangosSeleccionados){
                    if(d.rutasMuestreadas==0) d.rangoMin=d.rangoMax=rango;
                    else{d.rangoMin=min(d.rangoMin,(long long)rango);d.rangoMax=max(d.rangoMax,(long long)rango);}
                    d.rutasMuestreadas++;d.rangoSuma+=rango;
                }
            }
        }
        EventosMemoria eventos = eventos_memoria(porComponente, tipoElegido,
            resultado.evaluacionesRuta > evaluadasRutaAntes,
            resultado.evaluacionesItems > evaluadasItemsAntes || resultado.inviables > inviablesAntes,
            resultado.admisiblesRuta > admisiblesRutaAntes, resultado.admisiblesItems > admisiblesItemsAntes);
        if(parametros.relojSoloRuta){
            auto separados=eventos_memoria(true,tipoElegido,
                resultado.evaluacionesRuta>evaluadasRutaAntes,
                resultado.evaluacionesItems>evaluadasItemsAntes || resultado.inviables>inviablesAntes,
                resultado.admisiblesRuta>admisiblesRutaAntes,resultado.admisiblesItems>admisiblesItemsAntes);
            eventos.avanzarRuta=separados.avanzarRuta;eventos.escapeRuta=separados.escapeRuta;
            eventos.avanzarItems=true;eventos.escapeItems=false;
        }
        if(tipoElegido==7)
            actualizar_memorias_ids(memoria,quitadas,itemsProhibidos,largoRutaActivo,largoItemsActivo,
                eventos.avanzarRuta,eventos.avanzarItems);
        else
            actualizar_memorias(memoria, quitadas, itemProhibido, largoRutaActivo, largoItemsActivo,
                                segundoProhibido, eventos.avanzarRuta, eventos.avanzarItems);
        if(tipoElegido==7){
            memoriaAntesCoord.ruta.push_back(quitadas);memoriaAntesCoord.items.push_back(itemsProhibidos);
            while(memoriaAntesCoord.ruta.size()>10)memoriaAntesCoord.ruta.pop_front();
            while(memoriaAntesCoord.items.size()>10)memoriaAntesCoord.items.pop_front();
            ostringstream a(ios::binary),b(ios::binary);
            checkpoint_io::Escritura wa{a},wb{b};wa(memoriaAntesCoord);wb(memoria);
            if(a.str()!=b.str())throw runtime_error("Memoria conjunta incorrecta");
            auto fisica=evaluar_solucion(instancia,actual);
            if(fisica.peso!=valorActual.peso||fisica.gananciaObjetos!=valorActual.gananciaObjetos||
                abs(fisica.gananciaNeta-valorActual.gananciaNeta)>1e-6+1e-11*abs(fisica.gananciaNeta))
                throw runtime_error("Movimiento conjunto fisicamente distinto");
        }
        #include "guardia_aplicacion.inc"
        libera.post(instancia,actual,memoria,valorActual.gananciaNeta,resultado.iteraciones);
        libera.fin_iteracion();
        resultado.avancesMemoriaRuta += eventos.avanzarRuta;
        resultado.avancesMemoriaItems += eventos.avanzarItems;
        resultado.escapesMemoriaRuta += eventos.escapeRuta;
        resultado.escapesMemoriaItems += eventos.escapeItems;
        resultado.insercionesMemoriaRuta += tipoElegido == 1 || tipoElegido == 4 || tipoElegido == 5 || tipoElegido == 6 || (tipoElegido == 7 && !interv.soloKP);
        resultado.insercionesMemoriaItems += tipoElegido == 2 || tipoElegido == 3 || tipoElegido == 7;
        segundosInicioIteracion = inicioDecision; segundosMejorInicio = mejorDecision;
        tresoptActivo = activarEnIteracion;
        coordinacionActiva = coordRealizada;
        vecinosAmpliados = vecinosEnMuestreo;
        if(coordinacionActiva) resultado.activacionesCoordinacion++;
        if(vecinosAmpliados) resultado.iteracionesVecinosAmpliados++;
        if(estudiarRuta && tresoptActivo) resultado.iteracionesTresoptActivas++;
        resultado.iteraciones++;
        resultado.iteracionParcial = agotado;
        tareas.cerrar(ahora(),resultado.iteraciones,agotado || (controlarTiempo&&chrono::steady_clock::now()>=limite));
        double instanteIteracion = ahora();
        if(mejora) resultado.segundosMejor = instanteIteracion;
        if(mejora && parametros.corteSegundos>0 && instanteIteracion<=parametros.corteSegundos){
            resultado.corte.mejor=resultado.mejor;
            resultado.corte.valor=resultado.evaluacion;
            resultado.corte.iteracionMejor=resultado.iteracionMejor;
            resultado.corte.segundosMejor=instanteIteracion;
        }
        bool decisionNueva=false;
        if(control && !agotado && control->al_cerrar_iteracion){
            CuotasCandidatos cuotas{parametros.muestrasRuta,parametros.muestrasReubicaciones,parametros.muestrasTresopt,
                parametros.muestrasRutaGeograficas,parametros.muestrasReubicacionesGeograficas,
                parametros.muestrasTresoptGeograficas,parametros.muestrasItems,parametros.muestrasIntercambios};
            if(control->al_cerrar_iteracion(cuotas,resultado,valorActual,instanteIteracion)){
                parametros.muestrasRuta=cuotas.dosopt;parametros.muestrasReubicaciones=cuotas.reubicacion;
                parametros.muestrasTresopt=cuotas.tresopt;parametros.muestrasRutaGeograficas=cuotas.geoDosopt;
                parametros.muestrasReubicacionesGeograficas=cuotas.geoReubicacion;parametros.muestrasTresoptGeograficas=cuotas.geoTresopt;
                parametros.muestrasItems=cuotas.bitflip;parametros.muestrasIntercambios=cuotas.intercambio;
                validar_parametros_tabu(parametros);
            }
        }
        ultimoMovimiento=movimiento;ultimaAspiracion=usaAspiracion;
        ultimoInicio=inicio;ultimoFin=fin;ultimoItem=idExterno;ultimoSegundo=segundoExterno;
        if(control && !agotado && control->necesitaCaptura && control->necesitaCaptura(resultado.iteraciones,ahora(),decisionNueva)){
            auto e=estadoActual(decisionNueva);
            if(control->capturar)control->capturar(e);
            if(control->detenerTrasCaptura){resultado.motivoFin="checkpoint";break;}
        }
        inicioRegistro = chrono::steady_clock::now();
        if(candidatos) escribir_candidatos(*candidatos, resultado.iteraciones, registros, elegido,
                                         instancia, anterior, mejorAnterior);
        if(mejoras && mejora) escribir_mejora(*mejoras, resultado, instancia, movimiento);
        if(ciudadesEventos && tipoElegido == 5){
            *ciudadesEventos << resultado.iteraciones << ',' << instanteIteracion << ',' << inicio << ',' << fin << ','
                << ciudadInicioAnterior << ',' << ciudadFinAnterior << ',' << anterior << ',' << valorActual.gananciaNeta << ','
                << mejorAnterior << ',' << ganador.tabu << ',' << usaAspiracion << '\n';
        }
        if(tresoptEventos && tipoElegido == 6){
            *tresoptEventos << resultado.iteraciones << ',' << instanteIteracion << ',' << inicio << ','
                << ganador.medio + 1 << ',' << fin << ',' << ganador.patron << ',' << anterior << ','
                << valorActual.gananciaNeta << ',' << mejorAnterior << ',' << ganador.tabu << ',' << usaAspiracion << ','
                << segundosInicioIteracion << ',' << segundosMejorInicio << '\n';
        }
        if(coordinadosEventos && tipoElegido==7){
            *coordinadosEventos << resultado.iteraciones << ',' << instanteIteracion << ',' << inicio << ','
                << ganador.medio+1 << ',' << fin << ',' << ganador.patron << ',';
            for(size_t i=0;i<ganador.cambiosItems.size();i++)
                *coordinadosEventos << (i ? "|" : "") << instancia.items[ganador.cambiosItems[i]].id;
            *coordinadosEventos << ',' << anterior << ',' << valorActual.gananciaNeta << ',' << mejorAnterior
                << ',' << ganador.tabu << ',' << usaAspiracion << ',' << segundosInicioIteracion << ',' << segundosMejorInicio << '\n';
        }
        ultimoMovimiento = movimiento; ultimaAspiracion = usaAspiracion;
        ultimoInicio = inicio; ultimoFin = fin; ultimoItem = idExterno; ultimoSegundo = segundoExterno;
        if(detallado || instanteIteracion >= siguienteMuestra){
            if(diagnosticoEventos) escribir_diagnostico(*diagnosticoEventos,resultado,instanteIteracion,"muestra");
            escribirProgreso(instanteIteracion, movimiento, usaAspiracion, inicio, fin, idExterno,
                             segundoExterno, "muestra");
            if(!detallado){
                // Saltar umbrales no observados, sin inventar filas para el pasado.
                double resto = fmod(instanteIteracion, parametros.intervaloHistorial);
                siguienteMuestra = instanteIteracion + (parametros.intervaloHistorial - resto);
                if(siguienteMuestra <= instanteIteracion)
                    siguienteMuestra = nextafter(instanteIteracion, numeric_limits<double>::infinity());
            }
        }
        resultado.segundosRegistro += chrono::duration<double>(chrono::steady_clock::now() - inicioRegistro).count();
        if(agotado){ resultado.motivoFin = "tiempo"; break; }
    }
    if(diag.eventos && diag.siguiente==0 && !diag.buffer.empty() && supervisor.activa && supervisor.ganancia>0){
        auto pausa=chrono::steady_clock::now();auto foto=estadoActual(false);diag.eventoTerminal=true;diag.guardar(foto);
        auto coste=chrono::steady_clock::now()-pausa;comienzo+=coste;
        if(controlarTiempo)limite+=coste;
    }
    supervisor.terminar(ahora(),resultado.iteraciones);
    inicioRegistro = chrono::steady_clock::now();
    if(!detallado)
        escribirProgreso(ahora(), ultimoMovimiento, ultimaAspiracion, ultimoInicio, ultimoFin,
                         ultimoItem, ultimoSegundo, "final");
    if(diagnosticoEventos){
        if(!detallado) escribir_diagnostico(*diagnosticoEventos,resultado,ahora(),"final");
        diagnosticoEventos->flush();
    }
    progreso.flush();
    if(candidatos) candidatos->flush();
    if(mejoras) mejoras->flush();
    if(ciudadesEventos) ciudadesEventos->flush();
    if(tresoptEventos) tresoptEventos->flush();
    if(coordinadosEventos) coordinadosEventos->flush();
    if(!progreso || (candidatos && !*candidatos) || (mejoras && !*mejoras) ||
       (ciudadesEventos && !*ciudadesEventos) || (tresoptEventos && !*tresoptEventos) ||
       (coordinadosEventos && !*coordinadosEventos))
        throw runtime_error("No se pudo completar el historial de busqueda.");
    resultado.segundosRegistro += chrono::duration<double>(chrono::steady_clock::now() - inicioRegistro).count();
    resultado.ultimaEvaluacion = valorActual;
    resultado.segundos = ahora();
    resultado.corte.alcanzado=parametros.corteSegundos>0 && resultado.segundos>=parametros.corteSegundos;
    if(diagnosticoEventos && !*diagnosticoEventos)
        throw runtime_error("No se pudo completar el diagnostico de busqueda.");
    resultado.segundos=ahora();
    if(control && control->salidaFinal)*control->salidaFinal=estadoActual(false);
    return resultado;
}
