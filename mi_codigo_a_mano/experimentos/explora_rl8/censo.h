#include "reloj_qpc.h"
#ifndef RL_CENSO_D20_H
#define RL_CENSO_D20_H
#include "evaluacion.h"
#include <array>
#include <random>
#include <string>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <chrono>

// Dos acciones de GENERACION: D20 previo o censo de ruta. No ajusta listas.
struct AgenteCensoD20{
 std::string politica="off";std::mt19937 azar{1};
 std::array<std::array<double,2>,3> q{};
 std::array<std::array<unsigned long long,2>,3> visitas{};
 unsigned long long decisiones=0,actualizaciones=0;int estado=0,accion=0;
 double escala=1,ultimoPremio=0,costo=0;bool activa=false;
 double uEpsilon=0,uAzar=0,uEmpate=0;int sinAprender=0;bool explora=false;
 void configurar(const std::string&p,unsigned semilla,double z){
  if(p!="off"&&p!="regla"&&p!="azar"&&p!="rl"&&p!="alterno"&&p!="bloques8")throw std::runtime_error("Politica censo desconocida");
  politica=p;azar.seed(semilla^0x5b7a81d3U);escala=std::max(1.,.001*std::abs(z));
  q={};visitas={};decisiones=actualizaciones=0;activa=false;
 }
 bool habilitado()const{return politica!="off";}
 int elegir(double ahora,double ultimoMejor){
  if(!habilitado()||activa)throw std::runtime_error("Decision censo fuera de frontera");
  double h=std::max(0.,ahora-ultimoMejor);estado=h<2?0:h<10?1:2;
  std::uniform_real_distribution<double> u(0,1);double eps=u(azar),random=u(azar),tie=u(azar);
  uEpsilon=eps;uAzar=random;uEmpate=tie;explora=politica=="rl" && eps<.2;
  sinAprender=(eps<.2?random:tie)<.5?0:1;
  if(politica=="alterno")accion=int(decisiones%2);
  else if(politica=="bloques8")accion=int((decisiones/8)%2);
  else if(politica=="regla")accion=estado>0?1:0;
  else if(politica=="azar")accion=random<.5?0:1;
  else if(eps<.2)accion=random<.5?0:1;
  else if(q[estado][0]==q[estado][1])accion=tie<.5?0:1;
  else accion=q[estado][1]>q[estado][0]?1:0;
  activa=true;decisiones++;return accion;
 }
 double cerrar(double aporte,double segundos){
  if(!activa||!std::isfinite(aporte)||!std::isfinite(segundos)||segundos<0){ttp_clock::fallo_censo(activa,aporte,segundos);throw std::runtime_error("Recompensa censo invalida");}
  // Aporte inmediato del candidato auxiliar, no progreso posterior de TS.
  double r=std::max(0.,aporte)/escala*.01/std::max(1e-6,segundos);ultimoPremio=1-1/(1+r);
  auto n=++visitas[estado][accion];
  if(politica=="rl"){q[estado][accion]+=(ultimoPremio-q[estado][accion])/n;actualizaciones++;}
  costo+=segundos;activa=false;return ultimoPremio;
 }
 void cancelar(double segundos){
  if(!activa||!std::isfinite(segundos)||segundos<0)throw std::runtime_error("Censura censo invalida");
  costo+=segundos;activa=false; // Una tarea incompleta no es recompensa cero.
 }
};

inline double tolerancia_censo(double a,double b){return std::max(1e-6,1e-10*std::max(std::abs(a),std::abs(b)));}
inline bool mejora_censo_completa(double z,double referencia){return std::isfinite(z)&&std::isfinite(referencia)&&z-referencia>tolerancia_censo(z,referencia);}

inline double delta_adyacente_censo(const Instancia&i,const Solucion&s,const std::vector<long long>&w,const std::vector<long long>&pref,int k){
 int n=(int)s.tour.size();if(k<1||k+1>=n)throw std::runtime_error("Par censo invalido");
 int p=s.tour[k-1],a=s.tour[k],b=s.tour[k+1],c=s.tour[(k+2)%n];
 double perdida=(i.velocidadMaxima-i.velocidadMinima)/i.capacidad;long long carga=pref[k-1];
 double v0=velocidad_con_carga(i,carga,perdida),va=velocidad_con_carga(i,carga+w[a],perdida),vb=velocidad_con_carga(i,carga+w[b],perdida),vab=velocidad_con_carga(i,pref[k+1],perdida);
 auto d=[&](int x,int y){return distancia(i.ciudades[x],i.ciudades[y]);};
 return i.renta*((d(p,a)-d(p,b))/v0+d(a,b)*(1/va-1/vb)+(d(b,c)-d(a,c))/vab);
}
struct OfertaCenso{int posicion=-1;double delta=0;long long examinados=0;bool completo=false;};
inline OfertaCenso proponer_censo(const Instancia&i,const Solucion&s,const std::vector<long long>&w,std::chrono::steady_clock::time_point limite,bool controlar){
 OfertaCenso r;int n=(int)s.tour.size();std::vector<long long> pref(n);long long p=0;
 for(int k=0;k<n;k++){if(controlar&&k%128==0&&std::chrono::steady_clock::now()>=limite)return r;p+=w[s.tour[k]];pref[k]=p;}
 for(int k=1;k<n-1;k++){
  if(controlar&&k%128==1&&std::chrono::steady_clock::now()>=limite)return r;
  double delta=delta_adyacente_censo(i,s,w,pref,k);r.examinados++;
  if(delta>r.delta){r.delta=delta;r.posicion=k;}
 }
 r.completo=true;return r;
}
#endif
