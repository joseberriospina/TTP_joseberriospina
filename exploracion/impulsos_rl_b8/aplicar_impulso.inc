        const long long iterImpulso=resultado.iteraciones+1;
        if (sondear && !agotado && elegido>=0 && desvio_b8::ordinario(ganador) &&
            !ganador.tabu && selector.preserva(mejorVecino,mejorAnterior)) {
            array<desvio_b8::Alternativa,2> ofertas{};
            for (int k=1;k<=6;++k) {
                const auto &b=(*porTipo)[k];
                if (k==ganador.tipo || b.indice<0 ||
                    !desvio_b8::dentro_de_perdida(mejorVecino-b.movimiento.valor.gananciaNeta,selector.escala))
                    continue;
                auto &opcion=ofertas[desvio_b8::componente(k)];
                if (opcion.indice<0 || b.movimiento.valor.gananciaNeta>opcion.movimiento.valor.gananciaNeta)
                    opcion=b;
            }
            const double t=ahora();
            const int mascaraImpulso=selector.mascara(ofertas);
            if (!selector.pendiente && mascaraImpulso!=1 &&
                selector.sondear(iterImpulso,t,resultado.segundosMejor,desplazamiento+parametros.segundos))
                selector.decidir(t,mejorAnterior,anterior,ganador.tipo,mascaraImpulso,ofertas,
                                  iterImpulso,t-resultado.segundosMejor,mejorVecino);
            if (selector.pendiente_en(iterImpulso)) {
                const auto &opcion=ofertas[selector.direccion(selector.accion)];
                if (opcion.indice>=0) {
                    auto oferta=opcion.movimiento;
                    Solucion nativa;
                    try {
                        sombraSelector=desvio_b8::aplicar_copia(instancia,actual,distancias,memoria,unaArista,oferta);
                        nativa=desvio_b8::aplicar_copia(instancia,actual,distancias,memoria,unaArista,ganador);
                        const auto v=evaluar_solucion(instancia,*sombraSelector);
                        if (v.peso>instancia.capacidad || !mismo_valor(v,oferta.valor) ||
                            !desvio_b8::dentro_de_perdida(mejorVecino-v.gananciaNeta,selector.escala))
                            throw runtime_error("Valor completo o capacidad no coincide con oferta");
                        oferta.valor=v;
                    } catch (const exception &e) {
                        throw runtime_error(string("ImpulsosB8 guardia: ")+e.what());
                    }
                    if (nativa.tour==sombraSelector->tour && nativa.seleccionados==sombraSelector->seleccionados) {
                        ++selector.equivalentes;
                        sombraSelector.reset();
                    } else {
                    testigoSelector=selector.desvios==0;
                    if (testigoSelector) {
                        ::guardar(selector.salida/"desvio_antes.txt",instancia,actual);
                        ::guardar(selector.salida/"desvio_propuesto.txt",instancia,*sombraSelector);
                        ::guardar(selector.salida/"desvio_nativo.txt",instancia,nativa);
                    }
                    selector.aplicado(iterImpulso,oferta.tipo,ganador.tipo,oferta.valor.gananciaNeta,
                                      mejorVecino,mejorAnterior,anterior,testigoSelector);
                    ganador=oferta;
                    elegido=opcion.indice;
                    mejorVecino=oferta.valor.gananciaNeta;
                    }
                }
            }
        }
