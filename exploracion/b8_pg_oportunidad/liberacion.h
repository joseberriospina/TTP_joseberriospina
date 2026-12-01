#pragma once
#include "guardias_kp.h"
#include "aprendiz.h"
struct MotorExploraRL:GuardiasKP {
 AprendizRL apr;RegistroCandidato raw,conservadora;bool rawOK=false,consOK=false;int rawAge=0,consAge=0;
 unsigned offset=0;long long ultimoPulso=-1000000;int restantes=0;double histIter=0,ultimoActual=0;
 double avancePrevio=0, duracionPrevia=0;
 unsigned long long ofertasFiltro=0,rechazosFiltro=0;
 static bool oportunidad(double n,double actual,double oferta){
  return n-actual<=tol(n,actual)&&oferta-actual>tol(oferta,actual);
 }
 static double diferenciaRitmo(double avance,double dt,double avanceAnterior,double duracionAnterior){
  return duracionAnterior>0 ? avance-avanceAnterior*dt/duracionAnterior : 0.;
 }
 int epS=0,epA=0;double epT=0,epH=0,epC=0;array<int,3>epMask{};array<double,3>epPi{},epU{};ofstream rl;
 void configurar(string path,unsigned s,double z,unsigned off=0){apr.cfg.cargar(path);GuardiasKP::configurar(apr.cfg.off?"off":"rl",s,z);offset=off;seed^=offset;rng.seed(seed);apr.iniciar();intervalo=apr.cfg.intervalo;ultimoActual=z;}
 void abrir(fs::path p){out=p;if(!activo())return;rl.open(p/"aprendiz.jsonl");eventos.open(p/"liberacion_aplicada.csv");eventos<<"decision,iteracion,item,item2,z_pre,z_post,historico,ganador_nativo,memoria,archivo\n";ofstream(p/"aprendiz_inicial.json")<<apr.foto().str();}
 void emitir(jrl::Obj j){if(rl)rl<<j.str()<<'\n';}
 void empezar(double t,double h){rawOK=consOK=valida=aplicar=false;histIter=h;}
 int recencia(const MemoriaTabu&m,int i,int j)const{int age=1000;for(int k=0;k<(int)m.items.size();k++)for(int id:m.items[k])if(id>=0&&(id==i||id==j))age=min(age,int(m.items.size())-1-k);return age;}
 void observar(const RegistroCandidato&r,const MemoriaTabu&m){if(!activo())return;
  if((r.tipo==2||r.tipo==3)&&r.evaluado&&r.factible&&r.tabu&&!r.admisible&&r.valor.gananciaNeta<histIter-tol(r.valor.gananciaNeta,histIter)){
   int age=recencia(m,r.item,r.segundoItem);if(age==1000)throw runtime_error("Liberacion KP tabú sin atributo");
   if(!rawOK||r.valor.gananciaNeta>raw.valor.gananciaNeta){raw=r;rawAge=age;rawOK=true;}
   if(age>=3&&(!consOK||r.valor.gananciaNeta>conservadora.valor.gananciaNeta)){conservadora=r;consAge=age;consOK=true;}
  }
 }
 bool eligible(const RegistroCandidato&r,double native)const{return r.valor.gananciaNeta-native>tol(r.valor.gananciaNeta,native);}
 int contexto(double current,double age)const{if(apr.cfg.contexto=="compartido"||apr.cfg.contexto=="filtro")return 0;bool sube=raw.valor.gananciaNeta-current>tol(raw.valor.gananciaNeta,current);if(!sube)return 2;if(apr.cfg.contexto=="recencia")return rawAge<3?0:1;return age<10?0:1;}
 void cerrarEp(double t,double h,double current,int next,const array<int,3>&mask,bool terminal){
  if(!pendiente)return;double dt=t-epT;bool complete=dt>=intervalo;double avance=max(0.,h-epH)/escala;
  double rawReward=apr.cfg.reward=="ritmo"?diferenciaRitmo(avance,dt,avancePrevio,duracionPrevia):avance;
  if(apr.cfg.reward=="balanceado")rawReward-=.25*max(0.,max(0.,h-current)-max(0.,epH-epC))/escala;
  double reward=complete?max(apr.cfg.reward!="historico"?-1.:0.,min(1.,rawReward)):0;
  if(complete&&apr.cfg.contexto=="filtro"){avancePrevio=avance;duracionPrevia=dt;}
  bool permitted=complete&&epT>=apr.cfg.despues&&(apr.cfg.congelar<0||t<=apr.cfg.congelar);
  string before=apr.foto().str();pair<double,double>td{0,0};if(complete)td=apr.aprender(epS,epA,reward,next,mask,epPi,epU[2],dt,terminal,permitted);else censuradas++;
  emitir(jrl::Obj().put("kind","actualizar").put("index",decisiones).put("ts",epT).put("te",t).put("s",epS).put("a",epA).put("next",next).put("next_mask",mask).put("pi",epPi).put("u_table",epU[2]).put("h0",epH).put("h1",h).put("c0",epC).put("c1",current).put("raw",rawReward).put("r",reward).put("complete",complete).put("terminal",terminal).put("permitted",permitted).put("target",td.first).put("delta",td.second).raw("before",before).raw("after",apr.foto().str()));pendiente=false;restantes=0;
 }
 void pulso(const RegistroCandidato&r,int age,double t,double h,double current,double native,long long it){candidata=r;propuesta=r.valor.gananciaNeta;base=native;zInicio=h;actualInicio=current;aplicar=valida=true;
  emitir(jrl::Obj().put("kind","pulso").put("index",decisiones).put("iter",it).put("t",t).put("a",epA).put("z",propuesta).put("native",native).put("h",h).put("c",current).put("recencia",age).put("restantes",restantes));}
 bool decidir(double t,double h,double current,double age,double native,long long it,bool agotado){
  ultimoActual=current;if(!activo()||agotado||age<2||!isfinite(native))return false;
  bool good=rawOK&&eligible(raw,native),safe=consOK&&eligible(conservadora,native);if(!good)return false;
  if(apr.cfg.contexto=="filtro"){
   ++ofertasFiltro;
   if(!oportunidad(native,current,raw.valor.gananciaNeta)){++rechazosFiltro;return false;}
   safe=safe&&oportunidad(native,current,conservadora.valor.gananciaNeta);
  }
  array<int,3>mask{1,1,0};if(apr.cfg.acciones=="selectiva")mask={1,int(safe),1};if(apr.cfg.acciones=="rafaga")mask={1,1,1};
  int s=contexto(current,age);
  if(pendiente&&t-epT<intervalo){if(apr.cfg.acciones=="rafaga"&&restantes>0&&it-ultimoPulso>=32){pulso(raw,rawAge,t,h,current,native,it);return true;}return false;}
  if(pendiente)cerrarEp(t,h,current,s,mask,false);
  array<double,3>u;for(double&x:u)x=uniform_real_distribution<double>(0,1)(rng);auto pi=apr.probabilidades(s,mask);int a=apr.elegir(s,mask,u),ref=apr.elegir(s,mask,u,true);if(a!=ref)influencias++;
  epS=s;epA=a;epT=t;epH=h;epC=current;epMask=mask;epPi=pi;epU=u;pendiente=true;decisiones++;iter=it;restantes=a==0?0:(apr.cfg.acciones=="rafaga"&&a==2?2:1);
  array<double,3>props{0,0,0};array<int,3>ages{0,0,0};if(apr.cfg.acciones=="selectiva"){props={0,safe?conservadora.valor.gananciaNeta:0,raw.valor.gananciaNeta};ages={0,safe?consAge:0,rawAge};}else{props={0,raw.valor.gananciaNeta,apr.cfg.na()==3?raw.valor.gananciaNeta:0};ages={0,rawAge,apr.cfg.na()==3?rawAge:0};}
  emitir(jrl::Obj().put("kind","decidir").put("index",decisiones).put("iter",it).put("t",t).put("s",s).put("a",a).put("mask",mask).put("pi",pi).put("u",u).put("ref",ref).put("h",h).put("c",current).put("edad",age).put("native",native).put("props",props).put("recencias",ages).raw("state",apr.foto().str()));
  if(a==0)return false;if(apr.cfg.acciones=="selectiva"&&a==1)pulso(conservadora,consAge,t,h,current,native,it);else pulso(raw,rawAge,t,h,current,native,it);return true;
 }
 void post(const Instancia&i,const Solucion&s,const MemoriaTabu&m,double valor,long long it){ultimoActual=valor;bool p=aplicar;GuardiasKP::post(i,s,m,valor,it);if(p){restantes--;ultimoPulso=it;}}
 void fin_iteracion(){GuardiasKP::fin_iteracion();rawOK=consOK=false;}
 void cerrar(double t,double h,bool terminal=false){if(terminal&&pendiente)cerrarEp(t,h,ultimoActual,-1,array<int,3>{},true);}
 template<class IO>void campos(IO&f){if(rawOK||consOK)throw runtime_error("AprendizRL captura durante evaluación");GuardiasKP::campos(f);apr.campos(f);f(offset,ultimoPulso,restantes,histIter,ultimoActual,epS,epA,epT,epH,epC,epMask,epPi,epU,avancePrevio,duracionPrevia,ofertasFiltro,rechazosFiltro);}
 void resumen(fs::path p){if(rl)rl.flush();if(eventos)eventos.flush();ofstream(p/"aprendiz_resumen.json")<<jrl::Obj().put("version","EXPLORA_RL8_1").raw("perfil",apr.cfg.json()).put("seed",seed).put("offset",offset).put("escala",escala).put("decisiones",decisiones).put("actualizaciones",apr.updates).put("influencias",influencias).put("aplicaciones",aplicaciones).put("censuradas",censuradas).put("ofertas_filtro",ofertasFiltro).put("rechazos_filtro",rechazosFiltro).raw("state",apr.foto().str()).str();}
};
inline MotorExploraRL libera;
