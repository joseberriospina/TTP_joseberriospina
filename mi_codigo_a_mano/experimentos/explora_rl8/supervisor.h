#include "medidas.h"
struct SupervisorCartera{
    string politica="fija",cobertura="actual",credito="tasa";mt19937 azar{1},azarPropuestas{1};
    array<array<double,4>,3> q{};array<array<int,4>,3> visitas{};
    double alfa=.1,epsilon=.2,intervalo=2,escala=1,cuota=.05,rafaga=.05,cada=0,congelar=1e99;
    double inicio=0,ganancia=0,costo=0,costoPropio=0,costoPreparar=0,ultimoAux=-1e99,mayorAux=0;
    double uGreedy=0,uAzar=0,uEpsilon=0;int estado=0,observado=0,accion=0,sinAprender=0;
    long long iterInicio=0,decisiones=0,actualizaciones=0,influencias=0,activaciones=0;
    bool activa=false,explora=false,calentamiento=false,contextual=false,actualizo=false;
    array<double,4> qDecision{};array<int,4> nDecision{};ofstream registro,atribucion;
    bool tareaCensurada=false;
    string feedback="elegido",denominador="regional";
    array<double,4> prefGan{},prefCosto{};array<int,4> prefVisto{};
    bool detalle=true;ofstream recursos,porAccion;double minimo=0;
    array<ResumenAccion,4> trabajo;
    bool credito_listo(double t,double gastado)const{
        return gastado<cuota*t && (minimo==0 || cuota*t-gastado>=minimo);
    }
    void registrar_trabajo(const MedidasAux&antes,double credito,double resto,double prep){trabajo[accion].sumar(antes,tomar_medidas(),credito,resto,prep);}
    void guardar_trabajo(){
        if(!porAccion)return;const auto&r=trabajo[accion];const auto&m=r.m;
        porAccion<<setprecision(17)<<decisiones<<','<<accion<<','<<r.activaciones<<','<<r.credito<<','<<r.paraRegion<<','
            <<m.poolRutas<<','<<m.poolEval<<','<<m.poolCompletas<<','<<m.regRutas<<','<<m.regEval<<','
            <<m.regCompletas<<','<<m.regPrevistas<<','<<m.regSinPuntaje<<','<<m.poolCosto<<','<<m.regCosto<<','<<m.preparar<<'\n';
    }
    long long auxSinRegion=0,regSinEval=0;double creditoSuma=0,creditoMin=1e99,creditoMax=0;
    void guardar_recursos(double t){
        guardar_trabajo();
        if(recursos)recursos<<setprecision(17)<<decisiones<<','<<t<<','<<accion<<','<<ganancia<<','<<costo<<','
            <<activaciones<<','<<creditoSuma<<','<<(activaciones?creditoMin:0)<<','<<creditoMax<<','<<auxSinRegion<<','
            <<cartera.activaciones<<','<<regSinEval<<','<<cartera.rutas<<','<<cartera.evaluaciones<<','<<cartera.admisibles<<','
            <<cartera.ventajas<<','<<cartera.aplicados<<','<<coord.propuestas<<','<<coord.factibles<<','<<coord.admisibles<<','
            <<coord.costo<<','<<cartera.costo<<','<<costoPreparar<<'\n';
    }
    double w1=1,w2=1,w3=1,w1t=1,w2t=1,w3t=1,cambio=1e99,prior1=0,prior2=0,prior3=0;
    double creditoAcumulado=0,costoAcumulado=0;
    int frecuencia(double t,double u)const{
        double a=t<cambio?w1:w1t,b=t<cambio?w2:w2t,c=t<cambio?w3:w3t;
        double x=u*(a+b+c);return x<a?1:x<a+b?2:3;
    }
    bool aprende()const{return politica=="q"||politica=="ucb";}
    int observar(double t,double mejor)const{double h=max(0.,t-mejor);return h<2?0:h<10?1:2;}
    int greedy(int s,double u)const{
        double mx=max(q[s][1],max(q[s][2],q[s][3]));vector<int> a;
        for(int k=1;k<=3;k++)if(q[s][k]==mx)a.push_back(k);
        return a[min((int)a.size()-1,(int)(u*a.size()))];
    }
    void configurar(const string&p,unsigned sem,double z,const fs::path&config){
        politica=p;azar.seed(sem^0x91a67d43U);azarPropuestas.seed(sem^0xe2ac7481U);escala=max(1.,.001*abs(z));
        ifstream f(config);string k,v;if(!f)throw runtime_error("Falta configuracion de cuota");
        while(f>>k>>v){
            if(k=="feedback")feedback=v;else if(k=="denominador")denominador=v;
            else if(k=="banco_regional"){}
            else if(k=="tarea_politica")politica=v;
            else if(k=="tarea_muestreo"||k=="tarea_rutas"||k=="tarea_regiones"||k=="control_ancho"){}
            else if(k=="cuota")cuota=stod(v);else if(k=="rafaga")rafaga=stod(v);else if(k=="cada")cada=stod(v);
            else if(k=="intervalo")intervalo=stod(v);else if(k=="contextual")contextual=stoi(v);
            else if(k=="congelar")congelar=stod(v);else if(k=="cobertura")cobertura=v;else if(k=="credito")credito=v;
            else if(k=="minimo")minimo=stod(v);else if(k=="detalle")detalle=stoi(v);
            else if(k=="w1")w1=stod(v);else if(k=="w2")w2=stod(v);else if(k=="w3")w3=stod(v);
            else if(k=="w1t")w1t=stod(v);else if(k=="w2t")w2t=stod(v);else if(k=="w3t")w3t=stod(v);
            else if(k=="cambio")cambio=stod(v);
            else if(k=="prior1")prior1=stod(v);else if(k=="prior2")prior2=stod(v);else if(k=="prior3")prior3=stod(v);else throw runtime_error("Parametro de cuota desconocido");
        }
        if(!(cuota>0&&cuota<=.2&&rafaga>0&&rafaga<=.2&&cada>=0&&intervalo>0&&congelar>=0))throw runtime_error("Rango de cuota invalido");
        if(!(minimo>=0&&minimo<=rafaga))throw runtime_error("Reserva de credito invalida");
        for(double x:{w1,w2,w3,w1t,w2t,w3t,prior1,prior2,prior3,cambio})if(!isfinite(x)||x<0)throw runtime_error("Valor de experiencia invalido");
        if(w1+w2+w3<=0||w1t+w2t+w3t<=0||max(prior1,max(prior2,prior3))>1)throw runtime_error("Distribucion o prior invalidos");
        for(auto& fila:q)fila={0,prior1,prior2,prior3};
        if(cobertura!="actual"&&cobertura!="corta"&&cobertura!="estratos")throw runtime_error("Cobertura invalida");
        if(credito!="tasa"&&credito!="ganancia")throw runtime_error("Credito invalido");
        if((feedback!="elegido"&&feedback!="compartido")||(denominador!="regional"&&denominador!="total"))throw runtime_error("Credito de prefijos invalido");
    }
    void elegir(double t,double mejor,long long it){
        inicio=t;iterInicio=it;observado=observar(t,mejor);estado=contextual?observado:0;ganancia=costo=0;activa=true;
        uGreedy=uniform_real_distribution<double>(0,1)(azar);uAzar=uniform_real_distribution<double>(0,1)(azar);uEpsilon=uniform_real_distribution<double>(0,1)(azar);
        sinAprender=1+min(2,(int)(uGreedy*3));explora=false;calentamiento=false;
        qDecision=q[estado];nDecision=visitas[estado];
        if(politica=="fija")accion=0;else if(politica=="pool")accion=1;else if(politica=="region")accion=2;
        else if(politica=="frecuencias")accion=frecuencia(t,uAzar);
        else if(politica=="mix")accion=3;else if(politica=="regla")accion=observado<2?1:3;
        else if(politica=="ciclo")accion=1+(int)(decisiones%3);
        else{
            vector<int> pendientes;for(int k=1;k<=3;k++)if(!visitas[estado][k])pendientes.push_back(k);
            calentamiento=!pendientes.empty();
            if(calentamiento)accion=pendientes[min((int)pendientes.size()-1,(int)(uAzar*pendientes.size()))];
            else if(politica=="azar")accion=1+min(2,(int)(uAzar*3));
            else if(politica=="ucb"){
                double total=visitas[estado][1]+visitas[estado][2]+visitas[estado][3],mx=-1e99;vector<int> as;
                for(int k=1;k<=3;k++){
                    double valor=q[estado][k]+.25*sqrt(log(total+1)/visitas[estado][k]);
                    if(valor>mx){mx=valor;as={k};}else if(valor==mx)as.push_back(k);
                }
                accion=as[min((int)as.size()-1,(int)(uGreedy*as.size()))];
            }else{
                explora=uEpsilon<epsilon;accion=explora?1+min(2,(int)(uAzar*3)):greedy(estado,uGreedy);
            }
            if(aprende()&&!calentamiento&&!explora&&accion!=sinAprender)influencias++;
        }
        coord.politica=(accion&1)?"continua":"base";cartera.regionalActivo=accion&2;decisiones++;
    }
    void cerrar(double t,long long it,bool terminal){
        if(!activa)return;
        creditoAcumulado+=ganancia;costoAcumulado+=costo;
        guardar_recursos(t);
        double d=t-inicio;if(d<=0)throw runtime_error("Intervalo no positivo");
        double x=ganancia/escala;
        if(credito=="tasa")x*=.01/max(.000001,costo);
        double r=x/(1+x),antes=q[estado][accion];actualizo=aprende()&&inicio<congelar&&!tareaCensurada;
        if(actualizo){
            for(int k=1;k<=3;k++)if((feedback=="compartido"&&prefVisto[k])||(feedback=="elegido"&&k==accion)){
                double valor=r;
                if(feedback=="compartido"){
                    double xk=prefGan[k]/escala*.01/max(.000001,prefCosto[k]);valor=xk/(1+xk);
                }
                double paso=politica=="ucb"?1./(visitas[estado][k]+1):alfa;
                q[estado][k]+=paso*(valor-q[estado][k]);actualizaciones++;
            }
        }
        if(!tareaCensurada)visitas[estado][accion]++;
        if(registro){
            registro<<setprecision(17)<<decisiones<<','<<inicio<<','<<t<<','<<iterInicio<<','<<it<<','<<estado<<','<<accion<<','
                <<calentamiento<<','<<explora<<','<<uGreedy<<','<<uAzar<<','<<uEpsilon<<','<<sinAprender<<','
                <<(aprende()&&!calentamiento&&!explora&&accion!=sinAprender)<<','<<ganancia<<','<<costo<<','<<d<<','<<r<<','<<antes<<','<<q[estado][accion]<<','<<terminal;
            for(double v:qDecision)registro<<','<<v;
            for(int n:nDecision)registro<<','<<n;
            registro<<','<<observado<<','<<actualizo<<'\n';
        }
        activa=false;
    }
    void antes(double t,double mejor,long long it){
        auto reloj=chrono::steady_clock::now();if(activa&&t-inicio>=intervalo)cerrar(t,it,false);if(!activa)elegir(t,mejor,it);
        costoPropio+=chrono::duration<double>(chrono::steady_clock::now()-reloj).count();
    }
    void terminar(double t,long long it){auto reloj=chrono::steady_clock::now();cerrar(t,it,true);costoPropio+=chrono::duration<double>(chrono::steady_clock::now()-reloj).count();}
};
static SupervisorCartera supervisor;
static void probar_supervisor(){
    SupervisorCartera reserva;reserva.minimo=.05;reserva.cuota=.05;
    if(reserva.credito_listo(0,0)||reserva.credito_listo(.25,0)||!reserva.credito_listo(1,0)||reserva.credito_listo(1,.001))throw runtime_error("Admision por reserva incorrecta");
    reserva.minimo=0;if(!reserva.credito_listo(.25,0)||reserva.credito_listo(1,.05))throw runtime_error("Admision anterior alterada");
    SupervisorCartera s;s.politica="q";s.escala=10;s.credito="ganancia";s.epsilon=0;
    for(auto&v:s.visitas)v.fill(1);
    s.elegir(0,0,0);s.accion=3;s.ganancia=10;s.costo=.01;s.cerrar(2,1,true);
    if(abs(s.q[0][3]-.05)>1e-14||s.greedy(0,.01)!=3||s.actualizaciones!=1)throw runtime_error("Influencia de Q incorrecta");
    s.congelar=0;s.elegir(2,0,1);s.ganancia=100;s.cerrar(4,2,true);
    if(s.actualizaciones!=1||s.q[0][3]!=.05)throw runtime_error("Congelacion incorrecta");
    SupervisorCartera u;u.politica="ucb";u.escala=10;u.credito="tasa";u.elegir(0,0,0);u.ganancia=10;u.costo=.01;
    int a=u.accion;u.cerrar(2,1,true);if(abs(u.q[0][a]-.5)>1e-14)throw runtime_error("UCB o tasa incorrecta");
}
