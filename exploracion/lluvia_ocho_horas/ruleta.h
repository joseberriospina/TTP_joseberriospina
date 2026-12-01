#pragma once

class RuletaOperadores {
public:
    using Preferencias = array<double, 6>;
    static constexpr array<int, 6> tipos{1, 4, 6, 2, 3, 7};
    static constexpr int lluvia = 5;
    string modo = "off";
    unsigned semilla = 0;
    mt19937 azar, azarLluvia, azarApoyo;
    array<Preferencias, 6> q{};
    array<long long, 6> jugadas{}, ordinarios{}, aplicados{};
    long long pasos = 0, cambios = 0, aprende = 0, sondeos = 0, testigos = 0;
    long long lluviasFactibles = 0, retirados = 0, recompensasPositivas = 0;
    double escala = 1.;
    int porcentajeLluvia = 3;
    fs::path salida;
    ofstream traza;

    bool activo() const { return modo != "off"; }
    bool con_rl() const { return modo == "rl"; }

    void configurar(string perfil, unsigned seed, double z) {
        if (perfil != "off" && perfil != "fija" && perfil != "sin_intercambio"
            && perfil != "lluvia" && perfil != "rl")
            throw runtime_error("RuletaB8 perfil desconocido");
        modo = move(perfil);
        semilla = seed;
        azar.seed(seed ^ 0x37541B17u);
        azarLluvia.seed(seed ^ 0x2E137649u);
        azarApoyo.seed(seed ^ 0x7F910A9Bu);
        escala = max(1., 0.0001 * abs(z));
    }

    void abrir(const fs::path& out) {
        salida = out;
        if (!activo()) return;
        traza.open(salida / "ruleta.csv");
        traza << "paso,estado,accion,dado,exploracion,fija,edad,actual,historico,disponible,z,aplicado,parcial,q_antes,q_despues,sonda\n";
        traza << setprecision(17);
    }

    static int contexto(double edad, double actual, double historico, double escala) {
        return 2 * (edad < 2. ? 0 : edad < 10. ? 1 : 2) + (historico - actual >= escala);
    }

    Preferencias pesos() const {
        if (modo == "lluvia" || con_rl()) return {30, 15, 10, 20, 22, double(porcentajeLluvia)};
        return {31, 15, 10, 21, modo == "sin_intercambio" ? 0. : 23., 0};
    }

    static int tirar(const Preferencias& p, double u) {
        double total = accumulate(p.begin(), p.end(), 0.);
        double punto = u * total;
        int ultima = -1;
        for (int i = 0; i < 6; ++i) {
            if (!p[i]) continue;
            ultima = i;
            if (punto < p[i]) return i;
            punto -= p[i];
        }
        return ultima;
    }

    struct Decision {
        int estado = -1, accion = -1, fija = -1;
        double dado = 0., exploracion = 0., edad = 0., previa = 0.;
        bool sonda = false;
    };

    Decision decidir(double edad, double actual, double historico) {
        if (!activo()) return {};
        const int estado = contexto(edad, actual, historico, escala);
        const double explorar = double(azar()) / 4294967296.;
        const double dado = double(azar()) / 4294967296.;
        auto distribucion = pesos();
        const bool permiteLluvia = distribucion[lluvia] != 0.;
        const double probabilidad = porcentajeLluvia / 100.;
        if (permiteLluvia && dado < probabilidad)
            return {estado, lluvia, lluvia, dado, explorar, edad, q[estado][lluvia], false};
        distribucion[lluvia] = 0.;
        const double ordinario = permiteLluvia ? (dado - probabilidad) / (1. - probabilidad) : dado;
        int fija = tirar(distribucion, ordinario);
        if (con_rl() && explorar >= 0.3) {
            double maximo = *max_element(q[estado].begin(), q[estado].begin() + lluvia);
            for (int i = 0; i < 6; ++i)
                if (q[estado][i] < maximo) distribucion[i] = 0.;
        }
        int accion = tirar(distribucion, ordinario);
        return {estado, accion, fija, dado, explorar, edad, q[estado][accion], false};
    }

