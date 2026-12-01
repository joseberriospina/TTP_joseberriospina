#include "lector_ttp.h"
#include "evaluacion.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>

// Quitamos espacios y retornos de carro para aceptar archivos de Windows y Linux.
static string limpiar(string texto){
    size_t inicio = texto.find_first_not_of(" \t\r\n");
    if(inicio == string::npos) return "";
    size_t fin = texto.find_last_not_of(" \t\r\n");
    return texto.substr(inicio, fin - inicio + 1);
}

static long long entero(string texto){
    size_t usados = 0;
    long long valor = stoll(texto, &usados);
    if(usados != texto.size()) throw runtime_error("Numero entero invalido: " + texto);
    return valor;
}

static double decimal(string texto){
    size_t usados = 0;
    double valor = stod(texto, &usados);
    if(usados != texto.size() || !isfinite(valor))
        throw runtime_error("Numero decimal invalido: " + texto);
    return valor;
}

Instancia leer_instancia(string ruta){
    ifstream archivo(ruta);
    if(!archivo) throw runtime_error("No se pudo abrir la instancia: " + ruta);
    map<string, string> cabecera;
    string linea;
    bool encontroCiudades = false;
    while(getline(archivo, linea)){
        if(linea.find('\0') != string::npos)
            throw runtime_error("La instancia contiene bytes nulos.");
        linea = limpiar(linea);
        if(linea.empty()) continue;
        if(linea.find("NODE_COORD_SECTION") == 0){
            encontroCiudades = true;
            break;
        }
        size_t separador = linea.find(':');
        if(separador == string::npos) throw runtime_error("Cabecera sin dos puntos: " + linea);
        string clave = limpiar(linea.substr(0, separador));
        if(cabecera.count(clave)) throw runtime_error("Campo duplicado: " + clave);
        cabecera[clave] = limpiar(linea.substr(separador + 1));
    }
    vector<string> campos = {"PROBLEM NAME", "KNAPSACK DATA TYPE", "DIMENSION",
        "NUMBER OF ITEMS", "CAPACITY OF KNAPSACK", "MIN SPEED", "MAX SPEED",
        "RENTING RATIO", "EDGE_WEIGHT_TYPE"};
    for(int i = 0; i < (int)campos.size(); i++){
        if(!cabecera.count(campos[i])) throw runtime_error("Falta campo: " + campos[i]);
    }
    if(!encontroCiudades) throw runtime_error("Falta NODE_COORD_SECTION.");
    if(cabecera["EDGE_WEIGHT_TYPE"] != "CEIL_2D")
        throw runtime_error("Esta linea base solo admite distancias CEIL_2D.");

    long long n = entero(cabecera["DIMENSION"]);
    long long m = entero(cabecera["NUMBER OF ITEMS"]);
    if(n < 2 || n > numeric_limits<int>::max() || m < 0 || m > numeric_limits<int>::max())
        throw runtime_error("Cantidad de ciudades o items fuera de rango.");
    Instancia instancia;
    instancia.nombre = cabecera["PROBLEM NAME"];
    instancia.capacidad = entero(cabecera["CAPACITY OF KNAPSACK"]);
    instancia.velocidadMinima = decimal(cabecera["MIN SPEED"]);
    instancia.velocidadMaxima = decimal(cabecera["MAX SPEED"]);
    instancia.renta = decimal(cabecera["RENTING RATIO"]);
    if(instancia.capacidad <= 0 || instancia.velocidadMinima <= 0 ||
       instancia.velocidadMaxima < instancia.velocidadMinima || instancia.renta < 0)
        throw runtime_error("Capacidad, velocidades o renta invalidas.");

    instancia.ciudades.resize((int)n);
    vector<bool> ciudadLeida((int)n, false);
    for(int i = 0; i < n; i++){
        if(!getline(archivo, linea)) throw runtime_error("Faltan ciudades.");
        istringstream fila(linea);
        Ciudad ciudad;
        string extra, x, y;
        if(!(fila >> ciudad.id >> x >> y) || (fila >> extra))
            throw runtime_error("Fila de ciudad invalida: " + linea);
        // Exigir enteros escritos como enteros evita aceptar una fraccion que
        // stod pudiera redondear silenciosamente antes de comprobarla.
        long long coordenadaX = entero(x), coordenadaY = entero(y);
        if(coordenadaX < -1000000000000LL || coordenadaX > 1000000000000LL ||
           coordenadaY < -1000000000000LL || coordenadaY > 1000000000000LL)
            throw runtime_error("Coordenada fuera del dominio entero soportado.");
        ciudad.x = (double)coordenadaX;
        ciudad.y = (double)coordenadaY;
        if(
           !isfinite(ciudad.x) || !isfinite(ciudad.y) ||
           trunc(ciudad.x) != ciudad.x || trunc(ciudad.y) != ciudad.y ||
           fabs(ciudad.x) > 1e12 || fabs(ciudad.y) > 1e12 ||
           ciudad.id < 1 || ciudad.id > n || ciudadLeida[ciudad.id - 1])
            throw runtime_error("Fila de ciudad invalida: " + linea);
        ciudadLeida[ciudad.id - 1] = true;
        instancia.ciudades[ciudad.id - 1] = ciudad;
    }
    do{
        if(!getline(archivo, linea)) throw runtime_error("Falta ITEMS SECTION.");
        linea = limpiar(linea);
    }while(linea.empty());
    if(linea.find("ITEMS SECTION") != 0) throw runtime_error("Se esperaba ITEMS SECTION.");

    instancia.items.resize((int)m);
    vector<bool> itemLeido((int)m, false);
    long long sumaGanancias = 0;
    for(int i = 0; i < m; i++){
        if(!getline(archivo, linea)) throw runtime_error("Faltan items.");
        istringstream fila(linea);
        Item item;
        string extra;
        if(!(fila >> item.id >> item.ganancia >> item.peso >> item.ciudad) || (fila >> extra) ||
           item.id < 1 || item.id > m || itemLeido[item.id - 1] ||
           item.ganancia < 0 || item.peso <= 0 || item.ciudad < 2 || item.ciudad > n)
            throw runtime_error("Fila de item invalida: " + linea);
        if(item.ganancia > numeric_limits<long long>::max() - sumaGanancias)
            throw runtime_error("La suma de ganancias excede el rango de long long.");
        sumaGanancias += item.ganancia;
        itemLeido[item.id - 1] = true;
        item.ciudad--; // Solo aqui convertimos el ID externo a indice interno.
        instancia.items[item.id - 1] = item;
    }
    while(getline(archivo, linea)){
        linea = limpiar(linea);
        if(!linea.empty() && linea != "EOF") throw runtime_error("Datos sobrantes: " + linea);
    }
    return instancia;
}

vector<int> leer_tour_clk(string ruta, int cantidadCiudades){
    ifstream archivo(ruta);
    if(!archivo) throw runtime_error("No se pudo abrir el tour CLK: " + ruta);
    int n;
    if(!(archivo >> n) || n != cantidadCiudades)
        throw runtime_error("La dimension del tour CLK no coincide con la instancia.");
    vector<int> tour(n);
    for(int i = 0; i < n; i++){
        if(!(archivo >> tour[i])) throw runtime_error("El tour CLK esta incompleto.");
    }
    string extra;
    if(archivo >> extra) throw runtime_error("El tour CLK contiene datos sobrantes.");
    // CLK puede comenzar en cualquier ciudad; conservamos su sentido y rotamos.
    vector<int>::iterator inicio = find(tour.begin(), tour.end(), 0);
    if(inicio == tour.end()) throw runtime_error("El tour CLK no contiene la ciudad inicial.");
    rotate(tour.begin(), inicio, tour.end());
    validar_tour(tour, n);
    return tour;
}
