#include "evaluacion.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <limits>

double distancia(const Ciudad &a, const Ciudad &b){
    // Nuestro dominio CEIL_2D usa coordenadas enteras de magnitud <= 10^12.
    // hypot propone la raiz; los cuadrados ENTEROS deciden el redondeo exacto.
    for(double coordenada : {a.x, a.y, b.x, b.y}){
        if(!isfinite(coordenada) || trunc(coordenada) != coordenada || fabs(coordenada) > 1e12)
            throw runtime_error("CEIL_2D requiere coordenadas enteras de magnitud <= 10^12 en esta implementacion.");
    }
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    // GCC de 64 bits: 128 bits permiten sumar los cuadrados sin desbordamiento.
    __extension__ typedef unsigned __int128 EnteroGrande;
    unsigned long long x = (unsigned long long)fabs(dx), y = (unsigned long long)fabs(dy);
    EnteroGrande cuadrado = (EnteroGrande)x * x + (EnteroGrande)y * y;
    unsigned long long raiz = (unsigned long long)hypot(dx, dy);
    while((EnteroGrande)raiz * raiz > cuadrado) raiz--;
    while((EnteroGrande)(raiz + 1) * (raiz + 1) <= cuadrado) raiz++;
    return (double)(raiz + ((EnteroGrande)raiz * raiz != cuadrado));
}

double velocidad_con_carga(const Instancia &instancia, long long carga, double perdida){
    if(carga < 0 || carga > instancia.capacidad)
        throw runtime_error("Carga fuera de la capacidad de la mochila.");
    double velocidad = instancia.velocidadMaxima - carga * perdida;
    // En la mitad cargada evitamos restar numeros casi iguales. Tambien evitamos
    // usar un coeficiente subnormal que haya perdido precision al dividir.
    if(carga > instancia.capacidad / 2 || perdida < numeric_limits<double>::min()){
        double fraccionLibre = (double)(instancia.capacidad - carga) / instancia.capacidad;
        velocidad = instancia.velocidadMinima +
                    fraccionLibre * (instancia.velocidadMaxima - instancia.velocidadMinima);
    }
    if(carga == 0) velocidad = instancia.velocidadMaxima;
    if(carga == instancia.capacidad) velocidad = instancia.velocidadMinima;
    if(!isfinite(velocidad) || velocidad <= 0)
        throw runtime_error("Velocidad no representable como numero positivo finito.");
    return velocidad;
}

void validar_tour(const vector<int> &tour, int cantidadCiudades){
    if(cantidadCiudades < 2 || (int)tour.size() != cantidadCiudades)
        throw runtime_error("El tour debe contener cada ciudad una sola vez.");
    if(tour[0] != 0) throw runtime_error("El tour debe comenzar en la ciudad 1.");
    vector<bool> visitada(cantidadCiudades, false);
    for(int i = 0; i < cantidadCiudades; i++){
        int ciudad = tour[i];
        if(ciudad < 0 || ciudad >= cantidadCiudades || visitada[ciudad])
            throw runtime_error("El tour tiene una ciudad repetida o fuera de rango.");
        visitada[ciudad] = true;
    }
}

vector<long long> pesos_por_ciudad(const Instancia &instancia, const Solucion &solucion){
    vector<long long> pesos(instancia.ciudades.size(), 0);
    for(int i = 0; i < (int)instancia.items.size(); i++){
        if(solucion.seleccionados[i]){
            pesos[instancia.items[i].ciudad] += instancia.items[i].peso;
        }
    }
    return pesos;
}

static bool acumular_recorrido(const Instancia &instancia, const vector<int> &tour,
                              const vector<long long> &pesos, long long gananciaObjetos,
                              chrono::steady_clock::time_point limite, bool controlarTiempo,
                              Evaluacion &salida){
    Evaluacion resultado;
    resultado.gananciaObjetos = gananciaObjetos;
    double perdidaVelocidad = (instancia.velocidadMaxima - instancia.velocidadMinima) / instancia.capacidad;
    int n = (int)tour.size();
    for(int posicion = 0; posicion < n; posicion++){
        if(controlarTiempo && posicion % 128 == 0 && chrono::steady_clock::now() >= limite)
            return false;
        int ciudad = tour[posicion];
        int siguiente = tour[(posicion + 1) % n];
        // Recogemos ANTES de salir de la ciudad. Incluimos el regreso al inicio.
        resultado.peso += pesos[ciudad];
        double velocidad = velocidad_con_carga(instancia, resultado.peso, perdidaVelocidad);
        double tramo = distancia(instancia.ciudades[ciudad], instancia.ciudades[siguiente]);
        resultado.distancia += tramo;
        resultado.tiempo += tramo / velocidad;
    }
    resultado.gananciaNeta = resultado.gananciaObjetos - instancia.renta * resultado.tiempo;
    if(!isfinite(resultado.gananciaNeta) || !isfinite(resultado.tiempo))
        throw runtime_error("Tiempo u objetivo fuera del rango numerico soportado.");
    if(controlarTiempo && chrono::steady_clock::now() >= limite) return false;
    salida = resultado;
    return true;
}

