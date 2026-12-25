#pragma once
#include "../Algebra.h"
#include "StudyVisual.h"
#include <optional>

// A graph is a projection of actual Workspace evaluations, never a guess
// from a LaTeX caption or a symbolic relation. Infinite domains are sampled.
namespace MapPlot {
using namespace Algebra;
using RibbonVisual::S;
enum class Kind { None, Continuous, Natural, Integer, Rational, Finite, Coordinate };
struct Options {
    double center=0,radius=3.141592653589793,rangeCenter=0,rangeRadius=0;
    int xCoordinate=0,yCoordinate=0,slice=0,denominator=4;
    bool scatter=false;
};
enum Mode { Bands, Plot, Hybrid };
struct Point {double x=0,y=0;Map input,output;bool valid=false;};
struct Data {
    Kind kind=Kind::None;
    int arrow=0,xdim=1,ydim=1,xCoordinate=0,yCoordinate=0;
    double lo=-1,hi=1,bottom=-1,top=1;
    bool sourceIndex=false,targetIndex=false,scatter=false;
    int slice=0;
    std::vector<Point> points;
    std::vector<std::pair<size_t,size_t>> segments;
};
inline bool puncturedReal(const S& label){
    return label=="R^*"||label=="R*"||label=="\\mathbb{R}^*"||label=="\\mathbb{R}^{*}"||
        label=="\\mathbb{R}^\\times"||label=="\\mathbb{R}^{\\times}";
}
inline bool scalar(const Group& g){
    return g.abstract()&&!g.freeWord&&!g.symbolicFree&&g.rank==1&&
        (g.base=="R"||g.base=="Q"||g.base=="Z"||g.base=="N"||g.form==Form::Interval);
}
inline bool real(const Group& g){return scalar(g)&&(g.base=="R"||g.form==Form::Interval);}
inline bool coordinate(const Group& g){
    return g.abstract()&&!g.freeWord&&!g.symbolicFree&&g.rank>=1&&g.rank<=26&&
        (g.base=="Z"||g.base=="Q"||g.base=="R"||g.base=="C"||g.base=="N");
}
inline bool allowedScalar(const Group& g,double x){
    if(!scalar(g)||!std::isfinite(x)||puncturedReal(g.tex)&&x==0)return false;
    if(g.form==Form::Interval){
        if(x<g.lo||x>g.hi||g.tex.starts_with("(")&&x==g.lo||g.tex.ends_with(")")&&x==g.hi)return false;
    }
    if(g.base=="N")return x>=0&&std::floor(x)==x;
    if(g.base=="Z")return std::floor(x)==x&&(g.integerStep?std::fmod(x,g.integerStep)==0:x==0);
    // Rational-valued formulas are stored as floating approximations; no
    // irrationality/rationality assertion is inferred from a double.
    return true;
}
inline bool scalarMap(const Workspace& w,int id,int depth=0){
    if(depth>64||!w.arrows.contains(id))return false;
    auto& a=w.arrows.at(id);if(a.type==Morph::Formal)return false;
    if(!scalar(w.objects.at(a.from))||!scalar(w.objects.at(a.to)))return false;
    if(a.first)return scalarMap(w,a.first,depth+1)&&scalarMap(w,a.second,depth+1);
    return a.formula.valid()||!a.polynomial.empty()||a.path.empty()||a.relation==Relation::Inclusion;
}
inline std::optional<double> evaluateScalar(const Workspace& w,int id,double x,int depth=0){
    if(!scalarMap(w,id,depth))return {};
    auto& a=w.arrows.at(id);if(!allowedScalar(w.objects.at(a.from),x))return {};
    std::optional<double> y;
    if(a.first){auto u=evaluateScalar(w,a.first,x,depth+1);if(u)y=evaluateScalar(w,a.second,*u,depth+1);}
    else if(a.relation==Relation::Inclusion&&!a.formula.valid()&&a.polynomial.empty())y=x;
    else y=w.evaluateReal(id,x);
    if(!y||!allowedScalar(w.objects.at(a.to),*y))return {};
    return y;
}
inline bool indexedMap(const Workspace& w,int id,int depth=0){
    if(depth>64||!w.arrows.contains(id))return false;
    auto& a=w.arrows.at(id);if(a.type==Morph::Formal)return false;
    auto& g=w.objects.at(a.from);auto& h=w.objects.at(a.to);
    if((g.abstract()&&!coordinate(g))||(h.abstract()&&!coordinate(h)))return false;
    if(a.first)return indexedMap(w,a.first,depth+1)&&indexedMap(w,a.second,depth+1);
    if(a.formula.valid()||!a.polynomial.empty())return false;
    // The path-empty identity is an actual rule for supported carriers.
    return !a.image.empty()||!a.columns.empty()||a.path.empty();
}
inline Kind kind(const Workspace& w,int id){
    if(!w.arrows.contains(id))return Kind::None;
    auto& a=w.arrows.at(id);auto& g=w.objects.at(a.from),&h=w.objects.at(a.to);
    if(scalarMap(w,id)){
        if(g.base=="N")return Kind::Natural;
        if(g.base=="Z")return Kind::Integer;
        if(g.base=="Q")return Kind::Rational;
        return real(g)&&real(h)?Kind::Continuous:Kind::Rational;
    }
    if(indexedMap(w,id)){
        if(!g.abstract())return Kind::Finite;
        if(g.base=="N"&&g.rank==1)return Kind::Natural;
        if(g.base=="Z"&&g.rank==1&&(!h.abstract()||h.rank==1))return Kind::Integer;
        return Kind::Coordinate;
    }
    return Kind::None;
}
inline Options defaults(const Workspace& w,int id){
    Options o;auto k=kind(w,id);
    auto& g=w.objects.at(w.arrows.at(id).from);
    if(k==Kind::Finite){o.center=std::max(1,g.size()-1)*.5;o.radius=o.center;}
    if(g.form==Form::Interval&&g.hi>g.lo){o.center=(g.lo+g.hi)*.5;o.radius=(g.hi-g.lo)*.5;}
    if(k==Kind::Natural){o.center=16;o.radius=16;}
    if(k==Kind::Integer||k==Kind::Coordinate){o.radius=6;}
    if(k==Kind::Rational)o.radius=4;
    return o;
}
inline S caption(Kind k){
    switch(k){
        case Kind::Continuous:return "Sampled curve";
        case Kind::Natural:return "Natural indices";
        case Kind::Integer:return "Integer points";
        case Kind::Rational:return "Scalar samples";
        case Kind::Finite:return "Finite elements (indices)";
        case Kind::Coordinate:return "Coordinate samples";
        default:return "No computable graph";
    }
}
inline void constrainDomain(const Group& g,Kind k,double& lo,double& hi){
    double span=std::clamp(hi-lo,.00002,200000.);
    if(k==Kind::Natural||k==Kind::Integer||k==Kind::Finite||k==Kind::Coordinate)span=std::max(1.,span);
    double lower=-200000,upper=200000;
    if(g.abstract()&&g.base=="N")lower=0;
    if(!g.abstract()){lower=0;upper=std::max(1,g.size()-1);}
    if(g.form==Form::Interval){
        lower=g.lo;upper=g.hi;
        if(!(upper>lower)){lo=lower;hi=lower+1;return;}
    }
    span=std::min(span,upper-lower);
    double center=(lo+hi)*.5;
    center=std::clamp(center,lower+span*.5,upper-span*.5);
    lo=center-span*.5;hi=center+span*.5;
}
inline Data build(const Workspace& w,int id,Options o){
    Data d;d.arrow=id;d.kind=kind(w,id);if(d.kind==Kind::None)return d;
    auto& a=w.arrows.at(id);auto& g=w.objects.at(a.from);auto& h=w.objects.at(a.to);
    bool numeric=scalarMap(w,id);
    d.sourceIndex=!g.abstract();d.targetIndex=!h.abstract();
    d.xdim=g.abstract()&&coordinate(g)?g.rank:1;d.ydim=h.abstract()&&coordinate(h)?h.rank:1;
    d.xCoordinate=std::clamp(o.xCoordinate,0,d.xdim-1);d.yCoordinate=std::clamp(o.yCoordinate,0,d.ydim-1);
    d.scatter=o.scatter&&d.xdim>1&&!numeric;d.slice=std::clamp(o.slice,-64,64);
    if(!std::isfinite(o.center))o.center=0;if(!std::isfinite(o.radius))o.radius=3;
    o.center=std::clamp(o.center,-100000.,100000.);o.radius=std::clamp(o.radius,.00001,100000.);
    d.lo=o.center-o.radius;d.hi=o.center+o.radius;
    constrainDomain(g,d.kind,d.lo,d.hi);
    if(!(d.hi>d.lo))d.hi=d.lo+1;
    auto appendReal=[&](double x){
        Point p;p.x=x;auto y=evaluateScalar(w,id,x);
        if(y){p.y=*y;p.valid=true;}d.points.push_back(std::move(p));
    };
    auto appendMap=[&](double x,Map v){
        Point p;p.x=x;p.input=v;
        if(g.base=="N"&&std::any_of(v.begin(),v.end(),[](int j){return j<0;})){d.points.push_back(std::move(p));return;}
        std::optional<Map> result;
        try{result=w.evaluate(id,v);}catch(const std::exception&){return;}
        if(result&&!result->empty()&&d.yCoordinate<int(result->size())){
            p.output=*result;p.y=(*result)[d.yCoordinate];
            p.valid=h.abstract()||p.y>=0&&p.y<h.size();
            if(h.base=="N"&&std::any_of(result->begin(),result->end(),[](int j){return j<0;}))p.valid=false;
        }d.points.push_back(std::move(p));
    };
    if(d.sourceIndex){
        int first=std::max(0,int(std::ceil(d.lo))),last=std::min(g.size()-1,int(std::floor(d.hi)));
        int stride=std::max(1,(last-first+512)/512);
        for(int i=first;i<=last;i+=stride)appendMap(i,{i});
    }else if(d.kind==Kind::Continuous){
        for(int i=0;i<=320;i++)appendReal(d.lo+(d.hi-d.lo)*i/320.);
    }else {
        double tick=numeric&&d.kind==Kind::Rational?1./std::clamp(o.denominator,1,16):
            g.base=="Z"?std::max(1.,std::abs(double(g.integerStep))):1.;
        int last=int(std::floor(d.hi/tick)),first=int(std::ceil(d.lo/tick));
        int stride=std::max(1,(last-first+160)/160);
        for(int j=first;j<=last;j+=stride){
            double x=j*tick;
            if(numeric){appendReal(x);continue;}
            if(g.integerStep==0&&x!=0)continue;
            Map v(d.xdim,d.slice);v[d.xCoordinate]=int(x);
            if(g.base=="Z"&&g.integerStep>1)for(int z=0;z<d.xdim;z++)if(z!=d.xCoordinate)v[z]*=g.integerStep;
            if(!d.scatter)appendMap(x,v);
            else{int k=(d.xCoordinate+1)%d.xdim;for(int z=-3;z<=3;z++){v[k]=z*(g.base=="Z"?std::max(1,g.integerStep):1);appendMap(x,v);}}
        }
    }
    std::vector<double> ys;
    for(auto& p:d.points)if(p.valid&&std::isfinite(p.y)&&std::abs(p.y)<=1e100)ys.push_back(p.y);
    if(!ys.empty()){
        std::sort(ys.begin(),ys.end());
        // Trim pole outliers only in the dense sampled curve. For all
        // discrete sets retain the full sampled range, including extremes.
        bool trim=d.kind==Kind::Continuous&&ys.size()>50;
        size_t i=trim?ys.size()/50:0,j=ys.size()-1-i;
        d.bottom=ys[i];d.top=ys[j];
        if(!(d.top>d.bottom)){
            double margin=std::max(1.,std::abs(d.bottom)*.01);
            d.bottom-=margin;d.top+=margin;
        }
        double margin=(d.top-d.bottom)*.09;d.bottom-=margin;d.top+=margin;
    }
    if(std::isfinite(o.rangeCenter)&&std::isfinite(o.rangeRadius)&&o.rangeRadius>0){
        auto r=std::clamp(o.rangeRadius,1e-8,1e9);d.bottom=o.rangeCenter-r;d.top=o.rangeCenter+r;
    }
    if(d.kind==Kind::Continuous&&d.top>d.bottom){
        double span=d.top-d.bottom;
        for(size_t i=1;i<d.points.size();++i){
            auto& p=d.points[i-1];auto& q=d.points[i];
            if(!p.valid||!q.valid||p.y<d.bottom||p.y>d.top||q.y<d.bottom||q.y>d.top)continue;
            if(std::abs(q.y-p.y)>span*.45)continue;
            if((puncturedReal(g.tex)&&p.x*q.x<0)||(puncturedReal(h.tex)&&p.y*q.y<0))continue;
            bool safe=true;
            // Do not join across undefined probes or steep sampled jumps.
            // No finite sampling algorithm can certify global continuity.
            for(double t:{.25,.5,.75}){
                auto y=evaluateScalar(w,id,p.x+(q.x-p.x)*t);
                if(!y||*y<d.bottom||*y>d.top||
                    std::abs(*y-(p.y+(q.y-p.y)*t))>span*.055){safe=false;break;}
            }
            if(safe)d.segments.emplace_back(i-1,i);
        }
    }
    return d;
}
struct Box {float x=0,y=0,w=0,h=0;};
inline bool overlaps(Box a,Box b,float gap=6){
    return std::abs(a.x-b.x)<(a.w+b.w)*.5f+gap&&std::abs(a.y-b.y)<(a.h+b.h)*.5f+gap;
}
struct Candidate {int id;float ax,ay,bx,by;};
struct Position {int id;Box box;};
inline std::vector<Position> place(float width,float height,std::vector<Candidate> maps,std::vector<Box> blocked,int selected){
    std::stable_sort(maps.begin(),maps.end(),[&](auto a,auto b){return (a.id==selected)>(b.id==selected);});
    std::vector<Position> out;
    float w=std::clamp(width*.29f,170.f,300.f),h=std::clamp(height*.34f,118.f,210.f);
    if(width<w+12||height<h+12)return out;
    for(auto a:maps){
        float mx=(a.ax+a.bx)*.5f,my=(a.ay+a.by)*.5f,dx=a.bx-a.ax,dy=a.by-a.ay;
        float len=std::max(1.f,std::hypot(dx,dy));
        float nx=-dy/len,ny=dx/len;
        std::vector<std::pair<float,float>> tryAt;
        tryAt.emplace_back(mx,my);
        for(float k:{.6f,-.6f,1.1f,-1.1f})tryAt.emplace_back(mx+nx*w*k,my+ny*h*k);
        // Nearby free cells rather than overlapping objects or another card.
        for(int i=0;i<5;i++)for(int j=0;j<4;j++)tryAt.emplace_back((i/4.f-.5f)*(width-w-12),(j/3.f-.5f)*(height-h-12));
        std::stable_sort(tryAt.begin(),tryAt.end(),[&](auto p,auto q){
            return std::hypot(p.first-mx,p.second-my)<std::hypot(q.first-mx,q.second-my);
        });
        bool placed=false;
        for(auto [x,y]:tryAt){
            Box b{std::clamp(x,-(width-w)/2+5,(width-w)/2-5),std::clamp(y,-(height-h)/2+5,(height-h)/2-5),w,h};
            if(std::any_of(blocked.begin(),blocked.end(),[&](Box v){return overlaps(v,b);}))continue;
            out.push_back({a.id,b});blocked.push_back(b);placed=true;break;
        }
        // Dense diagrams can be zoomed/panned; don't occlude a node just
        // because no collision-free place remains for its plot card.
        if(out.size()>=6)break;
    }
    return out;
}
inline S vectorText(const Map& x){
    S s="(";for(size_t i=0;i<x.size();i++){if(i)s+=",";s+=std::to_string(x[i]);}return s+")";
}
struct Rect {
    float l,r,t,b;
    float X(double x,const Data& d)const{return l+float((x-d.lo)/(d.hi-d.lo))*(r-l);}
    float Y(double y,const Data& d)const{return b-float((y-d.bottom)/(d.top-d.bottom))*(b-t);}
};
inline Rect axes(Box b){return {b.x-b.w*.5f+37,b.x+b.w*.5f-12,b.y-b.h*.5f+26,b.y+b.h*.5f-32};}
// Local plot navigation. Domain options, not canvas geometry, are
// changed; the caller immediately rebuilds the mathematical samples.
inline bool navigate(auto& c,const Workspace& w,const Data& d,Box box,Options& o,auto& view){
    auto r=axes(box);if(r.r-r.l<=10||r.b-r.t<=10)return false;
    auto a=c.at(box.x-box.w*.5f,box.y-box.h*.5f),b=c.at(box.x+box.w*.5f,box.y+box.h*.5f);
    view.plotRects[d.arrow]={a.x,a.y,b.x,b.y};
    auto& io=ImGui::GetIO();
    bool over=c.hit(box.x,box.y,box.w*.5f,box.h*.5f);
    if(over&&ImGui::IsMouseClicked(2))view.plotDrag=d.arrow;
    bool dragging=view.plotDrag==d.arrow&&ImGui::IsMouseDown(2);
    if(!over&&!dragging)return false;
    view.plotCaptured=true;
    double lo=d.lo,hi=d.hi,bottom=d.bottom,top=d.top;
    double dx=hi-lo,dy=top-bottom;bool changed=false;
    if(over&&io.MouseWheel){
        double fx=std::clamp(double(c.mouse.x-r.l)/(r.r-r.l),0.,1.);
        double fy=std::clamp(double(r.b-c.mouse.y)/(r.b-r.t),0.,1.);
        double factor=std::pow(1.20,-double(io.MouseWheel));
        double ax=lo+fx*dx,ay=bottom+fy*dy;
        double nx=std::clamp(dx*factor,.00002,200000.);
        double ny=std::clamp(dy*factor,2e-8,2e9);
        lo=ax-fx*nx;hi=lo+nx;bottom=ay-fy*ny;top=bottom+ny;changed=true;
    }
    if(dragging&&ImGui::IsMouseDragging(2)){
        double mx=io.MouseDelta.x/(std::max(.01f,c.z)*(r.r-r.l))*(hi-lo);
        double my=io.MouseDelta.y/(std::max(.01f,c.z)*(r.b-r.t))*(top-bottom);
        lo-=mx;hi-=mx;bottom+=my;top+=my;changed|=mx!=0||my!=0;
    }
    if(!changed)return false;
    auto& g=w.objects.at(w.arrows.at(d.arrow).from);
    constrainDomain(g,d.kind,lo,hi);
    o.center=std::clamp((lo+hi)*.5,-100000.,100000.);o.radius=std::clamp((hi-lo)*.5,.00001,100000.);
    o.rangeCenter=std::clamp((bottom+top)*.5,-1e9,1e9);o.rangeRadius=std::clamp((top-bottom)*.5,1e-8,1e9);
    return true;
}
inline bool visible(const Point& p,const Data& d){return p.valid&&p.x>=d.lo&&p.x<=d.hi&&p.y>=d.bottom&&p.y<=d.top;}
inline std::optional<size_t> nearest(const Data& d,Box b,float mx,float my,float distance=11){
    auto r=axes(b);if(mx<r.l||mx>r.r||my<r.t||my>r.b)return {};
    std::optional<size_t> out;
    for(size_t i=0;i<d.points.size();i++){
        auto& p=d.points[i];if(!visible(p,d))continue;
        float dist=std::hypot(r.X(p.x,d)-mx,r.Y(p.y,d)-my);
        if(dist<distance){distance=dist;out=i;}
    }
    return out;
}
inline void draw(auto& c,const Workspace& w,const Data& d,Box b,const S& source,const S& target,const S& label,bool selected=false,bool graphObject=false){
    using namespace RibbonVisual;
    if(b.w<90||b.h<80)return;
    auto r=axes(b);float l=r.l,t=r.t;
    auto a=c.at(b.x-b.w*.5f,b.y-b.h*.5f),z=c.at(b.x+b.w*.5f,b.y+b.h*.5f);
    c.dl->AddRectFilled(a,z,IM_COL32(17,26,41,250),7*c.z);
    c.dl->AddRect(a,z,selected?fade(gold,180):fade(blue,110),7*c.z,0,1.2f*c.z);
    c.dl->PushClipRect(a,z,true);
    auto line=[&](float x,float y,float a,float q,C col,float width=1.f){c.dl->AddLine(c.at(x,y),c.at(a,q),col,std::max(.7f,width*c.z));};
    auto labelFit=[&](float x,float y,const S& text,float width,float font,C color){
        float length=MathNotation::label(nullptr,{},font,color,text);
        c.formula(x,y,text,color,font*std::min(1.f,width/std::max(1.f,length)));
    };
    S xName=d.xdim>1?"x_{"+std::to_string(d.xCoordinate+1)+"}":d.sourceIndex?"i":d.kind==Kind::Natural?"n":"x";
    S yName=d.ydim>1?"y_{"+std::to_string(d.yCoordinate+1)+"}":d.targetIndex?"j":"y";
    labelFit(b.x,b.y-b.h*.5f+12,graphObject?label+"\\subseteq "+source+"\\times "+target:label+": "+source+"\\to "+target,b.w-16,16,selected?gold:white);
    if(r.r-r.l<=10||r.b-r.t<=10){c.dl->PopClipRect();return;}
    int ticks=b.w>=350?7:4;
    auto tickStep=[&](double range,bool integer){
        double raw=range/ticks,scale=std::pow(10.,std::floor(std::log10(std::max(raw,1e-100))));
        double v=raw/scale;double step=(v<=1?1:v<=2?2:v<=5?5:10)*scale;
        return integer?std::max(1.,step):step;
    };
    bool discreteX=d.kind==Kind::Natural||d.kind==Kind::Integer||d.kind==Kind::Finite||d.kind==Kind::Coordinate;
    double dx=tickStep(d.hi-d.lo,discreteX),dy=tickStep(d.top-d.bottom,d.targetIndex||d.kind==Kind::Coordinate);
    for(int i=0;i<32;i++){
        double v=(std::ceil(d.lo/dx)+i)*dx;if(v>d.hi+dx*1e-8)break;
        float x=r.X(v,d);line(x,r.t,x,r.b,fade(muted,35));
        c.text(x,r.b+10,decimal(v),blue,b.w>=350?12:10);
    }
    for(int i=0;i<32;i++){
        double v=(std::ceil(d.bottom/dy)+i)*dy;if(v>d.top+dy*1e-8)break;
        float y=r.Y(v,d);line(r.l,y,r.r,y,fade(muted,35));
        c.text(r.l-17,y,decimal(v),mint,b.w>=350?12:10);
    }
    float originX=r.X(std::clamp(0.,d.lo,d.hi),d),originY=r.Y(std::clamp(0.,d.bottom,d.top),d);
    line(r.l,originY,r.r,originY,blue,1.6f);line(originX,r.t,originX,r.b,mint,1.6f);
    c.tip(r.r,originY,1,0,blue);c.tip(originX,r.t,0,-1,mint);
    labelFit(r.r-10,std::clamp(originY-12,r.t+9,r.b-12),xName,30,14,blue);
    labelFit(std::clamp(originX+15,r.l+15,r.r-15),r.t+10,yName,30,14,mint);
    auto clipA=c.at(r.l,r.t),clipB=c.at(r.r,r.b);c.dl->PushClipRect(clipA,clipB,true);
    for(auto [i,j]:d.segments){
        auto& p=d.points[i];auto& q=d.points[j];line(r.X(p.x,d),r.Y(p.y,d),r.X(q.x,d),r.Y(q.y,d),mint,1.8f);
    }
    for(auto& p:d.points)if(visible(p,d)){
        float radius=d.kind==Kind::Continuous?1.05f:3.1f;
        C color=d.kind==Kind::Continuous?fade(mint,140):mint;
        if(d.scatter&&p.input.size()>1){
            static constexpr C cloud[]={IM_COL32(92,184,255,255),IM_COL32(110,153,243,255),IM_COL32(147,161,250,255),
                IM_COL32(102,229,173,255),IM_COL32(143,231,139,255),IM_COL32(244,215,119,255),IM_COL32(255,168,112,255)};
            int other=(d.xCoordinate+1)%d.xdim;
            color=cloud[std::clamp(p.input[other],-3,3)+3];
        }
        c.dl->AddCircleFilled(c.at(r.X(p.x,d),r.Y(p.y,d)),std::max(.75f,radius*c.z),color);
    }
    auto hit=c.hover?nearest(d,b,c.mouse.x,c.mouse.y,12/std::max(.3f,c.z)):std::optional<size_t>{};
    if(hit){
        auto& p=d.points[*hit];float x=r.X(p.x,d),y=r.Y(p.y,d);
        line(x,y,x,originY,fade(gold,170));line(x,y,originX,y,fade(gold,170));
        c.dl->AddCircleFilled(c.at(x,y),4.4f*c.z,gold);
    }
    c.dl->PopClipRect();
    S note=caption(d.kind);
    if(d.kind==Kind::Coordinate)note+=d.scatter?" | colored by second input coordinate":" | remaining coordinates = "+std::to_string(d.slice);
    if(d.points.empty()||std::none_of(d.points.begin(),d.points.end(),[&](auto& p){return visible(p,d);}))note="No plotted values in this window";
    if(hit){
        auto& p=d.points[*hit];note=decimal(p.x)+" -> "+decimal(p.y);
        if(d.xdim>1||d.ydim>1)note=vectorText(p.input)+" -> "+vectorText(p.output);
        if(d.sourceIndex&&!p.input.empty())note=w.objects.at(w.arrows.at(d.arrow).from).label(p.input[0])+" -> "+(d.targetIndex&&!p.output.empty()?w.objects.at(w.arrows.at(d.arrow).to).label(p.output[0]):decimal(p.y));
    }
    c.text(b.x,b.y+b.h*.5f-10,note,hit?gold:muted,b.w>=350?12:10);
    c.dl->PopClipRect();
}
}
