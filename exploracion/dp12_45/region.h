#pragma once
#include "cpp/busqueda_tabu.h"
#include <algorithm>
#include <numeric>
#include <set>
#include <fstream>
#include <chrono>
#include <iomanip>
#include <cmath>

using RelojRegion=chrono::steady_clock;
inline double margen_region(double a,double b){return max(1e-6,1e-10*max(abs(a),abs(b)));}
inline bool admision_region(bool tabu,double z,double h){if(!isfinite(z)||!isfinite(h))throw runtime_error("Objetivo regional no finito");return !tabu||z-h>margen_region(z,h);}
inline array<pair<int,int>,14> arcos10(const Aristas&a){return {a.primera,a.segunda,a.tercera,a.cuarta,a.quinta,a.sexta,a.septima,a.octava,a.novena,a.decima,a.undecima,a.duodecima,a.decimotercera,a.decimocuarta};}
inline Aristas juntar10(const vector<pair<int,int>>&v){
    if(v.size()>14)throw runtime_error("Mas de diez atributos");Aristas a;
    array<pair<int,int>*,14> ps{&a.primera,&a.segunda,&a.tercera,&a.cuarta,&a.quinta,&a.sexta,&a.septima,&a.octava,&a.novena,&a.decima,&a.undecima,&a.duodecima,&a.decimotercera,&a.decimocuarta};
    for(size_t j=0;j<v.size();j++)*ps[j]=v[j];return a;
}
inline vector<pair<int,int>> arcos_region(const vector<int>&t,int inicio,int k){
    vector<pair<int,int>> v;for(int p=inicio-1;p<inicio+k;p++){int a=t[p],b=t[(p+1)%t.size()];v.emplace_back(min(a,b),max(a,b));}sort(v.begin(),v.end());return v;
}
inline Aristas diferencia_region(const vector<int>&a,const vector<int>&b,int inicio,int k){
    auto x=arcos_region(a,inicio,k),y=arcos_region(b,inicio,k);vector<pair<int,int>> v;
    set_difference(x.begin(),x.end(),y.begin(),y.end(),back_inserter(v));return juntar10(v);
}
struct ResRegion{
    bool encontrada=false,completa=false,tabu=false;Solucion s;Evaluacion v;Aristas quitadas,agregadas;
    int inicio=0,k=0,empaques=1;long long ordenes=0,transiciones=0,completas=0;double estimada=0,costo=0,mejorLibre=-1e300;
};
inline ResRegion resolver_region_ruta(const Instancia&i,const Solucion&a,const Evaluacion&va,const MemoriaTabu&m,double hist,int ini,int k,bool dp,RelojRegion::time_point plazo){
    auto tic=RelojRegion::now();ResRegion out;out.inicio=ini;out.k=k;
    int n=a.tour.size();if(k<3||k>12||ini<1||ini+k>n)throw runtime_error("Region fuera del recorrido");
    auto pesos=pesos_por_ciudad(i,a);long long cargaEntrada=0;
    for(int p=0;p<ini;p++)cargaEntrada+=pesos[a.tour[p]];
    double perdida=(i.velocidadMaxima-i.velocidadMinima)/i.capacidad;
    vector<double>w(1<<k),izq(k),der(k);vector<vector<double>>dist(k,vector<double>(k));
    for(int j=0;j<k;j++){
        izq[j]=distancia(i.ciudades[a.tour[ini-1]],i.ciudades[a.tour[ini+j]]);
        der[j]=distancia(i.ciudades[a.tour[ini+j]],i.ciudades[a.tour[(ini+k)%n]]);
        for(int h=0;h<k;h++)dist[j][h]=distancia(i.ciudades[a.tour[ini+j]],i.ciudades[a.tour[ini+h]]);
    }
    for(int mask=1;mask<(1<<k);mask++){int j=__builtin_ctz((unsigned)mask);w[mask]=w[mask&(mask-1)]+pesos[a.tour[ini+j]];}
    auto tiempo=[&](const vector<int>&o){double t=0;long long c=cargaEntrada;for(int j=0;j<k;j++){
        t+=(j?dist[o[j-1]][o[j]]:izq[o[j]])/velocidad_con_carga(i,c,perdida);c+=pesos[a.tour[ini+o[j]]];
    }return t+der[o.back()]/velocidad_con_carga(i,c,perdida);};
    vector<int> original(k);iota(original.begin(),original.end(),0);double anterior=tiempo(original),best=-1e300;
    auto considerar=[&](const vector<int>&o){
        out.ordenes++;double fast=va.gananciaNeta+i.renta*(anterior-tiempo(o));out.mejorLibre=max(out.mejorLibre,fast);
        if(o==original||fast<best-margen_region(best,fast))return;
        Solucion s=a;for(int j=0;j<k;j++)s.tour[ini+j]=a.tour[ini+o[j]];
        auto ag=diferencia_region(s.tour,a.tour,ini,k);bool tb=ruta_es_tabu(m,ag);
        // El valor rapido nunca autoriza un movimiento. Decidir solo tras evaluar completo.
        auto v=evaluar_solucion(i,s);out.completas++;
        if(v.peso!=va.peso||v.gananciaObjetos!=va.gananciaObjetos||s.seleccionados!=a.seleccionados)throw runtime_error("Se modifico empaque");
        if(abs(v.gananciaNeta-fast)>margen_region(v.gananciaNeta,fast))throw runtime_error("Estimacion regional inconsistente");
        if(!admision_region(tb,v.gananciaNeta,hist))return;
        if(!out.encontrada||v.gananciaNeta>best){best=v.gananciaNeta;out.encontrada=true;out.s=move(s);out.v=v;out.tabu=tb;
            out.agregadas=ag;out.quitadas=diferencia_region(a.tour,out.s.tour,ini,k);out.estimada=fast;}
    };
    if(dp){
        int lim=1<<k;vector<double>d(lim*k,numeric_limits<double>::infinity());vector<int>prev(lim*k,-1);
        for(int j=0;j<k;j++)d[(1<<j)*k+j]=izq[j]/velocidad_con_carga(i,cargaEntrada,perdida);
        for(int mask=1;mask<lim;mask++){
            if((mask&15)==0&&RelojRegion::now()>=plazo)goto fin_region;
            double vel=velocidad_con_carga(i,cargaEntrada+(long long)w[mask],perdida);
            for(int j=0;j<k;j++)if(mask>>j&1)for(int h=0;h<k;h++)if(!(mask>>h&1)){
                int nx=mask|(1<<h);double t=d[mask*k+j]+dist[j][h]/vel;out.transiciones++;
                if(t<d[nx*k+h]){d[nx*k+h]=t;prev[nx*k+h]=j;}
            }
        }
        {int j=0;double mejor=numeric_limits<double>::infinity(),vel=velocidad_con_carga(i,cargaEntrada+(long long)w.back(),perdida);
        for(int h=0;h<k;h++){double t=d[(lim-1)*k+h]+der[h]/vel;if(t<mejor){mejor=t;j=h;}}
        vector<int> o(k);int mask=lim-1;for(int p=k-1;p>=0;p--){o[p]=j;int q=prev[mask*k+j];mask^=1<<j;j=q;}considerar(o);considerar(original);}
        out.completa=true;
    }else{
        auto o=original;do{if(RelojRegion::now()>=plazo)goto fin_region;considerar(o);}while(next_permutation(o.begin(),o.end()));out.completa=true;
    }
    fin_region:out.costo=chrono::duration<double>(RelojRegion::now()-tic).count();return out;
}