Evaluacion evaluar_recorrido(const Instancia &instancia, const vector<int> &tour,
                            const vector<long long> &pesos, long long gananciaObjetos){
    Evaluacion resultado;
    acumular_recorrido(instancia, tour, pesos, gananciaObjetos,
                       chrono::steady_clock::time_point::max(), false, resultado);
    return resultado;
}

bool evaluar_recorrido_hasta(const Instancia &instancia, const vector<int> &tour,
                            const vector<long long> &pesos, long long gananciaObjetos,
                            chrono::steady_clock::time_point limite, Evaluacion &resultado){
    return acumular_recorrido(instancia, tour, pesos, gananciaObjetos, limite, true, resultado);
}

Evaluacion evaluar_solucion(const Instancia &instancia, const Solucion &solucion){
    validar_tour(solucion.tour, (int)instancia.ciudades.size());
    if(solucion.seleccionados.size() != instancia.items.size())
        throw runtime_error("La cantidad de decisiones de empaque no coincide con los items.");
    long long peso = 0;
    long long ganancia = 0;
    for(int i = 0; i < (int)instancia.items.size(); i++){
        if(solucion.seleccionados[i]){
            if(instancia.items[i].peso > instancia.capacidad - peso)
                throw runtime_error("La solucion supera la capacidad de la mochila.");
            peso += instancia.items[i].peso;
            ganancia += instancia.items[i].ganancia;
        }
    }
    vector<long long> pesos = pesos_por_ciudad(instancia, solucion);
    Evaluacion resultado = evaluar_recorrido(instancia, solucion.tour, pesos, ganancia);
    if(!isfinite(resultado.gananciaNeta) || !isfinite(resultado.tiempo))
        throw runtime_error("La evaluacion produjo un numero no finito.");
    return resultado;
}

// Las funciones anteriores conservan su implementacion original como oraculo.
bool preparar_distancias_ruta(const Instancia &instancia, const vector<int> &tour,
                             chrono::steady_clock::time_point limite, bool controlarTiempo,
                             DistanciasRuta &salida){
    auto vencido = [&](){ return controlarTiempo && chrono::steady_clock::now() >= limite; };
    if(vencido()) return false;
    if(instancia.ciudades.size() < 2 || instancia.ciudades.size() > (size_t)numeric_limits<int>::max() ||
       tour.size() != instancia.ciudades.size() || tour[0] != 0)
        throw runtime_error("Tour invalido para preparar sus distancias.");
    int n = (int)tour.size();
    vector<bool> visitadas(n, false);
    // Validar todos los indices antes de acceder tambien al siguiente vertice.
    for(int p = 0; p < n; p++){
        if(p % 128 == 0 && vencido()) return false;
        int ciudad = tour[p];
        if(ciudad < 0 || ciudad >= n || visitadas[ciudad])
            throw runtime_error("Tour repetido o fuera de rango al preparar distancias.");
        visitadas[ciudad] = true;
    }
    vector<double> calculadas(n);
    for(int p = 0; p < n; p++){
        if(p % 128 == 0 && vencido()) return false;
        calculadas[p] = distancia(instancia.ciudades[tour[p]],
                                 instancia.ciudades[tour[(p + 1) % n]]);
    }
    if(vencido()) return false;
    salida.tramos.swap(calculadas);
    return true;
}

