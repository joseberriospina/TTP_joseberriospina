
    if(argc==2 && string(argv[1])=="autoprueba_patron"){
        for(string pol:{"alterno","bloques8"}){
            EstadoCheckpointTS e;censoD20.configurar(pol,771,1000);
            auto comprobar=[&](int k){
                int a=censoD20.elegir(k,0);
                int esperado=pol=="alterno"?int(k%2):int(k%16>=8);
                if(a!=esperado)throw runtime_error("Patron independiente incorrecto");
                censoD20.cerrar(0,.01);return a;
            };
            for(int k=0;k<13;k++)comprobar(k);
            string original=bytes_completos(e);vector<int> adelante;
            for(int k=13;k<45;k++)adelante.push_back(comprobar(k));
            auto recuperado=leer_completo_bytes(original);vector<int> deNuevo;
            for(int k=13;k<45;k++)deNuevo.push_back(comprobar(k));
            if(adelante!=deNuevo||censoD20.actualizaciones)throw runtime_error("Patron no restaura su fase");
        }
        cout<<"{\"correcto\":true,\"fase_restaurada\":true,\"patrones_dos\":true}";return 0;
    }

    if(argc==4 && string(argv[1])=="verificar_azar_censo"){
        mt19937 motor(stoul(argv[2])^0x5b7a81d3U);uniform_real_distribution<double> u(0,1);
        ifstream f(argv[3]);string linea;getline(f,linea);vector<string> cab;
        {istringstream s(linea);string campo;while(getline(s,campo,','))cab.push_back(campo);}
        vector<size_t> ids;for(string nombre:{"u_epsilon","u_azar","u_empate"}){
            auto it=find(cab.begin(),cab.end(),nombre);if(it==cab.end())throw runtime_error("Campo azar ausente");
            ids.push_back(it-cab.begin());
        }
        int filas=0;while(getline(f,linea)){
            vector<string> campos;istringstream s(linea);string campo;while(getline(s,campo,','))campos.push_back(campo);
            for(size_t id:ids)if(id>=campos.size()||stod(campos[id])!=u(motor))throw runtime_error("Secuencia azar distinta");
            filas++;
        }
        cout<<"{\"azar_exacto\":true,\"filas\":"<<filas<<"}";return 0;
    }
    if(argc==2 && string(argv[1])=="autoprueba_censo_estado"){
        EstadoCheckpointTS e;censoD20.configurar("rl",771,1000);
        for(int k=0;k<13;k++){auto a=censoD20.elegir(k,0);censoD20.cerrar(a?10:3,.01);}
        censoD20.azar.discard(47);censoAplicados=7;
        string original=bytes_completos(e);censoD20.q={};censoD20.visitas={};censoD20.azar.discard(12);censoAplicados=0;
        auto restaurado=leer_completo_bytes(original);
        if(bytes_completos(restaurado)!=original||censoD20.actualizaciones!=13||censoAplicados!=7)throw runtime_error("No restaura agente completo");
        censoD20.elegir(20,0);bool rechazo=false;try{bytes_completos(e);}catch(const runtime_error&){rechazo=true;}
        censoD20.cancelar(0);if(!rechazo)throw runtime_error("Acepta captura activa");
        cout<<"{\"correcto\":true,\"agente_rng_restaurados\":true,\"captura_activa_rechazada\":true}"<<endl;return 0;
    }
    if(argc==6 && string(argv[1])=="regresion_censo"){
        auto inst=leer_instancia(argv[2]);auto antes=leer_solucion(inst,argv[3]);auto despues=leer_solucion(inst,argv[4]);
        auto a=evaluar_solucion(inst,antes),b=evaluar_solucion(inst,despues);double h=stod(argv[5]);
        cout<<setprecision(17)<<"{\"antes\":"<<a.gananciaNeta<<",\"despues\":"<<b.gananciaNeta<<",\"historico\":"<<h<<",\"supera_historico\":"<<(mejora_censo_completa(b.gananciaNeta,h)?"true":"false")<<"}"<<endl;return 0;
    }
