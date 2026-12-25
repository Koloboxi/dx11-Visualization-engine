#pragma once
#include "AtlasSemantics.h"
#include "TensorAlgebra.h"
namespace TensorAtlas {
using namespace AtlasSemantics;
using Scene=AtlasSemantics::Scene;
using TensorAlgebra::PowerKind;
inline const std::array<S,18> ids{
"VIII.2.1","VIII.2.2a","VIII.2.2b","VIII.2.2c","VIII.2.2d","VIII.2.3a","VIII.2.3b","VIII.2.4",
"VIII.3.1","VIII.3.2","VIII.3.3a","VIII.3.3b","VIII.4.1","VIII.4.2a","VIII.4.2b","VIII.4.2c","VIII.4.3","VIII.4.4"};
inline bool supported(const S& id){return std::find(ids.begin(),ids.end(),id)!=ids.end();}
inline bool cyclic(const S& id){return id=="VIII.2.2b"||id=="VIII.2.4";}
inline bool tensorInput(const S& id){return id=="VIII.2.1"||id=="VIII.2.2a"||id=="VIII.2.2c"||id=="VIII.2.2d"||id.starts_with("VIII.4.");}
inline bool degreeInput(const S& id){return id=="VIII.4.1"||id.starts_with("VIII.4.2");}
inline bool secondRank(const S& id){return id=="VIII.2.1"||id=="VIII.2.2a"||id=="VIII.2.2c"||id=="VIII.2.2d";}
inline bool integerBasis(const S& id){return id=="VIII.2.1"||id=="VIII.4.1"||id.starts_with("VIII.4.2");}
struct Inputs {
    int prime=2,rank=2,otherRank=1,degree=2,m=4,n=6;bool integral=false;
    bool operator==(const Inputs&)const=default;
    bool valid()const{return (prime==2||prime==3)&&rank>=1&&rank<=2&&otherRank>=1&&otherRank<=2&&degree>=1&&degree<=3&&m>=2&&m<=12&&n>=2&&n<=12;}
};
inline int powerInt(int p,int n){int r=1;while(n-- >0)r*=p;return r;}
inline S field(int p){return p==0?"\\mathbb{Z}":"\\mathbb{F}_{"+std::to_string(p)+"}";}
inline S rankName(int p,int r){return r?field(p)+"^{"+std::to_string(r)+"}":"0";}
inline S tuple(const Map& v){S s="(";for(size_t i=0;i<v.size();i++){if(i)s+=",";s+=std::to_string(v[i]);}return s+")";}
inline int module(Scene& s,int modulus,int rank,const S& label,float x,float y){return s.object(TensorAlgebra::freeModule(modulus,rank),label,x,y);}
inline int cyc(Scene& s,int modulus,int action,const S& label,float x,float y){
    Group g{Kind::Cyclic,modulus,1};g.structure=Structure::Module;g.form=Form::Module;g.scalars=action;g.alias="Cyclic module";g.tex=label;
    return s.object(std::move(g),label,x,y);
}
inline int ring(Scene& s,int modulus,float x,float y){
    Group g{Kind::Cyclic,modulus,1};g.structure=Structure::Ring;g.form=Form::Ring;g.tex="\\mathbb{Z}/"+std::to_string(modulus);
    return s.object(std::move(g),"\\mathbb{Z}/"+std::to_string(modulus),x,y);
}
inline int formal(Scene& s,int a,int b,const S& label,Relation rel=Relation::Map){return s.map(a,b,label,{},rel,Morph::Formal);}
inline int identity(Scene& s,int a,const S& label){Map v(s.w.objects.at(a).size());std::iota(v.begin(),v.end(),0);return s.map(a,a,label,std::move(v));}
inline int linearIdentity(Scene& s,int a,int b,const S& label){Map v(s.w.objects.at(a).size());std::iota(v.begin(),v.end(),0);return s.map(a,b,label,std::move(v),Relation::Map,Morph::Module);}
inline int tupleSet(Scene& s,const Map& factors,const S& label,float x,float y){
    std::vector<S> labels;int count=1;for(int a:factors)count*=s.w.objects.at(a).size();
    for(int i=0;i<count;i++){S t="(";int v=i;for(int a:factors){if(t!="(")t+=",";const auto& g=s.w.objects.at(a);t+=g.label(v%g.size());v/=g.size();}labels.push_back(t+")");}
    return s.carrier(label,std::move(labels),x,y);
}
inline void locate(Scene& s,int id,float x,float y,S label={}){if(!id||!s.w.objects.contains(id))return;s.w.objects.at(id).x=x;s.w.objects.at(id).y=y;if(!label.empty())s.nodes[id]=std::move(label);}
inline void labelDefault(Scene& s){
    for(auto& [id,g]:s.w.objects)if(!s.nodes.contains(id))s.nodes[id]=!g.tex.empty()?g.tex:g.type();
    for(auto& [id,f]:s.w.arrows)if(!s.edges.contains(id))s.edges[id]=f.relation==Relation::Projection?"\\pi":f.relation==Relation::Inclusion?"\\iota":"f_{"+std::to_string(id)+"}";
}
inline void layTensor(Scene& s,const TensorAlgebra::Result& t,const S& source,const S& target,float sx=.20f,float sy=.55f,float tx=.72f,float ty=.55f){
    locate(s,t.source,sx,sy,source);locate(s,t.object,tx,ty,target);
    if(t.tensor&&t.tensor!=t.object)locate(s,t.tensor,(sx+tx)*.5f,std::max(.09f,sy-.29f),"M^{\\otimes "+std::to_string(t.factors.size())+"}");
    if(t.arrow)s.edges[t.arrow]=t.projection?"\\bar\\tau":"\\tau";
    if(t.tensorArrow&&t.tensorArrow!=t.arrow)s.edges[t.tensorArrow]="\\tau";
    if(t.projection)s.edges[t.projection]="q";
}
inline bool finite(const Scene& s,const TensorAlgebra::Result& t){return t.exact&&t.source&&t.object&&t.arrow&&s.w.arrows.contains(t.arrow)&&!s.w.objects.at(t.source).abstract()&&!s.w.objects.at(t.object).abstract();}
inline Scene general(const S& id){
    Scene s;
    auto mod=[&](S label,float x,float y){return s.symbol(std::move(label),Form::Module,x,y,Structure::Module);};
    auto set=[&](S label,float x,float y){return s.symbol(std::move(label),Form::Set,x,y);};
    auto product=[&](S label,float x,float y){return s.symbol(std::move(label),Form::Product,x,y);};
    auto rr=[&](S label,float x,float y){return s.symbol(std::move(label),Form::Ring,x,y,Structure::Ring);};
    if(id=="VIII.2.1"||id=="VIII.4.1"){
        bool d=id=="VIII.4.1";int a=product(d?"M^d":"M\\times N",.15f,.5f),b=mod(d?"M^{\\otimes d}":"M\\otimes_R N",.52f,.18f),c=mod("P",.85f,.5f);
        int u=formal(s,a,b,"\\tau",Relation::Operation),f=formal(s,a,c,"b",Relation::Operation),h=formal(s,b,c,"\\bar b");
        s.pairs(u,{{d?"(m_1,\\ldots,m_d)":"(m,n)",d?"m_1\\otimes\\cdots\\otimes m_d":"m\\otimes n"}});
        int z=s.composite(u,h,"\\bar b\\tau");s.step({u,f},"Билинейность или мультилинейность задаётся на декартовых кортежах, не требует линейности по сумме модулей.");
        s.step({u,h},"Чистые тензоры порождают универсальный модуль.");
        s.compare(z,f,"Универсальное свойство требует единственного линейного продолжения и коммутативности.",false);
    }else if(id=="VIII.2.2a"||id=="VIII.3.2"){
        bool ext=id=="VIII.3.2";
        int a=set(ext?"\\mathrm{Hom}_S(S\\otimes_R M,N)":"\\mathrm{Hom}_R(M\\otimes_R N,P)",.16f,.45f),b=set(ext?"\\mathrm{Hom}_R(M,\\mathrm{Res}N)":"\\mathrm{Hom}_R(M,\\mathrm{Hom}_R(N,P))",.84f,.45f);
        int f=formal(s,a,b,ext?"f\\mapsto f(1\\otimes -)":"f\\mapsto(m\\mapsto f(m\\otimes-))"),g=formal(s,b,a,ext?"g\\mapsto(s\\otimes m\\mapsto sg(m))":"\\mathrm{uncurry}"),h=s.composite(f,g,"gf");
        s.step({f},"Переход к семейству линейных отображений по формуле.");s.step({g},"Обратный переход использует универсальное свойство тензорного произведения.");s.step({f,g,h},"Формулы задают взаимно обратные естественные преобразования; здесь схема общего случая.");
    }else if(id=="VIII.2.2b"||id=="VIII.2.4"){
        bool tor=id=="VIII.2.4";int a=mod(tor?"\\mathrm{Tor}_1^{\\mathbb{Z}}":"\\mathbb{Z}/m\\times\\mathbb{Z}/n",.12f,.5f),b=mod(tor?"\\mathbb{Z}/n":"(\\mathbb{Z}/m)\\otimes(\\mathbb{Z}/n)",.38f,.5f),c=mod(tor?"\\mathbb{Z}/n":"\\mathbb{Z}/\\gcd(m,n)",.66f,.5f);
        int f=formal(s,a,b,tor?"\\iota":"\\tau",tor?Relation::Inclusion:Relation::Operation),g=formal(s,b,c,tor?"m":"\\cong");
        int h=tor?formal(s,c,mod("\\mathrm{coker}(m)",.88f,.5f),"q",Relation::Projection):s.composite(f,g,"\\beta");
        if(tor){int z1=mod("\\mathbb{Z}",.38f,.17f),z2=mod("\\mathbb{Z}",.66f,.17f),z3=mod("\\mathbb{Z}/m",.90f,.17f);int k=formal(s,z1,z2,"m"),q=formal(s,z2,z3,"q");s.step({k,q},"Свободная резольвента циклической группы использует умножение на m в Z.");}
        else s.step({f},"Циклический объект описывается одним образующим и отношением.");
        s.step({g},tor?"Умножение на m получается после тензорирования свободной резольвенты.":"НОД аннулирует образующий тензор.");
        s.step({f,g,h},tor?"Ядро вычисляет первую гомологию, коядро нулевую.":"Универсальное свойство проверяет изоморфизм с циклическим фактором.");
    }else if(id=="VIII.2.3a"||id=="VIII.2.3b"){
        bool flat=id=="VIII.2.3b";std::array<int,3> a{},b{};
        for(int j=0;j<3;j++){S t=flat?(j==1?"\\mathbb{Z}/p^2":"\\mathbb{Z}/p"):(j==0?"A":j==1?"B":"C");a[j]=mod(t,.16f+.34f*j,.22f);b[j]=mod("("+t+")\\otimes_R N",.16f+.34f*j,.76f);}
        int f=formal(s,a[0],a[1],flat?"i":"f"),g=formal(s,a[1],a[2],"q"),u=formal(s,b[0],b[1],flat?"0":"f\\otimes1"),v=formal(s,b[1],b[2],"q\\otimes1"),z=formal(s,b[2],mod("0",.94f,.76f),"0");
        s.step({f,g},"Точная последовательность исходных модулей.");s.step({u,v},flat?"Тензорирование может уничтожить ненулевое вложение.":"Функтор тензорирования сохраняет коядро.");s.step({u,v,z},flat?"Контрпример показывает отсутствие плоскости.":"Правая точность нижней строки; левая здесь не утверждается.");
    }else if(id=="VIII.2.2c"||id=="VIII.2.2d"){
        bool sum=id=="VIII.2.2c";int a=mod(sum?"(M\\oplus N)\\otimes_R P":"(L\\otimes_R M)\\otimes_R N",.15f,.29f),b=mod(sum?"(M\\otimes_R P)\\oplus(N\\otimes_R P)":"L\\otimes_R(M\\otimes_R N)",.82f,.29f);
        int f=formal(s,a,b,"\\alpha"),g=formal(s,b,a,"\\beta"),h=s.composite(f,g,"\\beta\\alpha");
        if(!sum){int r=mod("R\\otimes_R M",.15f,.78f),m=mod("M",.82f,.78f);int u=formal(s,r,m,"r\\otimes m\\mapsto rm");s.step({u},"Единица скаляров даёт канонический изоморфизм.");}
        else s.step({f},"Распределение тензора по слагаемым.");
        s.step({g},"Обратная формула на чистых тензорах.");s.step({f,g,h},"Композиции тождественны на образующих; проверяется общим универсальным свойством.");
    }else if(id=="VIII.3.1"){
        int a=product("M\\times A\\times N",.15f,.5f),b=product("M\\times N",.52f,.18f),c=product("M\\times N",.52f,.82f),d=mod("M\\otimes_A N",.84f,.5f);
        int l=formal(s,a,b,"(m,a,n)\\mapsto(ma,n)",Relation::Operation),r=formal(s,a,c,"(m,a,n)\\mapsto(m,an)",Relation::Operation),u=formal(s,b,d,"\\tau"),v=formal(s,c,d,"\\tau");
        int f=s.composite(l,u,"\\tau_l"),g=s.composite(r,v,"\\tau_r");
        s.step({l,r},"Правое и левое действия переносят скаляр между аргументами.");s.compare(f,g,"Условие сбалансированности: два композита совпадают.",false);s.step({u,v},"Фактор представляет сбалансированные биаддитивные отображения.");
    }else if(id=="VIII.3.3a"||id=="VIII.3.3b"){
        bool trans=id=="VIII.3.3b";int r=rr("R",.15f,.18f),a=rr("S",.52f,.18f),b=rr(trans?"T":"S",.85f,.18f);
        int f=formal(s,r,a,"\\rho"),g=formal(s,a,b,trans?"\\sigma":"1_S");
        int m=mod("M",.15f,.72f),n=mod("S\\otimes_R M",.52f,.72f),t=mod(trans?"T\\otimes_S(S\\otimes_R M)":"\\mathrm{Res}(S\\otimes_R M)",.85f,.72f);
        int u=formal(s,m,n,"m\\mapsto1\\otimes m"),v=formal(s,n,t,trans?"1\\otimes -":"\\mathrm{Res}");
        s.step({f,g},"Гомоморфизмы колец определяют соответствующие действия скаляров.");s.step({u},"Расширение скаляров строится с помощью бимодуля.");
        if(trans){int d=mod("T\\otimes_R M",.52f,.94f);int k=formal(s,t,d,"\\alpha"),h=formal(s,m,d,"m\\mapsto1\\otimes m");s.step({k,h},"Повторное расширение канонически изоморфно однократному.");}else s.step({u,v},"Единица сопряжения получается из чистых тензоров.");
    }else if(id=="VIII.4.2a"||id=="VIII.4.2b"){
        bool ext=id=="VIII.4.2b";int a=product("M^d",.10f,.5f),b=mod("M^{\\otimes d}",.41f,.25f),c=mod(ext?"\\Lambda^d M":"\\mathrm{Sym}^d M",.77f,.5f),d=mod("P",.42f,.80f);
        int f=formal(s,a,b,"\\tau",Relation::Operation),q=formal(s,b,c,"q",Relation::Projection),h=formal(s,c,d,"\\bar b"),g=formal(s,a,d,"b");
        int j=s.composite(f,q,ext?"\\wedge":"\\odot"),k=s.composite(j,h,"\\bar b\\tau");
        s.step({f,q},ext?"Фактор уничтожает все чистые тензоры с совпавшими аргументами.":"Фактор идентифицирует перестановки чистых тензоров.");s.step({j,g},"Получается универсальное отображение требуемого типа.");s.compare(k,g,"Линейное продолжение факторизует исходное мультилинейное отображение.",false);
    }else if(id=="VIII.4.2c"){
        int a=mod("M=R^r",.25f,.16f),src=product("M^d",.75f,.16f),b=mod("M^{\\otimes d}",.48f,.43f),c=mod("\\mathrm{Sym}^d M",.20f,.75f),d=mod("\\Lambda^d M",.76f,.75f);
        formal(s,src,a,"\\pi_1",Relation::Projection);int tau=formal(s,src,b,"\\tau",Relation::Operation),f=formal(s,b,c,"q_S",Relation::Projection),g=formal(s,b,d,"q_\\Lambda",Relation::Projection);
        s.step({tau},"Упорядоченные слова дают r^d базисных элементов тензорной степени.");s.step({f},"Неубывающие слова индексируют симметрическую степень.");s.step({g},"Строго возрастающие слова индексируют внешнюю степень; при d>r она нулевая.");
    }else{
        bool graded=id=="VIII.4.3";int a=mod(graded?"A^a":"T^a(M)",.15f,.18f),b=mod(graded?"A^b":"T^b(M)",.80f,.18f),p=product(graded?"A^a\\times A^b":"T^a(M)\\times T^b(M)",.24f,.55f),c=mod(graded?"A^{a+b}":"T^{a+b}(M)",.72f,.55f),d=mod(graded?"\\bigoplus_{j\\geq0}A^j":"T_R(M)",.72f,.85f);
        formal(s,p,a,"\\pi_1",Relation::Projection);formal(s,p,b,"\\pi_2",Relation::Projection);int f=formal(s,p,c,"\\mu",Relation::Operation),g=formal(s,c,d,"\\iota",Relation::Inclusion);s.step({f},graded?"Градуированное умножение переводит степени a,b в a+b.":"Нулевая степень тензорной алгебры — скаляры R.");s.step({f},"Формулы произведения задаются на однородных элементах.");s.step({f,g},"Прямая сумма компонент — полный градуированный объект, не конечная таблица.");
    }
    labelDefault(s);return s;
}
inline Scene pureExample(const S& id,const Inputs& p){
    Scene s;bool binary=id=="VIII.2.1";int q=p.integral?0:p.prime;
    int m=module(s,q,p.rank,"M="+rankName(q,p.rank),.12f,.15f),n=binary?module(s,q,p.otherRank,"N="+rankName(q,p.otherRank),.47f,.15f):m;
    auto t=binary?TensorAlgebra::product(s.w,{m,n}):TensorAlgebra::power(s.w,m,p.degree,PowerKind::Tensor);
    layTensor(s,t,binary?"M\\times N":"M^{"+std::to_string(p.degree)+"}",binary?"M\\otimes_R N":"M^{\\otimes "+std::to_string(p.degree)+"}",.18f,.61f,.54f,.61f);
    S desc="Базис имеет "+std::to_string(t.basis.rank())+" упорядоченных слов; чистый тензор вычисляется как произведение координат.";
    if(finite(s,t)){
        int target=module(s,q,1,field(q),.86f,.61f);auto sizes=Categorical::sizes(s.w,t.factors);
        int b=s.table(t.source,target,"b",[&](int i){auto digits=Categorical::decodeTuple(i,sizes);int v=1;for(int j:digits)v=v*(j%q)%q;return v;},Relation::Operation);
        auto h=TensorAlgebra::factor(s.w,t,b,target);if(!h)throw std::logic_error("Coordinate multilinear map must factor");s.edges[*h]="\\bar b";
        int c=s.composite(t.arrow,*h,"\\bar b\\tau");s.step({t.arrow,b},desc);s.step({t.arrow,*h},"Линейное продолжение на базисных словах задаёт значение b до всех кортежей.");s.compare(c,b,"Сравниваем непосредственно заданную координатную мультилинейную функцию с композитом на всех кортежах.",true);
    }else{
        std::vector<Map> inputs;for(int r:t.basis.ranks){Map v(r,0);if(r)v[0]=1;if(r>1)v[1]=q?1:-1;inputs.push_back(v);}
        S witness="Координаты типичного образа: ";if(auto v=TensorAlgebra::pure(t.basis,inputs))witness+=tuple(*v);else witness+="общая формула";
        s.step({t.arrow},desc);s.step({t.arrow},witness+". Координаты вычислены по базису; полный носитель не материализован.");s.step({t.arrow},"Общее универсальное свойство линейного продолжения относится ко всем модулям, а не только к этому свободному образцу.");
    }labelDefault(s);return s;
}
inline Scene cyclicExample(const S& id,const Inputs& p){
    Scene s;int g=std::gcd(p.m,p.n),l=std::lcm(p.m,p.n);
    S zm="\\mathbb{Z}/"+std::to_string(p.m),zn="\\mathbb{Z}/"+std::to_string(p.n),zg="\\mathbb{Z}/"+std::to_string(g);
    if(id=="VIII.2.2b"){
        int a=cyc(s,p.m,l,zm,.15f,.15f),b=cyc(s,p.n,l,zn,.54f,.15f),src=tupleSet(s,{a,b},zm+"\\times "+zn,.15f,.58f);
        s.table(src,a,"\\pi_1",[&](int i){return i%p.m;},Relation::Projection);s.table(src,b,"\\pi_2",[&](int i){return i/p.m;},Relation::Projection);
        int t=cyc(s,g,l,zm+"\\otimes "+zn,.52f,.58f),out=cyc(s,g,l,zg,.86f,.58f);
        int f=s.table(src,t,"\\tau",[&](int i){return (i%p.m)*(i/p.m)%g;},Relation::Operation),h=linearIdentity(s,t,out,"\\theta"),direct=s.table(src,out,"b",[&](int i){return (i%p.m)*(i/p.m)%g;},Relation::Operation),c=s.composite(f,h,"\\theta\\tau");
        s.step({f},"Тензор циклических модулей порождён одним образом 1⊗1; действия Z факторизуются по НОК.");s.step({h},"НОД равен "+std::to_string(g)+": это порядок циклического тензора в примере.");s.compare(c,direct,"Две таблицы произведения остатков совпадают на всех парах. Изоморфизм следует из порождения и отношений.",true);
    }else{
        int a=cyc(s,p.n,p.n,zn,.31f,.50f),b=cyc(s,p.n,p.n,zn,.65f,.50f),k=cyc(s,g,p.n,"\\mathrm{Tor}_1="+zg,.08f,.50f),c=cyc(s,g,p.n,"\\mathrm{coker}="+zg,.89f,.50f);
        int f=s.table(a,b,std::to_string(p.m),[&](int x){return p.m*x%p.n;},Relation::Map,Morph::Module),i=s.table(k,a,"\\iota",[&](int x){return x*(p.n/g);},Relation::Inclusion,Morph::Module),q=s.table(b,c,"q",[&](int x){return x%g;},Relation::Projection,Morph::Module),zero=s.table(k,b,"0",[](int){return 0;},Relation::Map,Morph::Module),h=s.composite(i,f,"m\\iota");
        int z1=module(s,0,1,"\\mathbb{Z}",.31f,.16f),z2=module(s,0,1,"\\mathbb{Z}",.65f,.16f),resolution=TensorAlgebra::linearFromBasis(s.w,z1,z2,{{p.m}});s.edges[resolution]=std::to_string(p.m);
        int quotient=cyc(s,p.m,p.m,zm,.89f,.16f),augment=s.w.byRule(z2,quotient,Morph::Function,{},{ "x\\mapsto[x]_m" });s.edges[augment]="q";
        s.step({resolution,augment,f},"Свободная резольвента Z --m→ Z после тензорирования с "+std::to_string(p.n)+"-элементным циклическим модулем даёт нижний эндоморфизм.");s.step({f,q},"Коядро и ядро имеют "+std::to_string(g)+" элементов, НОД выбранных m,n.");s.compare(h,zero,"Включение ядра затем умножение на m даёт ноль на всех его элементах. Ядро равно Tor₁, а не весь тензор.",true);
    }return s;
}
inline Scene adjunctionExample(bool extension,const Inputs& p){
    Scene s;int q=p.prime,rows=extension?1:p.rank,cols=extension?1:p.otherRank,dimension=rows*cols,count=powerInt(q,dimension);std::vector<S> left,right;
    for(int i=0;i<count;i++){auto v=TensorAlgebra::decode(i,q,dimension);left.push_back("a="+tuple(v));right.push_back((extension?"g(1)=":"(g_i)=")+tuple(v));}
    int a=s.carrier(extension?"\\mathrm{Hom}_S(S\\otimes_R R,S)":"\\mathrm{Hom}_R(M\\otimes_R N,R)",std::move(left),.16f,.45f),b=s.carrier(extension?"\\mathrm{Hom}_R(R,\\mathrm{Res}S)":"\\mathrm{Hom}_R(M,\\mathrm{Hom}_R(N,R))",std::move(right),.84f,.45f);
    int f=s.table(a,b,extension?"f\\mapsto f(1)":"\\mathrm{curry}",[&](int i){auto v=TensorAlgebra::decode(i,q,dimension);Map out(dimension);for(int a=0;a<rows;a++)for(int b=0;b<cols;b++)out[b*rows+a]=v[a*cols+b];return TensorAlgebra::encode(out,q);});
    int h=s.table(b,a,extension?"s\\otimes r\\mapsto sr g(1)":"\\mathrm{uncurry}",[&](int i){auto v=TensorAlgebra::decode(i,q,dimension);Map out(dimension);for(int a=0;a<rows;a++)for(int b=0;b<cols;b++)out[a*cols+b]=v[b*rows+a];return TensorAlgebra::encode(out,q);});
    int c=s.composite(f,h,"\\mathrm{uncurry}\\circ\\mathrm{curry}"),j=identity(s,a,"1");
    s.step({f},extension?"Пример R=Z/p², S=Z/p, M=R, N=S. Морфизмы задаются образом единицы.":"Пример над F_p. Линейные морфизмы на свободном тензоре задаются матрицей коэффициентов.");s.step({h},"Обратная формула перегруппировывает те же коэффициенты: "+std::to_string(count)+" возможных линейных отображений.");s.compare(c,j,"Композит двух действительных таблиц равен тождественному отображению на всём выбранном Hom-множестве.",true);return s;
}
inline Scene exactExample(bool nonflat,const Inputs& p){
    Scene s;int q=p.prime,r=q*q;
    int a=cyc(s,nonflat?q:r,r,nonflat?"\\mathbb{Z}/p":"R",.14f,.22f),b=cyc(s,r,r,"R=\\mathbb{Z}/p^2",.50f,.22f),c=cyc(s,q,r,"\\mathbb{Z}/p",.84f,.22f);
    int A=cyc(s,q,r,"A\\otimes N",.14f,.75f),B=cyc(s,q,r,"B\\otimes N",.50f,.75f),C=cyc(s,q,r,"C\\otimes N",.84f,.75f);
    int f=s.table(a,b,"p",[&](int x){return q*x%r;},nonflat?Relation::Inclusion:Relation::Map,Morph::Module),h=s.table(b,c,"\\pi",[&](int x){return x%q;},Relation::Projection,Morph::Module),F=s.table(A,B,"0",[](int){return 0;},Relation::Map,Morph::Module),H=s.table(B,C,"1",[](int i){return i;},Relation::Map,Morph::Module);
    int a1=s.table(a,A,"-\\otimes1",[&](int x){return x%q;},Relation::Map,Morph::Module),b1=s.table(b,B,"-\\otimes1",[&](int x){return x%q;},Relation::Map,Morph::Module),c1=s.table(c,C,"-\\otimes1",[&](int x){return x%q;},Relation::Map,Morph::Module);
    int l=s.composite(f,b1,"p\\otimes1"),k=s.composite(a1,F,"(p\\otimes1)\\tau"),u=s.composite(h,c1,"\\pi\\otimes1"),v=s.composite(b1,H,"(\\pi\\otimes1)\\tau");
    s.step({f,h},nonflat?"Вложение x↦px в Z/p² инъективно; все модули аннулируются p², так что тензор над Z совпадает с тензором над Z/p².":"Верхняя строка точна в среднем и правом членах: образ умножения на p равен ядру проекции.");s.compare(l,k,nonflat?"После тензорирования вложение стало нулевым; квадрат коммутирует на всех исходных классах.":"Умножение на p становится нулём после тензорирования с Z/p; квадрат коммутирует.",true);s.compare(u,v,nonflat?"Нижняя строка остаётся точною справа, но слева ненулевой объект уходит в ноль.":"Правая проекция становится тождественной и нижняя строка точна справа.",true);return s;
}
inline Scene distributeExample(bool sum,const Inputs& p){
    Scene s;int q=p.prime;
    if(sum){int r=p.rank+p.otherRank,a=module(s,q,r,"M\\oplus N",.18f,.16f),b=module(s,q,1,"P="+field(q),.54f,.16f);auto t=TensorAlgebra::product(s.w,{a,b});layTensor(s,t,"(M\\oplus N)\\times P","(M\\oplus N)\\otimes_R P",.13f,.64f,.48f,.64f);
        int target=module(s,q,r,"(M\\otimes_R P)\\oplus(N\\otimes_R P)",.85f,.64f),f=linearIdentity(s,t.object,target,"\\alpha"),h=linearIdentity(s,target,t.object,"\\beta"),c=s.composite(f,h,"\\beta\\alpha"),z=identity(s,t.object,"1");
        s.step({t.arrow,f},"P имеет ранг 1. Координаты M и N образуют два блока выбранного базиса.");s.step({h},"Обратный морфизм соединяет два блока координат.");s.compare(c,z,"Два линейных морфизма взаимно обратны на конечном свободном модуле.",true);
    }else{
        int R=module(s,q,1,"R",.13f,.13f),m=module(s,q,p.rank,"M",.49f,.13f),n=module(s,q,p.otherRank,"N",.85f,.13f);auto unit=TensorAlgebra::product(s.w,{R,m});
        layTensor(s,unit,"R\\times M","R\\otimes_R M",.15f,.40f,.48f,.40f);int iso=linearIdentity(s,unit.object,m,"r\\otimes m\\mapsto rm");linearIdentity(s,m,unit.object,"m\\mapsto1\\otimes m");
        auto t=TensorAlgebra::product(s.w,{R,m,n});layTensor(s,t,"R\\times M\\times N","(R\\otimes_R M)\\otimes_R N",.15f,.78f,.48f,.78f);
        int target=module(s,q,p.rank*p.otherRank,"R\\otimes_R(M\\otimes_R N)",.85f,.78f),f=linearIdentity(s,t.object,target,"\\alpha"),h=linearIdentity(s,target,t.object,"\\beta"),c=s.composite(f,h,"\\beta\\alpha"),z=identity(s,t.object,"1");
        s.step({unit.arrow,iso},"Базис R имеет единственный элемент 1; R⊗M и M имеют одинаковые координаты.");s.step({t.arrow,f},"Трёхлинейный образ задаёт координаты обоих способов расстановки скобок.");s.compare(c,z,"Обратная расстановка скобок возвращает каждый элемент конечного модуля.",true);
    }labelDefault(s);return s;
}
inline Scene balancedExample(){
    Scene s;int u=module(s,2,2,"M=\\mathbb{F}_2^{1\\times2}",.12f,.17f);
    Group A=TensorAlgebra::freeModule(2,4);A.structure=Structure::Ring;A.form=Form::Ring;A.scalars=0;A.ringUnit=9;A.alias="2x2 matrices over F2";A.tex="M_2(\\mathbb{F}_2)";
    auto mul=[](int x,int y){int out=0;for(int i=0;i<2;i++)for(int j=0;j<2;j++){int z=0;for(int k=0;k<2;k++)z^=((x>>(2*i+k))&1)*((y>>(2*k+j))&1);out|=z<<(2*i+j);}return out;};
    for(int i=0;i<16;i++)for(int j=0;j<16;j++)A.ringProducts.push_back(mul(i,j));
    int a=s.object(A,A.tex,.49f,.17f),v=module(s,2,2,"N=\\mathbb{F}_2^{2\\times1}",.84f,.17f),src=tupleSet(s,{u,a,v},"M\\times A\\times N",.12f,.58f),pair=tupleSet(s,{u,v},"M\\times N",.50f,.58f),out=module(s,2,1,"\\mathbb{F}_2",.86f,.58f);
    auto row=[](int u,int a){int r=0;for(int j=0;j<2;j++){int z=0;for(int i=0;i<2;i++)z^=((u>>i)&1)*((a>>(2*i+j))&1);r|=z<<j;}return r;};
    auto col=[](int a,int v){int r=0;for(int i=0;i<2;i++){int z=0;for(int j=0;j<2;j++)z^=((a>>(2*i+j))&1)*((v>>j)&1);r|=z<<i;}return r;};
    auto dot=[](int u,int v){return ((u&1)*(v&1))^(((u>>1)&1)*((v>>1)&1));};
    int left=s.table(src,pair,"(uA,v)",[&](int i){return row(i%4,(i/4)%16)+4*(i/64);},Relation::Operation),right=s.table(src,pair,"(u,Av)",[&](int i){return i%4+4*col((i/4)%16,i/64);},Relation::Operation),b=s.table(pair,out,"b(u,v)=uv",[&](int i){return dot(i%4,i/4);},Relation::Operation),f=s.composite(left,b,"b_l"),g=s.composite(right,b,"b_r");
    s.step({b},"Некоммутативное кольцо M₂(F₂): строки и столбцы спариваются скалярным произведением. Сначала показаны 16 пар; оба матричных действия и все 256 троек остаются в диаграмме.");s.compare(f,g,"На всех 256 тройках проверяется равенство (uA)v=u(Av).",true);s.step({b},"Сбалансированное скалярное произведение индуцирует отображение M⊗_A N→F₂. В примере явно закодированы действия; общего универсального сертификата нет.");return s;
}
inline Scene scalarsExample(bool trans,const Inputs& p){
    Scene s;int q=p.prime,R=trans?q*q*q:q*q,S1=trans?q*q:q,T=q;
    int r=ring(s,R,.13f,.18f),a=ring(s,S1,.50f,.18f),b=ring(s,T,.86f,.18f);
    int f=s.table(r,a,"\\rho",[&](int i){return i%S1;},Relation::Map,Morph::Ring),g=s.table(a,b,trans?"\\sigma":"1",[&](int i){return i%T;},Relation::Map,Morph::Ring);
    int m=cyc(s,R,R,"M=R",.13f,.72f),n=cyc(s,S1,R,"\\mathrm{Res}(S\\otimes_R R)",.50f,.72f),t=cyc(s,T,R,trans?"\\mathrm{Res}(T\\otimes_S S)":"\\mathrm{Res}S",.86f,.72f);
    int u=s.table(m,n,"m\\mapsto1\\otimes m",[&](int i){return i%S1;},Relation::Map,Morph::Module),v=s.table(n,t,trans?"1\\otimes -":"1",[&](int i){return i%T;},Relation::Map,Morph::Module),h=s.composite(u,v,"\\eta"),k=s.table(m,t,"m\\mapsto[m]_T",[&](int i){return i%T;},Relation::Map,Morph::Module);
    s.step({f,g},"Гомоморфизмы колец — проекции остатков. Действия ограниченных модулей вычисляются через общий исходный R.");s.step({u},"Расширение скаляров свободного модуля ранга 1 изоморфно новому кольцу как модулю над собой. Нижние объекты изображены с ограниченными действиями.");s.compare(h,k,trans?"Два последовательных расширения и прямое расширение совпадают на образе каждого исходного элемента.":"Единица сопряжения m↦1⊗m в данном примере есть проекция остатков.",true);return s;
}
inline int swapFirst(Scene& s,const TensorAlgebra::Result& t){auto sizes=Categorical::sizes(s.w,t.factors);return s.table(t.source,t.source,"\\sigma_{12}",[&](int k){auto v=Categorical::decodeTuple(k,sizes);std::swap(v[0],v[1]);return Categorical::encodeTuple(v,sizes);});}
inline Scene quotientExample(const S& id,const Inputs& p){
    Scene s;bool ext=id=="VIII.4.2b";int q=p.integral?0:p.prime,m=module(s,q,p.rank,"M="+rankName(q,p.rank),.12f,.14f);auto kind=ext?PowerKind::Exterior:PowerKind::Symmetric;auto t=TensorAlgebra::power(s.w,m,p.degree,kind);
    layTensor(s,t,"M^{"+std::to_string(p.degree)+"}",ext?"\\Lambda^{"+std::to_string(p.degree)+"} M":"\\mathrm{Sym}^{"+std::to_string(p.degree)+"}M",.15f,.62f,.80f,.62f);
    S count="Базис фактора содержит "+std::to_string(t.basis.rank())+" слов.";
    s.step({t.tensorArrow,t.projection},ext?"Проекция убирает чистые тензоры с совпавшими аргументами; знак учитывается даже при характеристике два.":"Проекция сортирует базисные слова и суммирует коэффициенты одинаковых классов.");
    if(finite(s,t)&&p.degree>=2){int sw=swapFirst(s,t),g=s.composite(sw,t.arrow,"\\tau\\sigma");
        if(ext){
            int neg=s.table(t.object,t.object,"-1",[&](int i){auto v=TensorAlgebra::decode(i,q,t.basis.rank());for(auto& x:v)x=(q-x)%q;return TensorAlgebra::encode(v,q);},Relation::Map,Morph::Module),h=s.composite(t.arrow,neg,"-\\tau");s.compare(g,h,"Перестановка первых двух аргументов меняет знак, на всех кортежах.",true);
            Map factors(p.degree-1,m);int diag=tupleSet(s,factors,"M^{"+std::to_string(p.degree-1)+"}",.15f,.87f);auto sizes=Categorical::sizes(s.w,t.factors),ds=Categorical::sizes(s.w,factors);
            int i=s.table(diag,t.source,"\\Delta_{12}",[&](int k){auto v=Categorical::decodeTuple(k,ds);v.insert(v.begin(),v.front());return Categorical::encodeTuple(v,sizes);}),f=s.composite(i,t.arrow,"\\wedge\\Delta"),z=s.table(diag,t.object,"0",[](int){return 0;});s.compare(f,z,count+" Повторённый первый аргумент всегда даёт ноль.",true);
        }else{s.compare(t.arrow,g,"Перестановка первых двух аргументов не меняет ни одного значения конечной таблицы.",true);s.step({t.arrow,t.projection},count+" Неубывающие слова индексируют коэффициенты; общий универсальный результат не следует из одной таблицы.");}
    }else{s.step({t.arrow,t.projection},ext?"Альтернирование сильнее кососимметрии в характеристике два.":"Симметрическое произведение не зависит от порядка сомножителей.");s.step({t.arrow},count+" Полный конечный носитель не нужен для подсчёта базисных слов; в общем случае это схема.");}
    labelDefault(s);return s;
}
inline TensorAlgebra::Result sharedQuotient(Scene& s,const TensorAlgebra::Result& t,int m,PowerKind kind,const S& label,float x,float y){
    auto r=t;r.basis=TensorAlgebra::basis(t.basis.modulus,t.basis.ranks,kind);r.object=s.object(TensorAlgebra::resultModule(r.basis,s.w.objects.at(m),label),label,x,y);
    r.projection=TensorAlgebra::quotientArrow(s.w,t.object,r.object,t.basis,r.basis);
    if(!s.w.arrows.at(t.arrow).image.empty()&&!s.w.arrows.at(r.projection).image.empty())r.arrow=s.w.combine(t.arrow,r.projection);
    else r.arrow=TensorAlgebra::pureArrow(s.w,t.source,r.object,t.factors,r.basis);
    r.exact=r.basis.supported&&r.basis.modulus>=2&&!s.w.objects.at(r.source).abstract()&&!s.w.objects.at(r.object).abstract()&&!s.w.arrows.at(r.arrow).image.empty();if(r.exact&&!TensorAlgebra::canonicalFinite(s.w,r))throw std::logic_error("Invalid shared tensor quotient");
    s.edges[r.projection]=kind==PowerKind::Symmetric?"q_S":"q_\\Lambda";s.edges[r.arrow]=kind==PowerKind::Symmetric?"\\odot":"\\wedge";return r;
}
inline Scene ranksExample(const Inputs& p){
    Scene s;int q=p.integral?0:p.prime,m=module(s,q,p.rank,"M="+rankName(q,p.rank),.14f,.15f);auto t=TensorAlgebra::power(s.w,m,p.degree,PowerKind::Tensor);
    layTensor(s,t,"M^{"+std::to_string(p.degree)+"}","M^{\\otimes "+std::to_string(p.degree)+"}",.14f,.63f,.50f,.43f);
    auto sym=sharedQuotient(s,t,m,PowerKind::Symmetric,"\\mathrm{Sym}^{"+std::to_string(p.degree)+"}M",.84f,.22f),ext=sharedQuotient(s,t,m,PowerKind::Exterior,"\\Lambda^{"+std::to_string(p.degree)+"} M",.84f,.73f);
    s.step({t.arrow},"Упорядоченных слов: "+std::to_string(t.basis.rank())+".");s.step({sym.projection,sym.arrow},"Неубывающих слов: "+std::to_string(sym.basis.rank())+". Это фактор того же самого тензорного модуля.");s.step({ext.projection,ext.arrow},"Строго возрастающих слов: "+std::to_string(ext.basis.rank())+". При степени больше ранга внешний модуль нулевой.");labelDefault(s);return s;
}
inline Scene gradedExample(bool tensor,const Inputs& p){
    Scene s;int q=p.prime,r=p.rank,m=module(s,q,r,"M=T^1",.49f,.14f);
    if(tensor){int R=module(s,q,1,"T^0=R",.12f,.14f);auto t=TensorAlgebra::power(s.w,m,2,PowerKind::Tensor);layTensor(s,t,"T^1\\times T^1","T^2",.48f,.50f,.82f,.75f);
        int src=tupleSet(s,{R,m},"T^0\\times T^1",.12f,.50f),f=s.table(src,m,"\\mu_{0,1}",[&](int i){auto v=TensorAlgebra::decode(i/q,q,r);for(int& x:v)x=x*(i%q)%q;return TensorAlgebra::encode(v,q);},Relation::Operation);
        s.step({f},"Нулевая степень T⁰ равна R; произведение T⁰×T¹→T¹ есть действие скаляров.");s.step({t.arrow},"Степень 1 умножается на степень 1 в степень 2; вычислена таблица чистых тензоров.");s.step({f,t.arrow},"Показана только малая часть градуированной алгебры T⁰,T¹,T², не вся бесконечная прямая сумма.");
    }else{
        auto t=TensorAlgebra::power(s.w,m,2,PowerKind::Tensor);locate(s,m,.14f,.14f);layTensor(s,t,"M\\times M","M^{\\otimes 2}",.14f,.63f,.50f,.43f);
        auto sym=sharedQuotient(s,t,m,PowerKind::Symmetric,"\\mathrm{Sym}^2 M",.84f,.22f),ext=sharedQuotient(s,t,m,PowerKind::Exterior,"\\Lambda^2 M",.84f,.73f);
        int sw=swapFirst(s,sym),g=s.composite(sw,sym.arrow,"\\odot\\sigma");s.compare(sym.arrow,g,"Симметрическое умножение степени 1 с 1 коммутативно на всех парах.",true);
        int i=s.table(m,ext.source,"\\Delta",[&](int k){int n=s.w.objects.at(m).size();return k+n*k;}),h=s.composite(i,ext.arrow,"\\wedge\\Delta"),z=s.table(m,ext.object,"0",[](int){return 0;});s.compare(h,z,"Квадрат элемента первой степени равен нулю во внешней алгебре, в том числе над F₂.",true);s.step({sym.arrow,ext.arrow},"Пример степеней 1+1=2. Полное правило градуированной коммутативности относится ко всем степеням.");
    }labelDefault(s);return s;
}
inline std::optional<Scene> build(const S& id,bool example,const Inputs& p={}){
    if(!supported(id)||!p.valid())return {};
    if(!example)return general(id);Scene s;
    if(id=="VIII.2.1"||id=="VIII.4.1")s=pureExample(id,p);else if(cyclic(id))s=cyclicExample(id,p);
    else if(id=="VIII.2.2a"||id=="VIII.3.2")s=adjunctionExample(id=="VIII.3.2",p);
    else if(id=="VIII.2.3a"||id=="VIII.2.3b")s=exactExample(id=="VIII.2.3b",p);
    else if(id=="VIII.2.2c"||id=="VIII.2.2d")s=distributeExample(id=="VIII.2.2c",p);
    else if(id=="VIII.3.1")s=balancedExample();else if(id=="VIII.3.3a"||id=="VIII.3.3b")s=scalarsExample(id=="VIII.3.3b",p);
    else if(id=="VIII.4.2a"||id=="VIII.4.2b")s=quotientExample(id,p);else if(id=="VIII.4.2c")s=ranksExample(p);else s=gradedExample(id=="VIII.4.4",p);
    labelDefault(s);return s;
}
}
