struct MedidasAux{
    long long poolRutas=0,poolEval=0,poolCompletas=0,regRutas=0,regEval=0,regCompletas=0,regPrevistas=0,regSinPuntaje=0;
    double poolCosto=0,regCosto=0,preparar=0;
};
static long long poolEvaluadas=0,poolCompletas=0;
static MedidasAux tomar_medidas(){
    MedidasAux m;m.poolRutas=coord.propuestas;m.poolEval=poolEvaluadas;m.poolCompletas=poolCompletas;
    m.regRutas=cartera.rutas;m.regEval=cartera.evaluaciones;m.regCompletas=diagReg.completas;m.regPrevistas=diagReg.previstas;m.regSinPuntaje=diagReg.sinPuntaje;
    m.poolCosto=coord.costo;m.regCosto=cartera.costo;return m;
}
struct ResumenAccion{
    MedidasAux m;long long activaciones=0;double credito=0,paraRegion=0;
    void sumar(const MedidasAux&a,const MedidasAux&b,double c,double r,double prep){
        activaciones++;credito+=c;paraRegion+=r;
        m.poolRutas+=b.poolRutas-a.poolRutas;m.poolEval+=b.poolEval-a.poolEval;m.poolCompletas+=b.poolCompletas-a.poolCompletas;
        m.regRutas+=b.regRutas-a.regRutas;m.regEval+=b.regEval-a.regEval;m.regCompletas+=b.regCompletas-a.regCompletas;
        m.regPrevistas+=b.regPrevistas-a.regPrevistas;m.regSinPuntaje+=b.regSinPuntaje-a.regSinPuntaje;
        m.poolCosto+=b.poolCosto-a.poolCosto;m.regCosto+=b.regCosto-a.regCosto;m.preparar+=prep;
    }
};
static bool diagnosticoAux=false;
static CandidatoTresopt rutaDiagnostico;

