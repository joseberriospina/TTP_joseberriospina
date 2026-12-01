// Online block interventions on the frozen D20-B8 kernel.
namespace mesetas {
constexpr unsigned SALT = 0x2af367d1U;
struct Perfil {
    int familia=0, credito=0, ancho=0, espera=0, horizonte=0, bloqueo=0;
    double perdida=0.;
    template<class IO> void campos(IO &w) {
        w(familia,credito,ancho,espera,horizonte,bloqueo,perdida);
    }
    void cargar(string token) {
        replace(token.begin(),token.end(),',',' ');
        istringstream s(token);
        string extra;
        if (!(s>>familia>>credito>>ancho>>espera>>horizonte>>bloqueo>>perdida) || (s>>extra) ||
            familia<0 || familia>4 || credito<0 || credito>2 || ancho<1 || ancho>3 ||
            espera<1 || horizonte<1 || bloqueo<0 || bloqueo>1 || perdida<=0. || perdida>.08)
            throw runtime_error("MesetaRL perfil incorrecto");
    }
};
struct Propuesta {
    int inicio=-1, fin=-1;
    vector<int> cambios, bloqueados;
    Evaluacion valor;
    int retirados=0, agregados=0;
};

static int porcentaje(int ancho,int a) {
    const int tamanos[3][3]={{2,5,10},{5,15,30},{15,25,30}};
    return tamanos[ancho-1][a-1];
}

struct Agente {
    Perfil p;
    mt19937 rng, propuestas;
    string spec;
    unsigned seed=0;
    fs::path out;
    ofstream log;
    double escala=1., ultimo=0., inicio=0., base=0., actualBase=0., costo=0.;
    double zAntes=0., zNativo=0., zDespues=0.;
    array<array<double,4>,4> q{};
    array<array<int,4>,4> n{};
    int estado=0, accion=0, decision=0, aplicaciones=0, actualizaciones=0, fallos=0, bloqueos=0;
    bool activa=false, aplicada=false;
    vector<int> prohibidos;

    template<class IO> void campos(IO &w) {
        p.campos(w);
        w(rng,propuestas,spec,seed,escala,ultimo,inicio,base,actualBase,costo,zAntes,zNativo,zDespues,
          q,n,estado,accion,decision,aplicaciones,actualizaciones,fallos,bloqueos,activa,aplicada,prohibidos);
    }

    bool bloqueado(int id) const {
        return id>=0 && binary_search(prohibidos.begin(),prohibidos.end(),id);
    }

    void abrir(const fs::path& carpeta,const string& token,unsigned sem,double z,bool restaurada) {
        if (!restaurada) {
            p.cargar(token);spec=token;seed=sem^SALT;rng.seed(seed);propuestas.seed(seed^0xe314f594U);
            escala=max(1.,abs(z)*.001);
        }
        if (spec!=token || seed!=(sem^SALT))
            throw runtime_error("MesetaRL restauracion distinta");
        out=carpeta;log.open(out/"meseta.csv");log<<setprecision(17)
            <<"evento,k,iter,t,s,a,u,v,h,c,zn,fin,r,q,n,aplico,retirados,agregados,bloqueados,pct,corte_i,corte_j,z_nuevo,costo\n";
    }

    void cerrar(long long it,double t,double h,double z,bool final=false) {
        if (!activa || (!final && t<inicio+p.horizonte)) return;
        const bool completa=t>=inicio+p.horizonte;
        double r=0.;
        if (completa) {
            double gain=max(0.,h-base)/escala;
            r=log1p(gain);
            if (p.credito==1)
                r+=.25*asinh((z-actualBase)/escala);
            if (p.credito==2)
                r=log1p(gain/(1.+max(0.,zNativo-zDespues)/escala));
            r-=.12*log1p(max(0.,zNativo-zDespues)/escala)+.6*costo;
            if (accion && !aplicada) r-=.1;
            auto& visits=n[estado][accion];auto& score=q[estado][accion];
            score+=(r-score)/++visits;++actualizaciones;
        }
        log<<"cierre,"<<decision<<','<<it<<','<<t<<','<<estado<<','<<accion<<",0,0,"<<h<<','<<z<<','
           <<zNativo<<','<<completa<<','<<r<<','<<q[estado][accion]<<','<<n[estado][accion]<<','<<aplicada
           <<",0,0,0,0,-1,-1,"<<zDespues<<','<<costo<<'\n';
        activa=false;
    }

