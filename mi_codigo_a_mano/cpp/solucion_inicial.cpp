#include "solucion_inicial.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>

// El puntaje solo decide el ORDEN en que intentamos agregar objetos.
// La aceptacion siempre se decide con la ganancia neta completa del TTP.
struct PuntajeItem{
    int item;
    double puntaje;
};

static bool mayor_puntaje(const PuntajeItem &a, const PuntajeItem &b){
    if(a.puntaje == b.puntaje) return a.item < b.item;
    return a.puntaje > b.puntaje;
}

vector<double> distancia_restante(const Instancia &instancia, const vector<int> &tour){
    validar_tour(tour, (int)instancia.ciudades.size());
    int n = (int)tour.size();
    vector<double> restante(n, 0);
    double acumulada = 0;
    for(int posicion = n - 1; posicion >= 0; posicion--){
        int ciudad = tour[posicion];
        int siguiente = tour[(posicion + 1) % n];
        acumulada += distancia(instancia.ciudades[ciudad], instancia.ciudades[siguiente]);
        restante[ciudad] = acumulada;
    }
    return restante;
}

// En empaque la ruta es fija: guardamos sus distancias para no calcular raices
// cada vez. Los pesos siguen cambiando y por eso recalculamos TODO el tiempo.
static Evaluacion evaluar_empaque(const Instancia &instancia, const vector<int> &tour,
                                 const vector<double> &tramos, const vector<long long> &pesos,
                                 long long ganancia){
    Evaluacion resultado;
    long long carga = 0;
    double tiempo = 0;
    double perdida = (instancia.velocidadMaxima - instancia.velocidadMinima) / instancia.capacidad;
    for(int i = 0; i < (int)tour.size(); i++){
        carga += pesos[tour[i]];
        resultado.distancia += tramos[i];
        tiempo += tramos[i] / velocidad_con_carga(instancia, carga, perdida);
    }
    double neta = ganancia - instancia.renta * tiempo;
    if(!isfinite(tiempo) || !isfinite(neta))
        throw runtime_error("Tiempo u objetivo de empaque fuera del rango numerico soportado.");
    resultado.peso = carga;
    resultado.gananciaObjetos = ganancia;
    resultado.tiempo = tiempo;
    resultado.gananciaNeta = neta;
    return resultado;
}

static void registrar_orientacion(ostream &salida, const string &texto,
                                 const string &orientacion, bool cabecera){
    istringstream entrada(texto);
    string linea;
    getline(entrada, linea);
    if(cabecera) salida << "orientacion," << linea << '\n';
    while(getline(entrada, linea)) salida << orientacion << ',' << linea << '\n';
    if(!salida) throw runtime_error("No se pudo escribir el registro de orientaciones.");
}

ResultadoEmpaque pack_ambas_orientaciones(const Instancia &instancia, const vector<int> &tour,
                                         int rondas, ostream *registro){
    vector<int> inversa = tour;
    validar_tour(tour, (int)instancia.ciudades.size());
    reverse(inversa.begin() + 1, inversa.end());
    ostringstream registroOriginal, registroInversa;
    ResultadoEmpaque original = pack_iterative(instancia, tour, rondas,
                                               registro ? &registroOriginal : nullptr);
    ResultadoEmpaque invertida = pack_iterative(instancia, inversa, rondas,
                                                registro ? &registroInversa : nullptr);
    double gananciaOriginal = evaluar_solucion(instancia, original.solucion).gananciaNeta;
    double gananciaInversa = evaluar_solucion(instancia, invertida.solucion).gananciaNeta;
    bool elegirInversa = gananciaInversa > gananciaOriginal;
    ResultadoEmpaque resultado = elegirInversa ? invertida : original;
    resultado.orientacionesProbadas = 2;
    resultado.orientacionElegida = elegirInversa ? "inversa" : "original";
    resultado.planesProbados = original.planesProbados + invertida.planesProbados;
    resultado.evaluaciones = original.evaluaciones + invertida.evaluaciones + 2;
    resultado.bloquesProbados = original.bloquesProbados + invertida.bloquesProbados;
    resultado.bloquesSinObjetos = original.bloquesSinObjetos + invertida.bloquesSinObjetos;
    if(registro){
        registrar_orientacion(*registro, registroOriginal.str(), "original", true);
        registrar_orientacion(*registro, registroInversa.str(), "inversa", false);
    }
    return resultado;
}

