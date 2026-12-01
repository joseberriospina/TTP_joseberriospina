#ifndef BUSQUEDA_TABU_H
#define BUSQUEDA_TABU_H

#include "evaluacion.h"
#include "tresopt.h"
#include <deque>
#include <array>
#include <ostream>
#include <utility>
#include <functional>

struct ParametrosTabu{
    int largoListaRuta = 10;
    int largoListaItems = 10;
    int muestrasRuta = 32;
    int muestrasItems = 32;
    int muestrasRutaLocales = 0;
    int longitudLocal = 32;
    bool mochilaFactible = false;
    int muestrasRutaGeograficas = 0;
    int vecinosGeograficos = 20;
    int vecinosTresopt = 20;
    int coordinacionObjetos = 0;
    int coordinacionRutas = 2;
    int periodoCoordinacion = 1;
    double estancamientoCoordinacion = 0;
    string poolCoordinacion = "global";
    int vecinosTresoptOcasionales = 0;
    int periodoVecinosTresopt = 1;
    string seleccionCoordinacion = "aleatoria";
    bool diagnostico = false;
    double corteSegundos = 0;
    bool relojSoloRuta = false;
    bool alternarComponentes = false;
    bool mochilaMarginal = false;
    int muestrasIntercambios = 0;
    int muestrasReubicaciones = 0;
    int muestrasCiudades = 0, muestrasCiudadesGeograficas = 0;
    int muestrasTresopt = 0, muestrasTresoptGeograficas = 0;
    double estancamientoTresopt = 0;
    string generadorTresopt = "una_arista";
    int periodoTresopt = 1;
    int longitudReubicacion = 32;
    int muestrasReubicacionesGeograficas = 0;
    string modoHistorial = "ligero";
    string desempate = "primero";
    string relojTabu = "global";
    string atributoRuta = "dos_aristas";
    double intervaloHistorial = 1;
    unsigned int semilla = 42;
    double segundos = 30;
    long long maxIteraciones = 0; // 0: sin limite de iteraciones; manda el tiempo.
};

struct Aristas{
    pair<int, int> primera = {-1, -1};
    pair<int, int> segunda = {-1, -1};
    pair<int, int> tercera = {-1, -1};
    pair<int, int> cuarta = {-1, -1};
};

struct MemoriaTabu{
    deque<Aristas> ruta;
    deque<vector<int>> items;
};

struct EventosMemoria{
    bool avanzarRuta = false, avanzarItems = false;
    bool escapeRuta = false, escapeItems = false;
};

struct EstadisticasCandidatos{
    long long candidatos = 0, factibles = 0, evaluados = 0, tabu = 0;
    long long aspiraciones = 0, admisibles = 0, seleccionados = 0;
    long long rechazosCapacidad = 0, rechazosTiempo = 0;
};

struct EstadisticasMovimientos{
    long long total = 0, mejoranActual = 0, empeoranActual = 0, igualanActual = 0;
    long long mejoranHistorico = 0, aspiraciones = 0;
};

struct DiagnosticoCompetencia{
    long long oportunidades = 0, parciales = 0, sinConjunto = 0, sinOrdinario = 0;
    long long comparables = 0, ganan = 0, empatan = 0, pierden = 0;
    double margenSuma = 0, margenMin = 0, margenMax = 0;
    long long rutasMuestreadas = 0, rangoSuma = 0, rangoMin = 0, rangoMax = 0;
    long double deltaGananciaSuma = 0, deltaPesoSuma = 0, deltaTiempoSuma = 0;
    array<long long,6> tiposOrdinarios{};
    bool ultimoConjunto = false, ultimoOrdinario = false;
    double maxConjunto = 0, maxOrdinario = 0, maxConjuntoFactible = 0;
    bool ultimoFactible = false;
};

struct CorteTabu{
    Solucion mejor;
    Evaluacion valor;
    long long iteracionMejor = 0;
    double segundosMejor = 0;
    bool alcanzado = false;
};

