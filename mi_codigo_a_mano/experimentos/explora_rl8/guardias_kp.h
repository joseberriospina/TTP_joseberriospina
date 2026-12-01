#pragma once
// Prototipo separado: aspiración selectiva de KP, sin borrar ni acortar las memorias.
struct GuardiasKP {
 string modo="off";mt19937 rng{1};unsigned seed=0;double escala=1,intervalo=10;
 array<array<double,2>,3>q{};array<array<unsigned long long,2>,3>n{};
 unsigned long long decisiones=0,updates=0,influencias=0,aplicaciones=0,censuradas=0;
 bool pendiente=false,valida=false,aplicar=false;int estado=0,accion=0;long long iter=0;
 double inicio=0,zInicio=0,actualInicio=0,edad=0,propuesta=0,base=0,uE=0,uA=0,q0=0,q1=0;bool explora=false;
 RegistroCandidato candidata;Solucion antes;MemoriaTabu memoriaAntes;fs::path out;ofstream log,eventos;
 bool activo()const{return modo!="off";}
 void configurar(string m,unsigned s,double z){
  if(m!="off"&&m!="siempre"&&m!="regla"&&m!="azar"&&m!="congelado"&&m!="rl")throw runtime_error("Modo liberacion desconocido");
  modo=m;seed=s^0x3d619b27U;rng.seed(seed);escala=max(1.,.001*abs(z));q={};n={};
 }
 template<class IO>void campos(IO&f){
  if(valida||aplicar)throw runtime_error("Captura dentro de liberacion KP");
  f(modo,rng,seed,escala,intervalo,q,n,decisiones,updates,influencias,aplicaciones,censuradas,pendiente,estado,accion,iter,inicio,zInicio,actualInicio,edad,propuesta,base,uE,uA,q0,q1,explora);
 }
 void abrir(fs::path p){out=p;if(!activo())return;
  log.open(p/"liberacion.csv");log<<"decision,iteracion,inicio,fin,estado,accion,explora,u_epsilon,u_azar,q0_pre,q1_pre,historico_pre,actual_pre,edad,propuesta,ganador_nativo,historico_post,recompensa,completa,q0_post,q1_post,n0,n1,aplicaciones\n";
  eventos.open(p/"liberacion_aplicada.csv");eventos<<"decision,iteracion,item,item2,z_pre,z_post,historico,ganador_nativo,memoria,archivo\n";
 }
 void cerrar(double t,double z,bool terminal=false){if(!pendiente)return;if(!terminal&&t-inicio<intervalo)return;
  bool completa=t-inicio>=intervalo;double reward=completa?min(1.,max(0.,z-zInicio)/escala):0;
  if(completa){auto k=++n[estado][accion];if(modo=="rl"){q[estado][accion]+=(reward-q[estado][accion])/(4.+k);updates++;}}else censuradas++;
  if(log)log<<setprecision(17)<<decisiones<<','<<iter<<','<<inicio<<','<<t<<','<<estado<<','<<accion<<','<<explora<<','<<uE<<','<<uA<<','<<q0<<','<<q1<<','<<zInicio<<','<<actualInicio<<','<<edad<<','<<propuesta<<','<<base<<','<<z<<','<<reward<<','<<completa<<','<<q[estado][0]<<','<<q[estado][1]<<','<<n[estado][0]<<','<<n[estado][1]<<','<<aplicaciones<<'\n';
  pendiente=false;
 }
 void empezar(double t,double z){cerrar(t,z);valida=false;aplicar=false;}
 void observar(const RegistroCandidato&r){if(!activo()||pendiente)return;
  if((r.tipo==2||r.tipo==3)&&r.evaluado&&r.factible&&r.tabu&&!r.admisible&&(!valida||r.valor.gananciaNeta>candidata.valor.gananciaNeta)){candidata=r;valida=true;}
 }
 static double tol(double a,double b){return max(1e-6,1e-10*max(abs(a),abs(b)));}
 bool decidir(double t,double hist,double current,double age,double native,long long it,bool agotado){
  if(!activo()||pendiente||!valida||agotado||age<2||!isfinite(native)||abs(candidata.valor.gananciaNeta-hist)<=tol(candidata.valor.gananciaNeta,hist)||candidata.valor.gananciaNeta-native<=tol(candidata.valor.gananciaNeta,native))return false;
  inicio=t;zInicio=hist;actualInicio=current;edad=age;base=native;propuesta=candidata.valor.gananciaNeta;iter=it;
  estado=propuesta-current>tol(propuesta,current)?(age<10?0:1):2;q0=q[estado][0];q1=q[estado][1];
  uniform_real_distribution<double>u(0,1);uE=u(rng);uA=u(rng);explora=uE<.3;
  int g=q1>q0?1:0;
  accion=modo=="siempre"?1:modo=="regla"?int(age>=10):modo=="azar"?int(uA>=.5):(explora?int(uA>=.5):g);
  if(modo=="rl"&&!explora&&g!=0)influencias++;
  pendiente=true;decisiones++;aplicar=accion==1;return aplicar;
 }
 void pre(const Instancia&i,const Solucion&s,const MemoriaTabu&m){
  if(!pendiente||!aplicar||!valida||!candidata.tabu)throw runtime_error("Liberacion KP sin permiso");
  if(!(item_es_tabu(m,candidata.item)||item_es_tabu(m,candidata.segundoItem)))throw runtime_error("Liberacion KP no coincide memoria");
  antes=s;memoriaAntes=m;auto a=s;a.seleccionados[candidata.item]=!a.seleccionados[candidata.item];if(candidata.segundoItem>=0)a.seleccionados[candidata.segundoItem]=!a.seleccionados[candidata.segundoItem];
  auto v=evaluar_solucion(i,a);
  if(abs(v.gananciaNeta-zInicio)<=tol(v.gananciaNeta,zInicio)||v.peso>i.capacidad||abs(v.gananciaNeta-propuesta)>1e-6||v.gananciaNeta-base<=tol(v.gananciaNeta,base))throw runtime_error("Liberacion KP falla evaluacion completa");
 }
 void post(const Instancia&i,const Solucion&s,const MemoriaTabu&m,double valor,long long it){
  if(!aplicar)return;auto expected=antes;expected.seleccionados[candidata.item]=!expected.seleccionados[candidata.item];if(candidata.segundoItem>=0)expected.seleccionados[candidata.segundoItem]=!expected.seleccionados[candidata.segundoItem];
  auto v=evaluar_solucion(i,s);if(s.tour!=expected.tour||s.seleccionados!=expected.seleccionados||abs(v.gananciaNeta-propuesta)>1e-6||abs(valor-v.gananciaNeta)>1e-6)throw runtime_error("Liberacion KP aplicacion fisica distinta");
  auto mem=memoriaAntes;mem.ruta.push_back(Aristas());mem.items.push_back({candidata.item,candidata.segundoItem});while(mem.ruta.size()>10)mem.ruta.pop_front();while(mem.items.size()>10)mem.items.pop_front();
  ostringstream x(ios::binary),y(ios::binary);checkpoint_io::Escritura wx{x},wy{y};wx(mem);wy(m);if(x.str()!=y.str())throw runtime_error("Liberacion KP altera FIFO10/10");
  aplicaciones++;string archivo="-";
  if(aplicaciones<=2){archivo="liberacion_fisica_"+to_string(aplicaciones);::guardar(out/(archivo+"_antes.txt"),i,antes);::guardar(out/(archivo+"_despues.txt"),i,s);}
  stringstream ids;bool first=true;for(auto&entry:memoriaAntes.items){if(!first)ids<<'|';first=false;for(size_t k=0;k<entry.size();k++){if(k)ids<<':';ids<<entry[k];}}
  if(eventos)eventos<<setprecision(17)<<decisiones<<','<<it<<','<<candidata.item<<','<<candidata.segundoItem<<','<<actualInicio<<','<<v.gananciaNeta<<','<<zInicio<<','<<base<<','<<ids.str()<<','<<archivo<<'\n';
  antes=Solucion();memoriaAntes=MemoriaTabu();aplicar=false;
 }
 void fin_iteracion(){valida=false;if(aplicar)throw runtime_error("Liberacion KP no aplicada");}
 void resumen(fs::path p){if(log)log.flush();if(eventos)eventos.flush();ofstream f(p/"liberacion_resumen.json");
  f<<setprecision(17)<<"{\"version\":\"LIBERACION_KP_B8_1\",\"modo\":\""<<modo<<"\",\"semilla\":"<<seed<<",\"escala\":"<<escala<<",\"intervalo\":10,\"epsilon\":0.3,\"pseudocuenta\":4,\"decisiones\":"<<decisiones<<",\"actualizaciones\":"<<updates<<",\"influencias\":"<<influencias<<",\"aplicaciones\":"<<aplicaciones<<",\"censuradas\":"<<censuradas<<",\"q\":[";
  bool first=true;for(auto a:q)for(auto v:a){if(!first)f<<',';first=false;f<<v;}f<<"],\"visitas\":[";first=true;for(auto a:n)for(auto v:a){if(!first)f<<',';first=false;f<<v;}f<<"]}";
 }
};

