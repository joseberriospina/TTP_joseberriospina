#ifndef TTP_RL_PROGRAMAS_1
#define TTP_RL_PROGRAMAS_1
#include <array>
#include <random>
#include <fstream>
#include <iomanip>
#include <string>
#include <cmath>
#include <stdexcept>
#include <algorithm>

// Decisiones de tramos completos; no aprendizaje dentro de cada propuesta.
struct AgenteProgramas {
 std::string politica="off";
 std::mt19937 azar{1};
 std::array<std::array<double,4>,3> q{};
 std::array<std::array<unsigned long long,4>,3> visitas{};
 double intervalo=10,alfa=.1,gamma=.9,epsilon=.2,escala=1;
 double fronteraPendiente=-1;
 double inicio=0,historicoInicio=0,ultimoInicio=0,ue=0,ua=0,ut=0,ultimoPremio=0;
 int estado=0,accion=0,sinAprender=0;
 bool activa=false,explora=false;
 unsigned long long decisiones=0,actualizaciones=0,influencias=0,iterInicio=0;
 unsigned long long faseAlterno=0,faseBloques=0,terminales=0;
 bool congelada=false,global=false,ponderado=false,tabla=false,despuesD20=false,forzadaAplicada=false;
 int congelarN=0,forzar=-1;unsigned semillaReal=0;
 std::array<int,3> tablaAcciones{1,3,3};
 std::ofstream registro;
 bool habilitado()const{return politica!="off";}
 bool aprende()const{return (politica=="prog_rl"||politica=="ratio_rl")&&!ponderado&&!tabla;}
 bool actualiza()const{return aprende()&&!congelada&&(!congelarN||actualizaciones<(unsigned)congelarN);}
 bool reparto()const{return politica=="ratio_rl"||politica=="ratio_azar";}
 int acciones()const{return reparto()?3:4;}
 void configurar(const std::string&p,unsigned semilla,double z){
  if(p!="prog_rl"&&p!="prog_azar"&&p!="prog_ciclo"&&p!="ratio_rl"&&p!="ratio_azar")throw std::runtime_error("Politica temporal desconocida");
  politica=p;semillaReal=semilla^0x31415926U;azar.seed(semillaReal);escala=std::max(1.,.001*std::abs(z));
  congelada=global=ponderado=tabla=despuesD20=forzadaAplicada=false;congelarN=0;forzar=-1;fronteraPendiente=-1;
  q={};visitas={};activa=false;decisiones=actualizaciones=influencias=faseAlterno=faseBloques=terminales=0;
 }
 int observar(double t,double ultimo)const{
  if(!std::isfinite(t)||!std::isfinite(ultimo)||t+1e-9<ultimo)throw std::runtime_error("Estado temporal invalido");
  double h=t-ultimo;return global?0:h<2?0:h<10?1:2;
 }
 template<class IO>void campos(IO&w){
  w(politica,azar,q,visitas,intervalo,alfa,gamma,epsilon,escala,inicio,historicoInicio,ultimoInicio,ue,ua,ut,ultimoPremio,
    estado,accion,sinAprender,activa,explora,decisiones,actualizaciones,influencias,iterInicio,faseAlterno,faseBloques,terminales,congelada,global,ponderado,tabla,despuesD20,forzadaAplicada,congelarN,forzar,tablaAcciones,semillaReal,fronteraPendiente);
 }
 void abrir(const std::string&p){
  registro.open(p);registro<<"decision,inicio,fin,iter_inicio,iter_fin,estado,accion,estado_sig,terminal,historico_inicio,historico_fin,recompensa,descuento,u_epsilon,u_azar,u_empate,sin_aprender,explora,actualizo,ultimo_inicio,ultimo_fin,forzada";
  for(std::string prefix:{"pre","post","n"})for(int s=0;s<3;s++)for(int a=0;a<4;a++)registro<<','<<prefix<<s<<a;
  registro<<'\n';
 }
 void iniciar(double t,double mejor,double ultimo,unsigned long long it){
  if(activa)throw std::runtime_error("Dos decisiones temporales activas");
  fronteraPendiente=-1;estado=observar(t,ultimo);inicio=t;historicoInicio=mejor;ultimoInicio=ultimo;iterInicio=it;
  std::uniform_real_distribution<double> u(0,1);ue=u(azar);ua=u(azar);ut=u(azar);
  int n=acciones();sinAprender=int((ue<epsilon?ua:ut)*n);explora=aprende()&&ue<epsilon;
  if(ponderado){double v=ue<epsilon?ua:ut;accion=v<100./480?0:v<231./480?1:v<312./480?2:3;}
  else if(tabla)accion=ue<epsilon?int(ua*n):tablaAcciones[estado];
  else if(politica=="prog_ciclo")accion=int(decisiones%n);
  else if(!aprende())accion=sinAprender;
  else if(explora)accion=int(ua*n);
  else{
   double maximo=q[estado][0];for(int a=1;a<n;a++)maximo=std::max(maximo,q[estado][a]);
   std::array<int,4> iguales{};int k=0;for(int a=0;a<n;a++)if(q[estado][a]==maximo)iguales[k++]=a;
   accion=iguales[int(ut*k)];
  }
  forzadaAplicada=false;
  if(forzar>=0){accion=forzar;forzar=-1;forzadaAplicada=true;}else if(despuesD20){accion=0;forzadaAplicada=true;}
  if(accion<0||accion>=n)throw std::runtime_error("Accion temporal fuera de mascara");
  if(aprende()&&!forzadaAplicada&&!explora&&accion!=sinAprender)influencias++;
  decisiones++;activa=true;
 }
 void cerrar(double t,double mejor,double ultimo,unsigned long long it,bool terminal){
  if(!activa)return;
  if(!std::isfinite(t)||!std::isfinite(mejor)||t<inicio||mejor+1e-7<historicoInicio)throw std::runtime_error("Transicion temporal invalida");
  auto antes=q;int siguiente=observar(t,ultimo);double ganancia=std::max(0.,mejor-historicoInicio);
  ultimoPremio=ganancia/(escala+ganancia);
  double descuento=terminal?0:std::pow(gamma,(t-inicio)/10.);
  bool update=actualiza();
  ++visitas[estado][accion];
  if(update){
   double futuro=q[siguiente][0];for(int a=1;a<acciones();a++)futuro=std::max(futuro,q[siguiente][a]);
   q[estado][accion]+=alfa*(ultimoPremio+descuento*futuro-q[estado][accion]);actualizaciones++;
  }
  if(terminal)terminales++;
  if(registro.is_open()){
   registro<<std::setprecision(17)<<decisiones<<','<<inicio<<','<<t<<','<<iterInicio<<','<<it<<','<<estado<<','<<accion<<','<<siguiente<<','<<terminal<<','<<historicoInicio<<','<<mejor<<','<<ultimoPremio<<','<<descuento<<','<<ue<<','<<ua<<','<<ut<<','<<sinAprender<<','<<explora<<','<<update<<','<<ultimoInicio<<','<<ultimo<<','<<forzadaAplicada;
   for(const auto&fila:antes)for(double v:fila)registro<<','<<v;
   for(const auto&fila:q)for(double v:fila)registro<<','<<v;
   for(const auto&fila:visitas)for(auto v:fila)registro<<','<<v;
   registro<<'\n';
   if(!registro)throw std::runtime_error("Registro temporal incompleto");
  }
  activa=false;fronteraPendiente=terminal?-1:t;
 }
 void antes(double t,double mejor,double ultimo,unsigned long long it){
  if(!habilitado())return;
  if(activa&&t-inicio>=intervalo)cerrar(t,mejor,ultimo,it,false);
  if(!activa)iniciar(fronteraPendiente>=0?fronteraPendiente:t,mejor,ultimo,it);
 }
 int brazo(double u){
  if(!activa||u<0||u>=1)throw std::runtime_error("Generacion fuera de programa activo");
  if(reparto()){double p=.25*(accion+1);return int(u>=1-p);}
  if(accion==0)return 0;
  if(accion==1)return int(u>=.5);
  if(accion==2)return int((faseAlterno++)%2);
  if(accion==3)return int(((faseBloques++)/8)%2);
  throw std::runtime_error("Programa invalido");
 }
 void resumen(const std::string&p){
  registro.flush();std::ofstream f(p);f<<std::setprecision(17)<<"{\"version\":\"RL_PROGRAMAS_1\",\"politica\":\""<<politica<<"\",\"acciones\":"<<acciones()<<",\"intervalo\":"<<intervalo<<",\"alfa\":"<<alfa<<",\"gamma\":"<<gamma<<",\"epsilon\":"<<epsilon<<",\"escala\":"<<escala<<",\"decisiones\":"<<decisiones<<",\"actualizaciones\":"<<actualizaciones<<",\"influencias\":"<<influencias<<",\"terminales\":"<<terminales<<",\"pendiente\":"<<activa<<",\"fase_alterno\":"<<faseAlterno<<",\"fase_bloques\":"<<faseBloques<<",\"q\":[";
  bool first=true;for(const auto&fila:q)for(double v:fila){if(!first)f<<',';first=false;f<<v;}f<<"],\"visitas\":[";
  first=true;for(const auto&fila:visitas)for(auto v:fila){if(!first)f<<',';first=false;f<<v;}f<<"]}";
  if(!f)throw std::runtime_error("Resumen temporal incompleto");
 }
};
static AgenteProgramas programas;
#endif
