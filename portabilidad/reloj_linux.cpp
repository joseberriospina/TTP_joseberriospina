#include "reloj_qpc.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <fstream>
#include <time.h>

namespace {
std::int64_t monotonic_ns() {
    timespec value{};
    if (clock_gettime(CLOCK_MONOTONIC, &value) != 0) {
        std::perror("TTP_RELOJ CLOCK_MONOTONIC");
        std::abort();
    }
    return std::int64_t(value.tv_sec) * 1000000000LL + value.tv_nsec;
}
struct Estado {
    const std::int64_t inicio = monotonic_ns();
    unsigned long long llamadas = 0;
    std::string carpeta;
};
Estado& estado() { static Estado value; return value; }
}

namespace ttp_clock {
unsigned long long llamadas() { return estado().llamadas; }
long long frecuencia() { return 1000000000LL; }
void guardar() {
    if (estado().carpeta.empty()) return;
    std::ofstream out(estado().carpeta + "/reloj_qpc.json");
    out << "{\"protocolo\":\"POSIX_MONOTONIC_WRAP_1\",\"llamadas\":" << llamadas()
        << ",\"frecuencia\":" << frecuencia()
        << ",\"epoch\":\"inicio_proceso\",\"hora_civil_no_utilizada\":true}";
}
void salida(const std::string& path) {
    estado().carpeta = path;
    static const bool registered = std::atexit(guardar) == 0;
    if (!registered) std::abort();
}
void fallo_censo(bool activa, double aporte, double costo) {
    std::fprintf(stderr, "TTP_GUARDIA componente=censo_cerrar activa=%d aporte=%.17g costo=%.17g llamadas=%llu\n",
                 int(activa), aporte, costo, llamadas());
}
}

extern "C" std::chrono::steady_clock::time_point __wrap__ZNSt6chrono3_V212steady_clock3nowEv() noexcept {
    auto& value = estado();
    const auto ticks = monotonic_ns() - value.inicio;
    if (ticks < 0) std::abort();
    ++value.llamadas;
    return std::chrono::steady_clock::time_point(std::chrono::nanoseconds(ticks));
}

extern "C" bool __real__Z15activar_tresoptddd(double, double, double);
extern "C" bool __wrap__Z15activar_tresoptddd(double t, double mejor, double espera) {
    if (!std::isfinite(t) || !std::isfinite(mejor) || !std::isfinite(espera)
        || t < 0 || mejor < 0 || espera < 0 || mejor > t)
        std::fprintf(stderr, "TTP_GUARDIA componente=tresopt instante=%.17g mejor=%.17g espera=%.17g\n",
                     t, mejor, espera);
    return __real__Z15activar_tresoptddd(t, mejor, espera);
}
