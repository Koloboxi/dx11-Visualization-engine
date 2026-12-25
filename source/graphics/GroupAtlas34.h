#pragma once
#include "AtlasSemantics.h"
#include "GroupTheory.h"

namespace GroupAtlas34 {
using namespace AtlasSemantics;
using Scene=AtlasSemantics::Scene;
namespace GT=GroupTheory;
inline const std::array<S,10> ids{"IV.3.1","IV.3.2","IV.3.3a","IV.3.3b","IV.4.1","IV.4.2","IV.4.3","IV.4.4a","IV.4.4b","IV.4.4c"};
inline bool supported(const S& id){return std::find(ids.begin(),ids.end(),id)!=ids.end();}
struct Inputs{int choice=0;bool operator==(const Inputs&)const=default;bool valid()const{return choice>=0&&choice<=3;}};
inline std::vector<S> optionLabels(const S& id){
    if(id=="IV.3.1")return {"C6","C12","C30"};
    if(id=="IV.3.2")return {"C12: C6 and C4","C18: C9 and C6","C20: C10 and C4"};
    if(id=="IV.3.3a")return {"S3","D4","S4"};
    if(id=="IV.3.3b")return {"S3","S4","A5"};
    if(id=="IV.4.1")return {"(123) in S3","(1234) in S4","(12)(345) in S5"};
    if(id=="IV.4.2"||id=="IV.4.3")return {"S3","S4","S5"};
    if(id=="IV.4.4a")return {"3-cycles in A4","5-cycles in A5","3-cycles in A5"};
    if(id=="IV.4.4b")return {"A5","A4 (contrast)","A3 (small simple exception)"};
    return {"S3","S4","S5","S2"};
}
inline S nat(int n){return std::to_string(n);}
inline S cyclic(int n){return n==1?"1":"C_{"+nat(n)+"}";}
inline int group(Scene& s,Group g,S label,float x,float y){g.tex=label;g.form=Form::Group;return s.object(std::move(g),std::move(label),x,y);}
inline int groupSymbol(Scene& s,S name,float x,float y){return s.symbol(std::move(name),Form::Group,x,y,Structure::Group);}
inline int formMap(Scene& s,int a,int b,S name,Relation relation=Relation::Map){return s.map(a,b,std::move(name),{},relation,Morph::Formal);}
inline int ident(Scene& s,int id,S label, Morph m=Morph::Function){Map a(s.w.objects.at(id).size());std::iota(a.begin(),a.end(),0);return s.map(id,id,std::move(label),std::move(a),Relation::Map,m);}
inline Map all(const Group& g){Map v(g.size());std::iota(v.begin(),v.end(),0);return v;}
inline Map subgroupIndices(int n,int order){Map v;for(int x=0;x<n;x+=n/order)v.push_back(x);return v;}
inline Map indices(const Map& outer,const Map& inner){Map v;for(int x:inner){auto it=std::find(outer.begin(),outer.end(),x);if(it==outer.end())throw std::logic_error("Not a subgroup inclusion");v.push_back(int(it-outer.begin()));}return v;}
inline std::vector<S> pairLabels(const Group& g){std::vector<S> v;for(int a=0;a<g.size();++a)for(int b=0;b<g.size();++b)v.push_back("("+g.label(a)+","+g.label(b)+")");return v;}
inline bool abelian(const Group& g){for(int a=0;a<g.size();++a)for(int b=0;b<g.size();++b)if(g.mul(a,b)!=g.mul(b,a))return false;return true;}
inline int classSet(Scene& s,const std::vector<Map>& classes,const S& name,float x,float y){std::vector<S> labels;for(int i=0;i<int(classes.size());++i)labels.push_back("K_{"+nat(i)+"}");return s.carrier(name,std::move(labels),x,y);}
inline Map classMap(int n,const std::vector<Map>& classes){Map result(n,-1);for(int i=0;i<int(classes.size());++i)for(int x:classes[i])result.at(x)=i;return result;}
inline S typeName(const Map& type){S label="(";for(int i=0;i<int(type.size());++i){if(i)label+=",";label+=nat(type[i]);}return label+")";}
inline int groupIdentityIndex(const std::vector<Map>& elems,const Map& p){auto i=std::lower_bound(elems.begin(),elems.end(),p);if(i==elems.end()||*i!=p)throw std::logic_error("Permutation index");return int(i-elems.begin());}

// The two chains use real group objects with inclusion and quotient maps. Index
// maps comparing cyclic prime factors are actual finite maps, not a purported
// machine proof of the Jordan–Hölder/Schreier theorems for arbitrary groups.
struct Chain {Map inclusions,projections,factors;std::vector<Map> orderFactors;};
inline Chain addChain(Scene& s,const Group& ambient,int root,const std::vector<Map>& groups,bool left,bool quotientNodes=true){
    Chain result;int prior=root;Map priorElements=all(ambient);const float x=left?.28f:.72f;
    int levels=int(groups.size())-1;float spacing=.60f/std::max(1,levels);
    for(int k=1;k<=levels;++k){auto sub=GT::subgroup(ambient,groups[k]);Map actual=std::move(sub.elements);S label=cyclic(sub.group.size());int node=group(s,std::move(sub.group),label,x,.13f+spacing*k);
        const Group& prev=s.w.objects.at(prior);Map incl=indices(priorElements,actual);int i=s.map(node,prior,"\\iota_{"+nat(k)+"}",incl,Relation::Inclusion,Morph::Group);result.inclusions.push_back(i);
        if(!GT::isNormal(prev,incl))throw std::logic_error("Non-subnormal chain");
        auto q=GT::quotient(prev,incl);int order=q.group.size();if(order<2)throw std::logic_error("Repeated non-strict chain term");
        if(quotientNodes){const float qx=left?.07f:.93f;S tex=cyclic(order);int obj=group(s,std::move(q.group),tex,qx,.13f+spacing*(k-.5f));result.projections.push_back(s.map(prior,obj,"q_{"+nat(k)+"}",std::move(q.projection),Relation::Projection,Morph::Group));}
        result.factors.push_back(order);result.orderFactors.push_back({order});prior=node;priorElements=std::move(actual);
    }return result;
}
inline void compareFactorLists(Scene& s,const Map& a,const Map& b,S note){
    auto sortedA=a,sortedB=b;std::sort(sortedA.begin(),sortedA.end());std::sort(sortedB.begin(),sortedB.end());if(sortedA!=sortedB)throw std::logic_error("Refinement factors disagree");
    Map orders=sortedA;orders.erase(std::unique(orders.begin(),orders.end()),orders.end());std::vector<S> iLabels,jLabels,typeLabels;
    for(int i=0;i<int(a.size());++i){iLabels.push_back("i_{"+nat(i+1)+"}");jLabels.push_back("j_{"+nat(i+1)+"}");}
    for(int o:orders)typeLabels.push_back(cyclic(o));int i=s.carrier("I",std::move(iLabels),.25f,.82f),j=s.carrier("J",std::move(jLabels),.75f,.82f),t=s.carrier("Q",std::move(typeLabels),.50f,.95f);
    Map f,g,sigma(a.size(),-1);std::vector<bool> used(b.size());for(int k=0;k<int(a.size());++k){f.push_back(int(std::lower_bound(orders.begin(),orders.end(),a[k])-orders.begin()));g.push_back(int(std::lower_bound(orders.begin(),orders.end(),b[k])-orders.begin()));for(int l=0;l<int(b.size());++l)if(!used[l]&&a[k]==b[l]){sigma[k]=l;used[l]=true;break;}}
    int u=s.map(i,t,"\\alpha",std::move(f)),v=s.map(j,t,"\\beta",std::move(g)),p=s.map(i,j,"\\sigma",std::move(sigma));int h=s.composite(p,v,"\\beta\\sigma");s.compare(u,h,std::move(note),true);
}
inline std::vector<int> primeFactors(int n){std::vector<int> p;for(int d=2;d<=n;++d)while(n%d==0){p.push_back(d);n/=d;}return p;}
inline std::vector<Map> compositionChain(int n,const Map& factors){std::vector<Map> chain{subgroupIndices(n,n)};int size=n;for(int q:factors){size/=q;chain.push_back(subgroupIndices(n,size));}return chain;}
inline Scene jordanHolderExample(int choice){
    Scene s;int n=std::array{6,12,30}.at(choice);Group g{Kind::Cyclic,n,1};int root=group(s,g,cyclic(n),.5f,.13f);
    auto p=primeFactors(n),q=p;std::reverse(q.begin(),q.end());auto l=addChain(s,g,root,compositionChain(n,p),true),r=addChain(s,g,root,compositionChain(n,q),false);
    s.step(l.inclusions,"Первый композиционный ряд циклической группы: соседние члены нормальны, индексы просты.");s.step(r.projections,"Второй ряд строится в противоположном порядке простых делителей; факторгруппы также циклические простого порядка.");
    compareFactorLists(s,l.factors,r.factors,"Перестановка позиций делает таблицы типов факторов равными. Здесь тип простого циклического фактора определяется порядком.");return s;
}
inline std::vector<Map> refine(const Group& g,const std::vector<Map>& a,const std::vector<Map>& b){
    std::vector<Map> result{a.front()};for(size_t i=0;i+1<a.size();++i)for(size_t j=1;j<b.size();++j){Map inter;std::set_intersection(a[i].begin(),a[i].end(),b[j].begin(),b[j].end(),std::back_inserter(inter));Map gens=a[i+1];gens.insert(gens.end(),inter.begin(),inter.end());auto h=GT::generated(g,gens);std::sort(h.begin(),h.end());if(h!=result.back())result.push_back(std::move(h));}return result;
}
inline Scene schreierExample(int choice){
    Scene s;auto orders=std::array{std::array{12,6,4},std::array{18,9,6},std::array{20,10,4}}.at(choice);int n=orders[0];Group g{Kind::Cyclic,n,1};int root=group(s,g,cyclic(n),.50f,.13f);auto a=std::vector<Map>{all(g),subgroupIndices(n,orders[1]),{0}},b=std::vector<Map>{all(g),subgroupIndices(n,orders[2]),{0}};
    auto aa=refine(g,a,b),bb=refine(g,b,a);auto left=addChain(s,g,root,aa,true),right=addChain(s,g,root,bb,false);
    s.step(left.inclusions,"Уточнение первого ряда построено произведениями Aᵢ₊₁ и Aᵢ∩Bⱼ; исходный член "+nat(orders[1])+" сохранён.");s.step(right.inclusions,"Второй ряд уточнён симметрично; исходный член "+nat(orders[2])+" сохранён, повторные члены удалены.");compareFactorLists(s,left.factors,right.factors,"Типы циклических факторов в двух уточнениях совпадают с точностью до перестановки; в общем случае требуется лемма Цассенхауза.");return s;
}
inline Group commGroup(int choice){if(choice==1)return Group{Kind::Dihedral,4,2};return GT::permutations(choice==0?3:4);}
inline Scene commutatorExample(int choice){
    Scene s;Group g=commGroup(choice);S name=choice==1?"D_4":choice==0?"S_3":"S_4";int a=group(s,g,name,.52f,.3f);auto derived=GT::derivedSubgroup(g);auto sub=GT::subgroup(g,derived);int b=group(s,sub.group,"G'",.53f,.78f),i=s.map(b,a,"\\iota",sub.elements,Relation::Inclusion,Morph::Group);
    auto q=GT::quotient(g,derived);if(!abelian(q.group))throw std::logic_error("Nonabelian abelianization");int c=group(s,q.group,"G/G'",.87f,.30f),p=s.map(a,c,"q",q.projection,Relation::Projection,Morph::Group);
    int x=s.carrier("G\\times G",pairLabels(g),.10f,.55f);int f=s.table(x,b,"[-,-]",[&](int k){int v=GT::commutator(g,k/g.size(),k%g.size());return indices(sub.elements,{v})[0];},Relation::Operation);
    // Also show a bounded one-variable commutator map to avoid presenting a
    // large array of pairs as the only view on the commutator operation.
    int sample=s.table(a,b,"[a,-]",[&](int k){return indices(sub.elements,{GT::commutator(g,1,k)})[0];});
    int v=s.composite(f,i,"\\iota[-,-]"),z=s.composite(v,p,"q[-,-]"),zero=s.table(x,c,"e",[](int){return 0;});
    s.step({sample},"Зафиксирован первый аргумент a="+g.label(1)+"; это срез функции коммутатора.");s.step({f,i},"Все коммутаторы лежат в G′; подгруппа G′ порядка "+nat(sub.group.size())+" порождена ими.");s.compare(z,zero,"В абелианизации каждый коммутатор переходит в единицу; равенство таблиц проверяется на всех парах.",true);return s;
}
inline Group seriesGroup(int choice,bool sym){if(sym)return GT::permutations(std::array{3,4,5,2}.at(choice));if(choice==2)return GT::permutations(5,true);return GT::permutations(choice+3);}
inline S seriesName(int choice,bool sym){if(sym)return "S_{"+nat(std::array{3,4,5,2}.at(choice))+"}";return choice==2?"A_5":"S_{"+nat(choice+3)+"}";}
inline Scene derivedExample(int choice,bool sym){
    Scene s;Group g=seriesGroup(choice,sym);S name=seriesName(choice,sym);auto chain=GT::derivedSeries(g);if(chain.empty())throw std::logic_error("Empty derived series");int current=group(s,g,name,.13f,.35f);Map ambientElements=all(g),incl,quot;const float dx=.62f/std::max<size_t>(1,chain.size()-1);
    for(int k=1;k<int(chain.size());++k){auto sub=GT::subgroup(g,chain[k]);Map local=indices(ambientElements,sub.elements);auto& cur=s.w.objects.at(current);if(!GT::isNormal(cur,local))throw std::logic_error("Derived subgroup not normal");auto q=GT::quotient(cur,local);if(!abelian(q.group))throw std::logic_error("Derived factor not abelian");int next=group(s,sub.group,"G^{("+nat(k)+")}",.13f+dx*k,.35f);incl.push_back(s.map(next,current,"\\iota_{"+nat(k)+"}",local,Relation::Inclusion,Morph::Group));int qnode=group(s,q.group,"Q_{"+nat(k)+"}",.13f+dx*(k-.5f),.77f);quot.push_back(s.map(current,qnode,"q_{"+nat(k)+"}",q.projection,Relation::Projection,Morph::Group));current=next;ambientElements=std::move(sub.elements);}
    bool solvable=ambientElements.size()==1;Map tail=GT::derivedSubgroup(s.w.objects.at(current));if(tail!=all(s.w.objects.at(current)))throw std::logic_error("Series did not stabilize");int identity=ident(s,current,"1",Morph::Group);
    S sizes;for(auto& part:chain){if(!sizes.empty())sizes+=" → ";sizes+=nat(int(part.size()));}
    s.step(incl.empty()?Map{identity}:incl,"Построен производный ряд, порядки членов: "+sizes+".");s.step(quot.empty()?Map{identity}:quot,"Каждый соседний фактор абелев; это проверено по таблицам умножения.");s.step({identity},solvable?"Последний член тривиален, поэтому выбранная группа разрешима.":"Последняя подгруппа совпадает со своей производной и нетривиальна; ряд стабилизировался, группа неразрешима.");return s;
}
inline Map composePerm(const Map& a,const Map& b){Map p(a.size());for(int i=0;i<int(a.size());++i)p[i]=a[b[i]];return p;}
inline Map chosenPerm(int choice){if(choice==0)return {1,2,0};if(choice==1)return {1,2,3,0};return {1,0,3,4,2};}
inline std::vector<Map> disjointCycles(const Map& p){int n=int(p.size());Map seen(n);std::vector<Map> ret;for(int i=0;i<n;++i)if(!seen[i]){Map c(n);std::iota(c.begin(),c.end(),0);int j=i;do{seen[j]=1;c[j]=p[j];j=p[j];}while(j!=i);if(c!=all(Group{Kind::Cyclic,n,1}))ret.push_back(std::move(c));}return ret;}
inline Scene cycleExample(int choice){
    Scene s;Map p=chosenPerm(choice);int n=int(p.size());auto g=GT::permutations(n);int ambient=group(s,g,"S_{"+nat(n)+"}",.20f,.20f);auto elements=GT::permutationElements(n);int e=groupIdentityIndex(elements,p);auto cyc=GT::generated(g,{e});auto h=GT::subgroup(g,cyc);int subgroup=group(s,h.group,"\\langle\\sigma\\rangle",.20f,.72f);int inc=s.map(subgroup,ambient,"\\iota",h.elements,Relation::Inclusion,Morph::Group);
    std::vector<S> labels;for(int i=1;i<=n;++i)labels.push_back(nat(i));int x=s.carrier("X",labels,.68f,.45f);int f=s.map(x,x,"\\sigma",p);Map arrows;for(auto& c:disjointCycles(p))arrows.push_back(s.map(x,x,GT::cycleNotation(c),c));if(arrows.empty())arrows.push_back(ident(s,x,"1_X"));int total=arrows[0];for(int i=1;i<int(arrows.size());++i)total=s.composite(total,arrows[i],"c_{"+nat(i+1)+"}\\cdots c_1");
    s.step({inc,f},"Выбрана перестановка "+GT::cycleNotation(p)+" в Sₙ и её циклическая подгруппа порядка "+nat(h.group.size())+".");s.step(arrows,"Действие каждого непересекающегося цикла задано отдельной таблицей на X; остальные точки фиксируются.");s.compare(f,total,"Композиция независимых циклов совпадает с исходной перестановкой на всех точках X.",true);return s;
}
inline Scene classTypeExample(int choice){
    Scene s;int n=choice+3;Group g=GT::permutations(n);auto elems=GT::permutationElements(n);auto classes=GT::conjugacyClasses(g);int a=group(s,g,"S_{"+nat(n)+"}",.14f,.22f),b=classSet(s,classes,"\\mathrm{Cl}(S_n)",.50f,.76f);int q=s.map(a,b,"q",classMap(g.size(),classes),Relation::Projection);
    std::vector<Map> types;for(auto& p:elems)types.push_back(GT::cycleType(n,p));auto unique=types;std::sort(unique.begin(),unique.end());unique.erase(std::unique(unique.begin(),unique.end()),unique.end());std::vector<S> labels;for(auto& p:unique)labels.push_back(typeName(p));int c=s.carrier("\\mathrm{Type}_n",std::move(labels),.86f,.22f);auto typeIndex=[&](int i){return int(std::lower_bound(unique.begin(),unique.end(),types[i])-unique.begin());};int f=s.table(a,c,"t",typeIndex);int h=s.table(b,c,"\\bar t",[&](int i){for(int x:classes[i])if(types[x]!=types[classes[i][0]])throw std::logic_error("Type not constant");return typeIndex(classes[i][0]);});if(Algebra::image(s.w.arrows.at(h)).size()!=classes.size()||classes.size()!=unique.size())throw std::logic_error("Wrong conjugacy classification");
    int conjugation=s.table(a,a,"c_a",[&](int i){return GT::conjugate(g,i,1);},Relation::Action,Morph::Group);int typeAfter=s.composite(conjugation,f,"t c_a"),typeVia=s.composite(q,h,"\\bar t q");
    s.compare(f,typeAfter,"Сопряжение выбранным элементом сохраняет тип на всех перестановках.",true);s.step({q,h},"Классы сопряжения вычислены по таблице группы; фактор типа имеет "+nat(int(unique.size()))+" элементов. Тип учитывает и неподвижные точки.");s.compare(f,typeVia,"Тип совпадает с композитом через множество классов; отображение между классами и типами в этом примере биективно.",true);return s;
}
inline Scene parityExample(int choice){
    Scene s;int n=choice+3;auto g=GT::permutations(n);auto elems=GT::permutationElements(n);auto alt=GT::permutationElements(n,true);int a=group(s,g,"S_{"+nat(n)+"}",.52f,.18f),c=group(s,Group{Kind::Cyclic,2,1},"C_2",.86f,.76f);Map ker;for(auto& p:alt)ker.push_back(groupIdentityIndex(elems,p));auto real=GT::subgroup(g,ker);int b=group(s,real.group,"A_{"+nat(n)+"}",.13f,.76f),i=s.map(b,a,"\\iota",real.elements,Relation::Inclusion,Morph::Group);
    int sign=s.table(a,c,"\\mathrm{sgn}",[&](int j){return GT::permutationParity(elems[j]);},Relation::Map,Morph::Group);if(kernel(s.w.arrows.at(sign))!=ker)throw std::logic_error("Alternating group not kernel");int f=s.composite(i,sign,"\\mathrm{sgn}\\iota"),zero=s.table(b,c,"0",[](int){return 0;},Relation::Map,Morph::Group);
    // Explicit factorization of a chosen permutation into transpositions on X.
    Map p=chosenPerm(choice);std::vector<S> labels;for(int j=1;j<=n;++j)labels.push_back(nat(j));int x=s.carrier("X",labels,.49f,.95f),full=s.map(x,x,"\\sigma",p);Map swaps;for(auto& cycle:disjointCycles(p)){int first=0;while(cycle[first]==first)++first;Map orbit{first};for(int j=cycle[first];j!=first;j=cycle[j])orbit.push_back(j);for(size_t j=1;j<orbit.size();++j){Map tr(n);std::iota(tr.begin(),tr.end(),0);std::swap(tr[first],tr[orbit[j]]);swaps.push_back(s.map(x,x,GT::cycleNotation(tr),tr));}}
    int total=swaps[0];for(size_t j=1;j<swaps.size();++j)total=s.composite(total,swaps[j],"\\tau_{"+nat(int(j+1))+"}\\cdots\\tau_1");
    s.compare(full,total,"Цикл разложен в транспозиции; полученный композит совпадает с выбранной перестановкой. Число сомножителей: "+nat(int(swaps.size()))+".",true);s.step({sign},"Чётность задана числом инверсий по модулю 2. Таблица sgn есть гомоморфизм группы Sₙ в C₂.");s.compare(f,zero,"Все чётные перестановки отображаются в 0; Aₙ совпадает с ядром sgn в вычисленном примере.",true);return s;
}
inline Scene alternatingClassesExample(int choice){
    Scene s;int n=choice==0?4:5;auto g=GT::permutations(n),a=GT::permutations(n,true);auto allPerm=GT::permutationElements(n),evenPerm=GT::permutationElements(n,true);Map embedding;for(auto& p:evenPerm)embedding.push_back(groupIdentityIndex(allPerm,p));int u=group(s,g,"S_{"+nat(n)+"}",.77f,.18f),v=group(s,a,"A_{"+nat(n)+"}",.23f,.18f),i=s.map(v,u,"\\iota",embedding,Relation::Inclusion,Morph::Group);
    auto ac=GT::conjugacyClasses(a),sc=GT::conjugacyClasses(g);Map aIndex=classMap(a.size(),ac),sIndex=classMap(g.size(),sc);int p=classSet(s,ac,"\\mathrm{Cl}(A_n)",.23f,.80f),q=classSet(s,sc,"\\mathrm{Cl}(S_n)",.77f,.80f),f=s.map(v,p,"q_A",aIndex,Relation::Projection),h=s.map(u,q,"q_S",sIndex,Relation::Projection);
    int k=s.table(p,q,"j",[&](int j){int t=sIndex[embedding[ac[j][0]]];for(int x:ac[j])if(sIndex[embedding[x]]!=t)throw std::logic_error("Inconsistent class map");return t;});int l=s.composite(i,h,"q_S\\iota"),r=s.composite(f,k,"j q_A");Map target=choice==1?Map{5}:choice==0?Map{3,1}:Map{3,1,1};int idx=-1;for(int j=0;j<a.size();++j)if(GT::cycleType(n,evenPerm[j])==target){idx=sIndex[embedding[j]];break;}if(idx<0)throw std::logic_error("Missing selected cycle type");int count=0;for(int j:s.w.arrows.at(k).image)count+=j==idx;
    s.step({i,f,h},"Вложение Aₙ⊂Sₙ и два независимо вычисленных множества классов сопряжения.");s.compare(l,r,"Коммутативность квадрата классов проверяется на всех чётных перестановках.",true);s.step({k},"Для выбранного типа "+typeName(target)+" над одним классом Sₙ находится "+nat(count)+" класс(а) Aₙ. Расщепление в два класса происходит для попарно различных нечётных длин циклов.");return s;
}
inline Scene simplicityExample(int choice){
    Scene s;int n=std::array{5,4,3}.at(choice);auto g=GT::permutations(n,true);auto cc=GT::conjugacyClasses(g);int a=group(s,g,"A_{"+nat(n)+"}",.14f,.16f),p=classSet(s,cc,"\\mathrm{Cl}(A_n)",.55f,.16f),q=s.map(a,p,"q",classMap(g.size(),cc),Relation::Projection);
    const int count=1<<int(cc.size()-1);std::vector<Map> unions;std::vector<S> names;Map sizes,valid,expected;
    // A normal subgroup is exactly a union of conjugacy classes containing
    // the identity which is a subgroup. Enumerate *all* such unions in A3,A4,A5.
    if(cc.empty()||cc[0]!=Map{0})throw std::logic_error("Identity class not first");
    for(int mask=0;mask<count;++mask){Map subset={0};for(int j=1;j<int(cc.size());++j)if(mask&(1<<(j-1)))subset.insert(subset.end(),cc[j].begin(),cc[j].end());std::sort(subset.begin(),subset.end());unions.push_back(subset);names.push_back("U_{"+nat(mask)+"}");sizes.push_back(int(subset.size()));valid.push_back(GT::isSubgroup(g,subset)?1:0);expected.push_back(subset.size()==1||subset.size()==size_t(g.size())||n==4&&subset.size()==4?1:0);}
    if(valid!=expected)throw std::logic_error("Normal subgroup candidates differ");auto vals=sizes;std::sort(vals.begin(),vals.end());vals.erase(std::unique(vals.begin(),vals.end()),vals.end());std::vector<S> sizeNames;for(int z:vals)sizeNames.push_back(nat(z));int source=s.carrier("\\mathcal U",names,.14f,.63f),sizesNode=s.carrier("|U|",sizeNames,.55f,.63f),truth=s.carrier("\\{0,1\\}",{"0","1"},.86f,.63f);
    int sizeMap=s.table(source,sizesNode,"\\#",[&](int j){return int(std::lower_bound(vals.begin(),vals.end(),sizes[j])-vals.begin());});int good=s.map(source,truth,"\\chi_N",valid),test=s.map(source,truth,"\\chi",expected);
    s.step({q},"Вычислены классы сопряжения Aₙ; всякая нормальная подгруппа есть объединение классов и содержит e.");s.step({sizeMap},"Перечислены все "+nat(count)+" объединений с e, и отображение # записывает их мощности. Критерий Лагранжа исключает мощности, не делящие порядок группы.");
    if(n==4){auto it=std::find_if(unions.begin(),unions.end(),[](auto& v){return v.size()==4;});if(it==unions.end())throw std::logic_error("Missing Klein group");auto h=GT::subgroup(g,*it);int v=group(s,h.group,"V_4",.14f,.90f);s.map(v,a,"\\iota",h.elements,Relation::Inclusion,Morph::Group);}
    s.compare(good,test,n==4?"Нормальные подгруппы A₄: 1,V₄,A₄; проверка замкнутости всех объединений показывает, что A₄ не проста.":"Для выбранной группы только тривиальная и вся группа являются нормальными подгруппами. Это конечная проверка, не доказательство простоты всех Aₙ при n≥5.",true);return s;
}
inline Scene general(const S& id){
    Scene s;auto set=[&](S label,float x,float y){return s.symbol(std::move(label),Form::Set,x,y);};auto grp=[&](S label,float x,float y){return groupSymbol(s,std::move(label),x,y);};auto arr=[&](int a,int b,S label,Relation rel=Relation::Map){return formMap(s,a,b,std::move(label),rel);};
    if(id=="IV.3.1"||id=="IV.3.2"){
        int g=grp("G",.50f,.12f),a=grp(id=="IV.3.1"?"G_1":"A_i",.18f,.43f),b=grp(id=="IV.3.1"?"H_1":"B_j",.82f,.43f),z=grp("1",.5f,.84f);int f=arr(a,g,"\\iota",Relation::Inclusion),h=arr(b,g,"\\iota",Relation::Inclusion),i=arr(z,a,"\\iota",Relation::Inclusion),j=arr(z,b,"\\iota",Relation::Inclusion);
        int l=grp(id=="IV.3.1"?"G/G_1":"A_{i+1}(A_i\\cap B_j)",.12f,.72f),r=grp(id=="IV.3.1"?"G/H_1":"B_{j+1}(B_j\\cap A_i)",.88f,.72f);int p=arr(id=="IV.3.1"?g:l,id=="IV.3.1"?l:a,id=="IV.3.1"?"q":"\\iota",id=="IV.3.1"?Relation::Projection:Relation::Inclusion),q=arr(id=="IV.3.1"?g:r,id=="IV.3.1"?r:b,id=="IV.3.1"?"q":"\\iota",id=="IV.3.1"?Relation::Projection:Relation::Inclusion);
        s.step({f,i},id=="IV.3.1"?"В первом ряду соседние члены нормальны, а промежуточные факторгруппы просты.":"Даны два конечных субнормальных ряда; нормальность требуется между соседними членами.");s.step({h,j,p,q},id=="IV.3.1"?"Во втором ряду те же требования; включения сами по себе не утверждают нормальность в G.":"Уточнение первого ряда строим произведениями Aᵢ₊₁(Aᵢ∩Bⱼ), второго — симметрично.");s.step({p,q},id=="IV.3.1"?"Теорема: число факторов и их классы изоморфизма не зависят от композиционного ряда с точностью до перестановки.":"Лемма Цассенхауза даёт попарно изоморфные факторы двух уточнений; тривиальные факторы удаляются.");
    }else if(id=="IV.3.3a"){
        int a=grp("G",.52f,.25f),b=grp("G'",.52f,.77f),c=grp("G/G'",.88f,.25f),x=set("G\\times G",.12f,.52f);int i=arr(b,a,"\\iota",Relation::Inclusion),f=arr(x,b,"[-,-]",Relation::Operation),p=arr(a,c,"q",Relation::Projection),h=s.composite(f,i,"\\iota[-,-]"),j=s.composite(h,p,"q[-,-]"),z=arr(x,c,"e");s.pairs(f,{{"(x,y)","xyx^{-1}y^{-1}"}});s.step({f},"Коммутатор измеряет нарушение коммутативности двух элементов.");s.step({i,h},"G′ — подгруппа, порождённая коммутаторами; она нормальна.");s.compare(j,z,"Фактор G/G′ абелев, и любой гомоморфизм в абелеву группу факторизуется через него.",false);
    }else if(id=="IV.3.3b"||id=="IV.4.4c"){
        int a=grp(id=="IV.4.4c"?"S_n":"G",.12f,.35f),b=grp("G^{(1)}",.38f,.35f),c=grp("G^{(2)}",.65f,.35f),d=grp("G^{(r)}",.91f,.35f),q=grp("G/G'",.30f,.78f);int f=arr(b,a,"\\iota",Relation::Inclusion),h=arr(c,b,"\\iota",Relation::Inclusion),i=arr(d,c,"\\iota",Relation::Inclusion),p=arr(a,q,"q",Relation::Projection);s.step({f,h},"Каждый следующий член производного ряда — коммутаторная подгруппа предыдущего.");s.step({p},"Все соседние факторы абелевы.");s.step({f,h,i},id=="IV.4.4c"?"Sₙ разрешима при n≤4; при n≥5 содержит неразрешимую Aₙ, поэтому неразрешима.":"Группа разрешима, когда некоторый член производного ряда тривиален.");
    }else if(id=="IV.4.1"){
        int a=set("X",.50f,.43f),b=grp("S_n",.15f,.12f),h=grp("\\langle\\sigma\\rangle",.15f,.78f);int i=arr(h,b,"\\iota",Relation::Inclusion),f=arr(a,a,"\\sigma"),c=arr(a,a,"c_1"),d=arr(a,a,"c_2"),j=s.composite(c,d,"c_2 c_1");s.pairs(f,{{"i_1","i_2"},{"i_2","i_3"}});s.step({i,f},"Выбираем перестановку конечного множества; каждый элемент принадлежит ровно одному циклу.");s.step({c,d},"Разлагаем действие по непересекающимся орбитам ⟨σ⟩; циклы коммутируют.");s.compare(f,j,"Произведение непересекающихся циклов восстанавливает перестановку (условная схема двух циклов).",false);
    }else if(id=="IV.4.2"||id=="IV.4.4a"){
        bool alt=id=="IV.4.4a";int a=grp(alt?"A_n":"S_n",.15f,.18f),b=set(alt?"\\mathrm{Cl}(A_n)":"\\mathrm{Cl}(S_n)",.15f,.80f),c=alt?grp("S_n",.85f,.18f):set("\\mathrm{Type}_n",.85f,.18f),d=alt?set("\\mathrm{Cl}(S_n)",.85f,.80f):c;
        int f=arr(a,b,"q_A",Relation::Projection),h=arr(a,c,alt?"\\iota":"t",alt?Relation::Inclusion:Relation::Map),k=arr(b,d,alt?"j":"\\bar t"),l=alt?arr(c,d,"q_S",Relation::Projection):h;int u=s.composite(f,k,"j q_A"),v=alt?s.composite(h,l,"q_S\\iota"):h;
        s.step({f,h},alt?"Включение Aₙ в Sₙ переносит сопряжённые элементы в сопряжённые.":"Тип перестановки — неупорядоченный набор длин всех циклов, включая неподвижные точки.");s.compare(u,v,"Коммутативность следует из совместимости типа/класса с сопряжением.",false);s.step({k},alt?"Класс чётной перестановки в Sₙ распадается на два класса в Aₙ ровно при попарно различных нечётных длинах циклов.":"Две перестановки Sₙ сопряжены тогда и только тогда, когда их типы совпадают.");
    }else if(id=="IV.4.3"){
        int a=grp("A_n",.12f,.50f),b=grp("S_n",.50f,.20f),c=grp("C_2",.88f,.50f);int i=arr(a,b,"\\iota",Relation::Inclusion),f=arr(b,c,"\\mathrm{sgn}"),z=arr(a,c,"0"),j=s.composite(i,f,"\\mathrm{sgn}\\iota");s.step({f},"Любой цикл длины r — произведение r−1 транспозиций, поэтому транспозиции порождают Sₙ.");s.step({f},"Число транспозиций по модулю 2 не зависит от разложения и образует гомоморфизм знака.");s.compare(j,z,"Ядро знака есть Aₙ, нормальная подгруппа индекса 2 при n≥2.",false);
    }else{
        int a=grp("A_n",.16f,.2f),b=grp("N",.16f,.8f),c=set("\\mathrm{Cl}(A_n)",.52f,.2f),d=grp("A_n/N",.85f,.2f);int i=arr(b,a,"\\iota",Relation::Inclusion),q=arr(a,c,"q",Relation::Projection),f=arr(a,d,"\\pi",Relation::Projection),j=s.composite(i,f,"\\pi\\iota");s.step({i,q},"Нормальная подгруппа состоит из целых классов сопряжения.");s.step({i},"Если n≥5, всякая нетривиальная нормальная подгруппа Aₙ содержит 3-цикл (общий аргумент, не проверка одного примера).");s.step({f,j},"Все 3-циклы сопряжены внутри Aₙ при n≥5 и порождают Aₙ; следовательно, N=Aₙ.");
    }return s;
}
inline std::optional<Scene> build(const S& id,bool example,const Inputs& p={}){
    if(!supported(id)||!p.valid()||p.choice>=int(optionLabels(id).size()))return {};
    if(!example)return general(id);
    if(id=="IV.3.1")return jordanHolderExample(p.choice);if(id=="IV.3.2")return schreierExample(p.choice);
    if(id=="IV.3.3a")return commutatorExample(p.choice);if(id=="IV.3.3b")return derivedExample(p.choice,false);
    if(id=="IV.4.1")return cycleExample(p.choice);if(id=="IV.4.2")return classTypeExample(p.choice);
    if(id=="IV.4.3")return parityExample(p.choice);if(id=="IV.4.4a")return alternatingClassesExample(p.choice);
    if(id=="IV.4.4b")return simplicityExample(p.choice);return derivedExample(p.choice,true);
}
}
