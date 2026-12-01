#pragma once
#include <optional>

namespace desvio_b8 {
constexpr double espera = 6.0;
constexpr double atrasoLargo = 25.0;
constexpr double epsilon = .25;
constexpr double perdidaMaxima = 5.0;
constexpr double reserva = 28.0;
constexpr int ventana = 128;
constexpr int acciones = 5;
constexpr int referenciaProgreso = 32;
constexpr double umbralProgreso = .5;
constexpr double protegeRecord = .02;

int componente(int tipo) { return tipo == 2 || tipo == 3 ? 1 : 0; }
bool ordinario(const RegistroCandidato &r) {
    return r.tipo >= 1 && r.tipo <= 6 && r.origenMuestra != "censo_adyacente";
}

struct Alternativa {
    int indice = -1;
    RegistroCandidato movimiento;
};

bool dentro_de_perdida(double perdida, double escala) {
    return isfinite(perdida) && perdida >= -1e-6 && perdida <= perdidaMaxima*escala+1e-6;
}

#include "perfiles_nocturnos.h"

struct Impulsos {
    string modo = "off";
    const PerfilN *perfil = nullptr;
    double avanceDecidido = 0.;
    fs::path salida;
    ofstream traza;
    mt19937 azar;
    array<array<double,acciones>,4> q{};
    array<array<long long,acciones>,4> visitas{};
    array<double,referenciaProgreso> historicos{};
    double escala = 1, h0 = 0, c0 = 0;
    double avanceReciente = 0, costoVentana = 0, gananciaTemprana = 0;
    int aplicadosVentana = 0;
    int estado = 0, accion = 0, distinto = 0;
    long long inicio = 0, decisiones = 0, actualizaciones = 0, desvios = 0, incompletas = 0;
    long long cambiosAprendidos = 0, equivalentes = 0;
    bool pendiente = false;
    bool progresoLento = false;
    bool congelarValoraciones = false;

    bool activo() const { return modo != "off"; }

    bool nuevo() const {
        return perfil || modo=="deuda" || modo=="segundo" || modo=="largo" || modo=="cruce";
    }
    int horizonte() const { return modo=="largo" ? 512 : ventana; }
    double reserva_efectiva() const { return modo=="largo" ? 75. : reserva; }
    bool multiple() const { return modo=="segundo" || (!nuevo() && modo!="doble"); }

    bool autoriza_paso(long long iter, double h, double actual) const {
        if (perfil) {
            if (iter==inicio) return true;
            if (aplicadosVentana!=(iter-inicio)/intervalo(accion) || h>h0+1e-6) return false;
            if (perfil->patron==PatronN::recuperado) return actual>=c0-.5*escala;
            if (perfil->patron==PatronN::racha) return costoVentana<=escala;
            return true;
        }
        if (modo!="segundo" || iter==inicio) return true;
        return aplicadosVentana==1 && h<=h0+1e-6 && actual>=c0-.5*escala;
    }

    void abrir(const string &perfil, unsigned seed, double inicial, const fs::path &out, bool rama) {
        if (!rama) {
            modo = perfil;
            azar.seed(seed ^ 0x6c187ad9U);
            escala = max(1., abs(inicial)*.0001);
        }
        this->perfil=perfil_n(modo);
        if (modo != perfil || (activo() && modo!="doble" && modo!="dosis" &&
                               modo!="ritmo" && modo!="retorno" && !nuevo()))
            throw runtime_error("ImpulsosB8 perfil incompatible");
        salida = out;
        if (activo()) {
            traza.open(out/"selector.jsonl");
            traza << setprecision(17);
            if (!traza) throw runtime_error("ImpulsosB8 falta traza");
        }
    }

    int dosis(int a) const {
        if (a==0) return 0;
        if (perfil && perfil->patron==PatronN::racha) return a<=2 ? 1 : 3;
        if (modo=="doble" || (nuevo() && modo!="segundo")) return 2;
        if (modo=="segundo") return a<=2 ? 1 : 2;
        return modo!="ritmo" && a<=2 ? 1 : 4;
    }

    int intervalo(int a) const {
        if (a && perfil && perfil->patron==PatronN::recuperado) return 16;
        if (a>2 && perfil && perfil->patron==PatronN::racha) return 4;
        return a>2 && modo=="segundo" ? 16 : modo=="ritmo" && a>2 ? 8 : 1;
    }
    int direccion(int a) const { return (a-1)%2; }
    int estado_desde(double h, double actual, double edad, int nativo) const {
        return 2*(modo=="cruce" ? componente(nativo) : int(edad>=atrasoLargo))+int(h-actual>=escala);
    }