static bool acumular_recorrido_con_distancias(
    const Instancia &instancia, const vector<int> &tour,
    const vector<long long> &pesos, long long gananciaObjetos,
    const DistanciasRuta &distancias, chrono::steady_clock::time_point limite,
    bool controlarTiempo, Evaluacion &salida){
    if(controlarTiempo && chrono::steady_clock::now() >= limite) return false;
    if(tour.size() < 2 || tour.size() > (size_t)numeric_limits<int>::max() ||
       tour.size() != instancia.ciudades.size() || pesos.size() != tour.size() ||
       distancias.tramos.size() != tour.size())
        throw runtime_error("Dimensiones incompatibles para evaluar con distancias.");
    Evaluacion resultado;
    resultado.gananciaObjetos = gananciaObjetos;
    double perdidaVelocidad = (instancia.velocidadMaxima - instancia.velocidadMinima) / instancia.capacidad;
    int n = (int)tour.size();
    for(int posicion = 0; posicion < n; posicion++){
        if(controlarTiempo && posicion % 128 == 0 && chrono::steady_clock::now() >= limite)
            return false;
        int ciudad = tour[posicion];
        if(ciudad < 0 || ciudad >= n)
            throw runtime_error("Ciudad fuera de rango al evaluar con distancias.");
        resultado.peso += pesos[ciudad];
        double velocidad = velocidad_con_carga(instancia, resultado.peso, perdidaVelocidad);
        double tramo = distancias.tramos[posicion];
        if(!isfinite(tramo) || tramo < 0)
            throw runtime_error("Distancia guardada invalida.");
        resultado.distancia += tramo;
        resultado.tiempo += tramo / velocidad;
    }
    resultado.gananciaNeta = resultado.gananciaObjetos - instancia.renta * resultado.tiempo;
    if(!isfinite(resultado.gananciaNeta) || !isfinite(resultado.tiempo))
        throw runtime_error("Tiempo u objetivo fuera del rango numerico soportado.");
    if(controlarTiempo && chrono::steady_clock::now() >= limite) return false;
    salida = resultado;
    return true;
}

Evaluacion evaluar_recorrido_con_distancias(const Instancia &instancia, const vector<int> &tour,
                                           const vector<long long> &pesos, long long gananciaObjetos,
                                           const DistanciasRuta &distancias){
    Evaluacion resultado;
    acumular_recorrido_con_distancias(instancia, tour, pesos, gananciaObjetos, distancias,
                                     chrono::steady_clock::time_point::max(), false, resultado);
    return resultado;
}

bool evaluar_recorrido_con_distancias_hasta(const Instancia &instancia, const vector<int> &tour,
                                          const vector<long long> &pesos, long long gananciaObjetos,
                                          const DistanciasRuta &distancias,
                                          chrono::steady_clock::time_point limite,
                                          Evaluacion &resultado){
    return acumular_recorrido_con_distancias(instancia, tour, pesos, gananciaObjetos,
                                            distancias, limite, true, resultado);
}

Reversion2optConDistancias::Reversion2optConDistancias(
    const Instancia &instancia, vector<int> &tour, DistanciasRuta &distancias, int inicio, int fin)
    : tour_(tour), distancias_(distancias), inicio_(inicio), fin_(fin){
    if(tour.size() < 2 || tour.size() > (size_t)numeric_limits<int>::max() ||
       tour.size() != instancia.ciudades.size() || distancias.tramos.size() != tour.size() ||
       inicio < 1 || fin <= inicio || fin >= (int)tour.size() || tour[0] != 0)
        throw runtime_error("Segmento o dimensiones invalidos para 2opt con distancias.");
    int n = (int)tour.size();
    int a = tour[inicio - 1], b = tour[inicio], c = tour[fin], d = tour[(fin + 1) % n];
    for(int ciudad : {a, b, c, d}){
        if(ciudad < 0 || ciudad >= n)
            throw runtime_error("Frontera fuera de rango para 2opt con distancias.");
    }
    // Ambas llamadas pueden fallar: se completan antes de mutar los vectores.
    double izquierdaNueva = distancia(instancia.ciudades[a], instancia.ciudades[c]);
    double derechaNueva = distancia(instancia.ciudades[b], instancia.ciudades[d]);
    izquierdaAnterior_ = distancias.tramos[inicio - 1];
    derechaAnterior_ = distancias.tramos[fin];
    reverse(tour.begin() + inicio, tour.begin() + fin + 1);
    reverse(distancias.tramos.begin() + inicio, distancias.tramos.begin() + fin);
    distancias.tramos[inicio - 1] = izquierdaNueva;
    distancias.tramos[fin] = derechaNueva;
    activa_ = true;
}

Reversion2optConDistancias::~Reversion2optConDistancias() noexcept{
    if(!activa_) return;
    reverse(tour_.begin() + inicio_, tour_.begin() + fin_ + 1);
    reverse(distancias_.tramos.begin() + inicio_, distancias_.tramos.begin() + fin_);
    distancias_.tramos[inicio_ - 1] = izquierdaAnterior_;
    distancias_.tramos[fin_] = derechaAnterior_;
}

void Reversion2optConDistancias::confirmar() noexcept{
    activa_ = false;
}
