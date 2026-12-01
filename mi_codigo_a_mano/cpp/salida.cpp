#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#include "salida.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <locale>
#include <stdexcept>
using namespace std;

static void texto_json(ostream &archivo, const string &texto){
    const char *digitos = "0123456789abcdef";
    archivo << '"';
    for(unsigned char caracter : texto){
        if(caracter == '"') archivo << "\\\"";
        else if(caracter == '\\') archivo << "\\\\";
        else if(caracter < 32){
            archivo << "\\u00" << digitos[caracter >> 4] << digitos[caracter & 15];
        }
        else archivo << caracter;
    }
    archivo << '"';
}

Json::Json(ostream &salida, int espacios) : archivo(salida), sangria(espacios){
    archivo.imbue(locale::classic());
    archivo << setprecision(17) << '{';
}

void Json::clave(const string &nombre){
    if(!primero) archivo << ',';
    archivo << '\n' << string(sangria + 2, ' ');
    texto_json(archivo, nombre);
    archivo << ": ";
    primero = false;
}

void Json::texto(const string &nombre, const string &valor){
    clave(nombre);
    texto_json(archivo, valor);
}

void Json::entero(const string &nombre, long long valor){
    clave(nombre);
    archivo << valor;
}

void Json::natural(const string &nombre, unsigned long long valor){
    clave(nombre);
    archivo << valor;
}

void Json::numero(const string &nombre, double valor){
    if(!isfinite(valor)) throw runtime_error("Valor no finito en el campo JSON: " + nombre);
    clave(nombre);
    archivo << valor;
}

void Json::logico(const string &nombre, bool valor){
    clave(nombre);
    archivo << (valor ? "true" : "false");
}

void Json::lista(const string &nombre, const vector<string> &valores){
    clave(nombre);
    archivo << '[';
    for(size_t i = 0; i < valores.size(); i++){
        if(i > 0) archivo << ',';
        texto_json(archivo, valores[i]);
    }
    archivo << ']';
}

void Json::objeto(const string &nombre, const function<void(Json &)> &contenido){
    clave(nombre);
    Json objeto(archivo, sangria + 2);
    contenido(objeto);
    objeto.cerrar();
}

void Json::cerrar(){
    archivo << '\n' << string(sangria, ' ') << '}';
}

