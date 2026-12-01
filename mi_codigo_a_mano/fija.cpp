#include "cpp/busqueda_tabu.h"
#include "cpp/solucion_inicial.h"
#include "utilidades.h"
#include <sstream>

ParametrosTabu parametros_base(const Instancia &i,unsigned semilla){
    ParametrosTabu p;int n=(int)i.ciudades.size();int ruta=n<=1000?1024:(n<=10000?512:128);
    p.semilla=semilla;p.largoListaRuta=p.largoListaItems=10;
    p.mochilaFactible=p.mochilaMarginal=true;p.desempate="aleatorio";p.generadorTresopt="dos_aristas";
    p.muestrasRuta=ruta*13/16;p.muestrasReubicaciones=ruta/8;p.muestrasTresopt=ruta/16;
    p.muestrasRutaGeograficas=p.muestrasRuta*3/4;p.muestrasReubicacionesGeograficas=p.muestrasReubicaciones*3/4;
    p.muestrasTresoptGeograficas=p.muestrasTresopt*3/4;p.muestrasItems=p.muestrasIntercambios=32;
    p.longitudReubicacion=32;return p;
}

void gecco(const fs::path &archivo,const Instancia &i,const Solucion &s){
    ofstream f(archivo);f<<'[';for(size_t k=0;k<s.tour.size();k++)f<<(k?",":"")<<s.tour[k]+1;
    f<<"]\n[";bool primero=true;for(size_t j=0;j<s.seleccionados.size();j++)if(s.seleccionados[j]){f<<(primero?"":",")<<i.items[j].id;primero=false;}f<<"]\n";
}

string azar_texto(const EstadoCheckpointTS &e){ostringstream f;f<<e.azar<<e.azarDesempates<<e.azarCiudades<<e.azarTresopt<<e.azarCoordinacion;return f.str();}

