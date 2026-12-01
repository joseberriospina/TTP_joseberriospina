#pragma once
#include <string>
namespace ttp_clock {
void salida(const std::string&);
unsigned long long llamadas();
long long frecuencia();
void guardar();
void fallo_censo(bool,double,double);
}
