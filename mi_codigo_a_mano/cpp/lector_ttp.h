#ifndef LECTOR_TTP_H
#define LECTOR_TTP_H

#include <vector>
#include <string>
using namespace std;

struct Ciudad{
    int id = 0;
    double x = 0, y = 0;
};

struct Item{
    int id = 0;
    long long ganancia = 0;
    long long peso = 0;
    int ciudad = 0;
};

struct Instancia{
    string nombre;
    long long capacidad = 0;
    double velocidadMinima = 0;
    double velocidadMaxima = 0;
    double renta = 0;
    vector<Ciudad> ciudades;
    vector<Item> items;
};

// Dentro del programa los indices empiezan en 0. El archivo TTP usa IDs desde 1.
Instancia leer_instancia(string ruta);
// Formato de ciclo de linkern: cantidad de ciudades, luego indices 0..n-1.
vector<int> leer_tour_clk(string ruta, int cantidadCiudades);

#endif
