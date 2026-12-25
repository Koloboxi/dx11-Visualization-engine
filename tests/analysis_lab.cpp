#include "../source/graphics/gui/AnalysisLab.h"
#include <cassert>
#include <iostream>

int main(){
    using namespace Algebra;
    using namespace AnalysisLab;
    Workspace w;
    auto number=[&](const char* base){
        Group g{Kind::Abstract,1,1};g.structure=Structure::Set;g.form=Form::Set;
        g.base=base;g.rank=1;return w.add(g);
    };
    int R=number("R"),S=number("R"),N=number("N");
    auto fun=[&](int a,int b,const char* expr){
        int k=w.byRule(a,b,Morph::Function,{});
        w.arrows.at(k).formula=RealMath::Formula(expr);assert(w.arrows.at(k).formula.valid());
        return k;
    };
    int square=fun(R,S,"x^2"),sequence=fun(N,S,"(-1)^x/(x+1)"),constant=fun(R,S,"-2");
    auto p=bind(w,square,EpsilonDelta);p.x=0;p.limit=0;p.epsilon=.25;p.delta=.4;
    auto clean=derive(w,p);
    assert(clean.evidence==Numerical&&clean.tested==256&&clean.bad==0);
    for(const auto& v:clean.samples)assert(v.x!=0&&std::abs(v.x)<p.delta);
    p.delta=1;auto failure=derive(w,p);assert(failure.evidence==Counterexample&&failure.bad>0);
    int pole=fun(R,S,"1/x");
    p=bind(w,pole,EpsilonDelta);p.x=0;p.limit=0;p.delta=.5;
    assert(derive(w,p).evidence==Counterexample);
    p=bind(w,sequence,Tail);p.limit=0;p.epsilon=.1;p.tail=0;p.count=3;
    assert(derive(w,p).evidence==Counterexample&&derive(w,p).tested==3);
    p.tail=20;p.count=16;auto tail=derive(w,p);assert(tail.evidence==Numerical&&tail.bad==0&&tail.samples.front().x==20&&tail.samples.back().x==35);
    p.epsilon=1e-6;assert(derive(w,p).evidence==Counterexample);
    p=bind(w,square,Tangent);p.x=2;p.h=.5;auto tangent=derive(w,p);
    assert(tangent.centralRate&&*tangent.centralRate==4&&*tangent.leftRate==3.5&&*tangent.rightRate==4.5);
    int cusp=fun(R,S,"abs(x)");p=bind(w,cusp,Tangent);p.x=0;
    auto cuspResult=derive(w,p);assert(cuspResult.evidence==Numerical&&*cuspResult.leftRate==-1&&*cuspResult.rightRate==1&&*cuspResult.centralRate==0);
    p=bind(w,pole,Tangent);p.x=0;assert(derive(w,p).evidence==Unavailable);
    p=bind(w,square,Riemann);p.left=0;p.right=1;p.count=4;p.rule=0;
    assert(std::abs(*derive(w,p).sum-.21875)<1e-12);
    p.rule=1;assert(std::abs(*derive(w,p).sum-.328125)<1e-12);
    p.rule=2;assert(std::abs(*derive(w,p).sum-.46875)<1e-12);
    p=bind(w,constant,Riemann);p.left=-1;p.right=1;p.count=8;
    auto signedSum=derive(w,p);assert(signedSum.sum&&*signedSum.sum==-4&&signedSum.slices.size()==8);
    auto opts=frameOptions(w,p);assert(opts.rangeCenter+opts.rangeRadius>=0&&opts.rangeCenter-opts.rangeRadius<=-2);
    p=bind(w,pole,Riemann);p.left=-1;p.right=1;p.count=3;p.rule=1;
    auto singular=derive(w,p);assert(!singular.sum&&singular.undefined==1);
    p.left=2;p.right=1;assert(derive(w,p).evidence==Unavailable);
    p=bind(w,square,Cover);p.left=-1;p.right=1;p.coverCount=5;p.coverRadius=.4;
    auto ok=derive(w,p);assert(ok.evidence==CheckedCover&&ok.chosen.size()==5);
    p.coverRadius=.25;auto gap=derive(w,p);assert(gap.evidence==FailedCover&&gap.gap&&*gap.gap==-.75);
    assert(checkCover(0,1,{{-1,0},{0,2}}).evidence==FailedCover);
    assert(checkCover(0,1,{{-1,1}}).evidence==FailedCover);
    auto redundant=checkCover(0,1,{{-1,.5},{-.5,1.5},{.6,2}});
    assert(redundant.evidence==CheckedCover&&redundant.chosen.size()==1&&redundant.chosen.front()==1);
    auto json=encode(p,w);assert(decode(json,w)==p);
    json["epsilon"]=0;try{decode(json,w);assert(false);}catch(const std::exception&){}
    assert(!supports(w,sequence,Tangent)&&!supports(w,square,Tail));
    // A changed semantic arrow immediately changes the investigation,
    // with no stale copied expression.
    p=bind(w,square,Riemann);p.left=0;p.right=1;p.count=10;
    auto changed=w.arrows.at(square);changed.formula=RealMath::Formula("2");
    w.replace(square,changed);assert(std::abs(*derive(w,p).sum-2)<1e-12);
    w.remove(0,square);assert(derive(w,p).evidence==Unavailable&&encode(p,w).is_null());
    std::cout<<"Analysis labs: strict punctured samples, real sequence tails, one-sided rates, signed sums, strict finite open covers, invalidation and JSON OK\n";
}
