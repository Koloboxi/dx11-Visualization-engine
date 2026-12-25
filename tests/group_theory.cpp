#include "../source/graphics/GroupTheory.h"
#include "../source/graphics/MathSceneIO.h"
#include <cassert>
#include <cstdio>

namespace T=GroupTheory;
using Algebra::Group;
using Algebra::Kind;
using Algebra::Map;
using Algebra::Morph;
using Algebra::Workspace;

static void roundtrip(const Workspace& w){
    auto encoded=MathSceneIO::graph(w);
    auto restored=MathSceneIO::graph(MathSceneIO::Json::parse(encoded.dump()));
    assert(restored.sameState(w));
}
static std::vector<int> sizes(const std::vector<Map>& Hs){
    std::vector<int> r;for(auto& H:Hs)r.push_back(int(H.size()));std::sort(r.begin(),r.end());return r;
}
template<class F>static void rejects(F&& f){
    bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}assert(rejected);
}
static void conjugation(const Group& g){
    assert(T::validGroup(g));
    auto cs=T::conjugacyClasses(g);
    Map seen;
    auto z=T::center(g);assert(T::isSubgroup(g,z)&&T::isNormal(g,z));
    for(auto& c:cs){
        seen.insert(seen.end(),c.begin(),c.end());
        auto x=c.front();auto C=T::centralizer(g,x);
        assert(T::isSubgroup(g,C)&&c.size()*C.size()==size_t(g.size()));
        assert(std::binary_search(z.begin(),z.end(),x)==(c.size()==1));
        for(int a=0;a<g.size();a++)assert(std::binary_search(c.begin(),c.end(),T::conjugate(g,x,a)));
    }
    std::sort(seen.begin(),seen.end());assert(seen==T::elements(g));
}
static void allSubgroups(const Group& g,size_t expected){
    auto all=T::subgroups(g);assert(all&&all->size()==expected);
    assert(all->front()==Map{0}&&all->back()==T::elements(g));
    assert(std::set<Map>(all->begin(),all->end()).size()==expected);
    for(auto& H:*all){
        assert(T::isSubgroup(g,H)&&g.size()%H.size()==0);
        auto normalized=T::subgroup(g,H,"H");
        assert(Algebra::preserves(normalized.group,g,normalized.elements));
        auto N=T::normalizer(g,H);assert(T::isSubgroup(g,N));
        std::set<Map> conjugates;
        for(int a=0;a<g.size();a++)conjugates.insert(T::conjugate(g,H,a));
        assert(conjugates.size()*N.size()==size_t(g.size()));
        if(T::isNormal(g,H)){
            auto Q=T::quotient(g,H,"G/H");
            assert(Algebra::preserves(g,Q.group,Q.projection));
            Map kernel;for(int a=0;a<g.size();a++)if(!Q.projection[a])kernel.push_back(a);
            assert(kernel==H&&Q.group.size()*H.size()==size_t(g.size()));
        }
    }
    for(int p:{2,3,5,7}){
        auto sylow=T::sylow(g,p);assert(sylow&&!sylow->empty());
        auto pOrder=T::sylowOrder(g.size(),p);
        assert(sylow->size()%p==1&&((g.size()/pOrder)%sylow->size()==0));
        std::set<Map> actual(sylow->begin(),sylow->end());
        for(int a=0;a<g.size();a++)assert(actual.contains(T::conjugate(g,sylow->front(),a)));
        for(auto& H:*sylow)assert(H.size()==size_t(pOrder));
        for(auto& K:*all){
            size_t k=K.size();while(k%p==0)k/=p;
            if(k!=1)continue;
            bool inSylow=false;
            for(auto& H:*sylow)inSylow|=std::includes(H.begin(),H.end(),K.begin(),K.end());
            assert(inSylow);
        }
    }
}
static void series(const Group& g,const Map& derivedOrders,const Map& factorOrders){
    auto D=T::derivedSeries(g);Map orders;
    for(auto& H:D)orders.push_back(int(H.size()));
    assert(orders==derivedOrders);
    for(size_t i=1;i<D.size();i++)assert(T::isNormalIn(g,D[i],D[i-1]));
    assert(T::derivedSubgroup(g,D.back())==D.back());
    auto chain=T::compositionSeries(g);assert(chain&&chain->front()==T::elements(g)&&chain->back()==Map{0});
    Map factors;
    for(size_t i=1;i<chain->size();i++){
        auto K=chain->at(i-1),H=chain->at(i);
        assert(T::isNormalIn(g,H,K));
        auto parent=T::subgroup(g,K);Map local;
        for(int x:H)local.push_back(int(std::lower_bound(parent.elements.begin(),parent.elements.end(),x)-parent.elements.begin()));
        auto q=T::quotient(parent.group,local);
        auto all=T::subgroups(q.group);assert(all);
        int normals=0;for(auto& M:*all)normals+=T::isNormal(q.group,M);
        assert(normals==2);
        factors.push_back(q.group.size());
    }
    std::sort(factors.begin(),factors.end());assert(factors==factorOrders);
}
static void cosets(const Group& g,const Map& H){
    auto c=T::leftCosets(g,H);
    assert(c.classes.front()==H&&c.projection[0]==0&&c.representatives.front()==0);
    for(int x=0;x<g.size();x++){
        auto f=T::cosetAction(g,H,x);
        assert(T::validPermutation(f));
        for(int y=0;y<g.size();y++){
            auto b=T::cosetAction(g,H,y);
            auto m=T::cosetAction(g,H,g.mul(x,y));
            for(size_t j=0;j<m.size();j++)assert(m[j]==f[b[j]]);
        }
        assert(f.front()==c.projection[x]);
    }
}
static void permutations(){
    auto S3=T::permutations(3),S4=T::permutations(4),A4=T::permutations(4,true),A5=T::permutations(5,true),S5=T::permutations(5);
    assert(S3.size()==6&&S4.size()==24&&A4.size()==12&&A5.size()==60&&S5.size()==120);
    assert(T::cycleNotation({1,2,0,3})=="(123)");
    assert(T::cycleType(4,{1,2,0,3})==Map({3,1}));
    assert(T::permutationParity({1,0,2,3})==1);
    auto ps=T::permutationElements(5);
    Map sign;
    for(auto& p:ps)sign.push_back(T::permutationParity(p));
    assert(Algebra::preserves(S5,T::cyclic(2),sign));
    assert(T::isNormal(S5,Algebra::kernel({1,2,sign})));
    for(auto& g:{S3,S4,A4,A5,S5})conjugation(g);
    assert(sizes(T::conjugacyClasses(A5))==Map({1,12,12,15,20}));
    assert(sizes(T::conjugacyClasses(S5))==Map({1,10,15,20,20,24,30}));
    allSubgroups(S3,6);allSubgroups(S4,30);allSubgroups(A4,10);allSubgroups(A5,59);allSubgroups(S5,156);
    series(S3,{6,3,1},{2,3});
    series(S4,{24,12,4,1},{2,2,2,3});
    series(A5,{60},{60});
    series(S5,{120,60},{2,60});
    cosets(S3,T::generated(S3,{1}));
    Workspace w;int G=w.add(S5);auto kernel=Algebra::kernel({1,2,sign});auto a=T::subgroup(S5,kernel,"A_5");int N=w.add(a.group);
    auto q=T::quotient(S5,kernel,"S_5/A_5");int Q=w.add(q.group);
    w.link(N,G,a.elements);w.link(G,Q,q.projection);roundtrip(w);
}
static void products(){
    auto c3=T::cyclic(3),c2=T::cyclic(2);
    auto direct=T::directProduct(c3,c2);
    auto semi=T::semidirectProduct(c3,c2,{{0,1,2},{0,2,1}});
    assert(direct.size()==6&&semi.size()==6);
    assert(T::center(direct).size()==6&&T::center(semi)==Map{0});
    assert(T::isNormal(semi,{0,1,2})&&!T::isNormal(semi,{0,3}));
    Map kernMap{0,0,0,1,1,1};
    assert(Algebra::preserves(semi,c2,kernMap)&&Algebra::preserves(c3,semi,{0,1,2}));
    assert(Algebra::preserves(c2,semi,{0,3}));
    auto bigger=T::directProduct(T::dihedral(4),T::cyclic(2));assert(bigger.size()==16&&T::validGroup(bigger));
    allSubgroups(T::dihedral(4),10);
    allSubgroups(Algebra::quaternion(),6);
    Workspace w;int N=w.add(c3),H=w.add(c2),E=w.add(semi);
    w.link(N,E,{0,1,2});w.link(E,H,kernMap);w.link(H,E,{0,3});
    int D=w.add(direct);w.link(D,N,{0,1,2,0,1,2});w.link(D,H,kernMap);
    roundtrip(w);
    rejects([&]{T::semidirectProduct(c3,c2,{{0,1,2},{0,0,0}});});
    rejects([&]{T::semidirectProduct(c3,T::cyclic(3),{{0,1,2},{0,2,1},{0,1,2}});});
}
static void legacyRealization(){
    // The existing Workspace kernel/cokernel tools must work for the groups
    // newly available in Chapter IV, not just for two-generator models.
    Map tbl;for(int a=0;a<16;a++)for(int b=0;b<16;b++)tbl.push_back(a^b);
    auto elementary=T::fromTable(16,tbl);
    Workspace w;int G=w.add(elementary);int H=w.subobject(G,{0,1,2,3,4,5,6,7});
    auto &sub=w.objects.at(w.arrows.at(H).from);
    assert(sub.generators.size()==3&&Algebra::extend(sub,sub,sub.generators,sub.generators)==T::elements(sub));
    int N=w.subobject(G,{0,8}),P=w.cokernel(N);auto &q=w.objects.at(w.arrows.at(P).to);
    assert(q.size()==8&&q.generators.size()==3&&Algebra::kernel(w.arrows.at(P))==Map({0,8}));
    assert(Algebra::extend(q,q,q.generators,q.generators)==T::elements(q));
    roundtrip(w);

    // Dicyclic group of order 12 is not A4. Its two-generator subquotient
    // must keep its exact table, and may not acquire the A4 name by size.
    tbl.clear();for(int a=0;a<12;a++)for(int b=0;b<12;b++){int j=a/6,k=b/6;tbl.push_back((a%6+(j?-1:1)*(b%6)+3*j*k+6)%6+6*((j+k)%2));}
    auto dic=T::fromTable(12,tbl),product=T::directProduct(dic,T::cyclic(2));
    Map all=T::elements(product),half(12);std::iota(half.begin(),half.end(),0);
    auto r=Algebra::realize(product,half,all,12);
    assert(r.group.kind==Kind::Tabulated&&r.group.alias!="A4"&&Algebra::preserves(r.group,product,r.elements));
    auto S4=T::permutations(4);auto ps=T::permutationElements(4);Map even;
    for(size_t i=0;i<ps.size();i++)if(!T::permutationParity(ps[i]))even.push_back(int(i));
    auto A4=Algebra::realize(S4,even,T::elements(S4),12);
    assert(A4.group.alias=="A4"&&Algebra::preserves(A4.group,S4,A4.elements));
}
static void bounds(){
    auto g=T::permutations(4);
    assert(!T::subgroups(g,1)&&!T::sylow(g,2,1)&&!T::compositionSeries(g,1));
    assert(T::sylow(T::cyclic(8),2,1)==std::vector<Map>{T::elements(T::cyclic(8))});
    assert(T::sylow(T::cyclic(8),3,1)==std::vector<Map>{{0}});
    assert(!T::subgroups(T::cyclic(256)));
    assert(!T::isSubgroup(g,{0,-1})&&!T::isSubgroup(g,{0,99}));
    rejects([&]{T::subgroup(g,{0,99});});
    rejects([&]{T::generated(g,{99});});
    rejects([&]{T::quotient(T::permutations(3),{0,1});});
    rejects([&]{T::sylow(g,4);});
    rejects([&]{T::permutations(6);});
    rejects([&]{T::fromTable(2,{0,1,0,1});});
    rejects([&]{T::fromTable(2,{0,1,1,9});});
    auto trivial=T::permutations(1,true);assert(trivial.size()==1&&T::subgroups(trivial)==std::vector<Map>{{0}});
}
int main(){
    permutations();products();legacyRealization();bounds();
    std::puts("Group theory: exact conjugation/cosets, S3/S4/A4/A5/S5 subgroup lattices and Sylow checks, composition/derived series, products and validated actions, scene roundtrip and bounded failure");
}
