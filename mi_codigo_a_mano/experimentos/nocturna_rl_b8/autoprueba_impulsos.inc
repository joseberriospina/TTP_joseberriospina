    if (argc==2 && string(argv[1])=="probar_impulsos") {
        using namespace desvio_b8;
        const auto check=[](bool ok){ if (!ok) throw runtime_error("ImpulsosB8 invariante sintética"); };
        check(dentro_de_perdida(0.,2.) && dentro_de_perdida(10.,2.));
        check(!dentro_de_perdida(10.002,2.) && !dentro_de_perdida(-.002,2.));
        Impulsos slow;
        for (int i=0;i<32;++i) slow.observar_progreso(i,100.);
        check(!slow.progresoLento && !slow.preserva(100.01,100.));
        slow.observar_progreso(32,100.25);
        check(slow.progresoLento && slow.preserva(100.26,100.25) && !slow.preserva(100.28,100.25));
        slow.observar_progreso(33,101.);
        check(!slow.progresoLento && !slow.preserva(101.01,101.));
        for (const string &perfil : {"doble","dosis","ritmo","retorno"}) {
            Impulsos a;
            a.modo=perfil;
            a.pendiente=true;
            a.inicio=11;
            for (int k=0;k<acciones;++k) {
                a.accion=k;
                int count=0;
                for (long long iter=1;iter<140;++iter) count+=a.pendiente_en(iter);
                check(count==a.dosis(k));
                if (k) check(a.pendiente_en(11) && !a.pendiente_en(10));
                if (perfil=="ritmo" && k>2)
                    check(!a.pendiente_en(12) && a.pendiente_en(19) && a.pendiente_en(35));
            }
            a.accion=1;a.c0=100.;a.h0=110.;a.escala=1.;
            a.cerrar(137,112.,101.);
            check(a.pendiente && !a.actualizaciones);
            a.cerrar(138,112.,101.);
            check(!a.pendiente && a.actualizaciones==1 && abs(a.q[0][1]-log(3.)-
                  (perfil=="retorno"?.25:0.))<1e-12);
            a.pendiente=true;a.inicio=139;
            a.cerrar(140,112.,100.,true);
            check(a.actualizaciones==1 && a.incompletas==1 && !a.pendiente);
        }
        Impulsos extra;
        extra.modo="segundo"; extra.inicio=100; extra.accion=3; extra.pendiente=true;
        extra.h0=110.; extra.c0=100.; extra.escala=2.;
        check(extra.pendiente_en(116) && !extra.pendiente_en(101));
        check(!extra.autoriza_paso(116,110.,100.) && extra.autoriza_paso(100,110.,100.));
        extra.aplicadosVentana=1;
        check(extra.autoriza_paso(116,110.,99.) && !extra.autoriza_paso(116,110.,98.9));
        check(!extra.autoriza_paso(116,110.01,100.) && !extra.preserva(110.01,110.));
        Impulsos deuda;
        deuda.modo="deuda"; deuda.pendiente=true; deuda.inicio=1; deuda.accion=1;
        deuda.h0=100.; deuda.costoVentana=3.;
        deuda.cerrar(128,100.,99.);
        check(deuda.q[0][1]<0. && abs(deuda.q[0][1]+.15*log(4.))<1e-12);
        Impulsos largo;
        largo.modo="largo"; largo.pendiente=true; largo.inicio=1; largo.h0=100.;
        largo.cerrar(128,101.,100.);
        largo.cerrar(511,102.,100.);
        check(largo.pendiente && largo.actualizaciones==0 && largo.reserva_efectiva()==75.);
        largo.cerrar(512,103.,100.);
        check(abs(largo.q[0][0]-.25*log(2.)-.75*log(4.))<1e-12);
        extra.modo="cruce";
        check(extra.estado_desde(105.,104.,60.,1)==0 && extra.estado_desde(105.,104.,3.,2)==2);
#include "autoprueba_nocturna.inc"
        cout<<"IMPULSOS_OK";
        return 0;
    }
    if (argc==4 && string(argv[1])=="azar_impulsos") {
        mt19937 rng(stoul(argv[2]) ^ 0x6c187ad9U);
        uniform_real_distribution<double> u01(0.,1.);
        ifstream trace(argv[3]);
        if (!trace) throw runtime_error("ImpulsosB8 falta traza de azar");
        int decisions=0;
        for (string line;getline(trace,line);) {
            if (line.find("\"evento\":\"decision\"")==string::npos) continue;
            const auto u=line.find("\"u\":"), v=line.find("\"v\":");
            if (u==string::npos || v==string::npos ||
                stod(line.substr(u+4))!=u01(rng) || stod(line.substr(v+4))!=u01(rng))
                throw runtime_error("ImpulsosB8 azar distinto");
            ++decisions;
        }
        cout<<decisions;
        return 0;
    }
