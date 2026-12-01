#ifndef CHECKPOINT_IO_H
#define CHECKPOINT_IO_H
#include "busqueda_tabu.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <limits>
#include <type_traits>
#include <cstdint>
#include <cmath>
#include <stdexcept>

namespace checkpoint_io {
struct Escritura{
    std::ostream &f;
    template<class... T> void operator()(const T&... x){(escribir(*this,x),...);}
};
struct Lectura{
    std::istream &f;
    template<class... T> void operator()(T&... x){(leer(*this,x),...);}
};
template<class T> using Numero=std::enable_if_t<std::is_arithmetic_v<T>,int>;
template<class T,Numero<T> =0> void escribir(Escritura &e,const T &v){
    if constexpr(std::is_same_v<T,bool>){uint8_t b=v?1:0;e(b);}
    else if constexpr(std::is_same_v<T,long double>){
        std::ostringstream s;s<<std::setprecision(std::numeric_limits<long double>::max_digits10)<<v;e(s.str());
    }else e.f.write(reinterpret_cast<const char*>(&v),sizeof(v));
    if(!e.f)throw std::runtime_error("No se pudo escribir checkpoint");
}
template<class T,Numero<T> =0> void leer(Lectura &e,T &v){
    if constexpr(std::is_same_v<T,bool>){uint8_t b;e(b);if(b>1)throw std::runtime_error("Bool invalido en checkpoint");v=b!=0;}
    else if constexpr(std::is_same_v<T,long double>){std::string s;e(s);std::istringstream f(s);f>>v;if(!f)throw std::runtime_error("Long double invalido en checkpoint");}
    else e.f.read(reinterpret_cast<char*>(&v),sizeof(v));
    if(!e.f)throw std::runtime_error("Checkpoint truncado");
    if constexpr(std::is_floating_point_v<T>)if(!std::isfinite(v))throw std::runtime_error("Numero no finito en checkpoint");
}
inline void escribir(Escritura &e,const std::string &s){uint64_t n=s.size();e(n);e.f.write(s.data(),static_cast<std::streamsize>(n));if(!e.f)throw std::runtime_error("No se pudo escribir texto checkpoint");}
inline void leer(Lectura &e,std::string &s){uint64_t n;e(n);if(n>64*1024*1024)throw std::runtime_error("Texto checkpoint demasiado grande");s.resize(static_cast<size_t>(n));e.f.read(s.data(),static_cast<std::streamsize>(n));if(!e.f)throw std::runtime_error("Texto checkpoint truncado");}
template<class A,class B>void escribir(Escritura&e,const std::pair<A,B>&p){e(p.first,p.second);}
template<class A,class B>void leer(Lectura&e,std::pair<A,B>&p){e(p.first,p.second);}
template<class T>void escribir(Escritura&e,const std::vector<T>&v){uint64_t n=v.size();e(n);for(const auto &x:v)e(x);}
template<class T>void leer(Lectura&e,std::vector<T>&v){uint64_t n;e(n);if(n>2000000)throw std::runtime_error("Vector checkpoint demasiado grande");v.resize(static_cast<size_t>(n));for(auto &x:v)e(x);}
inline void escribir(Escritura&e,const std::vector<bool>&v){uint64_t n=v.size();e(n);for(bool x:v)e(x);}
inline void leer(Lectura&e,std::vector<bool>&v){uint64_t n;e(n);if(n>2000000)throw std::runtime_error("Mochila checkpoint demasiado grande");v.resize(static_cast<size_t>(n));for(size_t i=0;i<v.size();i++){bool x;e(x);v[i]=x;}}
template<class T,size_t N>void escribir(Escritura&e,const std::array<T,N>&v){for(const auto&x:v)e(x);}
template<class T,size_t N>void leer(Lectura&e,std::array<T,N>&v){for(auto&x:v)e(x);}
template<class T>void escribir(Escritura&e,const std::deque<T>&v){uint64_t n=v.size();e(n);for(const auto&x:v)e(x);}
template<class T>void leer(Lectura&e,std::deque<T>&v){uint64_t n;e(n);if(n>100000)throw std::runtime_error("Memoria checkpoint demasiado grande");v.resize(static_cast<size_t>(n));for(auto&x:v)e(x);}
template<class K,class V>void escribir(Escritura&e,const std::map<K,V>&v){uint64_t n=v.size();e(n);for(const auto&x:v)e(x.first,x.second);}
template<class K,class V>void leer(Lectura&e,std::map<K,V>&v){uint64_t n;e(n);if(n>2000000)throw std::runtime_error("Mapa checkpoint demasiado grande");v.clear();for(uint64_t i=0;i<n;i++){K k;V x;e(k,x);if(!v.emplace(k,x).second)throw std::runtime_error("Clave duplicada checkpoint");}}
inline void escribir(Escritura&e,const std::mt19937&r){std::ostringstream s;s<<r;e(s.str());}
inline void leer(Lectura&e,std::mt19937&r){std::string s;e(s);std::istringstream f(s);f>>r;if(!f)throw std::runtime_error("RNG checkpoint invalido");}

#define CP_CAMPOS(nombre,tipo,...) \
template<class IO,class S>void campos_##nombre(IO&e,S&s){e(__VA_ARGS__);} \
inline void escribir(Escritura&e,const tipo&s){campos_##nombre(e,s);} \
inline void leer(Lectura&e,tipo&s){campos_##nombre(e,s);}

CP_CAMPOS(solucion,Solucion,s.tour,s.seleccionados)
CP_CAMPOS(evaluacion,Evaluacion,s.peso,s.gananciaObjetos,s.distancia,s.tiempo,s.gananciaNeta)
CP_CAMPOS(distancias,DistanciasRuta,s.tramos)
CP_CAMPOS(aristas,Aristas,s.primera,s.segunda,s.tercera,s.cuarta)
CP_CAMPOS(memoria,MemoriaTabu,s.ruta,s.items)
CP_CAMPOS(candidatos,EstadisticasCandidatos,s.candidatos,s.factibles,s.evaluados,s.tabu,s.aspiraciones,s.admisibles,s.seleccionados,s.rechazosCapacidad,s.rechazosTiempo)
CP_CAMPOS(movimientos,EstadisticasMovimientos,s.total,s.mejoranActual,s.empeoranActual,s.igualanActual,s.mejoranHistorico,s.aspiraciones)
CP_CAMPOS(tresopt,EstadisticasMuestreoTresopt,s.intentosGeograficos,s.generadosGeograficos,s.intentosGlobales,s.generadosGlobales,s.rellenoGlobal,s.generadosOriginales,s.generadosDirigidos,s.generadosPatron)
CP_CAMPOS(competencia,DiagnosticoCompetencia,s.oportunidades,s.parciales,s.sinConjunto,s.sinOrdinario,s.comparables,s.ganan,s.empatan,s.pierden,s.margenSuma,s.margenMin,s.margenMax,s.rutasMuestreadas,s.rangoSuma,s.rangoMin,s.rangoMax,s.deltaGananciaSuma,s.deltaPesoSuma,s.deltaTiempoSuma,s.tiposOrdinarios,s.ultimoConjunto,s.ultimoOrdinario,s.maxConjunto,s.maxOrdinario,s.maxConjuntoFactible,s.ultimoFactible)
CP_CAMPOS(corte,CorteTabu,s.mejor,s.valor,s.iteracionMejor,s.segundosMejor,s.alcanzado)
CP_CAMPOS(parametros,ParametrosTabu,s.largoListaRuta,s.largoListaItems,s.muestrasRuta,s.muestrasItems,s.muestrasRutaLocales,s.longitudLocal,s.mochilaFactible,s.muestrasRutaGeograficas,s.vecinosGeograficos,s.vecinosTresopt,s.coordinacionObjetos,s.coordinacionRutas,s.periodoCoordinacion,s.estancamientoCoordinacion,s.poolCoordinacion,s.vecinosTresoptOcasionales,s.periodoVecinosTresopt,s.seleccionCoordinacion,s.diagnostico,s.corteSegundos,s.relojSoloRuta,s.alternarComponentes,s.mochilaMarginal,s.muestrasIntercambios,s.muestrasReubicaciones,s.muestrasCiudades,s.muestrasCiudadesGeograficas,s.muestrasTresopt,s.muestrasTresoptGeograficas,s.estancamientoTresopt,s.generadorTresopt,s.periodoTresopt,s.longitudReubicacion,s.muestrasReubicacionesGeograficas,s.modoHistorial,s.desempate,s.relojTabu,s.atributoRuta,s.intervaloHistorial,s.semilla,s.segundos,s.maxIteraciones)
CP_CAMPOS(resultado,ResultadoTabu,s.mejor,s.evaluacion,s.iteraciones,s.movimientosRuta,s.movimientosItems,s.aspiraciones,s.empeoramientos,s.sinMovimiento,s.evaluaciones,s.candidatosRuta,s.candidatosItems,s.evaluacionesRuta,s.evaluacionesItems,s.evaluacionesInterrumpidas,s.inviables,s.tabuRuta,s.tabuItems,s.admisiblesRuta,s.admisiblesItems,s.avancesMemoriaRuta,s.avancesMemoriaItems,s.insercionesMemoriaRuta,s.insercionesMemoriaItems,s.escapesMemoriaRuta,s.escapesMemoriaItems,s.mejoras,s.iteracionMejor,s.candidatosIntercambios,s.evaluacionesIntercambios,s.tabuIntercambios,s.admisiblesIntercambios,s.movimientosIntercambios,s.segundosMejor,s.preparacionesTramos,s.preparacionesTramosInterrumpidas,s.segundosPreparacionTramos,s.segundosEvaluacion,s.segundosRegistro,s.segundosPreparacionVecinos,s.segundosPreparacionDistancias,s.segundosMuestreoRuta,s.segundosMuestreoMochila,s.candidatosCiudades,s.evaluacionesCiudades,s.tabuCiudades,s.admisiblesCiudades,s.movimientosCiudades,s.segundosMuestreoCiudades,s.muestreoTresopt,s.candidatosTresopt,s.evaluacionesTresopt,s.tabuTresopt,s.admisiblesTresopt,s.movimientosTresopt,s.iteracionesTresoptActivas,s.segundosMuestreoTresopt,s.candidatosCoordinados,s.evaluacionesCoordinados,s.tabuCoordinados,s.admisiblesCoordinados,s.movimientosCoordinados,s.segundosCoordinacion,s.activacionesCoordinacion,s.iteracionesVecinosAmpliados,s.diagnostico,s.corte,s.estadisticasCandidatos,s.estadisticasMovimientos,s.motivoFin,s.iteracionParcial,s.ultimaEvaluacion,s.segundos)
CP_CAMPOS(checkpoint,EstadoCheckpointTS,s.parametros,s.actual,s.valorActual,s.resultado,s.memoria,s.azar,s.azarDesempates,s.azarCiudades,s.azarTresopt,s.azarCoordinacion,s.frecuencias,s.distancias,s.vecinos,s.vecinosTresoptAdicionales,s.vecinosOcasionales,s.largoRutaActivo,s.largoItemsActivo,s.segundos,s.segundosInicioIteracion,s.segundosMejorInicio,s.siguienteMuestra,s.distanciasListas,s.tresoptActivo,s.coordinacionActiva,s.vecinosAmpliados,s.ultimoMovimiento,s.ultimaAspiracion,s.ultimoInicio,s.ultimoFin,s.ultimoItem,s.ultimoSegundo)
#undef CP_CAMPOS

}
#endif
