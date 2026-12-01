#include "evaluacion.h"
#include "cache_tramos.h"
#include "candidatos_mochila.h"
#include "ruta_geografica.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>

using namespace std;
namespace fs = filesystem;

struct Movimiento{
    int inicio = -1, fin = -1;
    vector<int> retiros, adiciones;
};

struct Resumen{
    string operador;
    long long total = 0, factibles = 0, inviables = 0;
    long long mejoras = 0, iguales = 0, comprobaciones = 0;
    bool tieneMejor = false;
    Evaluacion mejor;
    Movimiento movimiento;
};

string comillas(const string &texto){
    string salida = "\"";
    for(unsigned char c : texto){
        if(c == '\\' || c == '"') salida += '\\';
        if(c < 32) throw runtime_error("Caracter de control en ruta.");
        salida += (char)c;
    }
    return salida + '"';
}

Solucion leer_solucion(const Instancia &instancia, const string &ruta){
    ifstream archivo(ruta);
    string palabra;
    int n, cantidad;
    if(!(archivo >> palabra >> n) || palabra != "TOUR" || n != (int)instancia.ciudades.size())
        throw runtime_error("Cabecera TOUR invalida.");
    Solucion solucion;
    solucion.tour.resize(n);
    for(int &ciudad : solucion.tour){
        if(!(archivo >> ciudad)) throw runtime_error("Tour incompleto.");
        ciudad--;
    }
    if(!(archivo >> palabra >> cantidad) || palabra != "ITEMS" || cantidad < 0 ||
       cantidad > (int)instancia.items.size()) throw runtime_error("Cabecera ITEMS invalida.");
    solucion.seleccionados.assign(instancia.items.size(), false);
    for(int i = 0; i < cantidad; i++){
        int id;
        if(!(archivo >> id) || id < 1 || id > (int)instancia.items.size() ||
           instancia.items[id - 1].id != id || solucion.seleccionados[id - 1])
            throw runtime_error("ID de objeto invalido o repetido.");
        solucion.seleccionados[id - 1] = true;
    }
    if(archivo >> palabra) throw runtime_error("Datos sobrantes.");
    evaluar_solucion(instancia, solucion);
    return solucion;
}

Solucion aplicar(const Solucion &base, const Movimiento &m){
    Solucion vecino = base;
    if(m.inicio >= 0) reverse(vecino.tour.begin() + m.inicio, vecino.tour.begin() + m.fin + 1);
    for(int i : m.retiros){
        if(!vecino.seleccionados[i]) throw runtime_error("Retiro repetido o no seleccionado.");
        vecino.seleccionados[i] = false;
    }
    for(int i : m.adiciones){
        if(vecino.seleccionados[i]) throw runtime_error("Adicion repetida o ya seleccionada.");
        vecino.seleccionados[i] = true;
    }
    return vecino;
}

void guardar(const fs::path &ruta, const Instancia &instancia, const Solucion &solucion){
    if(fs::exists(ruta)) throw runtime_error("La salida ya existe.");
    ofstream archivo(ruta);
    archivo << "TOUR " << solucion.tour.size() << '\n';
    for(int ciudad : solucion.tour) archivo << ciudad + 1 << ' ';
    archivo << "\nITEMS " << count(solucion.seleccionados.begin(), solucion.seleccionados.end(), true) << '\n';
    for(int i = 0; i < (int)solucion.seleccionados.size(); i++)
        if(solucion.seleccionados[i]) archivo << instancia.items[i].id << ' ';
    archivo << '\n';
    archivo.close();
    if(!archivo) throw runtime_error("Error al escribir solucion.");
}

bool mismo_valor(const Evaluacion &a, const Evaluacion &b){
    return a.peso == b.peso && a.gananciaObjetos == b.gananciaObjetos &&
           a.distancia == b.distancia && a.tiempo == b.tiempo && a.gananciaNeta == b.gananciaNeta;
}

void incorporar(Resumen &r, const Evaluacion &valor, const Movimiento &m, double referencia){
    r.factibles++;
    r.mejoras += valor.gananciaNeta > referencia;
    r.iguales += valor.gananciaNeta == referencia;
    if(!r.tieneMejor || valor.gananciaNeta > r.mejor.gananciaNeta){
        r.tieneMejor = true;
        r.mejor = valor;
        r.movimiento = m;
    }
}

void escribir_valor(ostream &archivo, const Evaluacion &v){
    archivo << "{\"ganancia_neta\":" << v.gananciaNeta << ",\"ganancia_objetos\":" << v.gananciaObjetos
            << ",\"peso\":" << v.peso << ",\"distancia\":" << v.distancia
            << ",\"tiempo_viaje\":" << v.tiempo << '}';
}

void escribir_lista(ostream &archivo, const vector<int> &ids){
    archivo << '[';
    for(size_t i = 0; i < ids.size(); i++) archivo << (i ? "," : "") << ids[i] + 1;
    archivo << ']';
}

