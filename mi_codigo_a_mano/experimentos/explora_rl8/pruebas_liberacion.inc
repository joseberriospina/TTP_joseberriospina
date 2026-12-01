if(argc==2&&string(argv[1])=="autoprueba_rl8"){
 for(string alg:{"mc","ql","expected","double","ucb","pg","ac","trazas"}){
  AprendizRL a;a.cfg.alg=alg;a.iniciar();a.q[1]={.1,.3,.2};a.qb[1]={.3,.2,.1};a.v[1]=.2;
  array<int,3>mask{1,1,1};auto p=a.probabilidades(0,mask);auto d=a.aprender(0,1,1,1,mask,p,.1,10,false,true);
  if(a.updates!=1||a.n[0][1]!=1)throw runtime_error("AprendizRL conteos inválidos");
  if(alg=="ql"&&abs(a.q[0][1]-.248)>1e-12)throw runtime_error("AprendizRL Q doble actualización");
  if(alg=="expected"&&abs(a.q[0][1]-.2432)>1e-12)throw runtime_error("AprendizRL Expected objetivo incorrecto");
  if(alg=="double"&&abs(a.q[0][1]-.232)>1e-12)throw runtime_error("AprendizRL Double objetivo incorrecto");
  auto before=a.foto().str();a.aprender(0,1,1,1,mask,p,.1,10,false,false);if(a.updates!=1)throw runtime_error("AprendizRL congelado actualiza");
  mask={1,0,1};for(int k=0;k<100;k++)if(a.elegir(0,mask,array<double,3>{k/100.,(99-k)/100.,.1})==1)throw runtime_error("AprendizRL elige mascara prohibida");
  a.aprender(0,1,.5,-1,array<int,3>{},p,.1,10,true,true);
 }
 RegistroCandidato r;r.valor.gananciaNeta=100;if(libera.eligible(r,100.-1e-12))throw runtime_error("Liberacion KP acepta empate numérico");
 cout<<"{\"correcto\":true,\"algoritmos\":8,\"bootstrap\":true,\"congelacion\":true,\"mascaras\":true,\"terminal\":true}";return 0;
}
if(argc==3&&string(argv[1])=="verificar_estado_rl8"){
 auto e=leer_completo(argv[2]);string b=bytes_completos(e);string weights=libera.apr.foto().str();auto a=libera.rng(),c=libera.rng();
 e=leer_completo_bytes(b);if(libera.apr.foto().str()!=weights||libera.rng()!=a||libera.rng()!=c)throw runtime_error("AprendizRL checkpoint pierde aprendizaje/RNG");e=leer_completo_bytes(b);if(bytes_completos(e)!=b)throw runtime_error("AprendizRL checkpoint cambia bits");cout<<"{\"correcto\":true,\"aprendizaje_rng_exactos\":true}";return 0;
}
if(argc==5&&string(argv[1])=="verificar_azar_rl8"){
 mt19937 rng(stoul(argv[2])^0x3d619b27U^stoul(argv[3]));uniform_real_distribution<double>u(0,1);ifstream f(argv[4]);string line;int n=0;
 while(getline(f,line)){if(line.find("\"kind\":\"decidir\"")==string::npos)continue;auto pos=line.find("\"u\":[");if(pos==string::npos)throw runtime_error("AprendizRL falta sorteo");string v=line.substr(pos+5);istringstream s(v);for(int k=0;k<3;k++){string z;getline(s,z,k==2?']':',');if(stod(z)!=u(rng))throw runtime_error("AprendizRL RNG privado distinto");}n++;}
 cout<<"{\"correcto\":true,\"decisiones\":"<<n<<'}';return 0;
}
