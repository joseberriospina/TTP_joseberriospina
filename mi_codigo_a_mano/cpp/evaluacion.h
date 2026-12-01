#ifndef EVALUACION_H
#define EVALUACION_H

#include "lector_ttp.h"
#include <chrono>

struct Solucion{
    vector<int> tour;
    vector<bool> seleccionados;
};

struct Evaluacion{
    long long peso = 0;
    long long gananciaObjetos = 0;
    double distancia = 0;
    double tiempo = 0;
    double gananciaNeta = 0;
};

double distancia(const Ciudad &a, const Ciudad &b);
double velocidad_con_carga(const Instancia &instancia, long long carga, double perdida);
void validar_tour(const vector<int> &tour, int cantidadCiudades);
Evaluacion evaluar_solucion(const Instancia &instancia, const Solucion &solucion);

// La busqueda ya sabe que su tour es valido. Agrupar los pesos evita volver
// a recorrer todos los objetos cada vez que probamos cambiar la ruta.
vector<long long> pesos_por_ciudad(const Instancia &instancia, const Solucion &solucion);
Evaluacion evaluar_recorrido(const Instancia &instancia, const vector<int> &tour,
                            const vector<long long> &pesos, long long gananciaObjetos);
// Una evaluacion interrumpida no modifica resultado y nunca es un candidato valido.
bool evaluar_recorrido_hasta(const Instancia &instancia, const vector<int> &tour,
                            const vector<long long> &pesos, long long gananciaObjetos,
                            chrono::steady_clock::time_point limite, Evaluacion &resultado);

// Cache exacta por POSICION: tramos[p] une tour[p] con tour[(p+1)%n].
// Pertenece a la misma instancia inmutable y al tour actual, nunca a su empaque.
struct DistanciasRuta{
    vector<double> tramos;
};

// Valida el tour y calcula cada distancia con la funcion original.
// Solo publica al terminar: false por plazo o una excepcion conservan salida.
bool preparar_distancias_ruta(const Instancia &instancia, const vector<int> &tour,
                             chrono::steady_clock::time_point limite, bool controlarTiempo,
                             DistanciasRuta &salida);

// Conservan el recorrido completo, sus sumas ordenadas y sus velocidades.
// Requieren que la cache corresponda al tour y a las coordenadas actuales.
// La version hasta devuelve false sin modificar resultado si vence el plazo.
Evaluacion evaluar_recorrido_con_distancias(const Instancia &instancia, const vector<int> &tour,
                                           const vector<long long> &pesos, long long gananciaObjetos,
                                           const DistanciasRuta &distancias);
bool evaluar_recorrido_con_distancias_hasta(const Instancia &instancia, const vector<int> &tour,
                                          const vector<long long> &pesos, long long gananciaObjetos,
                                          const DistanciasRuta &distancias,
                                          chrono::steady_clock::time_point limite,
                                          Evaluacion &resultado);

// Revierte el segmento inclusivo [inicio,fin], sin mover el deposito.
// Requiere tour valido y cache coherente preparados por la API anterior.
// Restaura ambos al salir, incluso por excepcion; confirmar conserva el cambio.
// No mover ni modificar externamente esos vectores mientras vive la guarda.
class Reversion2optConDistancias{
public:
    Reversion2optConDistancias(const Instancia &instancia, vector<int> &tour,
                              DistanciasRuta &distancias, int inicio, int fin);
    ~Reversion2optConDistancias() noexcept;
    Reversion2optConDistancias(const Reversion2optConDistancias &) = delete;
    Reversion2optConDistancias &operator=(const Reversion2optConDistancias &) = delete;
    Reversion2optConDistancias(Reversion2optConDistancias &&) = delete;
    Reversion2optConDistancias &operator=(Reversion2optConDistancias &&) = delete;
    void confirmar() noexcept;
private:
    vector<int> &tour_;
    DistanciasRuta &distancias_;
    int inicio_, fin_;
    double izquierdaAnterior_ = 0, derechaAnterior_ = 0;
    bool activa_ = false;
};

#endif
