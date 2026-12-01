#include "reparacion.h"
struct ControlCartera{
    string politica="fija";mt19937 azar{1};
    double cuota=.05,cada=1,maxVentana=.05,ultimo=0,costo=0,mayorVentana=0;
    int maxRutas=8;
    long long activaciones=0,rutas=0,evaluaciones=0,admisibles=0,ventajas=0,aplicados=0,sinCambios=0,paradas=0;
    ofstream eventos;bool prueba=false,regionalActivo=false;CandidatoTresopt rutaPrueba;
    bool habilitado()const{return regionalActivo;}
};
static ControlCartera cartera;
