#include "../source/graphics/CategoryDiagram.h"
#include "../source/graphics/FiniteDiagram.h"
#include <cassert>
#include <iostream>
using namespace CategoryDiagram;
int main(){
    for(int i=0;i<8;i++)assert(build(preset(i)).lawful());
    auto chain=preset(5);auto t=build(chain);
    assert(t.arrows.size()==6&&t.composition[t.generators[0]][t.generators[1]]>=0);
    auto parallel=preset(4);assert(build(parallel).arrows.size()==4);
    auto cycle=chain;cycle.generators.push_back({"c",2,0});bool rejected=false;
    try{build(cycle);}catch(...){rejected=true;}assert(rejected);
    auto tooMany=preset(0);for(int i=0;i<12;i++)tooMany.objects.push_back(std::to_string(i));
    for(int i=0;i<11;i++){tooMany.generators.push_back({"a",i,i+1});tooMany.generators.push_back({"b",i,i+1});}
    rejected=false;try{build(tooMany);}catch(...){rejected=true;}assert(rejected);
    Workspace w;Algebra::Group g{Algebra::Kind::Cyclic,3,1};g.structure=Algebra::Structure::Set;
    int a=w.add(g),b=w.add(g),x=w.add(g);
    auto f=createFunctor(chain,0);f.objects={a,b,x};
    f.arrows={w.link(a,b,{0,0,1},false,Morph::Function),w.link(b,x,{2,0,1},false,Morph::Function)};
    assert(validate(w,chain,f).evidence==Checked);
    int composite=t.composition[t.generators[0]][t.generators[1]];
    assert(finiteImage(w,chain,f,composite)==Map({2,2,0}));
    assert(finiteImage(w,chain,f,t.identities[0])==Map({0,1,2}));
    auto wrong=f;wrong.arrows[0]=f.arrows[1];assert(validate(w,chain,wrong).evidence==Invalid);
    auto idempotent=preset(6),involution=preset(7);auto h=createFunctor(idempotent,1);h.objects={a};
    h.arrows={w.link(a,a,{0,1,1},false,Morph::Function)};assert(validate(w,idempotent,h).evidence==Checked);
    assert(validate(w,involution,h).evidence==Invalid);
    h.arrows={w.link(a,a,{1,0,2},false,Morph::Function)};assert(validate(w,involution,h).evidence==Checked);
    assert(validate(w,idempotent,h).evidence==Invalid);
    auto cospan=preset(2);auto cfun=createFunctor(cospan,2);cfun.objects={a,a,b};
    cfun.arrows={f.arrows[0],f.arrows[0]};assert(validate(w,cospan,cfun).evidence==Checked); // distinct index positions, same image
    auto dst=preset(5);auto dt=build(dst);
    auto q=createFunctor(cospan,2);q.targetIndex=0;q.objects={1,2,3};
    q.arrows={dt.composition[dt.generators[0]][dt.generators[1]]+1,dt.generators[1]+1};
    Status status;auto im=categoryImages(cospan,dst,q,status);assert(im&&status.evidence==Checked);
    auto lim=findCone(cospan,dst,q,false);assert(lim.exhaustive&&lim.universal&&lim.universal->apex==0);
    auto colim=findCone(cospan,dst,q,true);assert(colim.exhaustive&&colim.universal&&colim.universal->apex==2);
    auto empty=preset(0),disc=preset(1);auto ef=createFunctor(empty,0);ef.targetIndex=1;
    auto no=findCone(empty,disc,ef,false);assert(no.exhaustive&&!no.universal);
    assert(findCone(empty,disc,ef,true).exhaustive&&!findCone(empty,disc,ef,true).universal);
    auto inv=createFunctor(involution,0);inv.targetIndex=1;inv.objects={1};inv.arrows={2};
    assert(!categoryImages(involution,idempotent,inv,status)&&status.evidence==Invalid);
    assert(categoryImages(involution,involution,inv,status)&&status.evidence==Checked);
    Workspace finite;Algebra::Group set{Algebra::Kind::Cyclic,2,1};set.structure=Algebra::Structure::Set;
    int a0=finite.add(set),a1=finite.add(set),z=finite.add(set);
    auto fun=createFunctor(cospan,0);fun.objects={a0,a1,z};
    fun.arrows={finite.link(a0,z,{0,1},false,Morph::Function),finite.link(a1,z,{1,0},false,Morph::Function)};
    assert(validate(finite,cospan,fun).evidence==Checked);
    FiniteDiagram::Diagram diag{fun.objects,{{0,2,fun.arrows[0]},{1,2,fun.arrows[1]}}};
    auto limit=FiniteDiagram::buildLimit(finite,diag,Morph::Function);
    assert(limit.exact&&finite.objects.at(limit.object).size()==2&&limit.arrows.size()==3);
    auto dup=createFunctor(preset(1),0);dup.objects={a0,a0};
    assert(validate(finite,preset(1),dup).evidence==Checked);
    auto product=FiniteDiagram::buildLimit(finite,{dup.objects,{}},Morph::Function);
    assert(product.exact&&finite.objects.at(product.object).size()==4);
    auto emptyCarrier=FiniteDiagram::carrier(0,Morph::Function);
    int zero=finite.add(emptyCarrier);auto efun=createFunctor(preset(4),0);
    efun.objects={zero,a0};efun.arrows={finite.link(zero,a0,{},false,Morph::Function),finite.link(zero,a0,{},false,Morph::Function)};
    assert(validate(finite,preset(4),efun).evidence==Checked);
    Records records;records.categories={chain,involution,cospan};records.functors={f,h,cfun,q};
    auto js=encode(records,w);assert(decode(js,w)==records);
    auto bad=js;bad["functors"][0]["arrows"][0]=999;rejected=false;
    try{decode(bad,w);}catch(...){rejected=true;}assert(rejected);
    auto back=decode(js,w);w.remove(0,f.arrows[0]);back.prune(w);
    assert(back.functors[0].arrows[0]==0&&back.functors[2].arrows[1]==0&&back.functors[3].arrows==q.arrows);
    back.deleteCategory(0);assert(back.functors.size()==2&&back.functors[0].index==0&&back.functors[1].index==1);
    std::cout<<"Finite categories: identities/composition laws; cycle/path caps; typed functors and relation validation; exhaustive finite cones; no-limit cases; scene record round-trip OK\n";
}
