        if(esGanadorCenso){
            auto esperadoTour=tourAntesCenso;swap(esperadoTour[ganador.inicio],esperadoTour[ganador.fin]);
            if(actual.tour!=esperadoTour||actual.seleccionados!=itemsAntesCenso)throw runtime_error("Censo aplico otro movimiento");
            auto fisicaCenso=evaluar_solucion(instancia,actual);
            if(abs(fisicaCenso.gananciaNeta-valorActual.gananciaNeta)>1e-6 || !mejora_censo_completa(fisicaCenso.gananciaNeta,umbralCensoAplicacion) || (ganador.tabu && !mejora_censo_completa(fisicaCenso.gananciaNeta,mejorAnterior)))throw runtime_error("Censo viola ganancia completa estricta");
            bool tabuComprobado=ruta_es_tabu(memoriaAntesCenso,aristas_agregadas(tourAntesCenso,ganador.inicio,ganador.fin),unaArista);
            if(tabuComprobado!=ganador.tabu || usaAspiracion!=tabuComprobado)throw runtime_error("Admisibilidad censo no corresponde a memoria previa");
            Aristas atributoEsperado;auto canon=[](int a,int b){return make_pair(min(a,b),max(a,b));};
            atributoEsperado.primera=canon(tourAntesCenso[ganador.inicio-1],tourAntesCenso[ganador.inicio]);
            atributoEsperado.segunda=canon(tourAntesCenso[ganador.fin],tourAntesCenso[(ganador.fin+1)%n]);
            if(atributoEsperado.segunda<atributoEsperado.primera)swap(atributoEsperado.primera,atributoEsperado.segunda);
            memoriaAntesCenso.ruta.push_back(atributoEsperado);memoriaAntesCenso.items.push_back({-1,-1});
            while(memoriaAntesCenso.ruta.size()>10)memoriaAntesCenso.ruta.pop_front();
            while(memoriaAntesCenso.items.size()>10)memoriaAntesCenso.items.pop_front();
            ostringstream esperadoBytes(ios::binary),realBytes(ios::binary);checkpoint_io::Escritura eio{esperadoBytes},rio{realBytes};eio(memoriaAntesCenso);rio(memoria);
            if(esperadoBytes.str()!=realBytes.str())throw runtime_error("Censo altera contrato FIFO10/10");
            censoAplicados++;
            if(trazaAplicadosCenso)trazaAplicadosCenso<<setprecision(17)<<resultado.iteraciones<<','<<ganador.inicio<<','<<ganador.fin<<','<<anterior<<','<<mejorAnterior<<','<<fisicaCenso.gananciaNeta<<','<<ganador.tabu<<','<<usaAspiracion<<','<<memoria.ruta.size()<<','<<memoria.items.size()<<'\n';
        }
