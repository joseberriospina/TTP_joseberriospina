    double credito_n(double h) const {
        const double gain=max(0.,h-h0);
        double reward=log1p(gain/escala)-.15*log1p(costoVentana/escala);
        if (perfil->credito==CreditoN::residual)
            reward-=.30*log1p(4*max(0.,avanceDecidido)/escala);
        if (perfil->credito==CreditoN::proporcion)
            reward=log1p(gain/(escala+costoVentana));
        if (perfil->credito==CreditoN::salto)
            reward=log1p(max(0.,gain-.25*escala)/escala)-.15*log1p(costoVentana/escala);
        return reward;
    }

    int estado_n(double h, double actual, double edad, double zn, const array<OfertaN,2> &menu) const {
        array<double,2> precio{};
        for (int i=0;i<2;++i)
            precio[i]=menu[i].a.indice<0 ? (perfil->perdida+1)*escala :
                        max(0.,zn-menu[i].a.movimiento.valor.gananciaNeta);
        const int lejos=int(h-actual>=escala);
        switch (perfil->estado) {
            case EstadoN::precio: return 2*int(min(precio[0],precio[1])>.5*escala)+lejos;
            case EstadoN::asimetria: return 2*int(precio[0]<=precio[1])+int(abs(precio[0]-precio[1])>=.5*escala);
            case EstadoN::salto: return 2*int(avanceReciente<=1e-6)+lejos;
            default: return 2*int(edad>=atrasoLargo)+lejos;
        }
    }

    void decidir_n(double t, double h, double actual, int nativo, const array<OfertaN,2> &menu,
                   long long iter, double edad, double zn, int indiceNativo) {
        int mask=1;
        for (int i=0;i<2;++i) if (menu[i].a.indice>=0) {
            mask|=1<<(i+1);
            if (perfil->patron==PatronN::racha) mask|=1<<(i+3);
        }
        estado=estado_n(h,actual,edad,zn,menu);
        uniform_real_distribution<double> u01(0.,1.);
        const double u=u01(azar),v=u01(azar);
        accion=elegir(mask,estado,u,v);
        const int inicial=elegir(mask,estado,0.,v);
        distinto=int(accion!=inicial);
        inicio=iter; h0=h; c0=actual; pendiente=true; ++decisiones;
        costoVentana=gananciaTemprana=0.; aplicadosVentana=0; avanceDecidido=avanceReciente;
        traza << "{\"evento\":\"decision\",\"k\":"<<decisiones<<",\"t\":"<<t<<",\"iter\":"<<iter
              <<",\"h\":"<<h<<",\"c\":"<<actual<<",\"nativo\":"<<nativo<<",\"zn\":"<<zn
              <<",\"edad\":"<<edad<<",\"lento\":"<<progresoLento<<",\"avance\":"<<avanceReciente
              <<",\"mask\":"<<mask<<",\"s\":"<<estado<<",\"a\":"<<accion
              <<",\"u\":"<<u<<",\"v\":"<<v<<",\"inicial\":"<<inicial
              <<",\"dosis\":"<<dosis(accion)<<",\"paso\":"<<intervalo(accion)<<",\"idxN\":"<<indiceNativo;
        for (int i=0;i<2;++i) {
            const auto &a=menu[i].a;
            traza << ",\"tipo"<<i<<"\":"<<a.movimiento.tipo<<",\"z"<<i<<"\":"<<a.movimiento.valor.gananciaNeta
                  <<",\"canal"<<i<<"\":"<<menu[i].canal<<",\"idx"<<i<<"\":"<<a.indice;
        }
        traza << "}\n";
    }

    void aplicar_n(long long iter,const RegistroCandidato &r,int nativo,double z,double zn,double h,
                   double actual,bool testigo,int canal,int indice,int indiceNativo,int ciudades,long long carga) {
        if (!pendiente_en(iter) || !autoriza_paso(iter,h,actual) || indice==indiceNativo ||
            (canal!=r.tipo && canal!=atributo_n(r,ciudades,carga)))
            throw runtime_error("ImpulsosB8 aplicación fuera de la secuencia");
        ++desvios; ++aplicadosVentana; costoVentana+=max(0.,zn-z); cambiosAprendidos+=distinto;
        traza << "{\"evento\":\"desvio\",\"k\":"<<decisiones<<",\"iter\":"<<iter
              <<",\"tipo\":"<<r.tipo<<",\"nativo\":"<<nativo<<",\"z\":"<<z<<",\"zn\":"<<zn
              <<",\"h\":"<<h<<",\"c\":"<<actual<<",\"lento\":"<<progresoLento<<",\"avance\":"<<avanceReciente
              <<",\"testigo\":"<<testigo<<",\"canal\":"<<canal<<",\"idx\":"<<indice<<",\"idxN\":"<<indiceNativo
              <<",\"tramo\":"<<r.fin-r.inicio<<",\"ciudades\":"<<ciudades
              <<",\"retira\":"<<r.seleccionPrevia<<",\"peso\":"<<r.valor.peso
              <<",\"carga\":"<<carga<<"}\n";
    }
