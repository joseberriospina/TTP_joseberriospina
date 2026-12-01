        if(!censoD20.habilitado()){
            #include "cuota.inc"
        }else if(!agotado && !propuestasCoordinacion.empty() && tareas.admitir(ahora())){
            double previoCenso=elegido>=0?mejorVecino:anterior;
            auto inicioCenso=chrono::steady_clock::now();
            int accionCenso=censoD20.elegir(ahora(),mejorDecision);
            OfertaCenso oferta;bool completaCenso=true,aceptadaCenso=false,tabuCenso=false;double candidataCenso=previoCenso;
            if(accionCenso==0){
                #include "cuota.inc"
                completaCenso=!agotado;
            }else{
                oferta=proponer_censo(instancia,actual,pesos,limite,controlarTiempo);
                completaCenso=oferta.completo;
                if(oferta.completo && oferta.posicion>=1){
                    RegistroCandidato r;r.tipo=1;r.inicio=oferta.posicion;r.fin=r.inicio+1;r.origenMuestra="censo_adyacente";
                    Solucion copia=actual;swap(copia.tour[r.inicio],copia.tour[r.fin]);
                    r.evaluado=evaluar_recorrido_hasta(instancia,copia.tour,pesos,valorActual.gananciaObjetos,limite,r.valor);
                    completaCenso=r.evaluado;
                    if(r.evaluado){
                        candidataCenso=r.valor.gananciaNeta;resultado.evaluaciones++;resultado.evaluacionesRuta++;resultado.candidatosRuta++;
                        r.tabu=ruta_es_tabu(memoria,aristas_agregadas(actual.tour,r.inicio,r.fin),unaArista);tabuCenso=r.tabu;
                        if(r.tabu)resultado.tabuRuta++;
                        // SOLO valor COMPLETO estricto: nunca publicar delta aproximada.
                        if((!r.tabu || mejora_censo_completa(r.valor.gananciaNeta,mejorAnterior)) && mejora_censo_completa(r.valor.gananciaNeta,previoCenso)){
                            r.admisible=true;r.aspiracion=r.tabu;resultado.admisiblesRuta++;
                            elegido=candidatosIteracion;mejorVecino=r.valor.gananciaNeta;maximosEmpatados=1;aceptadaCenso=true;
                        }
                        registrarCandidato(r);
                    }
                }
            }
            double postCenso=elegido>=0?mejorVecino:anterior;
            double costoCenso=chrono::duration<double>(chrono::steady_clock::now()-inicioCenso).count();
            double premioCenso=0;
            if(completaCenso)premioCenso=censoD20.cerrar(max(0.,postCenso-previoCenso),costoCenso);
            else censoD20.cancelar(costoCenso);
            if(!completaCenso && controlarTiempo && chrono::steady_clock::now()>=limite)agotado=true;
            // D20 se cobra una sola vez en tareas.cerrar. Censo no inicia esa tarea.
            if(accionCenso==1)tareas.gastado+=chrono::duration<double>(chrono::steady_clock::now()-inicioCenso).count();
            if(trazaCenso)trazaCenso<<setprecision(17)<<censoD20.decisiones<<','<<resultado.iteraciones<<','<<ahora()<<','<<censoD20.estado<<','<<accionCenso<<','<<completaCenso<<','<<oferta.examinados<<','<<oferta.posicion<<','<<oferta.delta<<','<<anterior<<','<<mejorAnterior<<','<<previoCenso<<','<<postCenso<<','<<candidataCenso<<','<<tabuCenso<<','<<aceptadaCenso<<','<<costoCenso<<','<<premioCenso<<','<<censoD20.q[censoD20.estado][0]<<','<<censoD20.q[censoD20.estado][1]<<','<<censoD20.visitas[censoD20.estado][0]<<','<<censoD20.visitas[censoD20.estado][1]<<','<<censoD20.uEpsilon<<','<<censoD20.uAzar<<','<<censoD20.uEmpate<<','<<censoD20.sinAprender<<','<<censoD20.explora<<'\n';
        }
