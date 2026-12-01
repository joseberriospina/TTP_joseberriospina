#include "reloj_qpc.h"
#define main main_fija_original
#include "../../fija.cpp"
#undef main
#include "nucleo_cuota.cpp"

static void firma_core(const EstadoCheckpointTS&e,const fs::path&p){
    ofstream f(p,ios::binary);checkpoint_io::Escritura w{f};
    w(e.actual,e.valorActual,e.resultado.mejor,e.resultado.evaluacion,e.memoria,
      e.azar,e.azarDesempates,e.azarCiudades,e.azarTresopt,e.azarCoordinacion,e.frecuencias,
      e.distancias,e.vecinos,e.vecinosTresoptAdicionales,e.vecinosOcasionales,
      e.largoRutaActivo,e.largoItemsActivo,e.resultado.iteraciones);
}
int main(int argc,char**argv){try{
#include "autopruebas_main.inc"
#include "pruebas_liberacion.inc"
    if(argc==3 && string(argv[1])=="inspeccionar_selector"){
        auto e=leer_completo(argv[2]);
        const string bytes=bytes_completos(e);
        const auto q=selector.q;
        const auto azar=selector.azar;
        const auto pendiente=selector.pendiente;
        selector.azar.discard(4);selector.q[0][0]+=1;
        leer_completo_bytes(bytes);
        if(selector.q!=q||selector.azar!=azar||selector.pendiente!=pendiente)
            throw runtime_error("SelectorB8 restauracion incompleta");
        cout<<"{\"modo\":"<<comillas(selector.modo)<<",\"decisiones\":"<<selector.decisiones
            <<",\"actualizaciones\":"<<selector.actualizaciones<<",\"pendiente\":"<<pendiente<<"}";
        return 0;
    }
#include "autoprueba_impulsos.inc"
    if(argc==2 && string(argv[1])=="autoprueba"){probar_supervisor();probar_regional();probar_prefijos();
        tareas.gastado=.37;supervisor.cuota=.2;supervisor.minimo=.05;
        tareas.intervenir(2,.05);
        if(abs(tareas.derecho(2)-.4)>1e-12||abs(tareas.derecho(4)-.5)>1e-12||!tareas.admitir(2.41))throw runtime_error("Credito prospectivo invalido");
        tareas.intervenir(4,.1);
        if(abs(tareas.derecho(5)-.6)>1e-12)throw runtime_error("Segundo cambio inventa deuda");
        tareas.intervenir(5,0);if(tareas.admitir(10000))throw runtime_error("Desactivacion ineficaz");
        cout<<"Autoprueba tareas correcta\n";return 0;}
    if(argc==2&&string(argv[1])=="autoprueba_objetos"){probar_objetos();return 0;}
    if(argc==5&&string(argv[1])=="fisica_objetos"){
        auto i=leer_instancia(argv[2]);auto s=leer_solucion(i,argv[3]);fs::path out=argv[4];fs::create_directories(out);
        auto b=evaluar_solucion(i,s);objetosRL.configurar("rl",811,i.items.size(),b.gananciaNeta);objetosRL.abrir(out);
        mt19937 rng(811);auto propuestas=muestrear_mochila_aprendida(i,s,b.peso,32,32,rng,chrono::steady_clock::time_point::max(),false);
        guardar(out/"actual.txt",i,s);ofstream ev(out/"eventos.json");ev<<setprecision(17)<<'[';int k=0;
        for(int id:objetosRL.ids){auto t=s;t.seleccionados[id]=!t.seleccionados[id];auto v=evaluar_solucion(i,t);guardar(out/("candidato_"+to_string(k)+".txt"),i,t);objetosRL.observar(id,s.seleccionados[id],v.gananciaNeta-b.gananciaNeta);if(k)ev<<',';ev<<"{\"indice\":"<<k<<",\"id\":"<<id<<",\"delta\":"<<v.gananciaNeta-b.gananciaNeta<<'}';k++;}
        ev<<']';objetosRL.resumen(out);if(k!=4)throw runtime_error("Sin cuatro propuestas fisicas");return 0;
    }
    const bool congelado=argc==19 && string(argv[18])=="--congelar-valoraciones";
    if(argc!=18 && !congelado)throw runtime_error("Contrato SelectorB8 incorrecto");
    if(congelado && (string(argv[1])!="padre" || string(argv[8])!="-" ||
                     string(argv[9])!="0" || string(argv[12])!="0" ||
                     (string(argv[17])!="avance_residual" && string(argv[17])!="inversion_mochila")))
        throw runtime_error("SelectorB8 congelado solo admite una corrida completa desde la inicial");
    selector.congelarValoraciones=congelado;
    string modo=argv[1];Instancia i=leer_instancia(argv[2]);fs::path out=argv[4];
    if(fs::exists(out))throw runtime_error("Salida existente");fs::create_directories(out);ttp_clock::salida(out.string());
    unsigned sem=stoul(argv[5]);double segundos=stod(argv[6]);long long it=stoll(argv[11]);
    bool rama=modo=="rama"||modo=="reanudar";
    if(!rama&&modo!="padre"&&modo!="ensayo"&&modo!="cortar"&&modo!="prueba_evento")throw runtime_error("Modo desconocido");
    ParametrosTabu p;Solucion inicial;EstadoCheckpointTS entrada;double base=0;long long iterBase=0;
    if(rama){entrada=leer_completo(argv[3]);p=entrada.parametros;inicial=entrada.actual;
        base=entrada.segundos;iterBase=entrada.resultado.iteraciones;
        if(sem!=p.semilla)throw runtime_error("Semilla de captura diferente");
    }else{
        inicial=leer_solucion(i,argv[3]);p=parametros_base(i,sem);
        auto v=evaluar_solucion(i,inicial);objetosRL.configurar(argv[14],sem,i.items.size(),v.gananciaNeta);censoD20.configurar(argv[13],sem,v.gananciaNeta);supervisor.configurar(modo=="ensayo"||modo=="cortar"?"fija":"q",sem,v.gananciaNeta,argv[7]);
        coord.politica="base";coord.espera=0;coord.azar.seed(sem^0x4162c935U);coord.escala=max(1.,abs(v.gananciaNeta)*.001);coord.presupuesto=segundos;
        cartera.politica="q";cartera.azar.seed(sem^0x684bc731U);
    }
    
    if(supervisor.politica!="q"&&supervisor.politica!="mix"&&supervisor.politica!="region"&&supervisor.politica!="frecuencias"&&supervisor.politica!="regla"&&supervisor.politica!="ciclo")throw runtime_error("Politica de tareas invalida");
    if(rama){
        string recibido=bytes_completos(entrada);
        tareas.configurar(out,argv[7],sem);
        entrada=leer_completo_bytes(recibido);
        if(bytes_completos(entrada)!=recibido)throw runtime_error("Abrir registros altera captura");
        guardar_completo(entrada,out/"captura_recibida.bin");
        int futuro=stoi(argv[9]);if(futuro<0||futuro>1)throw runtime_error("Futuro desconocido");
        if(futuro){
            for(auto*g:{&entrada.azar,&entrada.azarDesempates,&entrada.azarCiudades,&entrada.azarTresopt,&entrada.azarCoordinacion,
                        &supervisor.azar,&supervisor.azarPropuestas,&coord.azar,&cartera.azar,&tareas.azarBanco})g->discard(257);
        }
        guardar_completo(entrada,out/"antes_cuota.bin");
        double nueva=stod(argv[10]);if(nueva>=0)tareas.intervenir(base,nueva);
        guardar_completo(entrada,out/"inicio_rama.bin");
    }else tareas.configurar(out,argv[7],sem);
    if(rama && censoD20.politica!=argv[13])throw runtime_error("Politica censo de captura distinta");
    if(rama){PerfilRL requested;requested.cargar(argv[15]);if(requested.json()!=libera.apr.cfg.json()||stoul(argv[16])!=libera.offset)throw runtime_error("AprendizRL captura y perfil incompatibles");}
    if(rama && objetosRL.modo!=argv[14])throw runtime_error("Modo objeto de captura distinto");
    if(p.relojTabu!="global" || p.largoListaRuta!=10 || p.largoListaItems!=10)throw runtime_error("Censo exige FIFOglobal10/10");
    double gastoBase=tareas.gastado,derechoInicio=tareas.derecho(base);
    auto visitasBase=supervisor.visitas;long long tareasBase=tareas.completas,censBase=tareas.censuradas;
    p.segundos=it?0:segundos;p.maxIteraciones=it?iterBase+it:0;
    auto vi=evaluar_solucion(i,inicial),mi=rama?entrada.resultado.evaluacion:vi;
    if(!rama)libera.configurar(argv[15],sem,vi.gananciaNeta,stoul(argv[16]));
    libera.abrir(out);
    selector.abrir(argv[17],sem,vi.gananciaNeta,out,rama);
    guardar(out/"entrada_actual.txt",i,inicial);guardar(out/"entrada_mejor.txt",i,rama?entrada.resultado.mejor:inicial);
    diag.out=out;diag.instancia=&i;diag.base=base;diag.forzar=rama?0:stoi(argv[9]);diag.duracion=rama?30:stod(argv[10]);
    diag.capturaIter=stoll(argv[12]);diag.detener=modo=="cortar"||(rama&&string(argv[8])!="-");
    if(diag.forzar<0||diag.forzar>3||diag.duracion<=0)throw runtime_error("Intervencion invalida");
    string tiempos=argv[8];diag.eventos=tiempos=="evento";if(tiempos!="-"&&tiempos!="evento"){istringstream ss(tiempos);string s;while(getline(ss,s,','))diag.tiempos.push_back(stod(s));}
    if(modo=="prueba_evento"){
        EstadoCheckpointTS e;e.parametros=p;e.actual=inicial;e.valorActual=vi;e.resultado.mejor=inicial;e.resultado.evaluacion=vi;
        diag.eventos=diag.sintetica=true;e.segundos=1;
        string original=bytes_completos(e);diag.guardar(e);
        supervisor.activa=true;supervisor.accion=3;supervisor.decisiones=1;supervisor.inicio=1;
        supervisor.ganancia=7;supervisor.costo=.02;supervisor.azar.discard(17);e.segundos=3;
        e.resultado.iteracionParcial=true;diag.eventoTerminal=true;
        string antes=bytes_completos(e);diag.guardar(e);
        if(diag.siguiente!=1||bytes_completos(e)!=antes)throw runtime_error("Observer altera estado vivo");
        auto vieja=leer_completo(out/"captura_0/estado.bin");
        if(bytes_completos(vieja)!=original)throw runtime_error("Buffer no contiene el pasado exacto");
        ofstream(out/"prueba.json")<<"{\"prueba_sintetica\":true,\"padre_intacto\":true,\"pasado_exacto\":true}";
        return 0;
    }
    supervisor.registro.open(out/"decisiones.csv");supervisor.registro<<"indice,inicio,fin,iter_inicio,iter_fin,estado,accion,cobertura,explora,u_greedy,u_azar,u_epsilon,accion_sin_aprender,influencia,ganancia_extra,costo_extra,duracion,recompensa,q_antes,q_despues,terminal,q0,q1,q2,q3,n0,n1,n2,n3,observado,actualizo\n";
    cartera.eventos.open(out/"reparaciones.csv");cartera.eventos<<"iteracion,segundos,rutas,evaluaciones,z_previo_regional,z_ganador,costo_activacion,costo_acumulado,aplicado\n";
    trazaCenso.open(out/"censo.csv");trazaCenso<<"decision,iteracion,t,estado,accion,completo,examinados,k,delta_estimada,actual,historico,ganador_pre,ganador_post,candidata,tabu,aceptada,costo,recompensa,q0,q1,n0,n1,u_epsilon,u_azar,u_empate,sin_aprender,explora\n";
    trazaAplicadosCenso.open(out/"censo_aplicados.csv");trazaAplicadosCenso<<"iteracion,inicio,fin,actual_pre,historico_pre,actual_post,tabu,aspiracion,mem_ruta,mem_items\n";
    ofstream pro(out/"progreso.csv"),mej(out/"mejoras.csv"),mov(out/"coordinados.csv");
    objetosRL.abrir(out);
    auto qInicial=supervisor.q;long long decisionesBase=supervisor.decisiones;
    double costoBase=coord.costo+cartera.costo+supervisor.costoPreparar;
    EstadoCheckpointTS fin;ControlCheckpointTS control;control.salidaFinal=&fin;
    if(rama){control.reanudar=&entrada;control.iteracionesExtra=it;}
    control_checkpoint_tabu=&control;
    auto r=buscar_tabu(i,inicial,p,pro,nullptr,&mej,nullptr,nullptr,&mov);control_checkpoint_tabu=nullptr;
    if((!supervisor.aprende()||supervisor.congelar==0)&&(supervisor.q!=qInicial||supervisor.actualizaciones))throw runtime_error("Control sin aprendizaje cambia Q");
    libera.fin_iteracion();libera.cerrar(r.segundos,r.evaluacion.gananciaNeta,true);
    if(tareas.activa)throw runtime_error("Tarea sin cerrar");
    auto va=evaluar_solucion(i,fin.actual),vb=evaluar_solucion(i,r.mejor);
    if(!mismo_valor(va,fin.valorActual)||!mismo_valor(vb,r.evaluacion)||fin.largoRutaActivo!=10||fin.largoItemsActivo!=10)throw runtime_error("Resultado fisico inconsistente");
    if(r.avancesMemoriaRuta!=r.iteraciones||r.avancesMemoriaItems!=r.iteraciones)throw runtime_error("Memorias inconsistentes");
    guardar(out/"actual.txt",i,fin.actual);guardar(out/"mejor.txt",i,r.mejor);gecco(out/"gecco.txt",i,r.mejor);
    if(!r.iteracionParcial){
        guardar_completo(fin,out/"estado_final.bin");
        leer_completo(out/"estado_final.bin");
    }
    selector.cerrar(r.iteraciones,vb.gananciaNeta,va.gananciaNeta,true);
    selector.guardar_resumen(out);
    libera.resumen(out);
    objetosRL.resumen(out);
    firma_core(fin,out/"semantica.bin");ofstream(out/"generadores_finales.txt")<<azar_texto(fin);

    tareas.registro.flush();trazaCenso.flush();trazaAplicadosCenso.flush();
    {ofstream c(out/"censo_resumen.json");c<<setprecision(17)<<"{\"politica\":"<<comillas(censoD20.politica)<<",\"decisiones\":"<<censoD20.decisiones<<",\"actualizaciones\":"<<censoD20.actualizaciones<<",\"aplicados\":"<<censoAplicados<<",\"costo\":"<<censoD20.costo<<",\"cuota_compartida\":true,\"listas\":[10,10]}";}
    double local=diag.creditoLocal/supervisor.escala;local*=.01/max(.000001,diag.costoLocal);local=local/(1+local);
    ofstream f(out/"resultado.json");f<<setprecision(17)<<"{\"version\":\"cuota_estado60_1\",\"semilla\":"<<sem
       <<",\"modo\":"<<comillas(modo)<<",\"forzar\":"<<diag.forzar<<",\"base\":"<<base<<",\"iter_base\":"<<iterBase
       <<",\"z_inicial\":"<<vi.gananciaNeta<<",\"mejor_inicial\":"<<mi.gananciaNeta<<",\"z_actual\":"<<va.gananciaNeta<<",\"z_mejor\":"<<vb.gananciaNeta
       <<",\"segundos\":"<<r.segundos<<",\"iteraciones\":"<<r.iteraciones<<",\"decisiones_base\":"<<decisionesBase
       <<",\"decisiones\":"<<supervisor.decisiones<<",\"actualizaciones\":"<<supervisor.actualizaciones
       <<",\"observaciones\":"<<diag.observaciones<<",\"coste_observador\":"<<diag.costeObservador<<",\"capturas\":"<<diag.siguiente<<",\"pool_aplicados\":"<<r.movimientosCoordinados-cartera.aplicados<<",\"regional_aplicados\":"<<cartera.aplicados
       <<",\"costo_base\":"<<costoBase<<",\"costo_aux\":"<<coord.costo+cartera.costo+supervisor.costoPreparar<<",\"cuota\":"<<supervisor.cuota
       <<",\"escala\":"<<supervisor.escala<<",\"mayor_aux\":"<<supervisor.mayorAux
       <<",\"ganancia_local\":"<<diag.creditoLocal<<",\"costo_local\":"<<diag.costoLocal<<",\"recompensa_local\":"<<local
       <<",\"decision_primera\":"<<diag.decisionPrimera<<",\"inicio_forzado\":"<<diag.inicioReal<<",\"fin_forzado\":"<<diag.finForzado
       <<",\"duracion_forzada\":"<<diag.duracion<<",\"largos\":[10,10],\"restauracion_exacta\":true"
       <<",\"politica_tareas\":"<<comillas(supervisor.politica)<<",\"congelar\":"<<supervisor.congelar
       <<",\"tareas_completas\":"<<tareas.completas<<",\"tareas_censuradas\":"<<tareas.censuradas
       <<",\"costo_tareas_real\":"<<tareas.gastado<<",\"mayor_tarea\":"<<tareas.mayor
       <<",\"tarea_muestreo\":"<<comillas(tareas.muestreo)<<",\"tarea_rutas\":"<<tareas.rutasMax
       <<",\"tarea_regiones\":"<<tareas.regionesMax<<",\"control_ancho\":"<<comillas(tareas.controlAncho)
       <<",\"feedback\":"<<comillas(supervisor.feedback)<<",\"denominador\":"<<comillas(supervisor.denominador)
       <<",\"banco_regional\":"<<comillas(tareas.banco)
       <<",\"habilitada\":"<<tareas.habilitada<<",\"prospectiva\":"<<tareas.prospectiva
       <<",\"derecho_base\":"<<tareas.derechoBase<<",\"instante_base\":"<<tareas.instanteBase
       <<",\"gasto_base\":"<<gastoBase<<",\"derecho_inicio\":"<<derechoInicio
       <<",\"derecho_final\":"<<tareas.derecho(r.segundos)<<",\"tareas_base\":"<<tareasBase
       <<",\"cens_base\":"<<censBase<<",\"visitas_base\":[";
    for(int k=0;k<4;k++){if(k)f<<',';f<<visitasBase[0][k];}
    f<<"],\"iteracion_parcial\":"<<r.iteracionParcial<<",\"q\":[";
    bool primera=true;for(const auto&fila:supervisor.q)for(double x:fila){if(!primera)f<<',';primera=false;f<<x;}f<<"]}";
    if(!f)throw runtime_error("Salida incompleta");return 0;
}catch(const exception&e){cerr<<e.what()<<'\n';return 1;}}
