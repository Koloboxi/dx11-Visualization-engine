#pragma once
#include "AtlasSemantics.h"
#include "Categorical.h"
#include "GroupTheory.h"

// Chapter IV: product, splitting and finite abelian structure examples. All
// concrete arrows are real validated maps on the same editable carriers.
namespace GroupAtlas56 {
using namespace AtlasSemantics;
using Scene=AtlasSemantics::Scene;
inline const std::array<S,6> ids{"IV.5.1","IV.5.2","IV.5.3","IV.6.1","IV.6.2","IV.6.3"};
inline bool supported(const S& id){return std::find(ids.begin(),ids.end(),id)!=ids.end();}
struct Inputs {int choice=0;bool operator==(const Inputs&)const=default;bool valid()const{return choice>=0&&choice<5;}};
inline std::vector<S> optionLabels(const S& id){
    if(id=="IV.5.1")return {"C3 x C2","C4 x C2","C3 x C3","D3 x C2","C5 x C4"};
    if(id=="IV.5.2")return {"Split: C2 x C2","Nonsplit: C4","Split: C3 x C3","Nonsplit: C9","Nonsplit: C25"};
    if(id=="IV.5.3")return {"Dihedral D3 = C3 semidirect C2","Direct: C3 x C2","Dihedral D4 = C4 semidirect C2","Dihedral D5 = C5 semidirect C2","Direct: C4 x C2"};
    if(id=="IV.6.1"||id=="IV.6.2")return {"C4 x C6","C2 x C9","C8 x C6","C4 x C4","C6 x C6"};
    if(id=="IV.6.3")return {"F7* (order 6)","F5* (order 4)","Order 3 subgroup of F7*","Order 4 subgroup of F13*","F17* (order 16)"};
    return {};
}
inline S cName(int n){return "C_{"+std::to_string(n)+"}";}
inline S directName(const Map& factors){S r;for(int order:factors){if(!r.empty())r+="\\oplus ";r+=cName(order);}return r.empty()?"1":r;}
inline Map identity(int n){Map a(n);std::iota(a.begin(),a.end(),0);return a;}
inline int group(Scene& s,Group g,S label,float x,float y){g.tex=label;return s.object(std::move(g),std::move(label),x,y);}
inline int cyc(Scene& s,int n,float x,float y,S label={}){return group(s,GroupTheory::cyclic(n),label.empty()?cName(n):label,x,y);}
inline int symbol(Scene& s,S n,float x,float y,Form form=Form::Group){return s.symbol(std::move(n),form,x,y,Structure::Group);}
inline int formal(Scene& s,int a,int b,S n,Relation r=Relation::Map){return s.map(a,b,std::move(n),{},r,Morph::Formal);}
inline int homMap(Scene& s,int a,int b,S n,Map v,Relation r=Relation::Map){return s.map(a,b,std::move(n),std::move(v),r,Morph::Group);}
inline int homTable(Scene& s,int a,int b,S n,std::function<int(int)> f,Relation r=Relation::Map){return s.table(a,b,std::move(n),std::move(f),r,Morph::Group);}
inline int idMap(Scene& s,int a){return homMap(s,a,a,"1",identity(s.w.objects.at(a).size()));}
inline void locate(Scene& s,int id,S label,float x,float y){auto& g=s.w.objects.at(id);g.tex=label;g.x=x;g.y=y;s.nodes[id]=std::move(label);}
inline Map inverseMap(const Map& f,int targetSize){if(int(f.size())!=targetSize)throw std::logic_error("Not bijective");Map inv(targetSize,-1);for(int x=0;x<int(f.size());x++){int y=f[x];if(y<0||y>=targetSize||inv[y]>=0)throw std::logic_error("Not bijective");inv[y]=x;}return inv;}
inline void checkedIso(Scene& s,int a,int b,const Map& f,int& u,int& v,S name="\\phi"){
    u=homMap(s,a,b,name,f);v=homMap(s,b,a,name+"^{-1}",inverseMap(f,s.w.objects.at(b).size()));
}
inline Scene general(const S& id){
    Scene s;
    if(id=="IV.5.1"){
        int a=symbol(s,"G",.18f,.76f),b=symbol(s,"H",.82f,.76f),p=symbol(s,"G\\times H",.5f,.45f,Form::Product),t=symbol(s,"T",.5f,.08f);
        int f=formal(s,t,a,"f"),g=formal(s,t,b,"g"),p1=formal(s,p,a,"\\pi_1",Relation::Projection),p2=formal(s,p,b,"\\pi_2",Relation::Projection),u=formal(s,t,p,"u");
        s.pairs(u,{{"x","(f(x),g(x))"}});s.step({p1,p2},"Операции в произведении вычисляются покоординатно.");s.step({f,g,u},"Единственный возможный образ x — пара (f(x),g(x)).");s.step({u,p1,p2},"Проверка умножения покоординатна; обе проекции определяют u.");
    }else if(id=="IV.5.2"){
        int z=symbol(s,"1",.05f,.48f),n=symbol(s,"N",.24f,.48f),g=symbol(s,"G",.49f,.48f),h=symbol(s,"H",.75f,.48f),o=symbol(s,"1",.95f,.48f);
        int e=formal(s,z,n,"1",Relation::Sequence),i=formal(s,n,g,"i",Relation::Inclusion),q=formal(s,g,h,"q",Relation::Projection),r=formal(s,h,o,"1",Relation::Sequence),u=formal(s,h,g,"s");
        int p=s.composite(u,q,"qs"),j=formal(s,h,h,"1_H");s.step({e,i,q,r},"Точность: i инъективно, q сюръективно, im(i)=ker(q).");s.step({u,q},"Дополнительное условие: сечение s должно быть гомоморфизмом.");s.compare(p,j,"В случае расщепления qs=1_H; существование s не следует из точности.",false);
    }else if(id=="IV.5.3"){
        int n=symbol(s,"N",.18f,.18f),h=symbol(s,"H",.78f,.18f),p=symbol(s,"N\\rtimes H",.20f,.75f,Form::Product),g=symbol(s,"G",.78f,.75f),a=symbol(s,"\\operatorname{Aut}(N)",.49f,.18f);
        int i=formal(s,n,g,"i",Relation::Inclusion),j=formal(s,h,g,"j",Relation::Inclusion),f=formal(s,h,a,"\\alpha"),u=formal(s,p,g,"\\phi"),v=formal(s,g,p,"\\phi^{-1}");s.pairs(u,{{"(n,h)","nh"}});
        s.step({i,j},"N нормально в G, N∩H=1, NH=G. Это условия внутреннего произведения.");s.step({f},"Действие H на N индуцировано сопряжением h n h⁻¹.");s.step({u,v},"Умножение с действием даёт изоморфизм, а при тривиальном действии — прямой продукт.");
    }else if(id=="IV.6.1"){
        int p=symbol(s,"G_p",.14f,.22f),q=symbol(s,"G_q",.45f,.22f),a=symbol(s,"\\bigoplus_p G_p",.30f,.70f,Form::Product),g=symbol(s,"G",.84f,.70f),e=symbol(s,"\\bigoplus_{p,i} C_{p^{e_i}}",.84f,.22f,Form::Product);
        int i=formal(s,p,g,"i_p",Relation::Inclusion),j=formal(s,q,g,"i_q",Relation::Inclusion),f=formal(s,a,g,"\\phi"),h=formal(s,e,g,"\\psi"),v=formal(s,g,e,"\\psi^{-1}");
        s.step({i,j,f},"Первичные части дают G как прямую сумму: это следует из взаимной простоты их порядков и тождества Безу.");
        s.step({h},"Для абелевой p-группы A=<a> максимального порядка p^r выбираем максимальную B с A∩B=0. Если A+B≠G, берём x с px∈A+B и x∉A+B. В записи px=k a+b число k делится на p (иначе px имеет порядок p^r, что невозможно). Вычтя кратное a, получаем px∈B; тогда B+<x> по-прежнему не пересекает A ненулево, противоречие максимальности. Значит, G=A⊕B; применяем индукцию.");
        s.step({h,v},"Разности логарифмов чисел элементов p^k-кручения равны числам циклических слагаемых порядка не меньше p^k; их разности дают кратности каждого порядка.");
    }else if(id=="IV.6.2"){
        int g=symbol(s,"G",.49f,.12f),a=symbol(s,"\\bigoplus_i C_{d_i}",.18f,.70f,Form::Product),b=symbol(s,"\\bigoplus_{p,i}C_{p^{e_{p,i}}}",.82f,.70f,Form::Product);
        int f=formal(s,a,g,"\\phi"),h=formal(s,b,g,"\\psi"),u=formal(s,a,b,"\\chi"),v=formal(s,b,a,"\\chi^{-1}");s.step({f,u},"Китайская теорема об остатках раскладывает каждый порядок d_i в простые степени.");s.step({h,v},"В каждом простом столбце располагаем степени в возрастающем порядке, выравнивая справа.");int z=s.composite(u,h,"\\psi\\chi");s.compare(z,f,"Согласованный изоморфизм двух разложений; произведения столбцов дают цепочку делимости.",false);
    }else{
        int a=s.symbol("K",Form::Ring,.84f,.18f,Structure::Ring),h=symbol(s,"H",.50f,.42f),g=symbol(s,"K^\\times",.84f,.42f),c=symbol(s,"C_d",.13f,.42f),p=s.symbol("\\{1\\}",Form::Set,.50f,.80f);
        int i=formal(s,h,g,"i",Relation::Inclusion),j=formal(s,g,a,"i",Relation::Inclusion),f=formal(s,c,h,"\\phi"),u=formal(s,h,p,"x\\mapsto x^d");
        s.step({i,j},"Конечная подгруппа мультипликативной группы поля абелева. По классификации существует элемент порядка, равного экспоненте d.");s.step({u},"Все элементы удовлетворяют x^d=1. Многочлен X^d−1 ненулевой и имеет не более d корней над полем.");s.step({f},"Элемент порядка d даёт d различных корней в H, следовательно |H|=d и H циклична.");
    }return s;
}
inline Scene productExample(int choice){
    Scene s;static constexpr int ms[]={3,4,3,3,5},ns[]={2,2,3,2,4};int m=ms[choice],n=ns[choice];
    Group A=choice==3?GroupTheory::dihedral(m):GroupTheory::cyclic(m), B=GroupTheory::cyclic(n);
    int a=group(s,A,A.tex,.18f,.77f),b=group(s,B,B.tex,.82f,.77f),t=cyc(s,std::lcm(m,n),.5f,.10f,"T="+cName(std::lcm(m,n)));
    auto prod=Categorical::construct(s.w,{a,b},Categorical::Product,{A.tex,B.tex});if(!prod.exact)throw std::logic_error("Product unsupported");int p=prod.object;locate(s,p,A.tex+"\\times "+B.tex,.5f,.43f);
    int pa=prod.arrows[0],pb=prod.arrows[1];s.edges[pa]="\\pi_1";s.edges[pb]="\\pi_2";
    int f=homTable(s,t,a,"f",[&](int i){return i%m;}),g=homTable(s,t,b,"g",[&](int i){return i%n;});
    auto med=Categorical::universal(s.w,p,{f,g});if(!med||!med->exact())throw std::logic_error("Missing product mediator");int u=Categorical::addMediator(s.w,*med);s.edges[u]="u";
    int r=s.composite(u,pa,"\\pi_1u"),q=s.composite(u,pb,"\\pi_2u");s.step({pa,pb,u},"Покоординатное умножение на "+std::to_string(A.size()*B.size())+" парах. Из двух заданных стрелок построен универсальный морфизм.");s.compare(r,f,"Первая проекция u совпадает с f на всём T.",true);s.compare(q,g,"Вторая проекция u совпадает с g на всём T.",true);return s;
}
inline Scene extensionExample(int choice){
    Scene s;bool split=choice==0||choice==2;int p=choice<2?2:choice<4?3:5;
    auto G=split?GroupTheory::directProduct(GroupTheory::cyclic(p),GroupTheory::cyclic(p)):GroupTheory::cyclic(p*p);
    int z=cyc(s,1,.05f,.52f,"1"),n=cyc(s,p,.23f,.52f,"N="+cName(p)),g=group(s,G,"G="+G.tex,.5f,.52f),h=cyc(s,p,.77f,.52f,"H="+cName(p)),o=cyc(s,1,.95f,.52f,"1");
    int l=homMap(s,z,n,"1",{0},Relation::Sequence),i=homTable(s,n,g,"i",[&](int x){return split?x:p*x;},Relation::Inclusion),q=homTable(s,g,h,"q",[&](int x){return split?x/p:x%p;},Relation::Projection),r=homTable(s,h,o,"1",[](int){return 0;},Relation::Sequence);
    if(!s.w.junction(i,q).exact()||!s.w.junction(l,i).exact()||!s.w.junction(q,r).exact())throw std::logic_error("Extension not exact");
    int zq=s.composite(i,q,"qi"),zero=homTable(s,n,h,"1",[](int){return 0;});s.step({l,i,q,r},"В исходной последовательности ядро q совпадает с образом i; инъективность i и сюръективность q проверяются по таблицам.");s.compare(zq,zero,"Композиция qi — постоянный единичный морфизм.",true);
    auto section=s.w.section(q);
    if(split){if(section.empty())throw std::logic_error("Expected a section");int k=homMap(s,h,g,"s",section),v=s.composite(k,q,"qs"),id=idMap(s,h);s.compare(v,id,"Гомоморфное сечение существует; проверено qs=1 на каждом элементе H.",true);}
    else{if(!section.empty())throw std::logic_error("Unexpected section");
        auto candidates=Algebra::hom(s.w.objects.at(h),G),target=Algebra::hom(s.w.objects.at(h),s.w.objects.at(h));
        std::vector<S> la,lb;for(auto& u:candidates)la.push_back("1\\mapsto "+G.label(u.at(1)));for(auto& u:target)lb.push_back("1\\mapsto "+std::to_string(u.at(1)));
        int a=s.carrier("\\operatorname{Hom}(H,G)",la,.25f,.82f),b=s.carrier("\\operatorname{End}(H)",lb,.77f,.82f);
        int v=s.table(a,b,"q_*",[&](int x){Map im;for(int y:candidates[x])im.push_back(s.w.arrows.at(q).image[y]);auto it=std::find(target.begin(),target.end(),im);if(it==target.end())throw std::logic_error("Missing composite");return int(it-target.begin());});
        int unit=s.carrier("\\{1_H\\}",{"1_H"},.77f,.16f);int idx=int(std::find(target.begin(),target.end(),identity(p))-target.begin());int u=s.map(unit,b,"1_H",{idx},Relation::Inclusion);
        if(std::find(s.w.arrows.at(v).image.begin(),s.w.arrows.at(v).image.end(),idx)!=s.w.arrows.at(v).image.end())throw std::logic_error("Unexpected section in image");
        s.step({q,v,u},"Перечислены все "+std::to_string(candidates.size())+" гомоморфизмов H→G. Их композиции с q не содержат 1_H: всякий образ генератора имеет порядок, делящий p, и лежит в ядре. Сечение множеств возможно, но гомоморфного нет.");
    }return s;
}
inline Group units(int modulus){Map all{1};for(int a=2;a<modulus;a++)if(std::gcd(a,modulus)==1)all.push_back(a);Map table;std::vector<S> names;
    for(int a:all){names.push_back(std::to_string(a));for(int b:all)table.push_back(int(std::find(all.begin(),all.end(),a*b%modulus)-all.begin()));}
    return GroupTheory::fromTable(int(all.size()),std::move(table),std::move(names),"(\\mathbb Z/"+std::to_string(modulus)+")^\\times");}
inline Scene semidirectExample(int choice){
    Scene s;static constexpr int orders[]={3,3,4,5,4};int n=orders[choice];bool direct=choice==1||choice==4;
    Group A=GroupTheory::cyclic(n),B=GroupTheory::cyclic(2),G=direct?GroupTheory::directProduct(A,B):GroupTheory::dihedral(n);
    std::vector<Map> act(2,identity(n));if(!direct)for(int a=0;a<n;a++)act[1][a]=(n-a)%n;
    Group P=GroupTheory::semidirectProduct(A,B,act);int a=group(s,A,"N="+A.tex,.16f,.14f),b=group(s,B,"H="+B.tex,.81f,.14f),g=group(s,G,"G="+G.tex,.80f,.76f),p=group(s,P,A.tex+(direct?"\\times ":"\\rtimes ")+B.tex,.18f,.76f);
    int i=homTable(s,a,g,"i",[](int x){return x;},Relation::Inclusion),j=homTable(s,b,g,"j",[&](int x){return n*x;},Relation::Inclusion);
    Group aut=units(n);int c=group(s,aut,"\\operatorname{Aut}(N)",.5f,.14f);int k=0;if(!direct){auto it=std::find(aut.labels.begin(),aut.labels.end(),std::to_string(n-1));if(it==aut.labels.end())throw std::logic_error("Missing inversion");k=int(it-aut.labels.begin());}
    int alpha=homMap(s,b,c,"\\alpha",{0,k});
    Map ia=s.w.arrows.at(i).image,ib=s.w.arrows.at(j).image;if(!GroupTheory::isNormal(G,ia)||std::any_of(ia.begin(),ia.end(),[&](int x){return x&&std::find(ib.begin(),ib.end(),x)!=ib.end();}))throw std::logic_error("Invalid internal factors");
    Map f;for(int h=0;h<2;h++)for(int x=0;x<n;x++)f.push_back(G.mul(ia[x],ib[h]));int u,v;checkedIso(s,p,g,f,u,v);int z=s.composite(u,v,"\\phi^{-1}\\phi");
    s.step({i,j},"В этом G нормальное N и подгруппа H пересекаются только в единице; "+std::to_string(n*2)+" произведений nh дают весь носитель.");s.step({alpha},direct?"Действие H тривиально: это прямое произведение.":"Нетривиальный элемент H действует на N обращением; обычное покоординатное произведение не сохраняло бы закон умножения в G.");s.compare(z,idMap(s,p),"Проверены оба гомоморфизма и биективность множителей; композиция обратна на всём полупрямом произведении.",true);return s;
}
// Finite abelian structure recovered from torsion counts, rather than encoded
// by the caption of the starting group. The result is checked by explicit
// generator search and a full bijective homomorphism on the computed factors.
inline Map primeDivisors(int n){Map ps;for(int p=2;p<=n;p++)if(n%p==0){ps.push_back(p);while(n%p==0)n/=p;}return ps;}
inline Map primaryMembers(const Group& g,int p){int z=g.size();while(z%p==0)z/=p;int bound=g.size()/z;Map a;for(int i=0;i<g.size();i++)if(!g.power(i,bound))a.push_back(i);return a;}
inline std::vector<Map> elementaryColumns(const Group& g){
    if(g.abstract()||g.set())throw std::invalid_argument("Need finite abelian group");for(int a=0;a<g.size();a++)for(int b=0;b<g.size();b++)if(g.mul(a,b)!=g.mul(b,a))throw std::invalid_argument("Not abelian");
    std::vector<Map> cols;for(int p:primeDivisors(g.size())){Map counts;int pp=1,logPrev=0;while(pp<=g.size()/p&&g.size()%(pp*p)==0){pp*=p;int count=0;for(int x=0;x<g.size();x++)if(!g.power(x,pp))++count;int log=0;while(count%p==0){count/=p;log++;}if(count!=1||log<logPrev)throw std::logic_error("Invalid torsion count");counts.push_back(log-logPrev);logPrev=log;}
        counts.push_back(0);Map col;pp=1;for(size_t k=0;k+1<counts.size();k++){pp*=p;int reps=counts[k]-counts[k+1];if(reps<0)throw std::logic_error("Invalid abelian ranks");for(int i=0;i<reps;i++)col.push_back(pp);}cols.push_back(std::move(col));}
    return cols;
}
inline Map elementaryFactors(const Group& g){Map a;for(auto& c:elementaryColumns(g))a.insert(a.end(),c.begin(),c.end());return a;}
inline Map invariantFactors(const Group& g){auto cols=elementaryColumns(g);size_t n=0;for(auto& c:cols)n=std::max(n,c.size());Map out(n,1);for(auto& c:cols)for(size_t i=0;i<c.size();i++)out[n-c.size()+i]*=c[i];return out;}
inline Group cyclicProduct(const Map& orders){if(orders.empty())return GroupTheory::cyclic(1);Group g=GroupTheory::cyclic(orders[0]);for(size_t i=1;i<orders.size();i++)g=GroupTheory::directProduct(g,GroupTheory::cyclic(orders[i]));g.tex=directName(orders);return g;}
inline Map toGroup(const Group& g,const Map& orders){
    int count=1;for(int d:orders)count*=d;if(count!=g.size())throw std::invalid_argument("Wrong decomposition order");
    // Search independent cyclic generators. Build in index order: the first
    // cyclic coordinate varies fastest, as in GroupTheory::directProduct.
    Map result;size_t attempts=0;
    auto search=[&](auto&& self,size_t j,const Map& span)->bool{
        if(++attempts>200000)return false;if(j==orders.size()){result=span;return true;}int d=orders[j];
        for(int x=0;x<g.size();x++)if(g.order(x)==d){Map next;std::set<int> seen;bool ok=true;
            for(int i=0;i<d&&ok;i++){int y=g.power(x,i);for(int a:span){int z=g.mul(a,y);if(!seen.insert(z).second){ok=false;break;}next.push_back(z);}}
            if(ok&&self(self,j+1,next))return true;
        }return false;
    };if(!search(search,0,Map{0}))throw std::logic_error("No decomposition within search budget");return result;
}
inline Group abelianExampleGroup(int choice){static constexpr int a[]={4,2,8,4,6},b[]={6,9,6,4,6};return cyclicProduct({a[choice],b[choice]});}
inline Scene abelianExample(int choice,bool invariants){
    Scene s;Group G=abelianExampleGroup(choice);int g=group(s,G,"G="+G.tex,.50f,.15f);Map ef=elementaryFactors(G),df=invariantFactors(G);
    Group E=cyclicProduct(ef);int e=group(s,E,directName(ef),.16f,.72f);Map em=toGroup(G,ef);int u,v;checkedIso(s,e,g,em,u,v,"\\psi");
    if(invariants){Group D=cyclicProduct(df);int d=group(s,D,directName(df),.84f,.72f);Map dm=toGroup(G,df);int w,t;checkedIso(s,d,g,dm,w,t,"\\phi");
        int f=s.composite(w,v,"\\chi"),h=s.composite(f,u,"\\psi\\chi");
        s.step({u,v},"Элементарные делители восстановлены из размеров ядер умножения на p^k: "+std::to_string(ef.size())+" циклических простых степенных слагаемых.");s.step({w,t,f},"Столбцы простых степеней перемножены, получено "+std::to_string(df.size())+" инвариантных множителей; явные гомоморфизмы дают два изоморфизма с G.");s.compare(h,w,"Проверена коммутативность перехода между двумя разложениями на всех элементах.",true);return s;}
    // Construct each primary group by its actual subgroup of G.
    auto primes=primeDivisors(G.size());Map objects,inc,orders;std::vector<Map> local;for(size_t j=0;j<primes.size();j++){
        int p=primes[j];auto R=GroupTheory::subgroup(G,primaryMembers(G,p),"G_{"+std::to_string(p)+"}");int a=group(s,R.group,R.group.tex,.83f,.18f+.36f*float(j));objects.push_back(a);local.push_back(R.elements);orders.push_back(R.group.size());inc.push_back(homMap(s,a,g,"i_{"+std::to_string(p)+"}",R.elements,Relation::Inclusion));}
    Group P=s.w.objects.at(objects.front());for(size_t j=1;j<objects.size();j++)P=GroupTheory::directProduct(P,s.w.objects.at(objects[j]));int prod=group(s,P,"\\bigoplus_p G_p",.50f,.73f);
    Map m;for(int x=0;x<P.size();x++){auto tuple=Categorical::decodeTuple(x,orders);int y=0;for(size_t j=0;j<tuple.size();j++)y=G.mul(y,local[j][tuple[j]]);m.push_back(y);}int a,b;checkedIso(s,prod,g,m,a,b,"\\rho");
    for(size_t j=0;j<objects.size();j++)s.table(prod,objects[j],"\\pi_{"+std::to_string(primes[j])+"}",[&](int x){return Categorical::decodeTuple(x,orders)[j];},Relation::Projection,Morph::Group);
    s.step(inc,"Перечислены подгруппы элементов каждого простого степенного порядка. Подгруппы построены из реальных элементов G.");s.step({a,b},"Прямое произведение первичных частей отображается в G умножением компонент; вычислены гомоморфизм и его обратный.");int r=s.composite(u,v,"\\psi^{-1}\\psi");s.compare(r,idMap(s,e),"Циклические множители найдены по размерам ядер p^k, образующие — поиском независимых элементов подходящих порядков. Проверена обратная композиция на всём конечном произведении.",true);return s;
}
inline int mpow(int a,int k,int p){int r=1;while(k-- >0)r=r*a%p;return r;}
inline int primitiveRoot(int p){for(int a=2;a<p;a++){int k=1;while(mpow(a,k,p)!=1)k++;if(k==p-1)return a;}throw std::logic_error("No primitive root");}
inline Scene fieldExample(int choice){
    Scene s;static constexpr int ps[]={7,5,7,13,17},ds[]={6,4,3,4,16};int p=ps[choice],d=ds[choice],r=mpow(primitiveRoot(p),(p-1)/d,p);
    Map powers;for(int k=0;k<d;k++)powers.push_back(mpow(r,k,p));
    // Deliberately number subgroup by sorted field residues (identity first),
    // not in power order, so the cyclic isomorphism is actually visible.
    Map residues=powers;std::sort(residues.begin(),residues.end());std::vector<S> labels;Map table;for(int a:residues){labels.push_back(std::to_string(a));for(int b:residues){auto it=std::find(residues.begin(),residues.end(),a*b%p);if(it==residues.end())throw std::logic_error("Nonclosed subgroup");table.push_back(int(it-residues.begin()));}}
    Group H=GroupTheory::fromTable(d,std::move(table),std::move(labels),"H");int h=group(s,H,"H",.50f,.40f),c=cyc(s,d,.14f,.40f),k=s.residue(p,.83f,.40f);locate(s,k,"\\mathbb F_{"+std::to_string(p)+"}",.85f,.40f);
    Map f;for(int a:powers)f.push_back(int(std::find(residues.begin(),residues.end(),a)-residues.begin()));int u,v;checkedIso(s,c,h,f,u,v,"\\phi");
    int inc=s.map(h,k,"i",residues,Relation::Inclusion,Morph::Function);
    int exp=s.table(k,k,"x\\mapsto x^"+std::to_string(d),[&](int a){return mpow(a,d,p);},Relation::Operation),z=s.composite(inc,exp,"x^d");int constant=s.table(h,k,"1",[](int){return 1;});
    s.step({u,v,inc},"В поле из "+std::to_string(p)+" элементов построена мультипликативная подгруппа из "+std::to_string(d)+" элементов. Число "+std::to_string(r)+" имеет порядок "+std::to_string(d)+". Вложение в поле отображается как функция, не аддитивный гомоморфизм.");s.compare(z,constant,"Каждый элемент H — корень X^d−1; сравниваем значения функции степени с единицей на всём H.",true);int g=s.composite(u,v,"\\phi^{-1}\\phi");s.compare(g,idMap(s,c),"Изоморфизм C_d→H вычислен степенями образующего; проверены обе таблицы гомоморфизмов и обратная композиция.",true);return s;
}
inline std::optional<Scene> build(const S& id,bool example,const Inputs& p={}){
    if(!supported(id)||!p.valid())return {};
    if(!example)return general(id);
    if(id=="IV.5.1")return productExample(p.choice);
    if(id=="IV.5.2")return extensionExample(p.choice);
    if(id=="IV.5.3")return semidirectExample(p.choice);
    if(id=="IV.6.1"||id=="IV.6.2")return abelianExample(p.choice,id=="IV.6.2");
    return fieldExample(p.choice);
}
}
