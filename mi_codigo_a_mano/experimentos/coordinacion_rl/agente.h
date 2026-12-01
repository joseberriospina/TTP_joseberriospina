#include <array>
#include <numeric>

using RasgosCoord=array<double,13>;
static double normalizar_coord(double diferencia,double escala){
    return diferencia/(escala+abs(diferencia));
}
struct AgenteCoord{
    string politica="base";
    mt19937 azar{1};
    RasgosCoord pesos{};
    ofstream eventos,pares,aprendizaje,pruebaPool;
    double escala=1,presupuesto=600,espera=10,costo=0;
    long long oportunidades=0,actualizaciones=0,exploraciones=0,influencias=0;
    long long propuestas=0,mascaras=0,factibles=0,admisibles=0,ventajas=0;
    double sumaMargen=0;
    int ultimoElegido=-1;
    bool habilitado()const{return politica!="base";}
    double q(const RasgosCoord&x)const{
        double v=0;for(size_t k=0;k<x.size();k++)v+=pesos[k]*x[k];return v;
    }
    void aprender(const RasgosCoord&x,double r){
        double norma=1,anterior=q(x);for(double f:x)norma+=f*f;
        for(size_t k=0;k<x.size();k++)pesos[k]+=.1*(r-anterior)*x[k]/norma;
        for(double v:pesos)if(!isfinite(v)||abs(v)>1e6)throw runtime_error("Aprendizaje no finito");
        actualizaciones++;
    }
    int elegir(const array<RasgosCoord,2>&x,int cuantos,bool &explora,int &sinAprender){
        int empate=uniform_int_distribution<int>(0,cuantos-1)(azar);sinAprender=empate;
        int greedy=empate;
        for(int k=0;k<cuantos;k++)if(q(x[k])>q(x[greedy]))greedy=k;
        explora=uniform_real_distribution<double>(0,1)(azar)<.2;
        int sorteado=uniform_int_distribution<int>(0,cuantos-1)(azar);
        if(politica=="azar")return sorteado;
        if(politica=="congelada")return explora?sorteado:empate;
        if(politica=="q"){
            if(explora)exploraciones++;
            else if(greedy!=empate)influencias++;
            return explora?sorteado:greedy;
        }
        if(politica=="probe1")return 0;
        if(politica=="probe2")return cuantos==2?1:0;
        return 0;
    }
};
static AgenteCoord coord;

static RasgosCoord rasgos_coord(const RegistroCandidato&r,const Evaluacion&a,
    const ResultadoTabu&h,int n,long long capacidad,double t,double escala,double presupuesto){
    RasgosCoord x{};x[0]=1;
    x[1]=normalizar_coord(r.valor.gananciaNeta-a.gananciaNeta,escala);
    x[2]=normalizar_coord(h.evaluacion.gananciaNeta-a.gananciaNeta,escala);
    x[3]=double(r.fin-r.inicio+1)/n;x[4]=double(r.medio-r.inicio)/max(1,r.fin-r.inicio);
    x[5]=double(a.peso)/capacidad;x[6]=tanh(max(0.,t-h.segundosMejor)/10.);
    x[7]=min(1.,max(0.,t)/presupuesto);
    for(int k=0;k<4;k++)x[8+k]=r.patron==k?1:0;
    x[12]=r.tabu?1:0;return x;
}
