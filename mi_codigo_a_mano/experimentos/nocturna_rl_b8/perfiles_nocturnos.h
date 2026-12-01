// Offer slots 1–6 are the existing B8 operators. Slots 7–11 refine their shape.
enum class PatronN { doble, alterno, recuperado, corte3, corte2, venta_compra,
                    venta_canje, canje, ligero, racha };
enum class EstadoN { edad, precio, asimetria, salto };
enum class CreditoN { deuda, residual, proporcion, salto };

struct PerfilN {
    const char *nombre;
    PatronN patron;
    EstadoN estado;
    CreditoN credito;
    double perdida;
};

constexpr PerfilN perfiles_n[] = {
    {"precio_contexto", PatronN::doble, EstadoN::precio, CreditoN::deuda, 5},
    {"precio_asimetria", PatronN::doble, EstadoN::asimetria, CreditoN::deuda, 5},
    {"avance_residual", PatronN::doble, EstadoN::edad, CreditoN::residual, 5},
    {"avance_por_coste", PatronN::doble, EstadoN::edad, CreditoN::proporcion, 5},
    {"premio_salto", PatronN::doble, EstadoN::salto, CreditoN::salto, 5},
    {"puente", PatronN::alterno, EstadoN::precio, CreditoN::deuda, 5},
    {"puente_recuperado", PatronN::recuperado, EstadoN::precio, CreditoN::deuda, 5},
    {"tresopt_mochila", PatronN::corte3, EstadoN::precio, CreditoN::deuda, 8},
    {"inversion_mochila", PatronN::corte2, EstadoN::precio, CreditoN::deuda, 8},
    {"venta_compra", PatronN::venta_compra, EstadoN::precio, CreditoN::deuda, 8},
    {"venta_canje", PatronN::venta_canje, EstadoN::precio, CreditoN::deuda, 8},
    {"canje_doble", PatronN::canje, EstadoN::precio, CreditoN::deuda, 5},
    {"canje_ligero", PatronN::ligero, EstadoN::precio, CreditoN::deuda, 5},
    {"racha_pagada", PatronN::racha, EstadoN::precio, CreditoN::deuda, 5},
};

const PerfilN* perfil_n(const string &nombre) {
    for (const auto &p : perfiles_n) if (nombre==p.nombre) return &p;
    return nullptr;
}

struct OfertaN {
    Alternativa a;
    int canal=0;
};
using BancoN = array<array<Alternativa,2>,12>;

int atributo_n(const RegistroCandidato &r, int ciudades, long long carga) {
    const int tramo=max(2,ciudades/8);
    if (r.tipo==6 && r.fin-r.inicio>=tramo) return 7;
    if (r.tipo==1 && r.fin-r.inicio>=tramo) return 8;
    if (r.tipo==2) return r.seleccionPrevia ? 9 : 10;
    if (r.tipo==3 && r.valor.peso<=carga) return 11;
    return 0;
}

void ofrecer_n(BancoN &b, const RegistroCandidato &r, int indice, int filas, long long carga) {
    const auto agregar=[&](int canal) {
        auto &par=b[canal];
        const Alternativa propuesta{indice,r};
        if (par[0].indice<0 || r.valor.gananciaNeta>par[0].movimiento.valor.gananciaNeta) {
            par[1]=par[0];
            par[0]=propuesta;
        } else if (par[1].indice<0 || r.valor.gananciaNeta>par[1].movimiento.valor.gananciaNeta)
            par[1]=propuesta;
    };
    agregar(r.tipo);
    const int especial=atributo_n(r,filas,carga);
    if (especial) agregar(especial);
}

int grupo_n(PatronN p, int sentido, bool posterior) {
    switch (p) {
        case PatronN::alterno: case PatronN::recuperado:
            return posterior ? 13-sentido : 12+sentido;
        case PatronN::corte3: return sentido==0 ? (posterior ? 13 : 7) : 0;
        case PatronN::corte2: return sentido==0 ? (posterior ? 13 : 8) : 0;
        case PatronN::venta_compra: return sentido==1 ? (posterior ? 10 : 9) : 0;
        case PatronN::venta_canje: return sentido==1 ? (posterior ? 3 : 9) : 0;
        case PatronN::canje: return sentido==1 ? 3 : 0;
        case PatronN::ligero: return sentido==1 ? 11 : 0;
        default: return 12+sentido;
    }
}

OfertaN seleccionar_n(const BancoN &b, int grupo, int nativo, double zn, double maximo) {
    OfertaN salida;
    if (!grupo) return salida;
    for (int k=1;k<12;++k) {
        if (grupo<=11 ? k!=grupo : k>6 || componente(k)!=grupo-12) continue;
        for (const auto &x:b[k]) {
            if (x.indice<0 || x.indice==nativo) continue;
            const double perdida=zn-x.movimiento.valor.gananciaNeta;
            if (perdida < -1e-6 || perdida > maximo+1e-6) continue;
            if (salida.a.indice<0 || x.movimiento.valor.gananciaNeta>salida.a.movimiento.valor.gananciaNeta)
                salida={x,k};
        }
    }
    return salida;
}
