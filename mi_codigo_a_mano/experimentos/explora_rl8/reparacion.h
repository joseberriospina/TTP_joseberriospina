struct DiagRegional{long long intentos=0,completas=0,previstas=0,sinPuntaje=0;};
static DiagRegional diagReg;
struct PerfilReparacion{
    bool activo=false;double copia=0,puntaje=0,orden=0,evaluacion=0;
    long long intentos=0,sinPuntaje=0,completos=0,tabues=0,aspiran=0,sinCambios=0,objetos=0,noCaben=0;
    void reset(){*this=PerfilReparacion();activo=true;}
};
static PerfilReparacion perfilRep;
static double lapso(chrono::steady_clock::time_point t){return chrono::duration<double>(chrono::steady_clock::now()-t).count();}
#include <set>
struct CandidatoReparado{Solucion s;Evaluacion v;vector<int> cambios;bool tabu=false,admisible=false;int prefijo=0,ciudades=0;};
static vector<int> diferencias(const Solucion&a,const Solucion&b){
    vector<int> v;for(size_t j=0;j<a.seleccionados.size();j++)if(a.seleccionados[j]!=b.seleccionados[j])v.push_back((int)j);return v;
}
static vector<CandidatoReparado> reparar(const Instancia&i,const Solucion&actual,const MemoriaTabu&memoria,double mejor,const CandidatoTresopt&r,chrono::steady_clock::time_point plazo){
    auto etapa=chrono::steady_clock::time_point{};if(perfilRep.activo){etapa=chrono::steady_clock::now();perfilRep.intentos++;}
    diagReg.intentos++;
    Solucion s=actual;auto orden=indices_tresopt(r);
    for(size_t k=0;k<orden.size();k++)s.tour[r.inicio+k]=actual.tour[orden[k]];
    vector<bool> region(i.ciudades.size(),false);
    for(int k=r.inicio;k<=r.fin;k++)region[actual.tour[k]]=true;
    long long peso=0;
    for(size_t j=0;j<i.items.size();j++){
        if(region[i.items[j].ciudad])s.seleccionados[j]=false;
        else if(s.seleccionados[j])peso+=i.items[j].peso;
    }
    if(perfilRep.activo){perfilRep.copia+=lapso(etapa);etapa=chrono::steady_clock::now();}
    vector<double> scores;
    if(chrono::steady_clock::now()>=plazo || !scores_marginales_mochila(i,s,peso,scores,plazo,plazo!=chrono::steady_clock::time_point::max())){
        diagReg.sinPuntaje++;
        if(perfilRep.activo){perfilRep.puntaje+=lapso(etapa);perfilRep.sinPuntaje++;}return {};
    }
    if(perfilRep.activo){perfilRep.puntaje+=lapso(etapa);etapa=chrono::steady_clock::now();}
    vector<int> candidatos;
    for(size_t j=0;j<i.items.size();j++)if(region[i.items[j].ciudad]&&scores[j]>0&&i.items[j].ganancia>0)candidatos.push_back((int)j);
    sort(candidatos.begin(),candidatos.end(),[&](int a,int b){
        long double x=(long double)scores[a]/i.items[a].peso,y=(long double)scores[b]/i.items[b].peso;
        return x!=y?x>y:a<b;
    });
    vector<int> secuencia;long long carga=peso;
    for(int id:candidatos){if(perfilRep.activo)perfilRep.objetos++;if(i.items[id].peso<=i.capacidad-carga){carga+=i.items[id].peso;secuencia.push_back(id);}else if(perfilRep.activo)perfilRep.noCaben++;}
    set<int> puntos{0};for(int q=1;q<=4;q++)puntos.insert(((int)secuencia.size()*q+3)/4);
    diagReg.previstas+=(long long)puntos.size();
    auto ar=aristas_tresopt(actual.tour,r,false);Aristas a;a.primera=ar[0];a.segunda=ar[1];a.tercera=ar[2];
    bool tabuRuta=ruta_es_tabu(memoria,a);vector<CandidatoReparado> salida;int k=0;
    if(perfilRep.activo)perfilRep.orden+=lapso(etapa);
    for(int hasta:puntos){
        if(perfilRep.activo)etapa=chrono::steady_clock::now();
        if(chrono::steady_clock::now()>=plazo)break;
        while(k<hasta){s.seleccionados[secuencia[k]]=true;k++;}
        for(size_t j=0;j<i.items.size();j++)if(!region[i.items[j].ciudad]&&s.seleccionados[j]!=actual.seleccionados[j])throw runtime_error("Cambio fuera de region");
        CandidatoReparado c;c.s=s;c.v=evaluar_solucion(i,s);c.cambios=diferencias(actual,s);c.tabu=tabuRuta;
        for(int id:c.cambios)c.tabu=c.tabu||item_es_tabu(memoria,id);
        c.admisible=es_admisible(c.tabu,c.v.gananciaNeta,mejor);
        if(perfilRep.activo){perfilRep.evaluacion+=lapso(etapa);perfilRep.completos++;perfilRep.tabues+=c.tabu;
            perfilRep.aspiran+=c.tabu&&c.admisible;perfilRep.sinCambios+=c.cambios.empty();}
        c.prefijo=hasta;c.ciudades=r.fin-r.inicio+1;salida.push_back(move(c));
    }
    diagReg.completas+=salida.size()==puntos.size();
    return salida;
}