static void registrar_empaque(ostream *registro, const string &tipo, int plan,
                             double alpha, int tamanoBloque, int inicio, int fin,
                             const vector<int> &objetos, const Instancia &instancia,
                             const Evaluacion &evaluacion, bool aceptado){
    if(registro == nullptr) return;
    // El tiempo sale del evaluador. Recuperarlo a partir del costo fallaria si R = 0.
    ostringstream fila;
    fila.imbue(locale::classic());
    fila << setprecision(numeric_limits<double>::max_digits10);
    fila << tipo << ',' << plan << ',' << alpha << ',' << tamanoBloque << ',';
    if(inicio > 0) fila << inicio;
    fila << ',';
    if(fin > 0) fila << fin;
    fila << ",\"";
    for(int i = 0; i < (int)objetos.size(); i++){
        if(i > 0) fila << ';';
        fila << instancia.items[objetos[i]].id;
    }
    fila << "\"," << evaluacion.peso << ',' << evaluacion.gananciaObjetos << ','
         << evaluacion.tiempo << ',' << instancia.renta * evaluacion.tiempo << ','
         << evaluacion.gananciaNeta << ',' << (aceptado ? 1 : 0) << '\n';
    *registro << fila.str();
    if(!*registro) throw runtime_error("No se pudo escribir el registro de construccion inicial.");
}

static void registrar_plan(ostream *registro, int plan, double alpha, int bloque,
                           const Instancia &instancia, const Solucion &solucion,
                           const Evaluacion &evaluacion, bool aceptado){
    if(registro == nullptr) return;
    vector<int> objetos;
    for(int i = 0; i < (int)solucion.seleccionados.size(); i++){
        if(solucion.seleccionados[i]) objetos.push_back(i);
    }
    registrar_empaque(registro, "plan", plan, alpha, bloque, 0, 0,
                     objetos, instancia, evaluacion, aceptado);
}

Solucion empacar(const Instancia &instancia, const vector<int> &tour,
                const vector<double> &restante, double alpha, int tamanoBloque,
                ostream *registro, int plan, unsigned long long *evaluaciones,
                unsigned long long *bloquesProbados, unsigned long long *bloquesSinObjetos){
    if(!isfinite(alpha) || alpha <= 0 || tamanoBloque < 1)
        throw runtime_error("Parametros de empaque invalidos.");
    validar_tour(tour, (int)instancia.ciudades.size());
    if(restante.size() != instancia.ciudades.size())
        throw runtime_error("Vector de distancias restantes incompleto.");
    for(double valor : restante){
        if(!isfinite(valor) || valor < 0) throw runtime_error("Distancia restante invalida.");
    }
    int n = (int)tour.size();
    int m = (int)instancia.items.size();
    Solucion solucion;
    solucion.tour = tour;
    solucion.seleccionados.assign(m, false);
    vector<long long> pesos(n, 0);
    vector<double> tramos(n);
    for(int i = 0; i < n; i++){
        tramos[i] = distancia(instancia.ciudades[tour[i]], instancia.ciudades[tour[(i + 1) % n]]);
    }
    vector<PuntajeItem> orden;
    for(int i = 0; i < m; i++){
        const Item &item = instancia.items[i];
        if(item.ganancia == 0 || item.peso > instancia.capacidad) continue;
        // log((ganancia/peso)^alpha / distancia) mantiene el orden y evita
        // desbordar pow(). Distancia 0 significa que cargar el item no cuesta viaje.
        double puntaje = numeric_limits<double>::infinity();
        if(restante[item.ciudad] > 0){
            puntaje = alpha * (log((double)item.ganancia) - log((double)item.peso))
                    - log(restante[item.ciudad]);
        }
        orden.push_back({i, puntaje});
    }
    sort(orden.begin(), orden.end(), mayor_puntaje);
    long long pesoTotal = 0;
    long long ganancia = 0;
    Evaluacion confirmada = evaluar_empaque(instancia, tour, tramos, pesos, ganancia);
    if(evaluaciones != nullptr) (*evaluaciones)++;
    int inicio = 0;
    while(inicio < (int)orden.size()){
        int fin = inicio + min((int)orden.size() - inicio, tamanoBloque);
        vector<int> agregados;
        for(int posicion = inicio; posicion < fin; posicion++){
            int id = orden[posicion].item;
            const Item &item = instancia.items[id];
            if(item.peso <= instancia.capacidad - pesoTotal){
                solucion.seleccionados[id] = true;
                pesos[item.ciudad] += item.peso;
                pesoTotal += item.peso;
                ganancia += item.ganancia;
                agregados.push_back(id);
            }
        }
        // Si no entro ningun objeto, la mochila sigue IDENTICA. Su ganancia
        // ya esta calculada: no hace falta recorrer miles de ciudades de nuevo.
        Evaluacion candidata = confirmada;
        if(!agregados.empty()){
            candidata = evaluar_empaque(instancia, tour, tramos, pesos, ganancia);
            if(evaluaciones != nullptr) (*evaluaciones)++;
        }
        if(bloquesProbados != nullptr) (*bloquesProbados)++;
        if(agregados.empty() && bloquesSinObjetos != nullptr) (*bloquesSinObjetos)++;
        bool aceptado = candidata.gananciaNeta > confirmada.gananciaNeta;
        // Un bloque sin incorporaciones reutiliza el mismo valor y no crea un candidato nuevo.
        if(!agregados.empty())
            registrar_empaque(registro, "bloque", plan, alpha, tamanoBloque,
                             inicio + 1, fin, agregados, instancia, candidata, aceptado);
        if(aceptado){
            confirmada = candidata;
            inicio = fin;
        }
        else{
            // Deshacemos TODO el bloque rechazado, incluso el ultimo incompleto.
            for(int i = 0; i < (int)agregados.size(); i++){
                int id = agregados[i];
                const Item &item = instancia.items[id];
                solucion.seleccionados[id] = false;
                pesos[item.ciudad] -= item.peso;
                pesoTotal -= item.peso;
                ganancia -= item.ganancia;
            }
            if(tamanoBloque > 1) tamanoBloque = tamanoBloque / 2 + tamanoBloque % 2;
            else inicio = fin; // Este objeto no sirve; todavia probamos los siguientes.
        }
    }
    return solucion;
}