    bool pendiente_en(long long iter) const {
        if (!pendiente || !accion) return false;
        const long long offset = iter-inicio;
        const int paso = intervalo(accion);
        return offset>=0 && offset%paso==0 && offset/paso<dosis(accion);
    }

    bool sondear(long long iter, double t, double tMejor, double fin) const {
        return pendiente ? pendiente_en(iter) : (t-tMejor>=espera || progresoLento) && fin-t>=reserva_efectiva();
    }

    void observar_progreso(long long iter, double h) {
        auto &entrada=historicos[iter%referenciaProgreso];
        avanceReciente=h-entrada;
        progresoLento=iter>=referenciaProgreso && avanceReciente<=umbralProgreso*escala;
        entrada=h;
    }

    bool preserva(double zn, double h) const {
        return zn<=h || (!nuevo() && progresoLento && zn-h<=protegeRecord*escala);
    }

    int elegir(int mask, int s, double u, double v) const {
        array<int,acciones> opciones{};
        int n = 0;
        double mejor = -numeric_limits<double>::infinity();
        for (int a=0; a<acciones; ++a) if (mask & (1<<a)) mejor = max(mejor,q[s][a]);
        for (int a=0; a<acciones; ++a)
            if ((mask & (1<<a)) && (u<epsilon || q[s][a]==mejor)) opciones[n++] = a;
        if (!n) throw runtime_error("ImpulsosB8 máscara vacía");
        return opciones[min(n-1,int(v*n))];
    }

    int mascara(const array<Alternativa,2> &ofertas) const {
        int mask=1;
        for (int c=0; c<2; ++c) if (ofertas[c].indice>=0) {
            mask|=1<<(c+1);
            if (multiple()) mask|=1<<(c+3);
        }
        return mask;
    }

    void decidir(double t, double h, double actual, int nativo, int mask,
                const array<Alternativa,2> &ofertas, long long iter, double edad, double zn) {
        estado = estado_desde(h,actual,edad,nativo);
        uniform_real_distribution<double> u01(0.,1.);
        const double u=u01(azar), v=u01(azar);
        accion=elegir(mask,estado,u,v);
        const int inicial=elegir(mask,estado,0.,v);
        distinto=int(accion!=inicial);
        inicio=iter; h0=h; c0=actual; pendiente=true; ++decisiones;
        costoVentana=gananciaTemprana=0.; aplicadosVentana=0;
        traza << "{\"evento\":\"decision\",\"k\":"<<decisiones<<",\"t\":"<<t<<",\"iter\":"<<iter
              <<",\"h\":"<<h<<",\"c\":"<<actual<<",\"nativo\":"<<nativo<<",\"zn\":"<<zn
              <<",\"edad\":"<<edad<<",\"lento\":"<<progresoLento<<",\"avance\":"<<avanceReciente
              <<",\"mask\":"<<mask<<",\"s\":"<<estado<<",\"a\":"<<accion
              <<",\"u\":"<<u<<",\"v\":"<<v<<",\"inicial\":"<<inicial
              <<",\"dosis\":"<<dosis(accion)<<",\"paso\":"<<intervalo(accion)
              <<",\"tipo0\":"<<ofertas[0].movimiento.tipo<<",\"z0\":"<<ofertas[0].movimiento.valor.gananciaNeta
              <<",\"tipo1\":"<<ofertas[1].movimiento.tipo<<",\"z1\":"<<ofertas[1].movimiento.valor.gananciaNeta<<"}\n";
    }

    void aplicado(long long iter, int tipo, int nativo, double z, double zn, double h,
                  double actual, bool testigo) {
        if (!pendiente_en(iter) || componente(tipo)!=direccion(accion))
            throw runtime_error("ImpulsosB8 movimiento fuera de la acción");
        ++desvios; ++aplicadosVentana;
        costoVentana+=max(0.,zn-z);
        cambiosAprendidos+=distinto;
        traza << "{\"evento\":\"desvio\",\"k\":"<<decisiones<<",\"iter\":"<<iter
              <<",\"tipo\":"<<tipo<<",\"nativo\":"<<nativo<<",\"z\":"<<z<<",\"zn\":"<<zn
              <<",\"h\":"<<h<<",\"c\":"<<actual<<",\"lento\":"<<progresoLento<<",\"avance\":"<<avanceReciente
              <<",\"testigo\":"<<testigo<<"}\n";
    }