struct ResultadoTabu{
    Solucion mejor;
    Evaluacion evaluacion;
    long long iteraciones = 0;
    long long movimientosRuta = 0;
    long long movimientosItems = 0;
    long long aspiraciones = 0;
    long long empeoramientos = 0;
    long long sinMovimiento = 0;
    long long evaluaciones = 0;
    long long candidatosRuta = 0, candidatosItems = 0;
    long long evaluacionesRuta = 0, evaluacionesItems = 0;
    long long evaluacionesInterrumpidas = 0;
    long long inviables = 0;
    long long tabuRuta = 0, tabuItems = 0;
    long long admisiblesRuta = 0, admisiblesItems = 0;
    long long avancesMemoriaRuta = 0, avancesMemoriaItems = 0;
    long long insercionesMemoriaRuta = 0, insercionesMemoriaItems = 0;
    long long escapesMemoriaRuta = 0, escapesMemoriaItems = 0;
    long long mejoras = 0, iteracionMejor = 0;
    long long candidatosIntercambios = 0, evaluacionesIntercambios = 0;
    long long tabuIntercambios = 0, admisiblesIntercambios = 0, movimientosIntercambios = 0;
    double segundosMejor = 0;
    long long preparacionesTramos = 0, preparacionesTramosInterrumpidas = 0;
    // Es un subconjunto de segundosEvaluacion, no otro costo para sumar.
    double segundosPreparacionTramos = 0;
    double segundosEvaluacion = 0, segundosRegistro = 0;
    double segundosPreparacionVecinos = 0;
    double segundosPreparacionDistancias = 0;
    double segundosMuestreoRuta = 0, segundosMuestreoMochila = 0;
    long long candidatosCiudades = 0, evaluacionesCiudades = 0;
    long long tabuCiudades = 0, admisiblesCiudades = 0, movimientosCiudades = 0;
    double segundosMuestreoCiudades = 0;
    EstadisticasMuestreoTresopt muestreoTresopt;
    long long candidatosTresopt = 0, evaluacionesTresopt = 0;
    long long tabuTresopt = 0, admisiblesTresopt = 0, movimientosTresopt = 0;
    long long iteracionesTresoptActivas = 0;
    double segundosMuestreoTresopt = 0;
    long long candidatosCoordinados = 0, evaluacionesCoordinados = 0;
    long long tabuCoordinados = 0, admisiblesCoordinados = 0, movimientosCoordinados = 0;
    double segundosCoordinacion = 0;
    long long activacionesCoordinacion = 0, iteracionesVecinosAmpliados = 0;
    DiagnosticoCompetencia diagnostico;
    CorteTabu corte;
    array<EstadisticasCandidatos, 7> estadisticasCandidatos;
    array<EstadisticasMovimientos, 8> estadisticasMovimientos;
    string motivoFin;
    bool iteracionParcial = false;
    Evaluacion ultimaEvaluacion;
    double segundos = 0;
};

struct EstadoCheckpointTS{
    ParametrosTabu parametros;
    Solucion actual;
    Evaluacion valorActual;
    ResultadoTabu resultado;
    MemoriaTabu memoria;
    mt19937 azar, azarDesempates, azarCiudades, azarTresopt, azarCoordinacion;
    map<pair<int,int>,long long> frecuencias;
    DistanciasRuta distancias;
    vector<vector<int>> vecinos, vecinosTresoptAdicionales, vecinosOcasionales;
    int largoRutaActivo=10, largoItemsActivo=10;
    double segundos=0;
    double segundosInicioIteracion=0, segundosMejorInicio=0, siguienteMuestra=1;
    bool distanciasListas=false, tresoptActivo=false, coordinacionActiva=false, vecinosAmpliados=false;
    string ultimoMovimiento="inicio";
    bool ultimaAspiracion=false;
    int ultimoInicio=0, ultimoFin=0, ultimoItem=0, ultimoSegundo=0;
};

