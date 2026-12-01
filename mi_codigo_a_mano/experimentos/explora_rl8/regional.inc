        {
            auto comienzoRegional=chrono::steady_clock::now();
            auto plazo=plazoAux;
            if(cartera.prueba){
                plazo=chrono::steady_clock::time_point::max();auto a=cartera.rutaPrueba;
                RegistroCandidato r;r.tipo=6;r.inicio=a.inicio;r.medio=a.medio;r.fin=a.fin;r.patron=a.patron;
                propuestasRegionales={r};
            }
            cartera.ultimo=inicioDecision;cartera.activaciones++;
            vector<int> orden(propuestasRegionales.size());iota(orden.begin(),orden.end(),0);
            if(supervisor.cobertura=="actual")shuffle(orden.begin(),orden.end(),cartera.azar);
            long long completasAntes=diagReg.completas;
            int vistas=0;long long evalAntes=cartera.evaluaciones;double ordinario=elegido>=0?mejorVecino:anterior;
            for(int k:orden){
                if(vistas>=tareas.cupo_region((int)orden.size()) || chrono::steady_clock::now()>=plazo)break;
                auto c=propuestasRegionales[k];CandidatoTresopt ruta{c.inicio,c.medio,c.fin,c.patron,""};
                auto reparados=reparar(instancia,actual,memoria,mejorAnterior,ruta,plazo);
                cartera.rutas++;vistas++;
                for(const auto &v:reparados){
                    cartera.evaluaciones++;resultado.evaluaciones++;
                    if(v.cambios.empty()){cartera.sinCambios++;continue;}
                    RegistroCandidato r=c;r.tipo=7;r.item=r.segundoItem=-1;r.cambiosItems=v.cambios;
                    r.valor=v.v;r.factible=true;r.evaluado=true;r.tabu=v.tabu;r.admisible=v.admisible;
                    r.aspiracion=r.tabu&&r.valor.gananciaNeta>mejorAnterior;r.origenMuestra="reparacion_regional";
                    resultado.evaluacionesItems++;resultado.evaluacionesCoordinados++;
                    if(r.admisible){
                        resultado.admisiblesItems++;resultado.admisiblesCoordinados++;cartera.admisibles++;
                        if(r.valor.gananciaNeta>ordinario)cartera.ventajas++;
                        if(r.valor.gananciaNeta>mejorVecino){
                            elegido=candidatosIteracion;mejorVecino=r.valor.gananciaNeta;maximosEmpatados=1;
                        }
                    }
                    registrarCandidato(r);
                }
                tareas.observar_prefijo(vistas,elegido>=0?mejorVecino:anterior,
                    chrono::duration<double>(chrono::steady_clock::now()-comienzoRegional).count(),
                    chrono::duration<double>(chrono::steady_clock::now()-tareas.reloj).count(),
                    diagReg.completas-completasAntes==vistas);
                if(chrono::steady_clock::now()>=plazo)cartera.paradas++;
            }
            if(elegido>=0 && ganador.origenMuestra=="reparacion_regional")cartera.aplicados++;
            double duracion=chrono::duration<double>(chrono::steady_clock::now()-comienzoRegional).count();
            cartera.costo+=duracion;cartera.mayorVentana=max(cartera.mayorVentana,duracion);coordRealizada=true;
            supervisor.regSinEval+=cartera.evaluaciones==evalAntes;
            if(supervisor.detalle&&cartera.eventos)cartera.eventos<<setprecision(17)<<resultado.iteraciones<<','<<inicioDecision<<','<<vistas<<','
                <<cartera.evaluaciones-evalAntes<<','<<ordinario<<','<<(elegido>=0?mejorVecino:anterior)<<','<<duracion<<','
                <<cartera.costo<<','<<(elegido>=0 && ganador.origenMuestra=="reparacion_regional")<<'\n';
        }
