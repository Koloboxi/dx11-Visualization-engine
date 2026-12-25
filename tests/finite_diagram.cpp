#include "../source/graphics/MathSceneIO.h"
#include <cassert>
#include <iostream>
using namespace Algebra;
using namespace FiniteDiagram;
int main(){
    Workspace w;
    int a=w.add(carrier(3,Morph::Function)),b=w.add(carrier(2,Morph::Function)),z=w.add(carrier(2,Morph::Function));
    int f=w.link(a,z,{0,1,1},false,Morph::Function),g=w.link(b,z,{1,0},false,Morph::Function);
    Diagram span{{a,b,z},{{0,2,f},{1,2,g}}};
    auto p=buildLimit(w,span);assert(p.exact&&w.objects.at(p.object).size()==3&&validDiagramConstruction(w,p.object));
    for(int x=0;x<w.objects.at(p.object).size();x++)assert(w.arrows.at(f).image[w.arrows.at(p.arrows[0]).image[x]]==w.arrows.at(g).image[w.arrows.at(p.arrows[1]).image[x]]);
    int x=w.add(carrier(2,Morph::Function)),xa=w.link(x,a,{1,0},false,Morph::Function),xb=w.link(x,b,{0,1},false,Morph::Function);
    auto u=universal(w,p.object,{xa,xb});assert(u&&u->exact&&u->image.size()==2);int pu=addMediator(w,*u);assert(validMediator(w,pu));
    assert(!universal(w,p.object,{xa,w.link(x,b,{1,1},false,Morph::Function)}));
    int f2=w.link(a,z,{1,0,0},false,Morph::Function);Diagram parallel{{a,z},{{0,1,f},{0,1,f2}}};
    auto e=buildLimit(w,parallel);assert(e.exact&&w.objects.at(e.object).emptySet&&w.objects.at(e.object).size()==0);
    for(int k:e.arrows)assert(w.arrows.at(k).emptyMap&&finiteMap(w,w.arrows.at(k))&&!w.evaluate(k,{0}));
    auto q=buildColimit(w,parallel);assert(q.exact&&w.objects.at(q.object).size()==1&&validDiagramConstruction(w,q.object));
    int empty=w.add(carrier(0,Morph::Function)),ea=w.link(empty,a,{},false,Morph::Function);auto eu=universal(w,e.object,{ea});
    assert(eu&&eu->exact&&eu->image.empty());int ek=addMediator(w,*eu);assert(w.arrows.at(ek).emptyMap&&validMediator(w,ek));
    assert(!universal(w,e.object,{xa}));
    auto qu=universal(w,q.object,{w.link(z,x,{1,1},false,Morph::Function)});
    assert(qu&&qu->exact&&qu->image==Map{1});assert(validMediator(w,addMediator(w,*qu)));
    int c=w.add(carrier(2,Morph::Function)),h=w.link(a,c,{0,0,1},false,Morph::Function);
    auto push=buildColimit(w,{{a,z,c},{{0,1,f},{0,2,h}}});assert(push.exact&&w.objects.at(push.object).size()==1);
    auto terminal=buildLimit(w,{{},{}},Morph::Function);auto initial=buildColimit(w,{{},{}},Morph::Function);
    assert(w.objects.at(terminal.object).size()==1&&w.objects.at(initial.object).emptySet);
    auto tu=universal(w,terminal.object,{},a);auto iu=universal(w,initial.object,{},a);
    assert(tu&&tu->exact&&tu->image==Map({0,0,0}));assert(iu&&iu->exact&&iu->image.empty());
    addMediator(w,*tu);addMediator(w,*iu);
    auto repeated=buildLimit(w,{{b,b},{}},Morph::Function);assert(w.objects.at(repeated.object).size()==4);
    int l1=w.link(x,b,{0,1},false,Morph::Function),l2=w.link(x,b,{1,0},false,Morph::Function);
    auto ru=universalIndexed(w,repeated.object,{l1,l2},x);assert(ru&&ru->exact&&ru->image==Map({2,1}));assert(validMediator(w,addMediator(w,*ru)));
    // Exact graph in an actual ambient product, including repeated endpoints.
    auto gr=graph(w,f,"f","A","Z");assert(gr.exact&&validGraph(w,gr.object)&&w.objects.at(gr.object).labels[1]=="(x_{2},x_{2})");
    assert(w.arrows.at(gr.first).image==Map({0,1,2})&&w.arrows.at(gr.second).image==Map({0,1,1}));
    assert(graphPoint(w,gr.object,1)==std::make_pair(1.,1.));
    auto ge=graph(w,ea);assert(ge.exact&&w.objects.at(ge.object).emptySet&&validGraph(w,ge.object));
    Group real{Kind::Abstract,1,1};real.form=Form::Set;real.structure=Structure::Set;real.base="R";real.rank=1;
    int r=w.add(real);int inverse=w.byRule(r,r,Morph::Function,{});w.arrows.at(inverse).formula=RealMath::Formula("1/x");
    auto ga=graph(w,inverse);assert(!ga.exact&&validGraph(w,ga.object));
    assert(!graphPoint(w,ga.object,0)&&graphPoint(w,ga.object,2)==std::make_pair(2.,.5));
    assert(!w.evaluateReal(ga.first,0)&&!w.evaluateReal(ga.second,0)&&w.evaluateReal(ga.first,2)==2&&w.evaluateReal(ga.second,2)==.5);
    int r6=w.add(carrier(6,Morph::Ring)),r4=w.add(carrier(4,Morph::Ring)),r2=w.add(carrier(2,Morph::Ring));
    int a6=w.link(r6,r2,{0,1,0,1,0,1},false,Morph::Ring),a4=w.link(r4,r2,{0,1,0,1},false,Morph::Ring);
    auto rp=buildLimit(w,{{r6,r4,r2},{{0,2,a6},{1,2,a4}}});assert(rp.exact&&w.objects.at(rp.object).size()==12&&validDiagramConstruction(w,rp.object));
    auto mod=[](int n){auto g=carrier(n,Morph::Module);g.scalars=6;return g;};
    int m2=w.add(mod(2)),m3=w.add(mod(3)),m6=w.add(mod(6));
    int mf=w.link(m2,m6,{0,3},false,Morph::Module),mg=w.link(m3,m6,{0,2,4},false,Morph::Module);
    auto mp=buildLimit(w,{{m2,m3,m6},{{0,2,mf},{1,2,mg}}});assert(mp.exact&&w.objects.at(mp.object).size()==1&&validDiagramConstruction(w,mp.object));
    auto mc=buildColimit(w,{{m2,m6},{{0,1,mf}}});assert(mc.exact&&w.objects.at(mc.object).size()==6&&validDiagramConstruction(w,mc.object));
    auto symbol=w.add({Kind::Abstract,1,1});assert(!category(w,{{symbol},{}}));
    auto j=MathSceneIO::document(w);auto back=MathSceneIO::decode(j);assert(back.sameState(w));
    auto bad=j;for(auto& row:bad["workspace"]["objects"])if(row["id"]==p.object)row["data"]["constructionEdges"][2]=999;
    bool reject=false;try{MathSceneIO::decode(bad);}catch(...){reject=true;}assert(reject);
    back.remove(0,f);assert(!back.objects.at(p.object).constructionKind&&!back.arrows.at(pu).universalKind&&!back.objects.at(gr.object).graphOf);
    MathSceneIO::decode(MathSceneIO::document(back));
    std::cout<<"Finite diagrams: pullback, pushout, equalizer, coequalizer, initial/terminal, repeat indices, modules/rings, graphs, mediators and save/load OK\n";
}
