#include "../source/graphics/TensorAtlas.h"
#include "../source/graphics/MathSceneIO.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace TensorAtlas;int checked=0,examples=0;
    for(const auto& id:ids){
        auto check=[&](bool example,const Inputs& p){
            try{
                auto s=build(id,example,p);assert(s&&s->steps.size()==3&&!s->w.objects.empty());
                for(const auto& [i,g]:s->w.objects)assert(s->nodes.contains(i));
                for(const auto& [i,f]:s->w.arrows)assert(s->edges.contains(i));
                for(const auto& step:s->steps){for(int i:step.arrows)assert(s->w.arrows.contains(i));assert(step.status(s->w)!=Evidence::Mismatch&&step.status(s->w)!=Evidence::Unchecked);if(step.equality.first){assert(step.status(s->w)==Evidence::Exact);checked++;}}
                auto doc=MathSceneIO::document(s->w);auto w=MathSceneIO::decode(doc);assert(w.sameState(s->w));if(example)examples++;
            }catch(const std::exception& e){std::cerr<<id<<" p="<<p.prime<<" rank="<<p.rank<<" other="<<p.otherRank<<" degree="<<p.degree<<" integral="<<p.integral<<": "<<e.what()<<"\n";throw;}
        };
        Inputs p;check(false,p);check(true,p);p.prime=3;p.rank=2;p.otherRank=2;p.degree=2;p.m=6;p.n=8;check(true,p);p.prime=2;p.rank=2;p.otherRank=1;p.degree=3;p.m=5;p.n=7;check(true,p);if(integerBasis(id)){p.integral=true;check(true,p);}
        std::cout<<id<<" OK\n";
    }
    auto dimensions=ranksExample(Inputs{});assert(dimensions.w.objects.size()==5);
    auto matrix=balancedExample();assert(matrix.steps.front().arrows.size()==1);assert(matrix.w.objects.at(matrix.w.arrows.at(matrix.steps.front().arrows.front()).from).size()==16);assert(matrix.steps[1].status(matrix.w)==Evidence::Exact);
    auto equality=matrix.steps[1].equality;assert(matrix.w.objects.at(matrix.w.arrows.at(equality.first).from).size()==256);assert(checked>=30);
    std::cout<<ids.size()<<" general cards and "<<examples<<" editable example variants, "<<checked<<" current finite equalities checked and scene roundtrips passed\n";
}