    vector<int> retirar(const Solucion& actual, const MemoriaTabu& memoria) {
        vector<bool> prohibidos(actual.seleccionados.size(), false);
        for (const auto& entrada : memoria.items)
            for (int id : entrada) if (id >= 0) prohibidos[id] = true;
        vector<int> disponibles;
        for (int id = 0; id < (int)actual.seleccionados.size(); ++id)
            if (actual.seleccionados[id] && !prohibidos[id]) disponibles.push_back(id);
        const int maximo = min({(int)disponibles.size(), 24,
            2 + int(sqrt(double(actual.seleccionados.size())) / 12.)});
        if (maximo < 2) return {};
        const int cuantos = uniform_int_distribution<int>(2, maximo)(azarLluvia);
        for (int k = 0; k < cuantos; ++k) {
            int j = uniform_int_distribution<int>(k, (int)disponibles.size() - 1)(azarLluvia);
            swap(disponibles[k], disponibles[j]);
        }
        disponibles.resize(cuantos);
        sort(disponibles.begin(), disponibles.end());
        return disponibles;
    }

    void cerrar(const Decision& d, double actual, double historico, bool oferta,
                 double z, bool aplicado, bool parcial) {
        if (d.accion < 0) return;
        ++pasos;
        ++jugadas[d.accion];
        ordinarios[d.accion] += oferta;
        aplicados[d.accion] += aplicado;
        cambios += d.accion != d.fija;
        sondeos += d.sonda;
        if (con_rl() && !parcial && oferta) {
            const double delta = clamp((z - actual) / escala, -1., 1.);
            const double record = clamp((z - historico) / escala, 0., 1.);
            const double premio = 0.7 * delta + 0.3 * record;
            q[d.estado][d.accion] += 0.12 * (premio - q[d.estado][d.accion]);
            recompensasPositivas += premio > 0.;
            ++aprende;
        }
        if (pasos <= 512 || pasos % 1024 == 0 || (d.accion == lluvia && aplicados[lluvia] <= 4)) {
            traza << pasos << ',' << d.estado << ',' << d.accion << ',' << d.dado << ',' << d.exploracion
                  << ',' << d.fija << ',' << d.edad << ',' << actual << ',' << historico << ',' << oferta
                  << ',' << z << ',' << aplicado << ',' << parcial << ',' << d.previa
                  << ',' << q[d.estado][d.accion] << ',' << d.sonda << '\n';
        }
    }

    template<class IO> void campos(IO& io) {
        io(modo, semilla, azar, azarLluvia, azarApoyo, q, jugadas, ordinarios, aplicados, pasos,
           cambios, aprende, sondeos, testigos, lluviasFactibles, retirados, recompensasPositivas, escala, porcentajeLluvia);
    }

    void resumen(const fs::path& out) {
        if (traza.is_open()) {
            traza.flush();
            if (!traza) throw runtime_error("RuletaB8 traza incompleta");
        }
        const auto lista = [](ostream& f, const auto& valores) {
            f << '[';
            int posicion = 0;
            for (auto valor : valores) f << (posicion++ ? "," : "") << valor;
            f << ']';
        };
        ofstream f(out / "ruleta_resumen.json");
        f << setprecision(17) << "{\"modo\":" << comillas(modo) << ",\"semilla\":" << semilla
          << ",\"escala\":" << escala << ",\"pasos\":" << pasos << ",\"cambios\":" << cambios
          << ",\"actualizaciones\":" << aprende << ",\"sondeos\":" << sondeos
          << ",\"testigos\":" << testigos << ",\"lluvias_factibles\":" << lluviasFactibles
          << ",\"retirados\":" << retirados << ",\"recompensas_positivas\":" << recompensasPositivas
          << ",\"pesos\":";
        lista(f, pesos());
        f << ",\"jugadas\":"; lista(f, jugadas);
        f << ",\"ordinarios\":"; lista(f, ordinarios);
        f << ",\"aplicados\":"; lista(f, aplicados);
        f << ",\"q\":[";
        for (int s = 0; s < 6; ++s) {
            if (s) f << ',';
            lista(f, q[s]);
        }
        f << "]}\n";
        if (!f) throw runtime_error("RuletaB8 resumen incompleto");
    }
};
