#pragma once
namespace jrl {
inline string val(const string&s){string t="\"";for(char c:s){if(c=='"'||c=='\\')t+='\\';t+=c;}return t+'"';}
inline string val(const char*s){return val(string(s));}
inline string val(bool b){return b?"true":"false";}
template<class T>string val(const T&v){ostringstream o;o<<setprecision(17)<<v;return o.str();}
template<class T,size_t N>string val(const array<T,N>&v){string s="[";for(size_t k=0;k<N;k++){if(k)s+=',';s+=val(v[k]);}return s+"]";}
struct Obj{string s="{";bool first=true;template<class T>Obj&put(string k,const T&v){if(!first)s+=',';first=false;s+=val(k)+":"+val(v);return *this;}Obj&raw(string k,string v){if(!first)s+=',';first=false;s+=val(k)+":"+v;return *this;}string str()const{return s+"}";}};
}
struct PerfilRL {
 string alg="mc",acciones="selectiva",contexto="base",politica="epsilon",reward="historico";
 double congelar=-1,despues=0,intervalo=10;bool off=false;
 void cargar(const string&path){if(path=="off"){off=true;return;}ifstream f(path);if(!f)throw runtime_error("AprendizRL falta perfil");string k,v;map<string,string>m;while(f>>k>>v){if(!m.emplace(k,v).second)throw runtime_error("AprendizRL clave duplicada");}
  if(m.size()!=8)throw runtime_error("AprendizRL perfil incompleto");alg=m.at("alg");acciones=m.at("acciones");contexto=m.at("contexto");politica=m.at("politica");reward=m.at("reward");congelar=stod(m.at("congelar"));despues=stod(m.at("despues"));intervalo=stod(m.at("intervalo"));
  if(set<string>{"mc","ql","expected","double","ucb","pg","ac","trazas","dr"}.count(alg)!=1||set<string>{"binaria","selectiva","rafaga"}.count(acciones)!=1||set<string>{"base","recencia","compartido","menu"}.count(contexto)!=1||set<string>{"epsilon","softmax"}.count(politica)!=1||set<string>{"historico","balanceado","evento"}.count(reward)!=1||intervalo<5||intervalo>60||despues<0||!isfinite(congelar))throw runtime_error("AprendizRL opciones invalidas");
 }
 int na()const{return acciones=="binaria"?2:3;}int ns()const{return contexto=="compartido"?1:contexto=="menu"?2:3;}
 string json()const{return jrl::Obj().put("alg",alg).put("acciones",acciones).put("contexto",contexto).put("politica",politica).put("reward",reward).put("congelar",congelar).put("despues",despues).put("intervalo",intervalo).put("na",na()).put("ns",ns()).put("epsilon",.3).put("gamma",.8).put("lambda",.6).put("eta",.1).put("ucb",.25).put("temperatura",.15).put("prior",4).str();}
};
struct AprendizRL {
 using Tabla=array<array<double,3>,3>;using Conteos=array<array<unsigned long long,3>,3>;
 PerfilRL cfg;Tabla q{},qb{},theta{},et{};array<double,3>v{},ev{};Conteos n{};unsigned long long updates=0;
 void iniciar(){for(auto&r:theta)r[0]=log(4.);}
 array<double,3> valores(int s)const{array<double,3>a=q[s];if(cfg.alg=="double")for(int k=0;k<3;k++)a[k]=(q[s][k]+qb[s][k])/2;return a;}
 int greedy(array<double,3> x,const array<int,3>&mask)const{int a=-1;for(int k=0;k<cfg.na();k++)if(mask[k]&&(a<0||x[k]>x[a]))a=k;if(a<0)throw runtime_error("AprendizRL sin accion valida");return a;}
 array<double,3> probabilidades(int s,const array<int,3>&mask,bool nulo=false)const{
  array<double,3>scores=nulo?array<double,3>{}:valores(s),p{};int available=accumulate(mask.begin(),mask.end(),0);if(!available)throw runtime_error("AprendizRL mascara vacia");
  if(cfg.alg=="ucb"){double total=2;for(auto c:n[s])total+=c;for(int a=0;a<cfg.na();a++)scores[a]+=.25*sqrt(2*log(total)/(4.+n[s][a]));p[greedy(scores,mask)]=1;return p;}
  bool soft=cfg.alg=="pg"||cfg.alg=="ac"||cfg.alg=="trazas"||cfg.politica=="softmax";
  if(soft){for(int a=0;a<3;a++)scores[a]=(cfg.alg=="pg"||cfg.alg=="ac"||cfg.alg=="trazas")?(nulo?(a==0?log(4.):0):theta[s][a]):scores[a]/.15+(a==0?log(4.):0);
   if(cfg.alg=="dr"){
    scores[0]=log(4.);
    for(int a=1;a<3;a++)scores[a]=nulo?0:clamp(6.*qb[s][a],-1.2,1.2);
   }
   double top=scores[greedy(scores,mask)],sum=0;for(int a=0;a<cfg.na();a++)if(mask[a])sum+=(p[a]=exp(scores[a]-top));for(double&x:p)x/=sum;
  }else{for(int a=0;a<cfg.na();a++)if(mask[a])p[a]=.3/available;p[greedy(scores,mask)]+=.7;}
  return p;
 }
 int elegir(int s,const array<int,3>&mask,const array<double,3>&u,bool nulo=false)const{
  auto p=probabilidades(s,mask,nulo);
  if(cfg.alg=="ucb")return greedy(p,mask);
  bool soft=cfg.alg=="pg"||cfg.alg=="ac"||cfg.alg=="trazas"||cfg.politica=="softmax";
  if(!soft&&u[0]>=.3){auto x=nulo?array<double,3>{}:valores(s);return greedy(x,mask);}
  if(!soft){int c=accumulate(mask.begin(),mask.end(),0),want=min(c-1,int(u[1]*c));for(int a=0;a<cfg.na();a++)if(mask[a]&&want--==0)return a;}
  double acc=0;int last=0;for(int a=0;a<cfg.na();a++)if(mask[a]){last=a;acc+=p[a];if(u[1]<acc)return a;}return last;
 }
 pair<double,double> aprender(int s,int a,double r,int next,const array<int,3>&maskNext,const array<double,3>&pOld,double uTable,double dt,bool terminal,bool permitida,const array<int,3>&maskOld={}){
  auto count=++n[s][a];double gamma=terminal?0:pow(.8,dt/10),target=r,delta=0,alpha=1./(4.+count);auto current=valores(s);
  if(!permitida)return {0,0};
  if(cfg.alg=="dr"){
   // q predicts observed return. qb estimates each exception's advantage over B8.
   // The score is computed using predictions made before consuming this reward.
   const double residual=r-q[s][a];
   for(int b=1;b<3;b++)if(maskOld[b]){
    if(pOld[b]<=0||pOld[0]<=0)throw runtime_error("AprendizRL propensidad ausente");
    const double score=q[s][b]-q[s][0]+(a==b?residual/pOld[b]:0.)-(a==0?residual/pOld[0]:0.);
    qb[s][b]+=(clamp(score,-2.,2.)-qb[s][b])/(8.+ ++et[s][b]);
   }
   delta=residual;q[s][a]+=alpha*residual;
  }
  if(cfg.alg=="ql"&&!terminal){auto nq=valores(next);target+=gamma*nq[greedy(nq,maskNext)];}
  if(cfg.alg=="expected"&&!terminal){auto pi=probabilidades(next,maskNext);auto nq=valores(next);for(int k=0;k<cfg.na();k++)target+=gamma*pi[k]*nq[k];}
  if(cfg.alg=="double"){
   bool first=uTable<.5;auto&A=first?q:qb;auto&C=first?qb:q;if(!terminal)target+=gamma*C[next][greedy(A[next],maskNext)];delta=target-A[s][a];A[s][a]+=alpha*delta;
  }else if(cfg.alg=="pg"||cfg.alg=="ac"||cfg.alg=="trazas"){
   if(cfg.alg!="pg"&&!terminal)target+=gamma*v[next];delta=target-v[s];double actor=max(-1.,min(1.,delta));
   if(cfg.alg=="trazas"){
    double decay=pow(.8,dt/10)*.6;for(int k=0;k<3;k++){ev[k]*=decay;for(int b=0;b<3;b++)et[k][b]*=decay;}ev[s]+=1;for(int b=0;b<cfg.na();b++)et[s][b]+=(b==a?1.:0)-pOld[b];
    for(int k=0;k<3;k++){v[k]+=.1*delta*ev[k];for(int b=0;b<cfg.na();b++)theta[k][b]=max(-20.,min(20.,theta[k][b]+.1*actor*et[k][b]));}
   }else{v[s]+=.1*delta;for(int b=0;b<cfg.na();b++)theta[s][b]=max(-20.,min(20.,theta[s][b]+.1*actor*((b==a?1.:0)-pOld[b])));}
  }else if(cfg.alg=="mc"||cfg.alg=="ucb"){delta=target-current[a];q[s][a]+=alpha*delta;}
  // Q-learning yExpectedSARSA comparten la actualización escalar, no la del actor.
  if(cfg.alg=="ql"||cfg.alg=="expected"){delta=target-current[a];q[s][a]+=alpha*delta;}
  if(terminal){ev={};et={};}updates++;for(auto table:{q,qb,theta,et})for(auto row:table)for(double z:row)if(!isfinite(z))throw runtime_error("AprendizRL valor no finito");for(double z:v)if(!isfinite(z))throw runtime_error("AprendizRL critico no finito");return {target,delta};
 }
 template<class IO>void campos(IO&f){f(cfg.alg,cfg.acciones,cfg.contexto,cfg.politica,cfg.reward,cfg.congelar,cfg.despues,cfg.intervalo,cfg.off,q,qb,theta,et,v,ev,n,updates);}
 jrl::Obj foto()const{return jrl::Obj().put("q",q).put("qb",qb).put("theta",theta).put("v",v).put("et",et).put("ev",ev).put("n",n).put("updates",updates);}
};
