#ifndef SALIDA_H
#define SALIDA_H

#include "busqueda_tabu.h"
#include "solucion_inicial.h"
#include <filesystem>
#include <functional>
#include <fstream>

class Json{
    ostream &archivo;
    int sangria;
    bool primero = true;
    void clave(const string &nombre);
public:
    Json(ostream &salida, int espacios = 0);
    void texto(const string &nombre, const string &valor);
    void entero(const string &nombre, long long valor);
    void natural(const string &nombre, unsigned long long valor);
    void numero(const string &nombre, double valor);
    void logico(const string &nombre, bool valor);
    void lista(const string &nombre, const vector<string> &valores);
    void objeto(const string &nombre, const function<void(Json &)> &contenido);
    void cerrar();
};

struct TiemposCorrida{
    double lectura = 0, cpuLectura = 0;
    double empaque = 0, cpuEmpaque = 0;
    double busqueda = 0, cpuBusqueda = 0;
    double cierreHistorial = 0;
    double verificacion = 0, cpuVerificacion = 0;
    double escritura = 0, cpuEscritura = 0;
    double total = 0, cpuTotal = 0;
};

struct SalidasCorrida{
    string prefijo, archivoGecco;
    filesystem::path bloqueo, rutaGecco;
    vector<string> archivos;
    bool reservada = false;

    SalidasCorrida(const string &salida, const string &instancia, unsigned int semilla,
                  bool historialCompleto = true);
    ~SalidasCorrida();
    SalidasCorrida(const SalidasCorrida &) = delete;
    SalidasCorrida &operator=(const SalidasCorrida &) = delete;
};

void escribir_estado(const SalidasCorrida &salidas, const string &estado,
                     const string &etapa, const string &motivo, const string &error,
                     double segundos, double cpu);
void guardar_solucion(const string &ruta, const Instancia &instancia, const Solucion &solucion);
void guardar_gecco(const SalidasCorrida &salidas, const Instancia &instancia,
                   const Solucion &solucion);
void guardar_resumen(const SalidasCorrida &salidas, const string &rutaInstancia,
                     const string &rutaTour, const Instancia &instancia,
                     const ParametrosTabu &parametros, const ResultadoEmpaque &empaque,
                     const Evaluacion &inicial, const ResultadoTabu &resultado,
                     const TiemposCorrida &tiempos);

#endif
