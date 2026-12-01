        if(diagnosticoAux){
            RegistroCandidato r;r.tipo=6;r.inicio=rutaDiagnostico.inicio;r.medio=rutaDiagnostico.medio;r.fin=rutaDiagnostico.fin;r.patron=rutaDiagnostico.patron;
            Solucion copia=actual;auto orden=indices_tresopt(rutaDiagnostico);
            for(size_t k=0;k<orden.size();k++)copia.tour[r.inicio+k]=actual.tour[orden[k]];
            r.valor=evaluar_solucion(instancia,copia);r.factible=r.evaluado=true;propuestasCoordinacion={r};
        }
        double ordinarioSupervisor=elegido>=0?mejorVecino:anterior;
        double costoPrevioSupervisor=coord.costo+cartera.costo;
        double instanteAdmision=ahora();
        bool habilitarCuota=!agotado && !propuestasCoordinacion.empty() && tareas.admitir(instanteAdmision);
        vector<RegistroCandidato> propuestasRegionales;
        if(habilitarCuota){
            tareas.iniciar(instanteAdmision,mejorDecision,resultado.iteraciones,(int)propuestasCoordinacion.size());
            auto trabajoAntes=tomar_medidas();double prepAntes=supervisor.costoPreparar,restoRegion=0;
            auto inicioAux=chrono::steady_clock::now();supervisor.ultimoAux=inicioDecision;supervisor.activaciones++;
            double disponible=min(supervisor.rafaga,tareas.derecho(inicioDecision)-coord.costo-cartera.costo-supervisor.costoPreparar);
            auto plazoAux=limite; // El único corte temporal es el final global.
            supervisor.creditoSuma+=disponible;supervisor.creditoMin=min(supervisor.creditoMin,disponible);supervisor.creditoMax=max(supervisor.creditoMax,disponible);
            auto ordenadas=propuestasCoordinacion;
            if(supervisor.cobertura!="actual"){
                shuffle(ordenadas.begin(),ordenadas.end(),supervisor.azarPropuestas);
                stable_sort(ordenadas.begin(),ordenadas.end(),[](const RegistroCandidato&a,const RegistroCandidato&b){return a.fin-a.inicio<b.fin-b.inicio;});
                if(supervisor.cobertura=="estratos"){
                    vector<RegistroCandidato> mezcla;size_t l=0,h=ordenadas.size();bool lado=uniform_int_distribution<int>(0,1)(supervisor.azarPropuestas);
                    while(l<h){mezcla.push_back(lado?ordenadas[l++]:ordenadas[--h]);lado=!lado;}ordenadas=move(mezcla);
                }
            }
            tareas.ordinario=ordinarioSupervisor;
            propuestasRegionales=tareas.banco_regional(ordenadas);
            tareas.seleccionar(ordenadas,supervisor.azarPropuestas);
            bool hacerPool=tareas.rutasMax>0,hacerRegion=tareas.anchoActivo>0;
            auto plazoPool=plazoAux;
            supervisor.costoPreparar+=chrono::duration<double>(chrono::steady_clock::now()-inicioAux).count();
            if(hacerPool){
                auto ordenPool=ordenadas;
                if(supervisor.cobertura=="actual")shuffle(ordenPool.begin(),ordenPool.end(),supervisor.azarPropuestas);
                ordenPool.resize(tareas.cupo_pool((int)ordenPool.size()));
                for(size_t pos=0;pos<ordenPool.size()&&!agotado&&chrono::steady_clock::now()<plazoPool;pos+=2){
                    propuestasCoordinacion.assign(ordenPool.begin()+pos,ordenPool.begin()+min(pos+2,ordenPool.size()));
                    #include "pool.inc"
                }
            }
            tareas.despuesPool=elegido>=0?mejorVecino:anterior;
            tareas.costoRegionalAntes=cartera.costo;
            bool iniciarRegion=hacerRegion && !agotado && chrono::steady_clock::now()<plazoAux;
            if(hacerRegion&&!iniciarRegion)supervisor.auxSinRegion++;
            if(iniciarRegion){
                restoRegion=max(0.,chrono::duration<double>(plazoAux-chrono::steady_clock::now()).count());
                #include "regional.inc"
            }
            double duracion=chrono::duration<double>(chrono::steady_clock::now()-inicioAux).count();
            supervisor.mayorAux=max(supervisor.mayorAux,duracion);
            supervisor.registrar_trabajo(trabajoAntes,disponible,restoRegion,supervisor.costoPreparar-prepAntes);
        }
        if(habilitarCuota){
            tareas.despuesRegional=elegido>=0?mejorVecino:anterior;
            tareas.costoRegional=max(0.,cartera.costo-tareas.costoRegionalAntes);
            supervisor.ganancia=max(0.,tareas.despuesRegional-tareas.despuesPool);
        }
        supervisor.costo+=coord.costo+cartera.costo-costoPrevioSupervisor;
        if(habilitarCuota&&supervisor.detalle&&supervisor.atribucion){
            double g=elegido>=0&&ganador.tipo==7?max(0.,mejorVecino-ordinarioSupervisor):0.;
            supervisor.atribucion<<setprecision(17)<<resultado.iteraciones<<','<<inicioDecision<<','<<supervisor.accion<<','
                <<ordinarioSupervisor<<','<<(elegido>=0?mejorVecino:anterior)<<','<<g<<','
                <<coord.costo+cartera.costo-costoPrevioSupervisor<<','<<(elegido>=0?ganador.tipo:0)<<','
                <<(elegido>=0?ganador.origenMuestra:"")<<'\n';
        }
