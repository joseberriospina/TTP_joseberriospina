        if(expDP.fijo&&expDP.probar&&!expDP.hecho){
            auto tic=chrono::steady_clock::now();expDP.hecho=true;
            double previo=elegido>=0?mejorVecino:-1e300;
            vector<int> inicios((int)actual.tour.size()-8);iota(inicios.begin(),inicios.end(),1);shuffle(inicios.begin(),inicios.end(),d20r.rng);
            int hechas=0;bool lista=false;
            for(int ini:inicios){
                if(hechas>=expDP.pruebas)break;hechas++;d20r.intentos++;
                auto v=resolver_region_ruta(instancia,actual,valorActual,memoria,mejorAnterior,ini,8,true,chrono::steady_clock::time_point::max());
                d20r.completas+=v.completa;
                if(v.completa&&v.encontrada&&v.v.gananciaNeta>previo+margen_region(previo,v.v.gananciaNeta)){
                    d20r.propuesta=move(v);lista=true;break;
                }
            }
            // Primera propuesta elegible en un orden aleatorio, sin mirar las continuaciones.
            expDP.elegible=lista;
            ofstream gen(expDP.out/"generadores_decision.txt");
            gen<<azar<<'\n'<<azarDesempates<<'\n'<<azarCiudades<<'\n'<<azarTresopt<<'\n'<<azarCoordinacion<<'\n'
               <<supervisor.azar<<'\n'<<supervisor.azarPropuestas<<'\n'<<coord.azar<<'\n'<<cartera.azar<<'\n'<<tareas.azarBanco<<'\n'<<d20r.rng;
            ofstream oferta(expDP.out/"oferta.json");oferta<<setprecision(17)<<"{\"elegible\":"<<lista<<",\"propuestas\":"<<hechas
              <<",\"iteracion\":"<<resultado.iteraciones+1<<",\"actual\":"<<valorActual.gananciaNeta<<",\"historico\":"<<mejorAnterior
              <<",\"ordinario_D20\":"<<previo<<",\"z_dp\":"<<(lista?d20r.propuesta.v.gananciaNeta:0)
              <<",\"inicio\":"<<(lista?d20r.propuesta.inicio:-1)<<",\"orden\":[";
            if(lista)for(int k=0;k<8;k++){if(k)oferta<<',';oferta<<d20r.propuesta.s.tour[d20r.propuesta.inicio+k];}oferta<<"]}";
            ResRegion mejor12;vector<int> ventanas;
            if(lista)for(int d=0;d<64;d++){int ini=1+((int)actual.tour.size()-13)*d/63;if(find(ventanas.begin(),ventanas.end(),ini)==ventanas.end())ventanas.push_back(ini);}
            ofstream ofertas12(expDP.out/"ventanas12.csv");ofertas12<<"inicio,completa,encontrada,z,costo,transiciones,z8_banco,ancho_aporta,fallback8,costo12,costo8,transiciones8\n";
            double referencia=lista?d20r.propuesta.v.gananciaNeta:0;
            for(int ini:ventanas){auto v=resolver_region_ruta(instancia,actual,valorActual,memoria,mejorAnterior,ini,12,true,chrono::steady_clock::time_point::max());
              auto v8=resolver_region_ruta(instancia,actual,valorActual,memoria,mejorAnterior,ini+2,8,true,chrono::steady_clock::time_point::max());
              double costo12=v.costo,costo8=v8.costo;long long transiciones12=v.transiciones,transiciones8=v8.transiciones;
              double z8=v8.encontrada?v8.v.gananciaNeta:-1e300;bool ancho=v.encontrada&&v.v.gananciaNeta>z8+margen_region(v.v.gananciaNeta,z8),fallback=false;
              if(v8.encontrada&&(!v.encontrada||v8.v.gananciaNeta>v.v.gananciaNeta)){v=move(v8);v.inicio=ini;v.k=12;v.agregadas=diferencia_region(v.s.tour,actual.tour,ini,12);v.quitadas=diferencia_region(actual.tour,v.s.tour,ini,12);fallback=true;}
              ofertas12<<setprecision(17)<<ini<<','<<v.completa<<','<<v.encontrada<<','<<(v.encontrada?v.v.gananciaNeta:0)<<','<<costo12+costo8<<','<<transiciones12<<','<<z8<<','<<ancho<<','<<fallback<<','<<costo12<<','<<costo8<<','<<transiciones8<<'\n';
              if(v.encontrada&&v.v.gananciaNeta>=referencia-margen_region(v.v.gananciaNeta,referencia)&&v.s.tour!=d20r.propuesta.s.tour&&(!mejor12.encontrada||v.v.gananciaNeta>mejor12.v.gananciaNeta))mejor12=move(v);}
            exp12.elegible=mejor12.encontrada;
            ofstream oferta12(expDP.out/"oferta12.json");oferta12<<setprecision(17)<<"{\"elegible\":"<<exp12.elegible<<",\"k\":12,\"inicio\":"<<(mejor12.encontrada?mejor12.inicio:-1)<<",\"z8\":"<<referencia<<",\"z12\":"<<(mejor12.encontrada?mejor12.v.gananciaNeta:0)<<",\"ventanas\":"<<ventanas.size()<<"}";
            if(mejor12.encontrada){guardar(expDP.out/"candidato12.txt",instancia,mejor12.s);}
            if(expDP.aplicar){if(!exp12.elegible)throw runtime_error("Aplicar12 sin oportunidad adicional");d20r.propuesta=move(mejor12);}
            if(expDP.aplicar&&lista){
                auto v=evaluar_solucion(instancia,d20r.propuesta.s);bool tb=ruta_es_tabu(memoria,d20r.propuesta.agregadas);
                if(!admision_region(tb,v.gananciaNeta,mejorAnterior))throw runtime_error("DP experimental tabu sin aspiracion");
                ganador=RegistroCandidato();ganador.tipo=8;ganador.inicio=d20r.propuesta.inicio;ganador.fin=ganador.inicio+d20r.propuesta.k-1;
                ganador.valor=v;ganador.factible=ganador.evaluado=ganador.admisible=true;ganador.tabu=tb;ganador.aspiracion=tb;
                mejorVecino=v.gananciaNeta;elegido=candidatosIteracion;
            }
            double coste=chrono::duration<double>(chrono::steady_clock::now()-tic).count();d20r.costo+=coste;supervisor.costoPreparar+=coste;
        }
