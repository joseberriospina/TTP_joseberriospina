#ifndef TTP_OBJETOS_RL_B8_1
#define TTP_OBJETOS_RL_B8_1
#include "candidatos_mochila.h"
#include <array>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>
#include <filesystem>
#include <iostream>
struct AprendizObjetos {
 std::string modo="off";std::mt19937 azar{1};double escala=1;unsigned semilla=0;
 std::vector<std::array<double,2>> q;std::vector<std::array<unsigned long long,2>> n;
 unsigned long long g=0,actualizaciones=0,cambiadas=0,selecciones=0;
 std::vector<int> ids,lados,vistos;std::vector<double> priors;
 std::ofstream decisiones,feedback;
 bool activo()const{return modo!="off";}
 void configurar(const std::string&m,unsigned sem,size_t objetos,double z){
  if(m!="off"&&m!="shadow"&&m!="random"&&m!="marginal"&&m!="rl")throw std::runtime_error("Modo objetos desconocido");
  modo=m;semilla=sem^0x239c715bU;azar.seed(semilla);escala=std::max(1.,.001*std::abs(z));
  q.assign(activo()?objetos:0,{});n.assign(q.size(),{});g=actualizaciones=cambiadas=selecciones=0;limpiar();
 }
 void limpiar(){ids.clear();priors.clear();lados.clear();vistos.clear();}
 template<class IO>void campos(IO&w){w(modo,azar,escala,semilla,q,n,g,actualizaciones,cambiadas,selecciones,ids,lados,vistos,priors);}
 double u(){return std::uniform_real_distribution<double>(0,1)(azar);}
 template<class T>static std::string lista(const std::vector<T>&v){std::ostringstream s;s<<std::setprecision(17);for(size_t k=0;k<v.size();k++){if(k)s<<'|';s<<v[k];}return s.str();}
 void abrir(const std::filesystem::path&p){
  if(!activo())return;
  decisiones.open(p/"objetos_decisiones.csv");feedback.open(p/"objetos_feedback.csv");
  decisiones<<"g,pool,lados,prior,planeados,efectivos,lados_efectivos,prior_efectivos,u_epsilon,u_azar\n";
  feedback<<"g,id,lado,prior,recompensa,q_pre,q_post,n_pre,n_post\n";
 }
 void proponer(std::vector<CandidatoMochila>&salida,const std::vector<int>&elegibles,const std::vector<double>&scores,const Solucion&s){
  limpiar();g++;std::vector<int> slots;
  for(int k=0;k<(int)salida.size();k++)if(salida[k].origen=="aleatorio"&&(salida[k].retirar<0||salida[k].agregar<0))slots.push_back(k);
  if(slots.size()>4)slots.erase(slots.begin(),slots.end()-4);
  if(slots.empty()||elegibles.empty())return;
  std::vector<int> pool,side;std::vector<double> prior;
  for(int t=0;t<64&&pool.size()<8&&pool.size()<elegibles.size();t++){
   int id=elegibles[(size_t)(u()*elegibles.size())];
   if(std::find(pool.begin(),pool.end(),id)!=pool.end())continue;
   pool.push_back(id);side.push_back(s.seleccionados[id]?1:0);prior.push_back((s.seleccionados[id]?-scores[id]:scores[id])/escala);
  }
  int count=std::min(slots.size(),pool.size());if(!count)return;
  std::vector<int> restante;for(int k=0;k<(int)pool.size();k++)restante.push_back(k);
  std::vector<int> planned;std::vector<double> ue,ur;
  for(int k=0;k<count;k++){
   double e=u(),r=u();ue.push_back(e);ur.push_back(r);int pos=0;
   bool learned=modo=="rl"||modo=="shadow";
   auto val=[&](int p){int t=restante[p];return prior[t]+(learned?q[pool[t]][side[t]]:0.);};
   for(int p=1;p<(int)restante.size();p++)if(val(p)>val(pos)||(val(p)==val(pos)&&pool[restante[p]]<pool[restante[pos]]))pos=p;
   if(modo=="random"||e<.2)pos=(int)(r*restante.size());
   int ix=restante[pos];planned.push_back(pool[ix]);restante.erase(restante.begin()+pos);
   int old=salida[slots[k]].retirar>=0?salida[slots[k]].retirar:salida[slots[k]].agregar;
   int id=modo=="shadow"?old:pool[ix];int st=s.seleccionados[id]?1:0;
   ids.push_back(id);lados.push_back(st);priors.push_back((st?-scores[id]:scores[id])/escala);vistos.push_back(0);
   if(modo!="shadow")salida[slots[k]]={st?id:-1,st?-1:id,"objeto_aprendido"};
   cambiadas+=id!=old;selecciones++;
  }
  std::set<int> unico;for(const auto&v:salida){int id=v.retirar>=0?v.retirar:v.agregar;if(v.retirar>=0&&v.agregar>=0)continue;if(!unico.insert(id).second)throw std::runtime_error("Objeto duplicado por agente");}
  if(decisiones.is_open())decisiones<<g<<','<<lista(pool)<<','<<lista(side)<<','<<lista(prior)<<','<<lista(planned)<<','<<lista(ids)<<','<<lista(lados)<<','<<lista(priors)<<','<<lista(ue)<<','<<lista(ur)<<'\n';
 }
 void observar(int id,bool lado,double delta){
  auto it=std::find(ids.begin(),ids.end(),id);if(it==ids.end())return;int k=it-ids.begin();
  if(vistos[k]||lados[k]!=int(lado)||!std::isfinite(delta))throw std::runtime_error("Credito objeto no corresponde a propuesta");
  vistos[k]=1;double reward=delta/escala,pre=q[id][lado];auto antes=n[id][lado];
  double target=std::max(-1.,std::min(1.,reward-priors[k]));q[id][lado]+=.1*(target-q[id][lado]);n[id][lado]++;actualizaciones++;
  if(feedback.is_open())feedback<<std::setprecision(17)<<g<<','<<id<<','<<lado<<','<<priors[k]<<','<<reward<<','<<pre<<','<<q[id][lado]<<','<<antes<<','<<n[id][lado]<<'\n';
 }
 void resumen(const std::filesystem::path&p){
  decisiones.flush();feedback.flush();std::ofstream f(p/"objetos_resumen.json");
  f<<std::setprecision(17)<<"{\"version\":\"OBJETOS_B8_1\",\"modo\":\""<<modo<<"\",\"escala\":"<<escala<<",\"semilla\":"<<semilla<<",\"generaciones\":"<<g<<",\"actualizaciones\":"<<actualizaciones<<",\"selecciones\":"<<selecciones<<",\"cambiadas\":"<<cambiadas<<",\"dimension\":"<<q.size()<<",\"slots\":4,\"pool\":8,\"alpha\":0.1,\"epsilon\":0.2}";
  std::ofstream out(p/"objetos_Q.csv");out<<"id,lado,q,n\n";out<<std::setprecision(17);
  for(size_t i=0;i<q.size();i++)for(int j=0;j<2;j++)if(n[i][j])out<<i<<','<<j<<','<<q[i][j]<<','<<n[i][j]<<'\n';
  std::ofstream rng(p/"objetos_rng_final.txt");rng<<azar;
 }
};
inline AprendizObjetos objetosRL;
std::vector<CandidatoMochila> muestrear_mochila_aprendida(const Instancia&,const Solucion&,long long,int,int,std::mt19937&,std::chrono::steady_clock::time_point,bool);
inline void probar_objetos(){
 Solucion s;s.seleccionados.assign(20,false);std::vector<double>scores(20);for(int k=0;k<20;k++)scores[k]=k;
 for(std::string mode:{"shadow","random","marginal","rl"}){
  objetosRL.configurar(mode,81,20,1000);std::vector<CandidatoMochila>out;for(int k=0;k<8;k++)out.push_back({-1,k,"aleatorio"});std::vector<int>eligible;for(int k=8;k<20;k++)eligible.push_back(k);
  objetosRL.proponer(out,eligible,scores,s);if(objetosRL.ids.size()!=4)throw std::runtime_error("Slots incorrectos");
  auto before=out;for(int id:objetosRL.ids)objetosRL.observar(id,false,2.);
  if(objetosRL.actualizaciones!=4)throw std::runtime_error("No aprende objetos");
  if(mode=="shadow")for(int k=0;k<8;k++)if(out[k].agregar!=k)throw std::runtime_error("Shadow cambia propuesta");
 }
 std::cout<<"{\"correcto\":true,\"modos\":4,\"slots\":4,\"aprendizaje\":true,\"shadow_neutro\":true}";
}
#endif