struct CuotasCandidatos{
    int dosopt, reubicacion, tresopt, geoDosopt, geoReubicacion, geoTresopt, bitflip, intercambio;
};

struct ControlCheckpointTS{
    const EstadoCheckpointTS *reanudar=nullptr;
    EstadoCheckpointTS *salidaFinal=nullptr;
    long long iteracionesExtra=0;
    int fijarRuta=-1, fijarItems=-1;
    bool detenerTrasCaptura=false;
    // Solo puede cambiar cuotas. El observador devuelve false y no interviene.
    function<bool(CuotasCandidatos&,const ResultadoTabu&,const Evaluacion&,double)> al_cerrar_iteracion;
    function<bool(long long,double,bool)> necesitaCaptura;
    function<void(const EstadoCheckpointTS&)> capturar;
};

extern thread_local ControlCheckpointTS *control_checkpoint_tabu;
void guardar_checkpoint_tabu(const EstadoCheckpointTS &estado, const string &archivo);
EstadoCheckpointTS leer_checkpoint_tabu(const string &archivo);

// Un generador separado evita consumir numeros de las propuestas al resolver empates.
inline unsigned int semilla_desempate(unsigned int semilla){ return semilla ^ 0x9e3779b9U; }

inline bool activar_ocasional(long long iteracionesCompletas, double segundos,
    double segundosMejor, int periodo, double espera){
    if(iteracionesCompletas < 0 || periodo < 1)
        throw runtime_error("Periodo ocasional invalido.");
    bool estancada = activar_tresopt(segundos, segundosMejor, espera);
    return iteracionesCompletas % periodo == periodo - 1 && estancada;
}

void validar_parametros_tabu(const ParametrosTabu &parametros);

Aristas aristas_quitadas(const vector<int> &tour, int inicio, int fin);
Aristas aristas_agregadas(const vector<int> &tour, int inicio, int fin);
Aristas aristas_reubicacion_quitadas(const vector<int> &tour, int origen, int destino);
Aristas aristas_reubicacion_agregadas(const vector<int> &tour, int origen, int destino);
Aristas aristas_ciudades_quitadas(const vector<int> &tour, int inicio, int fin);
Aristas aristas_ciudades_agregadas(const vector<int> &tour, int inicio, int fin);
bool ruta_es_tabu(const MemoriaTabu &memoria, Aristas agregadas);
bool ruta_es_tabu(const MemoriaTabu &memoria, Aristas agregadas, bool unaArista);
bool item_es_tabu(const MemoriaTabu &memoria, int item);
bool es_admisible(bool tabu, double candidata, double mejorHistorica);
void avanzar_memorias(MemoriaTabu &memoria, Aristas quitadas, int item,
                     int largoRuta, int largoItems, int segundoItem = -1);
EventosMemoria eventos_memoria(bool porComponente, int tipoElegido,
                              bool examinadaRuta, bool examinadaItems,
                              bool admisiblesRuta, bool admisiblesItems);
void actualizar_memorias(MemoriaTabu &memoria, Aristas quitadas, int item,
                         int largoRuta, int largoItems, int segundoItem,
                         bool avanzarRuta, bool avanzarItems);
void actualizar_memorias_ids(MemoriaTabu &memoria, Aristas quitadas, const vector<int> &items,
    int largoRuta, int largoItems, bool avanzarRuta, bool avanzarItems);
ResultadoTabu buscar_tabu(const Instancia &instancia, const Solucion &inicial,
                         const ParametrosTabu &parametros, ostream &progreso,
                         ostream *candidatos = nullptr, ostream *mejoras = nullptr,
                         ostream *ciudadesEventos = nullptr, ostream *tresoptEventos = nullptr,
                         ostream *coordinadosEventos = nullptr, ostream *diagnosticoEventos = nullptr);

#endif