int main(int argc,char **argv){try{
    if(argc<5)throw runtime_error("Uso: fija.exe construir instancia tour carpeta | resolver instancia inicial carpeta segundos semilla [iteraciones] [observacion_segundos] [capturas_csv] | rama instancia checkpoint carpeta iteraciones [replica]");
    string modo=argv[1];Instancia i=leer_instancia(argv[2]);fs::path out=argv[4];
    if(fs::exists(out))throw runtime_error("La carpeta de salida ya existe");
    fs::create_directories(out);
    if(modo=="construir"){
        auto tour=leer_tour_clk(argv[3],i.ciudades.size());ofstream log(out/"inicializacion.csv");
        auto empaque=pack_ambas_orientaciones(i,tour,20,&log);auto valor=evaluar_solucion(i,empaque.solucion);
        guardar(out/"inicial.txt",i,empaque.solucion);
        ofstream f(out/"resultado.json");f<<setprecision(17)<<"{\"version\":\"fija_limpia_v1\",\"tipo\":\"construccion\",\"z_inicial\":"<<valor.gananciaNeta<<",\"alpha\":"<<empaque.alpha<<",\"sentido\":"<<comillas(empaque.orientacionElegida)<<"}";
        return 0;
    }
    EstadoCheckpointTS entrada,fin;ControlCheckpointTS control;Solucion inicial;ParametrosTabu p;
    if(modo=="resolver"){
        if(argc<7 || argc>10)throw runtime_error("Argumentos resolver invalidos");
        inicial=leer_solucion(i,argv[3]);p=parametros_base(i,stoul(argv[6]));p.segundos=stod(argv[5]);p.maxIteraciones=argc>7?stoll(argv[7]):0;
    }else if(modo=="rama"){
        if(argc<6 || argc>7)throw runtime_error("Argumentos rama invalidos");
        entrada=leer_checkpoint_tabu(argv[3]);int replica=argc>6?stoi(argv[6]):0;
        if(replica<0 || replica>2)throw runtime_error("Replica invalida");
        for(auto rng:{&entrada.azar,&entrada.azarDesempates,&entrada.azarCiudades,&entrada.azarTresopt,&entrada.azarCoordinacion})rng->discard(100003ULL*replica);
        inicial=entrada.actual;p=entrada.parametros;p.segundos=0;p.maxIteraciones=1;
        control.reanudar=&entrada;control.iteracionesExtra=stoll(argv[5]);
    }else throw runtime_error("Modo desconocido");
    ofstream pro(out/"progreso.csv"),mej(out/"mejoras.csv"),observacion(out/"observacion.csv");
    observacion<<"iteracion,segundos,actual,mejor\n";
    double cada=modo=="resolver" && argc>8?stod(argv[8]):0,siguiente=cada;
    if(cada<0)throw runtime_error("Intervalo invalido");
    if(cada>0)control.al_cerrar_iteracion=[&](CuotasCandidatos&,const ResultadoTabu&r,const Evaluacion&a,double t){
        if(t>=siguiente){observacion<<setprecision(17)<<r.iteraciones<<','<<t<<','<<a.gananciaNeta<<','<<r.evaluacion.gananciaNeta<<'\n';siguiente=t+cada;}return false;
    };
    vector<double> capturas;int numero=0;
    if(modo=="resolver" && argc>9){istringstream f(argv[9]);string token;while(getline(f,token,','))capturas.push_back(stod(token));
        if(capturas.empty() || capturas.size()>10 || !is_sorted(capturas.begin(),capturas.end()) || capturas.front()<=0)throw runtime_error("Capturas invalidas");
        control.necesitaCaptura=[&](long long,double t,bool){return numero<(int)capturas.size() && t>=capturas[numero];};
        control.capturar=[&](const EstadoCheckpointTS&e){string n="punto_"+to_string(++numero);guardar_checkpoint_tabu(e,(out/(n+".bin")).string());guardar(out/(n+".actual.txt"),i,e.actual);guardar(out/(n+".mejor.txt"),i,e.resultado.mejor);};
    }
    control.salidaFinal=&fin;control_checkpoint_tabu=&control;
    auto r=buscar_tabu(i,inicial,p,pro,nullptr,&mej);control_checkpoint_tabu=nullptr;
    auto vf=evaluar_solucion(i,r.mejor),va=evaluar_solucion(i,fin.actual),vi=evaluar_solucion(i,inicial);
    if(!mismo_valor(vf,r.evaluacion)||!mismo_valor(va,fin.valorActual)||r.movimientosCoordinados)throw runtime_error("Resultado inconsistente");
    guardar(out/"inicial.txt",i,inicial);guardar(out/"actual.txt",i,fin.actual);guardar(out/"mejor.txt",i,r.mejor);gecco(out/"gecco.txt",i,r.mejor);
    if(!r.iteracionParcial)guardar_checkpoint_tabu(fin,(out/"estado_final.bin").string());
    ofstream rng(out/"generadores_finales.txt");rng<<azar_texto(fin);
    ofstream f(out/"resultado.json");f<<setprecision(17)<<"{\"version\":\"fija_limpia_v1\",\"tipo\":"<<comillas(modo)<<",\"semilla\":"<<p.semilla<<",\"largo_ruta\":10,\"largo_items\":10,\"coordinacion\":false,\"rl\":false,\"z_inicial\":"<<vi.gananciaNeta<<",\"z_actual\":"<<va.gananciaNeta<<",\"z_mejor\":"<<vf.gananciaNeta<<",\"iteraciones\":"<<r.iteraciones<<",\"evaluaciones\":"<<r.evaluaciones<<",\"segundos\":"<<r.segundos<<",\"parcial_final\":"<<(r.iteracionParcial?"true":"false")<<",\"capturas\":"<<numero<<",\"movimientos_ruta\":"<<r.movimientosRuta<<",\"movimientos_kp\":"<<r.movimientosItems<<",\"movimientos_3opt\":"<<r.movimientosTresopt<<"}";
    return 0;
}catch(const exception &e){cerr<<e.what()<<'\n';return 1;}}
