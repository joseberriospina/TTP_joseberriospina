
struct TareasFinitas{
    bool habilitada=true,prospectiva=false;double derechoBase=0,instanteBase=0;
    bool activa=false;long long completas=0,censuradas=0;double gastado=0,mayor=0;
    string muestreo="prefijo",controlAncho="fijo";int rutasMax=2,regionesMax=1,anchoActivo=1;
    int disponibles=0,seleccionadas=0,globalesDisponibles=0,globalesElegidas=0;
    int previstasPool=0,previstasRegion=0;MedidasAux antes;chrono::steady_clock::time_point reloj;
    double ordinario=0,despuesPool=0,despuesRegional=0,costoRegionalAntes=0,costoRegional=0;
    unsigned long long firmaPool=0;
    string banco="prefijo";mt19937 azarBanco{1};
    array<double,4> ganancias{},costesReg{},costesTot{};array<int,4> vistos{};
    ofstream registro;
    int cupo_pool(int n)const{return min(rutasMax,n);}
    int cupo_region(int n)const{return min(anchoActivo,n);}
    vector<RegistroCandidato> banco_regional(const vector<RegistroCandidato>&r){
        auto x=r;
        if(banco=="diverso"&&x.size()>4){
            vector<RegistroCandidato> resto(x.begin()+2,x.end());shuffle(resto.begin(),resto.end(),azarBanco);
            x.resize(2);x.push_back(resto[0]);x.push_back(resto[1]);
        }else x.resize(min((int)x.size(),4));
        return x;
    }
    void observar_prefijo(int hechas,double valor,double cr,double ct,bool completa){
        if(!completa)return;
        for(int k=1;k<=3;k++)if(min(1<<(k-1),disponibles)==hechas){
            vistos[k]=1;ganancias[k]=max(0.,valor-despuesPool);costesReg[k]=max(.000001,cr);costesTot[k]=max(.000001,ct);
        }
    }
    void seleccionar(vector<RegistroCandidato>&r,mt19937&azar){
        (void)azar;disponibles=(int)r.size();globalesDisponibles=0;
        for(const auto&x:r)globalesDisponibles+=x.origenMuestra.rfind("global",0)==0;
        r.resize(cupo_pool((int)r.size()));seleccionadas=(int)r.size();globalesElegidas=0;
        firmaPool=1469598103934665603ULL;
        for(const auto&x:r){
            globalesElegidas+=x.origenMuestra.rfind("global",0)==0;
            for(int v:{x.inicio,x.medio,x.fin,x.patron}){firmaPool^=(unsigned long long)v;firmaPool*=1099511628211ULL;}
        }
    }
    void configurar(const fs::path&out,const fs::path&cfg,unsigned sem){
        azarBanco.seed(sem^0x7cd41b39U);
        ifstream f(cfg);string k,v;if(!f)throw runtime_error("Configuracion regional ausente");
        while(f>>k>>v){
            if(k=="banco_regional")banco=v;
            else if(k=="tarea_muestreo")muestreo=v;else if(k=="tarea_rutas")rutasMax=stoi(v);
            else if(k=="tarea_regiones")regionesMax=stoi(v);else if(k=="control_ancho")controlAncho=v;
        }
        if(muestreo!="prefijo"||(rutasMax!=0&&rutasMax!=2)||
           (regionesMax!=0&&regionesMax!=1&&regionesMax!=2&&regionesMax!=4)||
           (controlAncho!="fijo"&&controlAncho!="agente"))throw runtime_error("Perfil regional invalido");
        if(controlAncho=="agente"&&(rutasMax!=2||(supervisor.politica!="q"&&supervisor.politica!="frecuencias"&&supervisor.politica!="regla"&&supervisor.politica!="ciclo")))throw runtime_error("Agente sin Pool comun");
        if(controlAncho=="fijo"&&supervisor.politica!="mix")throw runtime_error("Control fijo invalido");
        if(banco!="prefijo"&&banco!="diverso")throw runtime_error("Banco invalido");
        registro.open(out/"tareas.csv");registro<<setprecision(17)<<"decision,iteracion,inicio,fin,accion,completa,censurada,ganancia,costo_recompensa,costo_contabilizado,gastado,pool_rutas,pool_completas,regional_rutas,regional_completas,regional_eval,actualizo,pool_previstas,regional_previstas,disponibles,seleccionadas,globales_disponibles,globales_elegidas,ancho,ordinario,despues_pool,despues_regional,ganancia_pool,costo_regional,firma_pool,v1,g1,cr1,ct1,v2,g2,cr2,ct2,v4,g4,cr4,ct4\n";
    }
    void preparar(){
        if(activa)throw runtime_error("Tarea cruza iteracion");
        coord.politica="continua";cartera.regionalActivo=true;
    }
    double derecho(double t)const{return prospectiva?derechoBase+supervisor.cuota*(t-instanteBase):supervisor.cuota*t;}
    void intervenir(double t,double cuota){
        if(activa||supervisor.activa||cuota<0||cuota>.2)throw runtime_error("Intervencion fuera de frontera completa");
        if(cuota==0){habilitada=false;return;}
        if(cuota==supervisor.cuota)return;
        double previo=derecho(t);derechoBase=previo;instanteBase=t;prospectiva=true;supervisor.cuota=cuota;
        if(derecho(t)!=previo)throw runtime_error("Intervencion inventa credito");
    }
    bool admitir(double t)const{return habilitada&&!activa&&gastado<derecho(t)&&derecho(t)-gastado>=supervisor.minimo;}
    void iniciar(double t,double mejor,long long it,int rutas){
        if(activa||!admitir(t))throw runtime_error("Admision incorrecta");
        reloj=chrono::steady_clock::now();antes=tomar_medidas();supervisor.tareaCensurada=false;
        supervisor.elegir(t,mejor,it);activa=true;
        anchoActivo=controlAncho=="agente"?(1<<(supervisor.accion-1)):regionesMax;
        coord.politica=rutasMax?"continua":"base";cartera.regionalActivo=anchoActivo>0;
        previstasPool=cupo_pool(rutas);previstasRegion=cupo_region(rutas);
        ordinario=despuesPool=despuesRegional=costoRegionalAntes=costoRegional=0;
        ganancias.fill(0);costesReg.fill(0);costesTot.fill(0);vistos.fill(0);
        supervisor.prefGan.fill(0);supervisor.prefCosto.fill(0);supervisor.prefVisto.fill(0);
    }
    void cerrar(double t,long long it,bool limite){
        if(!activa)return;auto despues=tomar_medidas();
        bool termino=despues.poolRutas-antes.poolRutas==previstasPool
            &&despues.poolCompletas-antes.poolCompletas==previstasPool
            &&despues.regRutas-antes.regRutas==previstasRegion
            &&despues.regCompletas-antes.regCompletas==previstasRegion;
        if(!termino&&!limite)throw runtime_error("Tarea parcial sin final global");
        supervisor.tareaCensurada=!termino;
        supervisor.prefGan=ganancias;supervisor.prefVisto=vistos;
        supervisor.prefCosto=supervisor.denominador=="regional"?costesReg:costesTot;
        int elegido=controlAncho=="agente"?supervisor.accion:(anchoActivo==1?1:anchoActivo==2?2:3);
        supervisor.costo=supervisor.denominador=="regional"?max(.000001,costoRegional):
            max(.000001,chrono::duration<double>(chrono::steady_clock::now()-reloj).count());
        if(termino&&anchoActivo>0)supervisor.costo=max(.000001,supervisor.prefCosto[elegido]);
        double g=supervisor.ganancia,coste=supervisor.costo;long long decision=supervisor.decisiones;int a=supervisor.accion;
        supervisor.cerrar(t,it,!termino);
        double fisico=chrono::duration<double>(chrono::steady_clock::now()-reloj).count();
        gastado+=fisico;mayor=max(mayor,fisico);completas+=termino;censuradas+=!termino;
        if(registro)registro<<decision<<','<<it<<','<<supervisor.inicio<<','<<t<<','<<a<<','<<termino<<','<<!termino<<','<<g<<','<<coste<<','<<fisico<<','<<gastado<<','
            <<despues.poolRutas-antes.poolRutas<<','<<despues.poolCompletas-antes.poolCompletas<<','
            <<despues.regRutas-antes.regRutas<<','<<despues.regCompletas-antes.regCompletas<<','<<despues.regEval-antes.regEval<<','<<supervisor.actualizo<<','
            <<previstasPool<<','<<previstasRegion<<','<<disponibles<<','<<seleccionadas<<','<<globalesDisponibles<<','<<globalesElegidas<<','<<anchoActivo<<','
            <<ordinario<<','<<despuesPool<<','<<despuesRegional<<','<<max(0.,despuesPool-ordinario)<<','<<costoRegional<<','<<firmaPool;
        if(registro){for(int k=1;k<=3;k++)registro<<','<<vistos[k]<<','<<ganancias[k]<<','<<costesReg[k]<<','<<costesTot[k];registro<<'\n';}
        activa=false;
    }
};
static TareasFinitas tareas;