    void cerrar(long long iter, double h, double actual, bool terminal=false) {
        if (!pendiente) return;
        const long long trabajo=iter-inicio+1;
        if (modo=="largo" && trabajo==ventana) gananciaTemprana=log1p(max(0.,h-h0)/escala);
        const bool completa=trabajo>=horizonte();
        if (!completa && !terminal) return;
        const double ganancia=log1p(max(0.,h-h0)/escala);
        const double recupera=modo=="retorno" ? .25*clamp((actual-c0)/escala,-1.,1.) : 0.;
        double credito=ganancia+recupera;
        if (modo=="deuda") credito-=.15*log1p(costoVentana/escala);
        if (modo=="largo") credito=.25*gananciaTemprana+.75*ganancia;
        if (perfil) credito=credito_n(h);
        const double r=completa ? credito : 0.;
        double &valor=q[estado][accion];
        const double previo=valor;
        if (completa) {
            auto &n=visitas[estado][accion];
            ++n;
            if (!congelarValoraciones) {
                valor+=(r-valor)/n;
                ++actualizaciones;
            }
        } else ++incompletas;
        traza << "{\"evento\":\"cierre\",\"k\":"<<decisiones<<",\"iter\":"<<iter<<",\"h\":"<<h
              <<",\"c\":"<<actual<<",\"completa\":"<<completa<<",\"r\":"<<r
              <<",\"previo\":"<<previo<<",\"q\":"<<valor<<"}\n";
        pendiente=false;
    }

#include "decisiones_nocturnas.inc"

    template<class IO> void campos(IO &w) {
        w(modo,azar,q,visitas,historicos,escala,h0,c0,avanceReciente,estado,accion,distinto,inicio,
          decisiones,actualizaciones,desvios,incompletas,cambiosAprendidos,equivalentes,pendiente,progresoLento,
          costoVentana,gananciaTemprana,aplicadosVentana,avanceDecidido);
        perfil=perfil_n(modo);
    }

    void guardar_resumen(const fs::path &out) {
        if (activo()) { traza.flush(); if (!traza) throw runtime_error("ImpulsosB8 no guardó la traza"); }
        ofstream f(out/"selector_resumen.json");
        f << setprecision(17)<<"{\"modo\":"<<comillas(modo)<<",\"escala\":"<<escala
          <<",\"decisiones\":"<<decisiones<<",\"actualizaciones\":"<<actualizaciones
          <<",\"desvios\":"<<desvios<<",\"incompletas\":"<<incompletas
          <<",\"cambios_aprendidos\":"<<cambiosAprendidos<<",\"equivalentes\":"<<equivalentes;
        if (congelarValoraciones) f << ",\"valoraciones_congeladas\":true";
        f << "}";
        if (!f) throw runtime_error("ImpulsosB8 no guardó el resumen");
    }
};

Solucion aplicar_copia(const Instancia &i, const Solucion &s, const DistanciasRuta &d,
                       const MemoriaTabu &memoria, bool unaArista, const RegistroCandidato &r) {
    Solucion copia=s;
    if (r.tipo == 2 || r.tipo == 3) {
        if (item_es_tabu(memoria,r.item)||item_es_tabu(memoria,r.segundoItem))
            throw runtime_error("ImpulsosB8 candidato KP tabú");
        copia.seleccionados[r.item]=!copia.seleccionados[r.item];
        if (r.tipo==3) copia.seleccionados[r.segundoItem]=!copia.seleccionados[r.segundoItem];
        return copia;
    }
    auto distancias=d;
    Aristas agregadas;
    switch(r.tipo) {
    case 1: {
        agregadas=aristas_agregadas(s.tour,r.inicio,r.fin);
        Reversion2optConDistancias m(i,copia.tour,distancias,r.inicio,r.fin); m.confirmar();
        break;
    }
    case 4: {
        agregadas=aristas_reubicacion_agregadas(s.tour,r.inicio,r.fin);
        ReubicacionConDistancias m(i,copia.tour,distancias,r.inicio,r.fin); m.confirmar();
        break;
    }
    case 5: {
        agregadas=aristas_ciudades_agregadas(s.tour,r.inicio,r.fin);
        IntercambioCiudadesConDistancias m(i,copia.tour,distancias,r.inicio,r.fin); m.confirmar();
        break;
    }
    case 6: {
        CandidatoTresopt c{r.inicio,r.medio,r.fin,r.patron,""};
        auto ar=aristas_tresopt(s.tour,c,false);
        agregadas.primera=ar[0]; agregadas.segunda=ar[1]; agregadas.tercera=ar[2];
        TresoptConDistancias m(i,copia.tour,distancias,c); m.confirmar();
        break;
    }
    default: throw runtime_error("ImpulsosB8 operador inesperado");
    }
    if (ruta_es_tabu(memoria,agregadas,unaArista))
        throw runtime_error("ImpulsosB8 candidato de ruta tabú");
    return copia;
}
}
