        if(coord.habilitado() && !agotado && !propuestasCoordinacion.empty() &&
           (parametros.maxIteraciones>0 || inicioDecision-mejorDecision>=coord.espera)){
            auto inicioCoord=chrono::steady_clock::now();
            const double ordinario=elegido>=0?mejorVecino:anterior;
            if(supervisor.cobertura=="actual")shuffle(propuestasCoordinacion.begin(),propuestasCoordinacion.end(),azarCoordinacion);
            int cuantos=min(2,(int)propuestasCoordinacion.size());
            array<RasgosCoord,2> xs;
            for(int k=0;k<cuantos;k++)xs[k]=rasgos_coord(propuestasCoordinacion[k],valorActual,resultado,n,
                instancia.capacidad,inicioDecision,coord.escala,coord.presupuesto);
            bool explora=false;int congelada=-1;
            int eleccion=coord.elegir(xs,cuantos,explora,congelada);coord.ultimoElegido=eleccion;
            coord.oportunidades++;
            if(coord.oportunidades==1 && coord.pares)for(int k=0;k<cuantos;k++){
                auto r=propuestasCoordinacion[k];
                coord.pares<<k<<','<<r.inicio<<','<<r.medio<<','<<r.fin<<','<<r.patron<<','<<r.valor.gananciaNeta;
                for(double x:xs[k])coord.pares<<','<<x;
                coord.pares<<'\n';
            }
            vector<int> estudiar;
            if(coord.politica=="wait10"||coord.politica=="continua")
                for(int k=0;k<cuantos;k++)estudiar.push_back(k);
            else if(coord.politica!="probe0")estudiar.push_back(eleccion);
            bool primeraOportunidad=coord.oportunidades==1;
            bool forzadaPrueba=false;
            for(int k:estudiar){
                if(chrono::steady_clock::now()>=plazoPool)break;
                if(controlarTiempo && chrono::steady_clock::now()>=limite){agotado=true;break;}
                auto c=propuestasCoordinacion[k];coord.propuestas++;
                CandidatoTresopt ruta{c.inicio,c.medio,c.fin,c.patron,""};
                auto ar=aristas_tresopt(actual.tour,ruta,false);Aristas agregadas;
                agregadas.primera=ar[0];agregadas.segunda=ar[1];agregadas.tercera=ar[2];
                bool tabuRuta=ruta_es_tabu(memoria,agregadas,unaArista);
                bool huboAdmisible=false;double mejorConjunto=-numeric_limits<double>::infinity();
                long long factiblesAntes=coord.factibles;
                {
                    TresoptConDistancias temporal(instancia,actual.tour,distancias,ruta);
                    vector<double> scores;
                    if(!scores_marginales_mochila(instancia,actual,valorActual.peso,scores,plazoPool,true)){
                        break;
                    }
                    vector<int> retirables,agregables;
                    for(size_t j=0;j<scores.size();j++)(actual.seleccionados[j]?retirables:agregables).push_back((int)j);
                    partial_sort(retirables.begin(),retirables.begin()+min(2,(int)retirables.size()),retirables.end(),[&](int a,int b){return scores[a]!=scores[b]?scores[a]<scores[b]:a<b;});
                    partial_sort(agregables.begin(),agregables.begin()+min(2,(int)agregables.size()),agregables.end(),[&](int a,int b){return scores[a]!=scores[b]?scores[a]>scores[b]:a<b;});
                    vector<int> pool;
                    for(int j=0;j<min(2,(int)retirables.size());j++)pool.push_back(retirables[j]);
                    for(int j=0;j<min(2,(int)agregables.size());j++)pool.push_back(agregables[j]);
                    long long mascarasAntes=coord.mascaras,evaluadasAntes=poolEvaluadas;
                    for(int mascara=1;mascara<(1<<(int)pool.size());mascara++){
                        if(chrono::steady_clock::now()>=plazoPool)break;
                        if(controlarTiempo && chrono::steady_clock::now()>=limite){agotado=true;break;}
                        coord.mascaras++;
                        RegistroCandidato r=c;r.tipo=7;r.item=r.segundoItem=-1;r.cambiosItems.clear();
                        r.evaluado=false;r.aspiracion=false;r.admisible=false;r.factible=true;r.tabu=tabuRuta;
                        r.origenMuestra="coordinacion_pool4";
                        long long peso=valorActual.peso,ganancia=valorActual.gananciaObjetos;
                        for(int j=0;j<(int)pool.size();j++)if(mascara&(1<<j)){
                            int id=pool[j],signo=actual.seleccionados[id]?-1:1;
                            peso+=signo*instancia.items[id].peso;ganancia+=signo*instancia.items[id].ganancia;
                            r.cambiosItems.push_back(id);r.tabu=r.tabu||item_es_tabu(memoria,id);
                        }
                        if(peso>instancia.capacidad){r.factible=false;resultado.inviables++;registrarCandidato(r);continue;}
                        if(peso<0)throw runtime_error("Peso negativo coordinado");
                        coord.factibles++;
                        for(int id:r.cambiosItems){int signo=actual.seleccionados[id]?-1:1;pesos[instancia.items[id].ciudad]+=signo*instancia.items[id].peso;}
                        completar(r,ganancia);
                        for(int id:r.cambiosItems){int signo=actual.seleccionados[id]?-1:1;pesos[instancia.items[id].ciudad]-=signo*instancia.items[id].peso;}
                        if(r.evaluado)poolEvaluadas++;
                        if(coord.politica=="prueba" && r.evaluado){
                            coord.pruebaPool<<r.inicio<<','<<r.medio<<','<<r.fin<<','<<r.patron<<','<<r.valor.peso<<','<<r.valor.gananciaObjetos<<','<<r.valor.tiempo<<','<<r.valor.gananciaNeta<<',';
                            for(size_t ii=0;ii<r.cambiosItems.size();ii++)coord.pruebaPool<<(ii?"|":"")<<instancia.items[r.cambiosItems[ii]].id;
                            coord.pruebaPool<<'\n';
                            if(r.admisible && (!forzadaPrueba || r.valor.gananciaNeta>mejorVecino)){
                                elegido=candidatosIteracion;mejorVecino=r.valor.gananciaNeta;maximosEmpatados=1;forzadaPrueba=true;
                            }
                        }
                        if(r.evaluado && r.admisible){
                            coord.admisibles++;huboAdmisible=true;mejorConjunto=max(mejorConjunto,r.valor.gananciaNeta);
                        }
                        registrarCandidato(r);
                        if(agotado)break;
                    }
                    if(coord.mascaras-mascarasAntes==(1LL<<pool.size())-1 && coord.factibles-factiblesAntes==poolEvaluadas-evaluadasAntes)poolCompletas++;
                }
                coordRealizada=true;
                double margen=huboAdmisible?mejorConjunto-ordinario:0.;
                if(huboAdmisible){coord.sumaMargen+=margen;coord.ventajas+=margen>0;}
                double recompensa=huboAdmisible?normalizar_coord(margen,coord.escala):-1.;
                double antes=coord.q(xs[k]);
                if(coord.aprendizaje && !agotado){
                    int64_t iter=resultado.iteraciones;int32_t accion=k;
                    coord.aprendizaje.write((const char*)&iter,sizeof(iter));
                    coord.aprendizaje.write((const char*)&accion,sizeof(accion));
                    coord.aprendizaje.write((const char*)xs[k].data(),sizeof(double)*xs[k].size());
                    coord.aprendizaje.write((const char*)&recompensa,sizeof(recompensa));
                }
                if(coord.politica=="q" && !agotado)coord.aprender(xs[k],recompensa);
                if(coord.eventos && (primeraOportunidad||coord.oportunidades<=64||coord.oportunidades%1024==0||(margen>0&&coord.oportunidades<4096))){
                    coord.eventos<<resultado.iteraciones<<','<<inicioDecision<<','<<coord.oportunidades<<','<<k<<','<<cuantos<<','
                        <<c.inicio<<','<<c.medio<<','<<c.fin<<','<<c.patron<<','<<c.valor.gananciaNeta<<','<<ordinario<<','
                        <<(huboAdmisible?mejorConjunto:ordinario)<<','<<huboAdmisible<<','<<margen<<','<<recompensa<<','
                        <<antes<<','<<coord.q(xs[k])<<','<<explora<<','<<congelada<<','<<coord.influencias<<','
                        <<coord.factibles-factiblesAntes<<','<<agotado;
                    for(double x:xs[k])coord.eventos<<','<<x;
                    coord.eventos<<'\n';
                }
                if(agotado)break;
            }
            coord.costo+=chrono::duration<double>(chrono::steady_clock::now()-inicioCoord).count();
        }