static void probar_regional(){
    vector<RegistroCandidato> base(64);
    for(int k=0;k<64;k++){base[k].inicio=k;base[k].medio=k+1;base[k].fin=k+2;base[k].patron=k%7;}
    for(int sem=1;sem<=1000;sem++){
        vector<int> patron;mt19937 estado;
        for(int ancho:{1,2,4}){
            TareasFinitas t;t.anchoActivo=ancho;
            mt19937 azar(sem),copia=azar;auto region=t.banco_regional(base);auto pool=base;t.seleccionar(pool,azar);
            if(azar!=copia||region.size()!=4||pool.size()!=2)throw runtime_error("Bancos mezclados");
            shuffle(pool.begin(),pool.end(),azar);vector<int> ids;for(auto&x:pool)ids.push_back(x.inicio);
            if(ancho==1){patron=ids;estado=azar;auto legado=base;legado.resize(2);mt19937 viejo(sem);shuffle(legado.begin(),legado.end(),viejo);
                if(legado[0].inicio!=pool[0].inicio||legado[1].inicio!=pool[1].inicio||viejo!=azar)throw runtime_error("R1 altera Pool legado");}
            else if(ids!=patron||azar!=estado)throw runtime_error("Ancho regional altera Pool oRNG");
        }
    }
    TareasFinitas deuda;supervisor.cuota=.1;supervisor.minimo=.05;deuda.gastado=.2;
    if(deuda.admitir(2.49)||!deuda.admitir(2.51))throw runtime_error("Admision sin reserva");
    supervisor=SupervisorCartera();supervisor.politica="q";supervisor.congelar=1e99;
    supervisor.elegir(1,0,0);auto q=supervisor.q;auto visitas=supervisor.visitas;
    TareasFinitas corte;corte.activa=true;corte.antes=tomar_medidas();corte.previstasPool=1;
    corte.reloj=chrono::steady_clock::now()-chrono::milliseconds(1);corte.cerrar(1.01,1,true);
    if(!corte.censuradas||corte.activa||supervisor.q!=q||supervisor.visitas!=visitas||supervisor.actualizaciones)throw runtime_error("Censura aprende");
    supervisor=SupervisorCartera();
}