    bool decidir(long long it,double t,double h,double z,double zn,double edad,double limite) {
        if (activa || t-ultimo<p.espera || edad<p.espera || t+p.horizonte+2.>limite) return false;
        estado=2*int(edad>=3.*p.espera)+int(h-z>=escala);
        double u=double(rng())/4294967296., v=double(rng())/4294967296.;
        vector<int> opciones;
        double best=*max_element(q[estado].begin(),q[estado].end());
        for(int a=0;a<4;++a) if (u<.25 || q[estado][a]==best) opciones.push_back(a);
        accion=opciones[size_t(v*opciones.size())];activa=true;aplicada=false;
        inicio=ultimo=t;base=h;actualBase=z;zAntes=z;zNativo=zDespues=zn;costo=0.;
        ++decision;
        log<<"decision,"<<decision<<','<<it<<','<<t<<','<<estado<<','<<accion<<','<<u<<','<<v<<','<<h<<','<<z<<','
            <<zn<<",0,0,"<<q[estado][accion]<<','<<n[estado][accion]<<",0,0,0,0,0,-1,-1,"<<zn<<",0\n";
        return accion!=0;
    }

    Propuesta proponer(const Instancia &ins,const Solucion &actual,const MemoriaTabu &mem,bool unaArista) {
        Propuesta oferta;
        auto s=actual;
        const int ciudades=int(s.tour.size());
        if (p.familia>=3) {
            const int tramo=p.familia==3 ? max(2,ciudades*porcentaje(p.ancho,accion)/100)
                                        : max(2,ciudades*(12+4*accion)/100);
            oferta.inicio=1+int(propuestas()%unsigned(max(1,ciudades-tramo-1)));
            oferta.fin=min(ciudades-1,oferta.inicio+tramo);
            if (ruta_es_tabu(mem,aristas_agregadas(s.tour,oferta.inicio,oferta.fin),unaArista)) return {};
            reverse(s.tour.begin()+oferta.inicio,s.tour.begin()+oferta.fin+1);
        }
        const int m=int(ins.items.size());
        vector<long long> carga(ciudades);
        vector<int> pos(ciudades);
        long long peso=0;
        for(int k=0;k<ciudades;++k) pos[s.tour[k]]=k;
        for(int i=0;i<m;++i) if(s.seleccionados[i]){
            carga[pos[ins.items[i].ciudad]]+=ins.items[i].peso;peso+=ins.items[i].peso;
        }
        const double ratio=(ins.velocidadMaxima-ins.velocidadMinima)/ins.capacidad;
        vector<double> borde(ciudades);
        long long acumulado=0;
        for(int k=0;k<ciudades;++k) {
            acumulado+=carga[k];
            const double vel=max(ins.velocidadMinima,ins.velocidadMaxima-ratio*acumulado);
            borde[k]=distancia(ins.ciudades[s.tour[k]],ins.ciudades[s.tour[(k+1)%ciudades]])/(vel*vel);
        }
        for(int k=ciudades-2;k>=0;--k)borde[k]+=borde[k+1];
        vector<pair<double,int>> sacar, meter;
        vector<double> utilidad(m);
        vector<bool> tabu(m);
        for (const auto& entrada:mem.items) for(int i:entrada) if(i>=0)tabu[i]=true;
        int seleccionados=0;
        for(int i=0;i<m;++i) {
            const auto &item=ins.items[i];
            const int k=pos[item.ciudad];
            const double margen=item.ganancia-item.peso*ins.renta*ratio*borde[k];
            const double densidad=margen/item.peso;
            utilidad[i]=p.familia==4 ? densidad : margen;
            const double u=double(propuestas())/4294967296.;
            const bool local=oferta.inicio<0 || (k>=oferta.inicio && k<=oferta.fin);
            if(s.seleccionados[i]) {
                seleccionados+=local;
                if(local && !tabu[i]) {
                    const double orden=p.familia==0 ? u : p.familia==2 ? margen : densidad;
                    sacar.emplace_back(orden+.1*u*(p.familia!=0),i);
                }
            } else if(!tabu[i] && !bloqueado(i) && (local || p.familia==3)) {
                const double orden=p.familia==2 ? u : utilidad[i];
                meter.emplace_back(orden+.05*u*(p.familia!=2),i);
            }
        }
        if(sacar.empty()||meter.empty()) return {};
        const int k=min(int(sacar.size()),max(1,seleccionados*porcentaje(p.ancho,accion)/100));
        if(k<int(sacar.size()))nth_element(sacar.begin(),sacar.begin()+k,sacar.end());
        sacar.resize(k);
        sort(sacar.begin(),sacar.end());
        sort(meter.rbegin(),meter.rend());
        const double minimo=zNativo-1000.*escala*p.perdida;
        Propuesta mejor;
        const int dosis[3]={k,max(1,k/4),1};
        for(int d=0;d<3;++d) {
            if(d>0 && dosis[d]==dosis[d-1]) continue;
            auto reparada=s;
            auto candidata=oferta;
            long long ocupacion=peso;
            vector<pair<double,int>> restaurar;
            for(int a=0;a<dosis[d];++a) {
                const int id=sacar[a].second;
                reparada.seleccionados[id]=false;
                ocupacion-=ins.items[id].peso;
                restaurar.emplace_back(utilidad[id],id);
            }
            const int incorporaciones=max(1,dosis[d]/(p.familia==2?2:4));
            for(auto elegido:meter) {
                const int id=elegido.second;
                if(ins.items[id].peso>ins.capacidad-ocupacion) continue;
                reparada.seleccionados[id]=true;
                ocupacion+=ins.items[id].peso;
                candidata.cambios.push_back(id);
                if(++candidata.agregados>=incorporaciones) break;
            }
            if(!candidata.agregados) continue;
            sort(restaurar.rbegin(),restaurar.rend());
            for(auto entrada:restaurar) {
                const int id=entrada.second;
                const bool conservarUnRetiro=candidata.retirados==0 && id==restaurar.back().second;
                if(!conservarUnRetiro && ins.items[id].peso<=ins.capacidad-ocupacion) {
                    reparada.seleccionados[id]=true;
                    ocupacion+=ins.items[id].peso;
                } else {
                    candidata.cambios.push_back(id);
                    ++candidata.retirados;
                }
            }
            if(p.bloqueo) {
                const int dosificacion[3]={5,15,20};
                const int cantidad=max(1,candidata.retirados*dosificacion[accion-1]/100);
                auto primero=candidata.cambios.begin()+candidata.agregados;
                candidata.bloqueados.assign(primero,primero+cantidad);
                sort(candidata.bloqueados.begin(),candidata.bloqueados.end());
            }
            candidata.valor=evaluar_solucion(ins,reparada);
            if(candidata.valor.peso!=ocupacion || ocupacion>ins.capacidad || !isfinite(candidata.valor.gananciaNeta))
                throw runtime_error("MesetaRL propuesta factible distinta");
            if(candidata.valor.gananciaNeta>=minimo) return candidata;
            if(mejor.cambios.empty() || candidata.valor.gananciaNeta>mejor.valor.gananciaNeta)
                mejor=move(candidata);
        }
        return mejor;
    }

