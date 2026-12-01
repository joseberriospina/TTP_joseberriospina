// Estado operacional. Los archivos de salida se abren de nuevo al reanudar.
namespace checkpoint_io{
template<class IO>void medida(IO&w,MedidasAux&m){w(m.poolRutas,m.poolEval,m.poolCompletas,m.regRutas,m.regEval,m.regCompletas,m.regPrevistas,m.regSinPuntaje,m.poolCosto,m.regCosto,m.preparar);}
inline void escribir(Escritura&w,const MedidasAux&m){medida(w,const_cast<MedidasAux&>(m));}
inline void leer(Lectura&w,MedidasAux&m){medida(w,m);}
template<class IO>void resumen(IO&w,ResumenAccion&m){w(m.m,m.activaciones,m.credito,m.paraRegion);}
inline void escribir(Escritura&w,const ResumenAccion&m){resumen(w,const_cast<ResumenAccion&>(m));}
inline void leer(Lectura&w,ResumenAccion&m){resumen(w,m);}
}
template<class IO>static void campos_globales(IO&w){
    libera.campos(w);
    selector.campos(w);
    objetosRL.campos(w);
    if(censoD20.activa)throw runtime_error("Captura con decision censo activa");
    w(censoD20.politica,censoD20.azar,censoD20.q,censoD20.visitas,censoD20.decisiones,censoD20.actualizaciones,censoD20.estado,censoD20.accion,censoD20.escala,censoD20.ultimoPremio,censoD20.costo,censoD20.activa,censoAplicados);
    auto&s=supervisor;
    w(s.politica,s.cobertura,s.credito,s.azar,s.azarPropuestas,s.q,s.visitas,
      s.alfa,s.epsilon,s.intervalo,s.escala,s.cuota,s.rafaga,s.cada,s.congelar,
      s.inicio,s.ganancia,s.costo,s.costoPropio,s.costoPreparar,s.ultimoAux,s.mayorAux,
      s.uGreedy,s.uAzar,s.uEpsilon,s.estado,s.observado,s.accion,s.sinAprender,
      s.iterInicio,s.decisiones,s.actualizaciones,s.influencias,s.activaciones,
      s.activa,s.explora,s.calentamiento,s.contextual,s.actualizo,s.qDecision,s.nDecision,
      s.detalle,s.minimo,s.trabajo,s.auxSinRegion,s.regSinEval,s.creditoSuma,s.creditoMin,s.creditoMax,
      s.w1,s.w2,s.w3,s.w1t,s.w2t,s.w3t,s.cambio,s.prior1,s.prior2,s.prior3,
      s.creditoAcumulado,s.costoAcumulado,s.tareaCensurada,s.feedback,s.denominador,s.prefGan,s.prefCosto,s.prefVisto);
    auto&t=tareas;
    if(t.activa||s.activa)throw runtime_error("Solo capturar entre tareas e iteraciones completas");
    w(t.habilitada,t.prospectiva,t.derechoBase,t.instanteBase,
      t.activa,t.completas,t.censuradas,t.gastado,t.mayor,t.muestreo,t.controlAncho,t.rutasMax,t.regionesMax,t.anchoActivo,
      t.disponibles,t.seleccionadas,t.globalesDisponibles,t.globalesElegidas,t.previstasPool,t.previstasRegion,t.antes,
      t.ordinario,t.despuesPool,t.despuesRegional,t.costoRegionalAntes,t.costoRegional,t.firmaPool,t.banco,t.azarBanco,
      t.ganancias,t.costesReg,t.costesTot,t.vistos);
    auto&c=coord;
    w(c.politica,c.azar,c.pesos,c.escala,c.presupuesto,c.espera,c.costo,c.oportunidades,
      c.actualizaciones,c.exploraciones,c.influencias,c.propuestas,c.mascaras,c.factibles,
      c.admisibles,c.ventajas,c.sumaMargen,c.ultimoElegido);
    auto&r=cartera;
    w(r.politica,r.azar,r.cuota,r.cada,r.maxVentana,r.ultimo,r.costo,r.mayorVentana,r.maxRutas,
      r.activaciones,r.rutas,r.evaluaciones,r.admisibles,r.ventajas,r.aplicados,r.sinCambios,r.paradas,
      r.prueba,r.regionalActivo,r.rutaPrueba.inicio,r.rutaPrueba.medio,r.rutaPrueba.fin,r.rutaPrueba.patron,r.rutaPrueba.origen);
    w(poolEvaluadas,poolCompletas,diagReg.intentos,diagReg.completas,diagReg.previstas,diagReg.sinPuntaje,
      perfilRep.activo,perfilRep.copia,perfilRep.puntaje,perfilRep.orden,perfilRep.evaluacion,
      perfilRep.intentos,perfilRep.sinPuntaje,perfilRep.completos,perfilRep.tabues,perfilRep.aspiran,
      perfilRep.sinCambios,perfilRep.objetos,perfilRep.noCaben);
    if(interv.activa||diagnosticoAux||cartera.prueba)throw runtime_error("Modo de prueba ajeno al checkpoint completo");
}
static string bytes_completos(const EstadoCheckpointTS&e){
    ostringstream f(ios::binary);checkpoint_io::Escritura w{f};
    w(string("TTP_NOCTURNA_RL_B8_COMPLETO_1"),uint64_t(0x0102030405060708ULL),e);campos_globales(w);return f.str();
}
static EstadoCheckpointTS leer_completo_bytes(const string&b){
    istringstream f(b,ios::binary);checkpoint_io::Lectura w{f};string version;uint64_t marca;EstadoCheckpointTS e;
    w(version,marca,e);
    if(version!="TTP_NOCTURNA_RL_B8_COMPLETO_1"||marca!=0x0102030405060708ULL)throw runtime_error("Version completa incompatible");
    campos_globales(w);
    if(f.peek()!=char_traits<char>::eof())throw runtime_error("Checkpoint incompleto");
    if(bytes_completos(e)!=b)throw runtime_error("La restauracion no conserva todos los bits");return e;
}
static EstadoCheckpointTS leer_completo(const fs::path&p){
    ifstream f(p,ios::binary);if(!f)throw runtime_error("Falta checkpoint completo");
    string b((istreambuf_iterator<char>(f)),{});auto e=leer_completo_bytes(b);
    if(e.resultado.iteracionParcial)throw runtime_error("No reanudar un cierre temporal parcial");
    return e;
}
static void guardar_completo(const EstadoCheckpointTS&e,const fs::path&p){
    string b=bytes_completos(e);auto vuelta=leer_completo_bytes(b);
    if(bytes_completos(vuelta)!=b)throw runtime_error("Serializacion altera estado");
    auto temporal=p;temporal+=".temporal";
    {ofstream f(temporal,ios::binary);f.write(b.data(),b.size());if(!f)throw runtime_error("Fallo al guardar captura completa");}
    fs::rename(temporal,p);
}
struct DiagnosticoCredito{
    vector<double> tiempos;size_t siguiente=0;fs::path out;const Instancia*instancia=nullptr;
    bool eventos=false,sintetica=false,eventoTerminal=false;string buffer;
    EstadoCheckpointTS fotoBuffer;double auxBuffer=0;long long decisionBuffer=0,actualizacionesBuffer=0;
    long long observaciones=0;double costeObservador=0;
    void evento(const EstadoCheckpointTS&e){
        observaciones++;
        if(!buffer.empty()&&supervisor.activa&&supervisor.ganancia>0){
            if(supervisor.decisiones!=decisionBuffer+1)throw runtime_error("Buffer no corresponde al intervalo positivo");
            string vivoAntes=bytes_completos(e);
            auto dir=out/"captura_0";fs::create_directory(dir);
            auto temporal=dir/"estado.temporal";
            {ofstream f(temporal,ios::binary);f.write(buffer.data(),buffer.size());if(!f)throw runtime_error("No se pudo guardar buffer");}
            fs::rename(temporal,dir/"estado.bin");
            ::guardar(dir/"actual.txt",*instancia,fotoBuffer.actual);
            ::guardar(dir/"mejor.txt",*instancia,fotoBuffer.resultado.mejor);
            {ofstream f(dir/"meta.temporal");f<<setprecision(17)
                <<"{\"tiempo\":"<<fotoBuffer.segundos<<",\"iteraciones\":"<<fotoBuffer.resultado.iteraciones
                <<",\"semilla\":"<<fotoBuffer.parametros.semilla<<",\"z_actual\":"<<fotoBuffer.valorActual.gananciaNeta
                <<",\"z_mejor\":"<<fotoBuffer.resultado.evaluacion.gananciaNeta
                <<",\"decisiones\":"<<decisionBuffer<<",\"actualizaciones\":"<<actualizacionesBuffer
                <<",\"auxiliar\":"<<auxBuffer<<",\"largos\":[10,10],\"restauracion_exacta\":true"
                <<",\"seleccion\":\"primer_intervalo_positivo\",\"evento_inicio\":"<<supervisor.inicio
                <<",\"evento_fin\":"<<e.segundos<<",\"evento_decision\":"<<supervisor.decisiones
                <<",\"evento_accion\":"<<supervisor.accion<<",\"evento_ganancia\":"<<supervisor.ganancia
                <<",\"evento_costo\":"<<supervisor.costo<<",\"evento_terminal\":"<<eventoTerminal
                <<",\"evento_iteracion_parcial\":"<<e.resultado.iteracionParcial<<",\"prueba_sintetica\":"<<sintetica<<"}";
                if(!f)throw runtime_error("Meta evento incompleta");}
            fs::rename(dir/"meta.temporal",dir/"meta.json");
            if(bytes_completos(e)!=vivoAntes)throw runtime_error("Guardar el pasado altera al padre vivo");
            siguiente=1;buffer.clear();fotoBuffer=EstadoCheckpointTS();
        }else{
            buffer=bytes_completos(e);fotoBuffer=e;
            auxBuffer=coord.costo+cartera.costo+supervisor.costoPreparar;
            decisionBuffer=supervisor.decisiones;actualizacionesBuffer=supervisor.actualizaciones;
        }
    }
    long long capturaIter=0;bool detener=false;int forzar=0;
    double base=0,duracion=30,inicioReal=0,finForzado=0,creditoBase=0,costoBase=0,creditoLocal=0,costoLocal=0;
    long long decisionPrimera=0;bool iniciada=false,liberada=false;
    bool necesita(long long it,double t)const{
        if(capturaIter>0)return it==capturaIter;
        if(eventos)return siguiente==0&&(!supervisor.activa||t-supervisor.inicio>=supervisor.intervalo);
        return siguiente<tiempos.size()&&t>=tiempos[siguiente]&&
            (!supervisor.activa||t-supervisor.inicio>=supervisor.intervalo);
    }
    void guardar(const EstadoCheckpointTS&e){
        if(eventos){auto t=chrono::steady_clock::now();evento(e);costeObservador+=chrono::duration<double>(chrono::steady_clock::now()-t).count();return;}
        auto dir=out/("captura_"+to_string(siguiente));fs::create_directory(dir);
        guardar_completo(e,dir/"estado.bin");
        ::guardar(dir/"actual.txt",*instancia,e.actual);::guardar(dir/"mejor.txt",*instancia,e.resultado.mejor);
        auto temporal=dir/"meta.temporal";
        {ofstream f(temporal);f<<setprecision(17)<<"{\"tiempo\":"<<e.segundos<<",\"iteraciones\":"<<e.resultado.iteraciones
          <<",\"semilla\":"<<e.parametros.semilla<<",\"z_actual\":"<<e.valorActual.gananciaNeta
          <<",\"z_mejor\":"<<e.resultado.evaluacion.gananciaNeta<<",\"decisiones\":"<<supervisor.decisiones
          <<",\"actualizaciones\":"<<supervisor.actualizaciones<<",\"auxiliar\":"<<coord.costo+cartera.costo+supervisor.costoPreparar
          <<",\"largos\":[10,10],\"restauracion_exacta\":true}";if(!f)throw runtime_error("Fallo meta captura");}
        fs::rename(temporal,dir/"meta.json");siguiente++;
    }
    void accion(double t,double mejor,long long it){
        if(forzar&&iniciada&&!liberada&&t-base>=duracion){
            supervisor.cerrar(t,it,false);finForzado=t;
            creditoLocal=supervisor.creditoAcumulado-creditoBase;costoLocal=supervisor.costoAcumulado-costoBase;
            liberada=true;
        }
        supervisor.antes(t,mejor,it);
        if(forzar&&!iniciada){
            creditoBase=supervisor.creditoAcumulado;costoBase=supervisor.costoAcumulado;
            decisionPrimera=supervisor.decisiones;inicioReal=t;iniciada=true;
        }
        if(forzar&&!liberada){supervisor.accion=forzar;coord.politica=(forzar&1)?"continua":"base";cartera.regionalActivo=forzar&2;}
    }
};
static DiagnosticoCredito diag;