static void probar_prefijos(){
    TareasFinitas t;t.disponibles=8;t.despuesPool=100;
    t.observar_prefijo(1,105,.01,.02,true);t.observar_prefijo(2,110,.02,.03,true);t.observar_prefijo(4,112,.04,.05,true);
    if(t.vistos!=array<int,4>{0,1,1,1}||t.ganancias!=array<double,4>{0,5,10,12})throw runtime_error("Prefijos no registrados");
    SupervisorCartera s;s.politica="q";s.feedback="compartido";s.escala=10;s.congelar=1e99;
    s.elegir(1,0,0);s.accion=3;s.ganancia=12;s.costo=.04;s.prefGan=t.ganancias;s.prefCosto=t.costesReg;s.prefVisto=t.vistos;s.cerrar(1.1,1,false);
    if(s.actualizaciones!=3||abs(s.q[0][1]-.1/3)>1e-12||abs(s.q[0][2]-.1/3)>1e-12||abs(s.q[0][3]-.03/1.3)>1e-12)throw runtime_error("Credito compartido incorrecto");
    auto q=s.q;auto n=s.visitas;s.elegir(2,0,1);s.tareaCensurada=true;s.cerrar(2.1,2,true);
    if(s.q!=q||s.visitas!=n||s.actualizaciones!=3)throw runtime_error("Censura comparte informacion");
    SupervisorCartera fijo;fijo.politica="mix";fijo.feedback="compartido";fijo.elegir(1,0,0);fijo.prefGan=t.ganancias;fijo.prefCosto=t.costesReg;fijo.prefVisto=t.vistos;fijo.costo=.04;fijo.cerrar(1.1,1,false);
    if(fijo.actualizaciones||fijo.q!=array<array<double,4>,3>{})throw runtime_error("Observacion altera aprendizaje fijo");
    TareasFinitas saturado;saturado.disponibles=1;saturado.despuesPool=0;saturado.observar_prefijo(1,4,.01,.02,true);
    if(saturado.vistos!=array<int,4>{0,1,1,1})throw runtime_error("Saturacion sin equivalencia");
}