ResultadoEmpaque pack_iterative(const Instancia &instancia, const vector<int> &tour,
                               int rondas, ostream *registro){
    if(rondas < 1) throw runtime_error("PackIterative necesita al menos una ronda.");
    if(registro != nullptr){
        *registro << "tipo,plan,alpha,tamano_bloque,inicio_bloque,fin_bloque,objetos_agregados,"
                     "peso,ganancia_objetos,tiempo_viaje,costo_alquiler,ganancia_neta,aceptado\n";
        if(!*registro) throw runtime_error("No se pudo escribir el registro de construccion inicial.");
    }
    vector<double> restante = distancia_restante(instancia, tour);
    int bloque = max(1, (int)instancia.items.size() / 100);
    double centro = 5;
    double amplitud = 2.5;
    ResultadoEmpaque resultado;
    resultado.solucion = empacar(instancia, tour, restante, centro, bloque, registro, 1,
                                &resultado.evaluaciones, &resultado.bloquesProbados,
                                &resultado.bloquesSinObjetos);
    resultado.planesProbados = 1;
    Evaluacion evaluacionInicial = evaluar_solucion(instancia, resultado.solucion);
    resultado.evaluaciones++;
    double mejorGanancia = evaluacionInicial.gananciaNeta;
    registrar_plan(registro, 1, centro, bloque, instancia, resultado.solucion, evaluacionInicial, true);
    for(int ronda = 0; ronda < rondas; ronda++){
        // Los dos lados se calculan con el MISMO centro, antes de actualizarlo.
        double izquierda = centro - amplitud;
        double derecha = centro + amplitud;
        int idIzquierdo = resultado.planesProbados + 1;
        int idDerecho = resultado.planesProbados + 2;
        Solucion planIzquierdo = empacar(instancia, tour, restante, izquierda, bloque,
                                       registro, idIzquierdo, &resultado.evaluaciones,
                                       &resultado.bloquesProbados, &resultado.bloquesSinObjetos);
        Solucion planDerecho = empacar(instancia, tour, restante, derecha, bloque,
                                     registro, idDerecho, &resultado.evaluaciones,
                                     &resultado.bloquesProbados, &resultado.bloquesSinObjetos);
        Evaluacion evaluacionIzquierda = evaluar_solucion(instancia, planIzquierdo);
        Evaluacion evaluacionDerecha = evaluar_solucion(instancia, planDerecho);
        resultado.evaluaciones += 2;
        double gananciaIzquierda = evaluacionIzquierda.gananciaNeta;
        double gananciaDerecha = evaluacionDerecha.gananciaNeta;
        resultado.planesProbados += 2;
        bool detener = fabs(gananciaIzquierda - mejorGanancia) <= 0.1 &&
                       fabs(gananciaDerecha - mejorGanancia) <= 0.1;
        bool aceptarIzquierda = gananciaIzquierda > mejorGanancia;
        if(aceptarIzquierda){
            mejorGanancia = gananciaIzquierda;
            resultado.solucion = planIzquierdo;
            resultado.alpha = izquierda;
            centro = izquierda;
        }
        bool aceptarDerecha = gananciaDerecha > mejorGanancia;
        if(aceptarDerecha){
            mejorGanancia = gananciaDerecha;
            resultado.solucion = planDerecho;
            resultado.alpha = derecha;
            centro = derecha;
        }
        registrar_plan(registro, idIzquierdo, izquierda, bloque, instancia,
                       planIzquierdo, evaluacionIzquierda, aceptarIzquierda);
        registrar_plan(registro, idDerecho, derecha, bloque, instancia,
                       planDerecho, evaluacionDerecha, aceptarDerecha);
        // Guardamos las mejoras ANTES de decidir parar, tambien en la ultima ronda.
        if(detener) break;
        amplitud /= 2;
    }
    return resultado;
}