    void registrar(long long it,double t,const Propuesta &propuesta,bool aplica,double gasto) {
        costo=gasto;aplicada=aplica;
        zDespues=aplica?propuesta.valor.gananciaNeta:zNativo;
        if (aplica) {
            prohibidos=propuesta.bloqueados;bloqueos+=int(prohibidos.size());++aplicaciones;
        } else ++fallos;
        log<<"propuesta,"<<decision<<','<<it<<','<<t<<','<<estado<<','<<accion<<",0,0,"<<base<<','<<zAntes<<','
           <<zNativo<<",0,0,"<<q[estado][accion]<<','<<n[estado][accion]<<','<<aplica<<','<<propuesta.retirados<<','
           <<propuesta.agregados<<','<<prohibidos.size()<<','<<porcentaje(p.ancho,accion)<<','<<propuesta.inicio<<','
           <<propuesta.fin<<','<<zDespues<<','<<costo<<'\n';
    }

    void resumen() {
        ofstream f(out/"meseta.json");
        f<<"{\"perfil\":"<<comillas(spec)<<",\"seed\":"<<seed<<",\"decisiones\":"<<decision
         <<",\"aplicaciones\":"<<aplicaciones<<",\"bloqueos\":"<<bloqueos<<",\"fallos\":"<<fallos
         <<",\"actualizaciones\":"<<actualizaciones<<"}";
    }
};
static Agente agente;
}
