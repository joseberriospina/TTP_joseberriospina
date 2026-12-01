struct IntervencionComponentes{
    bool activa=false,soloKP=false,aplicada=false,usada=false,factible=true,admisible=true,tabu=false,aspiracion=false;
    string variante="normal";
    CandidatoTresopt ruta;
    vector<int> ids;
    Evaluacion ordinario,solicitada;
};
static IntervencionComponentes interv;
