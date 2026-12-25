#include "../source/graphics/GroupAtlas34.h"
#include "../source/graphics/MathSceneIO.h"
#include <cassert>
#include <iostream>
int main(){using namespace GroupAtlas34;int concrete=0,equalities=0;
    for(auto& id:ids){for(int k=-1;k<int(optionLabels(id).size());++k){
        Inputs p;p.choice=std::max(k,0);try{auto s=build(id,k>=0,p);assert(s&&s->steps.size()==3&&!s->w.objects.empty());
        for(auto& [x,g]:s->w.objects){assert(s->nodes.contains(x));if(!g.set()&&!g.abstract())assert(GT::validGroup(g));}
        for(auto& [x,f]:s->w.arrows){assert(s->edges.contains(x));if(!s->w.objects.at(f.from).abstract())assert(validMap(s->w.objects.at(f.from),s->w.objects.at(f.to),f.image,f.type));}
        for(auto& step:s->steps){assert(!step.arrows.empty());for(int x:step.arrows)assert(s->w.arrows.contains(x));assert(step.status(s->w)!=Evidence::Mismatch&&step.status(s->w)!=Evidence::Unchecked);if(step.equality.first){assert(step.status(s->w)==Evidence::Exact);equalities++;}}
        auto restored=MathSceneIO::decode(MathSceneIO::document(s->w));assert(restored.sameState(s->w));if(k>=0)concrete++;
        }catch(const std::exception& e){std::cerr<<id<<" choice="<<k<<": "<<e.what()<<"\n";throw;}
    }std::cout<<id<<" OK\n";}
    assert(concrete>=30&&equalities>=20);assert(!GroupAtlas34::build("IV.3.9",true,Inputs{}));assert(!build("IV.3.1",true,Inputs{3}));
    // Regression: finite witness is a live comparison, not a stored badge.
    auto s=cycleExample(1);auto e=s.steps.back().equality;assert(s.steps.back().status(s.w)==Evidence::Exact);s.w.arrows.at(e.first).image[0]=0;assert(s.steps.back().status(s.w)==Evidence::Mismatch);
    // Independent known group-theoretic results and counterexamples.
    assert(GT::derivedSeries(GT::permutations(4)).back().size()==1);assert(GT::derivedSeries(GT::permutations(5)).back().size()==60);
    assert(GT::conjugacyClasses(GT::permutations(4,true)).size()==4);assert(GT::conjugacyClasses(GT::permutations(5,true)).size()==5);
    std::cout<<ids.size()<<" general cards, "<<concrete<<" editable variants, "<<equalities<<" live finite equalities and JSON roundtrip PASS\n";
}
