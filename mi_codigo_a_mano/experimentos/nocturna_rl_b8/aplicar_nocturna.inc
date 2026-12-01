        const long long iterImpulso=resultado.iteraciones+1;
        if (sondear && !agotado && elegido>=0 && desvio_b8::ordinario(ganador) &&
            !ganador.tabu && selector.preserva(mejorVecino,mejorAnterior)) {
            const auto &perfil=*selector.perfil;
            const auto oferta_en=[&](int sentido,bool posterior) {
                return desvio_b8::seleccionar_n(*porTipo,desvio_b8::grupo_n(perfil.patron,sentido,posterior),
                                               elegido,mejorVecino,perfil.perdida*selector.escala);
            };
            const double t=ahora();
            if (!selector.pendiente && selector.sondear(iterImpulso,t,resultado.segundosMejor,
                                                       desplazamiento+parametros.segundos)) {
                const array<desvio_b8::OfertaN,2> menu{oferta_en(0,false),oferta_en(1,false)};
                if (menu[0].a.indice>=0 || menu[1].a.indice>=0)
                    selector.decidir_n(t,mejorAnterior,anterior,ganador.tipo,menu,iterImpulso,
                                       t-resultado.segundosMejor,mejorVecino,elegido);
            }
            if (selector.pendiente_en(iterImpulso) && selector.autoriza_paso(iterImpulso,mejorAnterior,anterior)) {
                const auto opcion=oferta_en(selector.direccion(selector.accion),iterImpulso!=selector.inicio);
                if (opcion.a.indice>=0) {
                    auto oferta=opcion.a.movimiento;
                    Solucion nativa;
                    try {
                        sombraSelector=desvio_b8::aplicar_copia(instancia,actual,distancias,memoria,unaArista,oferta);
                        nativa=desvio_b8::aplicar_copia(instancia,actual,distancias,memoria,unaArista,ganador);
                        const auto v=evaluar_solucion(instancia,*sombraSelector);
                        const double precio=mejorVecino-v.gananciaNeta;
                        if (v.peso>instancia.capacidad || !mismo_valor(v,oferta.valor) ||
                            precio < -1e-6 || precio > perfil.perdida*selector.escala+1e-6)
                            throw runtime_error("Valor completo o capacidad no coincide con oferta");
                        oferta.valor=v;
                    } catch (const exception &e) {
                        throw runtime_error(string("ImpulsosB8 guardia nocturna: ")+e.what());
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
                        selector.aplicar_n(iterImpulso,oferta,ganador.tipo,oferta.valor.gananciaNeta,
                            mejorVecino,mejorAnterior,anterior,testigoSelector,opcion.canal,
                            opcion.a.indice,elegido,static_cast<int>(actual.tour.size()),valorActual.peso);
                        ganador=oferta;
                        elegido=opcion.a.indice;
                        mejorVecino=oferta.valor.gananciaNeta;
                    }
                }
            }
        }
