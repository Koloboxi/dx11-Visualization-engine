#pragma once
#include "MapPlot.h"
#include "../MathSceneIO.h"

// Numerical investigations tied to the actual semantic arrow, never to its
// displayed formula or a separate sample function. The finite interval cover
// test is an exact endpoint calculation; all function tests are numerical.
namespace AnalysisLab {
using namespace Algebra;
using RibbonVisual::S;
enum Mode { EpsilonDelta, Tail, Tangent, Riemann, Cover };
enum Evidence { Unavailable, Numerical, Counterexample, CheckedCover, FailedCover };
struct State {
    int arrow=0,mode=EpsilonDelta;
    double x=0,limit=0,epsilon=.25,delta=.5,h=.35,left=-1,right=1,coverRadius=.5;
    int tail=8,count=8,rule=1,coverCount=5;
    bool operator==(const State&)const=default;
    bool valid()const {
        auto bounded=[](double z){return std::isfinite(z)&&std::abs(z)<=10000;};
        auto positive=[](double z){return std::isfinite(z)&&z>=.000001&&z<=10000;};
        return arrow>=0&&mode>=EpsilonDelta&&mode<=Cover&&bounded(x)&&bounded(limit)&&positive(epsilon)&&
            positive(delta)&&positive(h)&&bounded(left)&&bounded(right)&&positive(coverRadius)&&
            tail>=0&&tail<=100000&&count>=1&&count<=128&&rule>=0&&rule<=2&&coverCount>=1&&coverCount<=24;
    }
};
struct Sample {double x=0,y=0;bool defined=false,inside=false;};
struct Slice {double left=0,right=0,x=0,height=0;bool defined=false;};
struct Interval {double lo=0,hi=0;};
struct Result {
    Evidence evidence=Unavailable;
    S headline,detail;
    std::vector<Sample> samples;
    std::vector<Slice> slices;
    std::vector<Interval> intervals;
    std::vector<int> chosen;
    std::optional<double> value,leftRate,rightRate,centralRate,sum,gap;
    int tested=0,bad=0,undefined=0;
};
inline const char* modeName(int mode){
    static constexpr const char* names[]={"Epsilon-delta","Sequence tail","Secant / tangent","Riemann sums","Open covers"};
    return mode>=EpsilonDelta&&mode<=Cover?names[mode]:"Unknown";
}
inline bool supports(const Workspace& w,int k,int mode){
    if(!k||!MapPlot::scalarMap(w,k))return false;
    auto& a=w.arrows.at(k);auto& g=w.objects.at(a.from);auto& t=w.objects.at(a.to);
    return MapPlot::real(t)&&(mode==Tail?g.base=="N"&&g.rank==1:MapPlot::real(g));
}
inline State bind(const Workspace& w,int k,int mode){
    State p;p.arrow=k;p.mode=mode;
    if(!supports(w,k,mode)){p.arrow=0;return p;}
    const auto& g=w.objects.at(w.arrows.at(k).from);
    if(g.form==Form::Interval){
        p.left=std::clamp(g.lo,-10000.,10000.);p.right=std::clamp(g.hi,-10000.,10000.);
        p.x=(p.left+p.right)*.5;
        p.delta=std::clamp((p.right-p.left)*.25,.000001,10000.);
        p.h=p.delta;p.coverRadius=std::clamp((p.right-p.left)*.2,.000001,10000.);
    }
    if(auto y=MapPlot::evaluateScalar(w,k,mode==Tail?1000.:p.x);y&&std::abs(*y)<=10000)p.limit=*y;
    return p;
}
inline S display(double v){return RibbonVisual::decimal(v);}
inline bool inClosedSegment(const Group& g,double l,double r) {
    return l<r&&MapPlot::allowedScalar(g,l)&&MapPlot::allowedScalar(g,r)&&
        (!MapPlot::puncturedReal(g.tex)||l*r>0);
}
// Strictly open intervals must overlap, not just touch. Greedy selection
// maximizes the right endpoint of the covered connected component at
// each step; a closed endpoint needs strict containment too.
inline Result checkCover(double left,double right,const std::vector<Interval>& intervals) {
    Result r;r.intervals=intervals;
    if(!std::isfinite(left)||!std::isfinite(right)||left>right||
       std::any_of(intervals.begin(),intervals.end(),[](auto v){return !std::isfinite(v.lo)||!std::isfinite(v.hi)||!(v.lo<v.hi);})){
        r.headline="Invalid interval data";return r;
    }
    double front=left;
    for(size_t j=0;j<=intervals.size();j++){
        int best=-1;double furthest=front;
        for(int i=0;i<int(intervals.size());i++)if(intervals[i].lo<front&&intervals[i].hi>furthest){furthest=intervals[i].hi;best=i;}
        if(best<0){
            r.evidence=FailedCover;r.gap=front;r.headline="Not a cover of the closed interval";
            r.detail="Uncovered point: "+display(front)+". Open intervals that only touch leave a gap.";return r;
        }
        r.chosen.push_back(best);front=furthest;
        if(front>right){
            r.evidence=CheckedCover;r.headline="Closed interval covered";
            r.detail="Finite subcover: "+std::to_string(r.chosen.size())+" of "+std::to_string(intervals.size())+
                " candidates (strict endpoint check). This example does not prove compactness.";return r;
        }
    }
    r.headline="Invalid cover";return r;
}
inline Result derive(const Workspace& w,const State& p) {
    Result r;
    if(!p.valid()||!supports(w,p.arrow,p.mode)){
        r.headline="Choose a compatible computable map";return r;
    }
    const auto& g=w.objects.at(w.arrows.at(p.arrow).from);
    auto eval=[&](double x){return MapPlot::evaluateScalar(w,p.arrow,x);};
    auto sample=[&](double x){
        if(!MapPlot::allowedScalar(g,x))return;
        auto y=eval(x);Sample s{x,y.value_or(0),y.has_value(),y&&std::abs(*y-p.limit)<p.epsilon};
        r.samples.push_back(s);++r.tested;
        if(!s.defined)++r.undefined;else if(!s.inside)++r.bad;
    };
    if(p.mode==EpsilonDelta||p.mode==Tail){
        if(p.mode==EpsilonDelta){
            // Punctured neighbourhood: do not infer f(a)=L, and never test
            // the excluded a or boundary a +/- delta.
            for(int i=1;i<=128;i++)for(int sign:{-1,1})
                sample(p.x+sign*p.delta*i/129.);
        }else for(int i=0;i<p.count;i++)sample(p.tail+i);
        if(!r.tested){r.headline="No domain samples in this neighbourhood";return r;}
        if(r.bad||r.undefined){
            r.evidence=r.bad?Counterexample:Unavailable;
            r.headline=r.bad?"Sampled violation found":"Undefined samples encountered";
        }else {r.evidence=Numerical;r.headline="All tested samples inside the band";}
        r.detail=std::to_string(r.tested)+" tested, "+std::to_string(r.bad)+" outside, "+
            std::to_string(r.undefined)+" undefined. Finite sampling is not a limit proof.";
    }else if(p.mode==Tangent){
        auto y=eval(p.x),l=eval(p.x-p.h),h=eval(p.x+p.h);
        r.value=y;
        if(y&&l)r.leftRate=(*y-*l)/p.h;
        if(y&&h)r.rightRate=(*h-*y)/p.h;
        if(y&&l&&h)r.centralRate=(*h-*l)/(2*p.h);
        if(!r.centralRate||!std::isfinite(*r.centralRate)||!std::isfinite(*r.leftRate)||!std::isfinite(*r.rightRate)){
            r.headline="Two-sided finite difference unavailable";
            r.detail="Need valid finite values at a-h, a and a+h.";return r;
        }
        r.samples={{p.x-p.h,*l,true,true},{p.x,*y,true,true},{p.x+p.h,*h,true,true}};
        r.evidence=Numerical;r.headline="Finite difference: "+display(*r.centralRate);
        r.detail="Left "+display(*r.leftRate)+"; right "+display(*r.rightRate)+
            ". Central secant slope is a candidate tangent, not a derivative proof.";
    }else if(p.mode==Riemann){
        if(!inClosedSegment(g,p.left,p.right)){r.headline="Choose a closed interval inside the map domain";return r;}
        double width=(p.right-p.left)/p.count,s=0;
        for(int i=0;i<p.count;i++){
            double a=p.left+i*width,b=i==p.count-1?p.right:p.left+(i+1)*width;
            double x=p.rule==0?a:p.rule==2?b:p.left+(p.right-p.left)*(double(i)+.5)/p.count;
            auto y=eval(x);r.slices.push_back({a,b,x,y.value_or(0),y.has_value()});++r.tested;
            if(y)s+=*y*(b-a);else ++r.undefined;
        }
        if(r.undefined||!std::isfinite(s)){
            r.headline="Sum unavailable: undefined sample or overflow";
            r.detail="An undefined height is not zero. Change the interval or sample rule.";return r;
        }
        r.evidence=Numerical;r.sum=s;r.headline="Signed Riemann sum: "+display(s);
        r.detail=std::to_string(p.count)+" rectangles, width "+display(width)+". This is an approximation, not an integral proof.";
    }else {
        if(!inClosedSegment(g,p.left,p.right)){r.headline="Choose a closed interval inside the map domain";return r;}
        std::vector<Interval> candidates;
        for(int i=0;i<p.coverCount;i++){
            double x=p.coverCount==1?(p.left+p.right)*.5:p.left+(p.right-p.left)*i/(p.coverCount-1);
            candidates.push_back({x-p.coverRadius,x+p.coverRadius});
        }
        r=checkCover(p.left,p.right,candidates);
    }
    return r;
}
inline S summary(const State& p){
    switch(p.mode){
    case EpsilonDelta:return "eps="+display(p.epsilon)+", delta="+display(p.delta);
    case Tail:return "n >= "+std::to_string(p.tail)+", eps="+display(p.epsilon);
    case Tangent:return "a="+display(p.x)+", h="+display(p.h);
    case Riemann:return "partition: "+std::to_string(p.count);
    case Cover:return "open cover: "+std::to_string(p.coverCount);
    default:return "";
    }
}
inline MapPlot::Options frameOptions(const Workspace& w,const State& p){
    auto o=MapPlot::defaults(w,p.arrow);
    if(p.mode==EpsilonDelta||p.mode==Tangent){
        o.center=p.x;double r=p.mode==Tangent?p.h:p.delta;
        o.radius=std::clamp(r*2.7,.00001,100000.);
    }else if(p.mode==Tail){o.center=p.tail+p.count*.4;o.radius=std::max(5.,p.count*.7);}
    else if(p.left<p.right){
        o.center=(p.left+p.right)/2;
        o.radius=(p.right-p.left)*.65+(p.mode==Cover?p.coverRadius*.8:0);
    }
    if(p.mode==EpsilonDelta||p.mode==Tail){
        o.rangeCenter=p.limit;o.rangeRadius=p.epsilon*2.6;
    }else if(p.mode==Riemann){
        // Keep the zero baseline in view even for functions strictly
        // positive or negative on the chosen integration interval.
        auto v=derive(w,p);double lo=0,hi=0;
        for(auto& q:v.slices)if(q.defined&&std::abs(q.height)<=1e9){lo=std::min(lo,q.height);hi=std::max(hi,q.height);}
        o.rangeCenter=(lo+hi)*.5;
        o.rangeRadius=std::clamp(std::max(.001,(hi-lo)*.62),.00000001,1e9);
    }
    return o;
}
inline MathSceneIO::Json encode(const State& p,const Workspace& w){
    if(p.arrow&&!w.arrows.contains(p.arrow))return nullptr;
    return {{"arrow",p.arrow},{"mode",p.mode},{"x",p.x},{"limit",p.limit},{"epsilon",p.epsilon},
        {"delta",p.delta},{"h",p.h},{"left",p.left},{"right",p.right},{"coverRadius",p.coverRadius},
        {"tail",p.tail},{"count",p.count},{"rule",p.rule},{"coverCount",p.coverCount}};
}
inline State decode(const MathSceneIO::Json& j,const Workspace& w){
    using namespace MathSceneIO;
    if(j.is_null())return {};
    State p;
    p.arrow=integer(j.at("arrow"),0,100000000);p.mode=integer(j.at("mode"),0,4);
    auto real=[&](const char* key){const auto& v=j.at(key);require(v.is_number(),"Invalid analysis parameter");return v.get<double>();};
    p.x=real("x");p.limit=real("limit");p.epsilon=real("epsilon");p.delta=real("delta");p.h=real("h");
    p.left=real("left");p.right=real("right");p.coverRadius=real("coverRadius");
    p.tail=integer(j.at("tail"),0,100000);p.count=integer(j.at("count"),1,128);
    p.rule=integer(j.at("rule"),0,2);p.coverCount=integer(j.at("coverCount"),1,24);
    require(p.valid()&&(!p.arrow||w.arrows.contains(p.arrow)),"Invalid analysis investigation");
    return p;
}
}
