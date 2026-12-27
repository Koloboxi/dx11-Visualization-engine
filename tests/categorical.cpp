#include "../source/graphics/MathSceneIO.h"
#include <cassert>
#include <iostream>
using namespace Algebra;
using namespace Categorical;
Group object(int n,Structure s=Structure::Group,int scalar=0,int action=0){
    Group g{Kind::Cyclic,n,1};g.structure=s;g.scalars=scalar;g.action=action;return g;
}
void verify(const Workspace& w,Result p){
    assert(validConstruction(w,p.object));
    for(auto edge:p.arrows){
        auto& f=w.arrows.at(edge);
        if(p.exact)assert(validMap(w.objects.at(f.from),w.objects.at(f.to),f.image,p.category));
    }
}
void constructions(){
    namespace G=GroupConstructions;
    for(int n=3;n<=12;n++){
        auto g=G::presented(2,G::parseRelations("a^"+std::to_string(n)+",b^2,bab=a^-1",2));
        assert(!g.abstract()&&g.size()==2*n&&GroupTheory::validGroup(g));
        for(auto& relation:g.relators)assert(G::substitute(g,g.presentedGenerators,relation)==0);
        Group d{Kind::Dihedral,n,2};
        auto f=extend(g,d,g.presentedGenerators,{1,n});
        assert(preserves(g,d,f)&&std::set<int>(f.begin(),f.end()).size()==size_t(2*n));
    }
    auto trivial=G::presented(1,G::parseRelations("a^6, a^5",1));
    assert(!trivial.abstract()&&trivial.size()==1);
    auto torus=G::presented(2,G::parseRelations("ab=ba",2));assert(torus.abstract());
    auto klein=G::presented(2,G::parseRelations("a^2,b^2,ab=ba",2));assert(klein.size()==4);
    Workspace w;int a=w.add(object(2,Structure::Set)),d=w.add({Kind::Dihedral,3,2});
    int inc=w.freeGroup(a),free=w.arrows.at(inc).to;
    int u=w.link(a,d,{1,3},false,Morph::Function);
    auto all=G::family(w,free,d,Morph::Group,G::Hom,"H");
    assert(all.maps.size()==36&&std::find(all.maps.begin(),all.maps.end(),Map{1,3})!=all.maps.end());
    auto ext=G::extension(w,free,u);assert(ext&&ext->type==Morph::Group);
    auto e=w.byRule(free,d,ext->type,ext->columns);
    int composite=w.combine(inc,e);
    for(int x=0;x<2;x++)assert(w.evaluate(composite,{x})==w.evaluate(u,{x}));
    assert(w.evaluate(e,{-1,2})==Map{5});
    assert(!G::extension(w,free,inc));
    int c=w.add(object(6)),b=w.add(object(3));
    auto homs=G::family(w,c,b,Morph::Group,G::Hom,"H");
    assert(homs.maps.size()==3&&homs.object.size()==3);
    assert(G::family(w,c,b,Morph::Function,G::Hom,"F").object.abstract());
    assert(G::family(w,a,a,Morph::Function,G::End,"E").maps.size()==4);
    assert(G::family(w,a,a,Morph::Function,G::Aut,"A").maps.size()==2);
    for(auto [i,aut,inn,out]:{std::array{d,6,6,1},std::array{c,2,1,2}}){
        auto t=G::family(w,i,i,Morph::Group,G::Aut,"A");
        assert(t.object.size()==aut&&GroupTheory::validGroup(t.object));
        for(int x=0;x<aut;x++)for(int y=0;y<aut;y++)for(int j=0;j<w.objects.at(i).size();j++)
            assert(t.maps[t.object.mul(x,y)][j]==t.maps[x][t.maps[y][j]]);
        assert(G::family(w,i,i,Morph::Group,G::Inn,"I").object.size()==inn);
        assert(G::family(w,i,i,Morph::Group,G::Out,"O").object.size()==out);
        w.add(t.object);
    }
    int z=w.add(torus);w.add(klein);w.add(trivial);
    int k=w.byRule(z,c,Morph::Group,{{1},{2}});
    assert(w.evaluate(k,{1,2,-1,-2})==Map{0});
    assert(MathSceneIO::decode(MathSceneIO::document(w)).sameState(w));
}
int main(){
    constructions();
    Workspace w;
    int a=w.add(object(2)),b=w.add(object(3,Structure::Set)),c=w.add(object(4,Structure::Ring));
    auto p=construct(w,{a,b,c},Product);assert(p.exact&&p.category==Morph::Function&&w.objects.at(p.object).size()==24);verify(w,p);
    int x=w.add(object(2,Structure::Set));Map legs={w.link(x,a,{1,0},false,Morph::Function),w.link(x,b,{2,0},false,Morph::Function),w.link(x,c,{3,1},false,Morph::Function)};
    auto u=universal(w,p.object,legs);assert(u&&u->image==Map({23,6})&&commutes(w,*u,u->image));
    int ue=addMediator(w,*u);assert(validMediator(w,ue)&&addMediator(w,*u)==ue);
    assert(!universal(w,p.object,{legs[0],legs[1]}));
    int y=w.add(object(2,Structure::Set));assert(!universal(w,p.object,{legs[0],legs[1],w.link(y,c,{0,1},false,Morph::Function)}));
    auto q=construct(w,{a,b,c},Coproduct);verify(w,q);assert(w.objects.at(q.object).size()==9);
    Map cocone={w.link(a,x,{0,1},false,Morph::Function),w.link(b,x,{1,0,1},false,Morph::Function),w.link(c,x,{1,0,1,0},false,Morph::Function)};
    auto v=universal(w,q.object,cocone);assert(v&&v->image==Map({0,1,1,0,1,1,0,1,0})&&commutes(w,*v,v->image));assert(validMediator(w,addMediator(w,*v)));
    int d=w.add({Kind::Dihedral,3,2});
    auto gp=construct(w,{a,c,d},Product);verify(w,gp);assert(gp.exact&&gp.category==Morph::Group&&w.objects.at(gp.object).size()==48);
    auto gc=construct(w,{a,d},Coproduct);verify(w,gc);assert(!gc.exact&&w.arrows.at(gc.arrows[0]).image.empty());
    auto gu=universal(w,gc.object,{w.link(a,a,{0,1}),w.link(d,a,{0,0,0,1,1,1})});assert(gu&&!gu->exact());assert(validMediator(w,addMediator(w,*gu)));
    int r2=w.add(object(2,Structure::Ring)),r3=w.add(object(3,Structure::Ring)),r6=w.add(object(6,Structure::Ring));
    auto rp=construct(w,{r2,r3},Product);verify(w,rp);
    auto& r=w.objects.at(rp.object);assert(r.ringUnit==3&&r.ringMul(2,4)==4&&r.ringMul(1,2)==0);
    auto rc=construct(w,{c,r6},Coproduct);verify(w,rc);assert(w.objects.at(rc.object).size()==2&&w.arrows.at(rc.arrows[0]).image==Map({0,1,0,1}));
    auto ru=universal(w,rc.object,{w.link(c,r2,{0,1,0,1},false,Morph::Ring),w.link(r6,r2,{0,1,0,1,0,1},false,Morph::Ring)});assert(ru&&ru->image==Map({0,1}));assert(validMediator(w,addMediator(w,*ru)));
    int m2=w.add(object(2,Structure::Module,6)),m3=w.add(object(3,Structure::Module,6)),m6=w.add(object(6,Structure::Module,6)),m7=w.add(object(7,Structure::Module,7));
    auto mp=construct(w,{m2,m3},Coproduct);verify(w,mp);assert(mp.exact&&mp.category==Morph::Module);
    auto mu=universal(w,mp.object,{w.link(m2,m6,{0,3},false,Morph::Module),w.link(m3,m6,{0,2,4},false,Morph::Module)});
    assert(mu&&mu->image==Map({0,3,2,5,4,1}));assert(validMediator(w,addMediator(w,*mu)));
    assert(common(w,{m2,m7})==Morph::Group);
    auto quot=w.link(c,a,{0,1,0,1},false,Morph::Group);w.arrows.at(quot).relation=Relation::Projection;
    int f=w.link(c,a,{0,1,0,1});auto factor=factorization(w,quot,f,QuotientFactor);assert(factor&&factor->image==Map({0,1}));assert(validMediator(w,addMediator(w,*factor)));
    assert(!factorization(w,quot,w.link(c,c,{0,1,2,3},true,Morph::Ring),QuotientFactor));
    auto incl=w.link(a,c,{0,2});w.arrows.at(incl).relation=Relation::Inclusion;
    auto lift=factorization(w,incl,w.link(a,c,{0,2}),InclusionFactor);assert(lift&&lift->image==Map({0,1}));assert(validMediator(w,addMediator(w,*lift)));
    assert(!factorization(w,incl,w.link(c,c,{0,1,2,3},true,Morph::Ring),InclusionFactor));
    {
        Group z{Kind::Abstract,1,1};z.base="Z";z.structure=Structure::Module;z.rank=-1;
        int x=w.add(z),y=w.add(z);
        auto sum=construct(w,{x,y},Coproduct),prod=construct(w,{x,y},Product);
        assert(validConstruction(w,sum.object)&&validConstruction(w,prod.object));
        assert(w.objects.at(sum.object).basisBlocks==2);
        auto legacySum=MathSceneIO::document(w);
        for(auto& row:legacySum["workspace"]["objects"])if(row["id"]==sum.object){
            row["data"]["rank"]=0;row["data"].erase("basisBlocks");
        }
        for(auto& row:legacySum["workspace"]["arrows"])if(row["data"]["to"]==sum.object){
            row["data"].erase("basisRule");row["data"]["rules"]={"inclusion"};
        }
        auto upgraded=MathSceneIO::decode(legacySum);
        assert(upgraded.evaluate(sum.arrows[0],{4,5})==Map({4,10}));
        assert(MathSceneIO::decode(MathSceneIO::document(upgraded)).sameState(upgraded));
        assert(w.evaluate(sum.arrows[1],{3,5})==Map({3,11}));
        assert(w.evaluate(prod.arrows[0],{2,10,3,11})==Map({2,5}));
        int diff=w.byBasis(sum.object,y,Morph::Module,{{1,1,1},{2,1,-1}});
        assert(w.evaluate(diff,{2,10,3,11})==Map({-1,5}));
        assert(w.evaluate(diff,{3,10,3,11})==Map({0,0}));
        int split=w.byBasis(x,prod.object,Morph::Module,{{1,1,2},{1,2,-1,1,1}});
        assert(w.evaluate(split,{2,3})==Map({4,6,-2,9}));
        int left=w.byBasis(x,y,Morph::Module,{{1,1,1,1,-1}});
        int twice=w.byBasis(y,y,Morph::Module,{{1,1,2}});
        auto u=universal(w,sum.object,{left,twice});assert(u);
        int combined=addMediator(w,*u);
        assert(w.evaluate(combined,{1,0,1,2,1,1})==Map({3,0}));
        z.rank=2;int finite=w.add(z);
        int extract=w.byBasis(x,finite,Morph::Module,{{1,1,1,1,0,1},{1,2,1,1,0,2}});
        assert(w.evaluate(extract,{4,0,5,1,6,2})==Map({4,5}));
        assert(!w.evaluate(diff,{2,-1})&&!w.evaluate(diff,{1}));
        assert(!w.evaluate(twice,{std::numeric_limits<int>::max(),0}));
        auto badRule=MathSceneIO::document(w);
        for(auto& row:badRule["workspace"]["arrows"])if(row["id"]==diff)row["data"]["basisRule"][0]["source"]=3;
        bool rejectedRule=false;try{MathSceneIO::decode(badRule);}catch(...){rejectedRule=true;}assert(rejectedRule);
    }
    auto j=MathSceneIO::document(w);auto back=MathSceneIO::decode(j);
    assert(back.objects==w.objects);for(auto& [key,ar]:w.arrows)assert(back.arrows.at(key).sameState(ar));
    auto bad=j;for(auto& row:bad["workspace"]["objects"])if(row["id"]==p.object)row["data"]["constructionFactors"][0]=9999;
    bool rejected=false;try{MathSceneIO::decode(bad);}catch(...){rejected=true;}assert(rejected);
    Workspace old;old.add(object(2));auto legacy=MathSceneIO::document(old);
    for(auto& row:legacy["workspace"]["objects"])for(auto field:{"constructionKind","constructionCategory","constructionFactors","constructionArrows","constructionExact","ringProducts","ringUnit"})row["data"].erase(field);
    assert(MathSceneIO::decode(legacy).objects==old.objects);
    back.remove(0,legs[0]);assert(!back.arrows.at(ue).universalKind);
    back.remove(0,p.arrows[0]);assert(!back.objects.at(p.object).constructionKind);
    MathSceneIO::decode(MathSceneIO::document(back));
    std::cout<<"Categorical products, coproducts, finite/symbolic universal morphisms, factorization, JSON migration/validation OK\n";
}
