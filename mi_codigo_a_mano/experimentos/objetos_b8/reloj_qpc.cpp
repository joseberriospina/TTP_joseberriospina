#include "reloj_qpc.h"
#include <windows.h>
#include <chrono>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <limits>
#include <fstream>
namespace {
struct Estado {
 LARGE_INTEGER freq{},origen{}; std::atomic<unsigned long long> n{0};std::string dir;
 Estado(){if(!QueryPerformanceFrequency(&freq)||freq.QuadPart<=0||!QueryPerformanceCounter(&origen)){std::fputs("TTP_RELOJ error_inicializacion_QPC\n",stderr);std::abort();}}
};
Estado& estado(){static Estado s;return s;}
}
namespace ttp_clock {
unsigned long long llamadas(){return estado().n.load(std::memory_order_relaxed);}
long long frecuencia(){return estado().freq.QuadPart;}
void guardar(){
 auto&s=estado();if(s.dir.empty())return;
 std::ofstream f(s.dir+"/reloj_qpc.json");
 f<<"{\"protocolo\":\"QPC_WRAP_1\",\"llamadas\":"<<llamadas()<<",\"frecuencia\":"<<s.freq.QuadPart<<",\"epoch\":\"inicio_proceso\",\"hora_civil_no_utilizada\":true}";
}
void salida(const std::string&p){auto&s=estado();s.dir=p;static bool registro=(std::atexit(guardar)==0);if(!registro)std::abort();}
void fallo_censo(bool activa,double aporte,double coste){
 std::fprintf(stderr,"TTP_GUARDIA componente=censo_cerrar activa=%d aporte=%.17g coste=%.17g llamadas_QPC=%llu\n",int(activa),aporte,coste,llamadas());
}
}
extern "C" std::chrono::steady_clock::time_point __wrap__ZNSt6chrono3_V212steady_clock3nowEv() noexcept{
 auto&s=estado();LARGE_INTEGER t;
 if(!QueryPerformanceCounter(&t)||t.QuadPart<s.origen.QuadPart){std::fputs("TTP_RELOJ contador_QPC_invalido\n",stderr);std::abort();}
 auto ticks=t.QuadPart-s.origen.QuadPart;auto sec=ticks/s.freq.QuadPart;auto resto=ticks%s.freq.QuadPart;
 if(sec>std::numeric_limits<long long>::max()/1000000000LL){std::fputs("TTP_RELOJ overflow_segundos\n",stderr);std::abort();}
 long long frac=(long long)((long double)resto*1000000000.L/(long double)s.freq.QuadPart);
 auto ns=sec*1000000000LL+frac;s.n.fetch_add(1,std::memory_order_relaxed);
 return std::chrono::steady_clock::time_point(std::chrono::nanoseconds(ns));
}
extern "C" bool __real__Z15activar_tresoptddd(double,double,double);
extern "C" bool __wrap__Z15activar_tresoptddd(double t,double mejor,double espera){
 if(!std::isfinite(t)||!std::isfinite(mejor)||!std::isfinite(espera)||t<0||mejor<0||espera<0||mejor>t)
  std::fprintf(stderr,"TTP_GUARDIA componente=tresopt instante=%.17g mejor=%.17g espera=%.17g llamadas_QPC=%llu\n",t,mejor,espera,ttp_clock::llamadas());
 return __real__Z15activar_tresoptddd(t,mejor,espera);
}
