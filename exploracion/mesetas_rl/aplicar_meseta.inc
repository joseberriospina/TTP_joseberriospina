        const double instanteMeseta=ahora();
        const long long iterMeseta=resultado.iteraciones+1;
        mesetas::agente.cerrar(iterMeseta-1,instanteMeseta,mejorAnterior,anterior);
        bool aplicaMeseta=false;
        if(elegido>=0 && !agotado && ganador.tipo!=7 && ganador.origenMuestra!="censo_adyacente" &&
           !ganador.tabu && mejorVecino<=mejorAnterior &&
           mesetas::agente.decidir(iterMeseta,instanteMeseta,mejorAnterior,anterior,mejorVecino,
                instanteMeseta-resultado.segundosMejor,desplazamiento+parametros.segundos)){
            auto& agente=mesetas::agente;
            const auto propuesta=agente.proponer(instancia,actual,memoria,unaArista);
            const auto finPropuesta=ahora();
            if (!propuesta.cambios.empty() && finPropuesta<desplazamiento+parametros.segundos &&
                propuesta.valor.gananciaNeta>=mejorVecino-abs(agente.escala)*1000.*agente.p.perdida) {
                RegistroCandidato candidato;
                candidato.tipo=7;candidato.origenMuestra="meseta";
                candidato.inicio=propuesta.inicio;candidato.fin=propuesta.fin;
                candidato.cambiosItems=propuesta.cambios;candidato.valor=propuesta.valor;
                candidato.factible=candidato.evaluado=candidato.admisible=true;
                resultado.evaluaciones++;resultado.evaluacionesItems++;
                resultado.admisiblesItems++;
                elegido=candidatosIteracion;
                mejorVecino=candidato.valor.gananciaNeta;
                registrarCandidato(candidato);
                aplicaMeseta=true;
                if (agente.aplicaciones==0)
                    ::guardar(agente.out/"meseta_antes.txt",instancia,actual);
            }
            agente.registrar(iterMeseta,instanteMeseta,propuesta,aplicaMeseta,finPropuesta-instanteMeseta);
        }
