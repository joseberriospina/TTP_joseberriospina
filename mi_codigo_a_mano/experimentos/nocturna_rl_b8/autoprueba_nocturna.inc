        set<string> perfilesVistos;
        BancoN banco;
        RegistroCandidato corte;
        corte.tipo=6; corte.inicio=10; corte.fin=41; corte.valor.gananciaNeta=109.;
        ofrecer_n(banco,corte,21,240,10);
        corte.valor.gananciaNeta=110.;
        ofrecer_n(banco,corte,22,240,10);
        check(seleccionar_n(banco,7,22,110.,2.).a.indice==21);
        check(seleccionar_n(banco,7,22,110.,.5).a.indice<0);
        for (const auto &perfil:perfiles_n) {
            Impulsos nuevo;
            nuevo.modo=perfil.nombre;
            nuevo.perfil=perfil_n(nuevo.modo);
            nuevo.escala=2.;
            check(nuevo.perfil==&perfil && perfilesVistos.insert(nuevo.modo).second);
            check(!nuevo.preserva(110.001,110.) && nuevo.preserva(110.,110.));
            nuevo.h0=100.;nuevo.c0=97.;nuevo.pendiente=true;nuevo.inicio=1;
            nuevo.accion=grupo_n(perfil.patron,0,false) ? 1 : 2;
            check(nuevo.pendiente_en(1) && nuevo.autoriza_paso(1,100.,97.));
            check(!nuevo.autoriza_paso(1+nuevo.intervalo(nuevo.accion),100.,97.));
            nuevo.aplicadosVentana=1;
            check(!nuevo.autoriza_paso(1+nuevo.intervalo(nuevo.accion),100.01,97.));
            nuevo.costoVentana=3.;nuevo.avanceDecidido=.5;
            const auto reward=nuevo.credito_n(102.);
            check(isfinite(reward) && reward>0.);
            nuevo.cerrar(128,102.,97.);
            check(nuevo.actualizaciones==1 && abs(nuevo.q[0][nuevo.accion]-reward)<1e-12);
        }
        check(perfilesVistos.size()==14);
        for (const string name : {"avance_residual","inversion_mochila"}) {
            Impulsos enLinea, congelado;
            congelado.congelarValoraciones=true;
            for (auto *a : {&enLinea,&congelado}) {
                a->modo=name;
                a->perfil=perfil_n(name);
                a->h0=100.; a->c0=100.; a->inicio=1; a->accion=1; a->pendiente=true;
                check(a->elegir(3,0,.8,.1)==0);
                a->cerrar(128,104.,104.);
                check(!a->pendiente && a->visitas[0][1]==1);
            }
            check(enLinea.actualizaciones==1 && enLinea.q[0][1]>0.);
            check(congelado.actualizaciones==0 && congelado.q==decltype(congelado.q){});
            check(enLinea.elegir(3,0,.8,.1)==1 && congelado.elegir(3,0,.8,.1)==0);
        }