static void reservar_archivo(const filesystem::path &ruta){
#ifdef _WIN32
    HANDLE archivo = CreateFileW(ruta.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                                 nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if(archivo == INVALID_HANDLE_VALUE)
        throw runtime_error("No se pudo reservar una salida nueva: " + ruta.string());
    CloseHandle(archivo);
#else
    int archivo = open(ruta.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0666);
    if(archivo < 0) throw runtime_error("No se pudo reservar una salida nueva: " + ruta.string());
    close(archivo);
#endif
}

SalidasCorrida::SalidasCorrida(const string &salida, const string &instancia,
                             unsigned int semilla, bool historialCompleto)
                             : prefijo(salida), bloqueo(salida + ".reserva"){
    filesystem::path carpeta = filesystem::path(prefijo).parent_path();
    if(!carpeta.empty()) filesystem::create_directories(carpeta);
    if(!filesystem::create_directory(bloqueo))
        throw runtime_error("El prefijo esta reservado por otra corrida. Usa otro prefijo.");

    vector<filesystem::path> creados;
    filesystem::path carpetaGecco = prefijo + ".gecco";
    bool geccoCreada = false;
    try{
        for(const char *extension : {".resumen.json", ".estado.json", ".solucion.txt",
                                    ".inicial.txt", ".progreso.csv", ".candidatos.csv",
                                    ".mejoras.csv", ".inicializacion.csv"}){
            archivos.push_back(prefijo + extension);
        }
        for(const string &ruta : archivos){
            if(filesystem::exists(ruta))
                throw runtime_error("El prefijo ya tiene resultados. Usa otro para no sobrescribirlos.");
        }
        if(filesystem::exists(carpetaGecco))
            throw runtime_error("El prefijo ya tiene resultados. Usa otro para no sobrescribirlos.");
        if(!historialCompleto){
            auto candidato = find(archivos.begin(), archivos.end(), prefijo + ".candidatos.csv");
            archivos.erase(candidato);
        }
        for(const string &ruta : archivos){
            reservar_archivo(ruta);
            creados.push_back(ruta);
        }
        geccoCreada = filesystem::create_directory(carpetaGecco);
        if(!geccoCreada) throw runtime_error("La carpeta de salida GECCO ya existe.");
        long long instante = chrono::duration_cast<chrono::milliseconds>(
            chrono::system_clock::now().time_since_epoch()).count();
        archivoGecco = filesystem::path(instancia).filename().string()
                     + ".doble_tabu_s" + to_string(semilla) + "." + to_string(instante);
        rutaGecco = carpetaGecco / archivoGecco;
        reservar_archivo(rutaGecco);
        creados.push_back(rutaGecco);
        archivos.push_back(rutaGecco.string());
        reservada = true;
    }
    catch(...){
        error_code error;
        for(const filesystem::path &ruta : creados) filesystem::remove(ruta, error);
        if(geccoCreada) filesystem::remove(carpetaGecco, error);
        filesystem::remove(bloqueo, error);
        throw;
    }
}

SalidasCorrida::~SalidasCorrida(){
    if(reservada){
        error_code error;
        filesystem::remove(bloqueo / "estado.tmp", error);
        filesystem::remove(bloqueo, error);
    }
}

static void cerrar_archivo(ofstream &archivo, const string &ruta){
    archivo.close();
    if(!archivo) throw runtime_error("No se pudo completar la escritura: " + ruta);
}

static void reemplazar_estado(const filesystem::path &temporal, const filesystem::path &destino){
#ifdef _WIN32
    if(!MoveFileExW(temporal.c_str(), destino.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw runtime_error("No se pudo actualizar el estado de la corrida.");
#else
    filesystem::rename(temporal, destino);
#endif
}

void escribir_estado(const SalidasCorrida &salidas, const string &estado,
                     const string &etapa, const string &motivo, const string &error,
                     double segundos, double cpu){
    filesystem::path temporal = salidas.bloqueo / "estado.tmp";
    ofstream archivo(temporal);
    if(!archivo) throw runtime_error("No se pudo escribir el estado de la corrida.");
    Json json(archivo);
    json.entero("esquema_version", 2);
    json.texto("estado", estado);
    json.texto("etapa", etapa);
    json.texto("motivo_fin", motivo);
    json.texto("error", error);
    json.logico("salidas_parciales", estado != "completada");
    json.lista("archivos", salidas.archivos);
    json.lista("archivos_parciales", estado == "completada" ? vector<string>{} : salidas.archivos);
    json.numero("segundos_hasta_estado", segundos);
    json.numero("segundos_cpu_hasta_estado", cpu);
    json.texto("alcance_tiempo", "Desde el comienzo de main hasta antes de escribir este estado.");
    json.cerrar();
    archivo << '\n';
    cerrar_archivo(archivo, temporal.string());
    reemplazar_estado(temporal, salidas.prefijo + ".estado.json");
}

void guardar_solucion(const string &ruta, const Instancia &instancia, const Solucion &solucion){
    ofstream archivo(ruta);
    if(!archivo) throw runtime_error("No se pudo escribir: " + ruta);
    archivo << "TOUR " << solucion.tour.size() << '\n';
    for(int ciudad : solucion.tour) archivo << ciudad + 1 << ' ';
    archivo << '\n';
    int elegidos = 0;
    for(bool elegido : solucion.seleccionados) if(elegido) elegidos++;
    archivo << "ITEMS " << elegidos << '\n';
    for(size_t i = 0; i < solucion.seleccionados.size(); i++){
        if(solucion.seleccionados[i]) archivo << instancia.items[i].id << ' ';
    }
    archivo << '\n';
    cerrar_archivo(archivo, ruta);
}

void guardar_gecco(const SalidasCorrida &salidas, const Instancia &instancia,
                   const Solucion &solucion){
    ofstream archivo(salidas.rutaGecco);
    if(!archivo) throw runtime_error("No se pudo escribir la salida GECCO.");
    archivo << '[';
    for(size_t i = 0; i < solucion.tour.size(); i++){
        if(i > 0) archivo << ',';
        archivo << solucion.tour[i] + 1;
    }
    archivo << "]\n[";
    bool primero = true;
    for(size_t i = 0; i < solucion.seleccionados.size(); i++){
        if(solucion.seleccionados[i]){
            if(!primero) archivo << ',';
            archivo << instancia.items[i].id;
            primero = false;
        }
    }
    archivo << "]\n";
    cerrar_archivo(archivo, salidas.rutaGecco.string());
}

static void escribir_evaluacion(Json &json, const Evaluacion &evaluacion, double renta){
    json.entero("peso", evaluacion.peso);
    json.entero("ganancia_objetos", evaluacion.gananciaObjetos);
    json.numero("distancia", evaluacion.distancia);
    json.numero("tiempo_viaje", evaluacion.tiempo);
    json.numero("alquiler", renta * evaluacion.tiempo);
    json.numero("ganancia_neta", evaluacion.gananciaNeta);
}

void guardar_resumen(const SalidasCorrida &salidas, const string &rutaInstancia,
                     const string &rutaTour, const Instancia &instancia,
                     const ParametrosTabu &parametros, const ResultadoEmpaque &empaque,
                     const Evaluacion &inicial, const ResultadoTabu &resultado,
                     const TiemposCorrida &tiempos){
    string ruta = salidas.prefijo + ".resumen.json";
    ofstream archivo(ruta);
    if(!archivo) throw runtime_error("No se pudo escribir el resumen.");
    Json json(archivo);
    json.entero("esquema_version", 2);
    json.texto("version", "fija_v18_politica_memorias");
    json.texto("reloj_tabu", parametros.relojTabu);
    json.texto("atributo_ruta", parametros.atributoRuta);
    json.texto("desempate", parametros.desempate);
    json.entero("semilla_desempate", semilla_desempate(parametros.semilla));
    json.texto("generador_desempate", "mt19937 separado, semilla XOR 0x9e3779b9");
    json.texto("politica_desempate", parametros.desempate == "primero"
        ? "Primer maximo admisible. El generador de desempates no se utiliza."
        : "Reservoir uniforme entre maximos admisibles exactamente iguales, sin tolerancia.");
    json.texto("modo_historial", parametros.modoHistorial);
    json.numero("intervalo_historial", parametros.intervaloHistorial);
    json.texto("alcance_historial", parametros.modoHistorial == "ligero"
        ? "Muestras con tiempo real, inicial y final, mejoras exactas y contadores. Sin candidatos ni trayectoria completa."
        : "Cada iteracion y todos los candidatos examinados, con mejoras exactas.");
    json.texto("variante", "Fija");
    json.texto("estado", "completada");
    json.texto("motivo_fin", resultado.motivoFin);
    json.texto("instancia", rutaInstancia);
    json.texto("nombre_instancia", instancia.nombre);
    json.texto("ruta_tour", rutaTour);
    json.texto("archivo_gecco", salidas.archivoGecco);
    json.entero("semilla", parametros.semilla);
    json.entero("ciudades", instancia.ciudades.size());
    json.entero("items", instancia.items.size());
    json.entero("largo_ruta", parametros.largoListaRuta);
    json.entero("largo_items", parametros.largoListaItems);
    json.entero("muestras_ruta", parametros.muestrasRuta);
    json.entero("muestras_items", parametros.muestrasItems);
    json.entero("muestras_locales_ruta", parametros.muestrasRutaLocales);
    json.entero("longitud_local", parametros.longitudLocal);
    json.logico("mochila_factible", parametros.mochilaFactible);
    json.entero("muestras_geograficas_ruta", parametros.muestrasRutaGeograficas);
    json.entero("vecinos_geograficos", parametros.vecinosGeograficos);
    json.logico("alternar_componentes", parametros.alternarComponentes);
    json.logico("mochila_marginal", parametros.mochilaMarginal);
    json.entero("muestras_intercambios", parametros.muestrasIntercambios);
    json.entero("muestras_reubicaciones", parametros.muestrasReubicaciones);
    json.entero("longitud_reubicacion", parametros.longitudReubicacion);
    json.entero("muestras_geograficas_reubicacion", parametros.muestrasReubicacionesGeograficas);
    json.texto("politica_componentes", parametros.alternarComponentes ? "alternada" : "mejor_ambos");
    json.texto("atributo_tabu_ruta", parametros.atributoRuta == "dos_aristas"
        ? "al_menos_dos_aristas_quitadas" : "al_menos_una_arista_registrada");
    json.texto("envejecimiento_tabu", parametros.relojTabu == "global"
        ? "iteraciones_globales" : "movimiento_componente_o_escape_sin_admisibles");
    json.texto("orientacion_2opt_completa", "Conserva el par de extremos como atributo aunque las aristas no dirigidas coincidan.");
    json.texto("alcance_contadores_memoria", "Eventos nominales incluso con largo cero. Insercion: movimiento elegido del componente, incluido atributo vacio. Escape: muestra examinada sin admisibles en reloj componente. En global avanzan ambas colas por iteracion.");
    json.numero("limite_segundos_tabu", parametros.segundos);
    json.entero("limite_iteraciones", parametros.maxIteraciones);
    json.objeto("parametros", [&](Json &p){
        p.texto("orientaciones", empaque.orientacionesProbadas == 2 ? "ambas" : "original");
        p.texto("historial", parametros.modoHistorial);
        p.texto("desempate", parametros.desempate);
        p.texto("reloj_tabu", parametros.relojTabu);
        p.texto("atributo_ruta", parametros.atributoRuta);
        p.entero("semilla_desempate", semilla_desempate(parametros.semilla));
        p.numero("intervalo_historial", parametros.intervaloHistorial);
        p.entero("semilla", parametros.semilla);
        p.entero("largo_ruta", parametros.largoListaRuta);
        p.entero("largo_items", parametros.largoListaItems);
        p.entero("muestras_ruta", parametros.muestrasRuta);
        p.entero("muestras_items", parametros.muestrasItems);
        p.entero("muestras_locales_ruta", parametros.muestrasRutaLocales);
        p.entero("longitud_local", parametros.longitudLocal);
        p.logico("mochila_factible", parametros.mochilaFactible);
        p.entero("muestras_geograficas_ruta", parametros.muestrasRutaGeograficas);
        p.entero("vecinos_geograficos", parametros.vecinosGeograficos);
        p.logico("alternar_componentes", parametros.alternarComponentes);
        p.logico("mochila_marginal", parametros.mochilaMarginal);
        p.entero("muestras_intercambios", parametros.muestrasIntercambios);
        p.entero("muestras_reubicaciones", parametros.muestrasReubicaciones);
        p.entero("longitud_reubicacion", parametros.longitudReubicacion);
        p.entero("muestras_geograficas_reubicacion", parametros.muestrasReubicacionesGeograficas);
        p.numero("segundos", parametros.segundos);
        p.entero("iteraciones", parametros.maxIteraciones);
        p.entero("rondas_empaque", 20);
    });
    json.numero("alpha", empaque.alpha);
    json.entero("orientaciones_probadas", empaque.orientacionesProbadas);
    json.texto("orientacion_elegida", empaque.orientacionElegida);
    json.entero("planes_probados", empaque.planesProbados);
    json.natural("evaluaciones_empaque", empaque.evaluaciones);
    json.natural("bloques_probados", empaque.bloquesProbados);
    json.natural("bloques_sin_objetos", empaque.bloquesSinObjetos);
    json.numero("ganancia_inicial", inicial.gananciaNeta);
    json.numero("ganancia_final", resultado.evaluacion.gananciaNeta);
    json.entero("ganancia_objetos", resultado.evaluacion.gananciaObjetos);
    json.entero("peso", resultado.evaluacion.peso);
    json.entero("capacidad", instancia.capacidad);
    json.numero("distancia", resultado.evaluacion.distancia);
    json.numero("tiempo_viaje", resultado.evaluacion.tiempo);
    json.numero("alquiler_inicial", instancia.renta * inicial.tiempo);
    json.numero("alquiler_final", instancia.renta * resultado.evaluacion.tiempo);
    json.numero("tarifa_alquiler", instancia.renta);
    json.objeto("evaluacion_inicial", [&](Json &e){ escribir_evaluacion(e, inicial, instancia.renta); });
    json.objeto("evaluacion_mejor", [&](Json &e){ escribir_evaluacion(e, resultado.evaluacion, instancia.renta); });
    json.objeto("ultima_evaluacion", [&](Json &e){ escribir_evaluacion(e, resultado.ultimaEvaluacion, instancia.renta); });
    json.entero("iteracion_mejor", resultado.iteracionMejor);
    json.numero("segundos_mejor", resultado.segundosMejor);
    json.numero("segundos_lectura", tiempos.lectura);
    json.numero("segundos_empaque", tiempos.empaque);
    json.numero("segundos_tabu", resultado.segundos);
    json.numero("segundos_llamada_tabu", tiempos.busqueda);
    json.numero("segundos_cierre_historial", tiempos.cierreHistorial);
    json.numero("segundos_tabu_con_cierre", resultado.segundos + tiempos.cierreHistorial);
    json.numero("segundos_verificacion_final", tiempos.verificacion);
    json.numero("segundos_escritura_soluciones", tiempos.escritura);
    json.numero("segundos_evaluacion", resultado.segundosEvaluacion);
    json.entero("preparaciones_tramos", resultado.preparacionesTramos);
    json.entero("preparaciones_tramos_interrumpidas", resultado.preparacionesTramosInterrumpidas);
    json.numero("segundos_preparacion_tramos", resultado.segundosPreparacionTramos);
    json.numero("segundos_registro_tabu", resultado.segundosRegistro);
    json.numero("segundos_preparacion_vecinos", resultado.segundosPreparacionVecinos);
    json.numero("segundos_preparacion_distancias", resultado.segundosPreparacionDistancias);
    json.texto("evaluador_busqueda", "tramos_exactos_ruta_y_recorrido_completo_kp");
    json.texto("destino_reubicacion", "Posicion final despues de extraer la ciudad. Deposito fijo.");
    json.texto("frontera_intercambios", "todos_retiros_top4_adiciones_top128_pares");
    json.numero("segundos_muestreo_ruta", resultado.segundosMuestreoRuta);
    json.numero("segundos_muestreo_mochila", resultado.segundosMuestreoMochila);
    json.numero("segundos_solver", tiempos.total);
    json.numero("segundos_cpu_lectura", tiempos.cpuLectura);
    json.numero("segundos_cpu_empaque", tiempos.cpuEmpaque);
    json.numero("segundos_cpu_tabu", tiempos.cpuBusqueda);
    json.numero("segundos_cpu_verificacion_final", tiempos.cpuVerificacion);
    json.numero("segundos_cpu_escritura_soluciones", tiempos.cpuEscritura);
    json.numero("segundos_cpu_solver", tiempos.cpuTotal);
    json.texto("alcance_tiempo_solver", "Desde el comienzo de main hasta antes de escribir resumen.json. Incluye lectura, empaque, busqueda, registros, cierre de CSV, verificacion y soluciones. Excluye la escritura de este resumen y del estado final. CLK se prepara antes de este ejecutable.");
    json.texto("alcance_tiempo_tabu", "Tiempo interno de buscar_tabu, incluido registro y vaciado final. El cierre se informa por separado y en segundos_tabu_con_cierre. segundos_llamada_tabu incluye el cierre. Evaluacion y registro son desgloses internos. La preparacion de tramos ya esta incluida en evaluacion.");
    json.entero("iteraciones", resultado.iteraciones);
    json.logico("iteracion_parcial", resultado.iteracionParcial);
    json.entero("evaluaciones", resultado.evaluaciones);
    json.entero("evaluaciones_interrumpidas", resultado.evaluacionesInterrumpidas);
    json.entero("candidatos_ruta", resultado.candidatosRuta);
    json.entero("candidatos_items", resultado.candidatosItems);
    json.entero("evaluaciones_ruta", resultado.evaluacionesRuta);
    json.entero("evaluaciones_items", resultado.evaluacionesItems);
    json.entero("inviables", resultado.inviables);
    json.entero("tabu_ruta", resultado.tabuRuta);
    json.entero("tabu_items", resultado.tabuItems);
    json.entero("admisibles_ruta", resultado.admisiblesRuta);
    json.entero("admisibles_items", resultado.admisiblesItems);
    json.entero("avances_memoria_ruta", resultado.avancesMemoriaRuta);
    json.entero("avances_memoria_items", resultado.avancesMemoriaItems);
    json.entero("inserciones_memoria_ruta", resultado.insercionesMemoriaRuta);
    json.entero("inserciones_memoria_items", resultado.insercionesMemoriaItems);
    json.entero("escapes_memoria_ruta", resultado.escapesMemoriaRuta);
    json.entero("escapes_memoria_items", resultado.escapesMemoriaItems);
    json.entero("mejoras", resultado.mejoras);
    json.entero("movimientos_ruta", resultado.movimientosRuta);
    json.entero("movimientos_items", resultado.movimientosItems);
    json.entero("candidatos_intercambios", resultado.candidatosIntercambios);
    json.entero("evaluaciones_intercambios", resultado.evaluacionesIntercambios);
    json.entero("tabu_intercambios", resultado.tabuIntercambios);
    json.entero("admisibles_intercambios", resultado.admisiblesIntercambios);
    json.entero("movimientos_intercambios", resultado.movimientosIntercambios);
    json.entero("aspiraciones", resultado.aspiraciones);
    json.entero("empeoramientos", resultado.empeoramientos);
    json.entero("sin_movimiento", resultado.sinMovimiento);
    long long mejoranActual = 0, igualanActual = 0;
    for(const auto &e : resultado.estadisticasMovimientos){
        mejoranActual += e.mejoranActual;
        igualanActual += e.igualanActual;
    }
    json.entero("mejoran_actual", mejoranActual);
    json.entero("igualan_actual", igualanActual);
    const array<string, 5> nombres = {"2opt", "bitflip", "intercambio", "reubicacion", "ninguno"};
    json.objeto("estadisticas_candidatos", [&](Json &grupo){
        for(int i = 0; i < 4; i++){
            const auto &e = resultado.estadisticasCandidatos[i];
            grupo.objeto(nombres[i], [&](Json &c){
                c.entero("candidatos", e.candidatos); c.entero("factibles", e.factibles);
                c.entero("evaluados", e.evaluados); c.entero("tabu", e.tabu);
                c.entero("aspiraciones", e.aspiraciones); c.entero("admisibles", e.admisibles);
                c.entero("seleccionados", e.seleccionados);
                c.entero("rechazos_capacidad", e.rechazosCapacidad);
                c.entero("rechazos_tiempo", e.rechazosTiempo);
            });
        }
    });
    json.objeto("estadisticas_movimientos", [&](Json &grupo){
        for(int i = 0; i < 5; i++){
            const auto &e = resultado.estadisticasMovimientos[i];
            grupo.objeto(nombres[i], [&](Json &m){
                m.entero("total", e.total); m.entero("mejoran_actual", e.mejoranActual);
                m.entero("empeoran_actual", e.empeoranActual); m.entero("igualan_actual", e.igualanActual);
                m.entero("mejoran_historico", e.mejoranHistorico); m.entero("aspiraciones", e.aspiraciones);
            });
        }
    });
    json.texto("alcance_evaluaciones", "Evaluaciones TS completas, incluida su solucion de entrada. Las evaluaciones del empaque y la comprobacion final se informan por separado.");
    json.cerrar();
    archivo << '\n';
    cerrar_archivo(archivo, ruta);
}
