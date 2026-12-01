#include "checkpoint_io.h"
#include <filesystem>

thread_local ControlCheckpointTS *control_checkpoint_tabu=nullptr;

void guardar_checkpoint_tabu(const EstadoCheckpointTS &estado,const string &archivo){
    namespace fs=std::filesystem;
    fs::path destino(archivo),temporal(archivo+".temporal");
    if(fs::exists(destino)||fs::exists(temporal))throw runtime_error("Checkpoint de destino ya existe");
    ofstream f(temporal,ios::binary);
    checkpoint_io::Escritura e{f};
    e(string("TTP_CHECKPOINT_FIJA_2"),uint64_t(0x0102030405060708ULL),estado);
    f.close();if(!f)throw runtime_error("No se pudo cerrar checkpoint");
    fs::rename(temporal,destino);
}

EstadoCheckpointTS leer_checkpoint_tabu(const string &archivo){
    namespace fs=std::filesystem;
    if(fs::file_size(archivo)>256ULL*1024*1024)throw runtime_error("Archivo checkpoint demasiado grande");
    ifstream f(archivo,ios::binary);checkpoint_io::Lectura e{f};
    string formato;uint64_t marca=0;e(formato,marca);
    if(formato!="TTP_CHECKPOINT_FIJA_2"||marca!=0x0102030405060708ULL)throw runtime_error("Formato checkpoint invalido");
    EstadoCheckpointTS salida;e(salida);
    if(f.peek()!=char_traits<char>::eof())throw runtime_error("Sobrante en archivo checkpoint");
    if(salida.parametros.coordinacionObjetos!=0||salida.coordinacionActiva||salida.resultado.iteracionParcial)
        throw runtime_error("Checkpoint no corresponde a frontera completa sin coordinacion");
    return salida;
}
