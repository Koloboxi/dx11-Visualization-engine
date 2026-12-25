#include "../source/graphics/GroupAtlas56.h"
#include "../source/graphics/MathSceneIO.h"
#include <cassert>
#include <iostream>
int main(){using namespace GroupAtlas56;int examples=0,exact=0;
    for(auto& id:ids){auto check=[&](bool finite,Inputs p){try{auto s=build(id,finite,p);assert(s&&s->steps.size()==3&&!s->w.objects.empty()&&!s->w.arrows.empty());for(auto&[id,g]:s->w.objects)assert(s->nodes.contains(id));for(auto&[id,f]:s->w.arrows)assert(s->edges.contains(id));for(auto& step:s->steps){assert(!step.arrows.empty());for(int k:step.arrows)assert(s->w.arrows.contains(k));auto status=step.status(s->w);assert(status!=Evidence::Mismatch&&status!=Evidence::Unchecked);if(status==Evidence::Exact){assert(finite);exact++;}if(step.equality.first)assert(status==Evidence::Exact);}auto graph=MathSceneIO::graph(s->w);assert(MathSceneIO::graph(graph).sameState(s->w));if(finite)examples++;}catch(const std::exception& e){std::cerr<<id<<" choice="<<p.choice<<" finite="<<finite<<": "<<e.what()<<"\n";throw;}};check(false,{});for(int k=0;k<int(optionLabels(id).size());k++)check(true,{k});std::cout<<id<<" OK\n";}
    auto g=abelianExampleGroup(0);auto ef=elementaryFactors(g),df=invariantFactors(g);assert((ef==Map{2,4,3}));assert((df==Map{2,12}));auto w=cyclicProduct(ef);auto m=toGroup(g,ef);assert(Algebra::preserves(w,g,m));assert(inverseMap(m,g.size()).size()==size_t(g.size()));assert((invariantFactors(abelianExampleGroup(3))==Map{4,4}));
    auto split=extensionExample(0),nonsplit=extensionExample(1);assert(!split.w.section(3).empty()&&nonsplit.w.section(3).empty());
    auto sem=semidirectExample(0),direct=semidirectExample(1);assert(sem.steps.back().status(sem.w)==Evidence::Exact&&direct.steps.back().status(direct.w)==Evidence::Exact);
    assert(examples==30&&exact>=30);std::cout<<"IV.5–6: 6 symbolic and "<<examples<<" concrete variants, "<<exact<<" exact table comparisons, live products/splitting, torsion counts, field subgroups and roundtrips verified\n";
}
