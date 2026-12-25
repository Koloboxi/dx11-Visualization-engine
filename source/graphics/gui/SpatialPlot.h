#pragma once
#include "../Algebra.h"
#include "StudyVisual.h"
#include <array>

// A three-coordinate chart is a projection of (x,f(x)). Sampling varies
// explicitly selected input coordinates, with the others held fixed. This is
// not an embedding of a higher-dimensional graph or a proof of continuity.
namespace SpatialPlot {
using namespace Algebra;
using RibbonVisual::S;
struct State {
    bool enabled=false;
    std::array<int,3> axes{0,1,2};
    std::array<double,26> fixed{};
    float yaw=.70f,pitch=.50f,panX=0,panY=0;
};
inline std::array<int,3> validAxes(std::array<int,3> a,int count){
    for(int i=0;i<3;i++){
        bool valid=a[i]>=0&&a[i]<count;
        for(int j=0;j<i;j++)if(a[j]==a[i])valid=false;
        if(!valid)for(int k=0;k<count;k++)if(std::find(a.begin(),a.begin()+i,k)==a.begin()+i){a[i]=k;break;}
    }
    return a;
}
inline std::vector<int> variedAxes(std::array<int,3> a,int n){
    std::vector<int> v;
    for(int k:a)if(k<n)v.push_back(k);
    if(v.empty())for(int k=0;k<std::min(2,n);k++)v.push_back(k);
    return v;
}
inline S axisName(int axis,int n){
    return axis<n?"x_"+std::to_string(axis+1):"y_"+std::to_string(axis-n+1);
}
inline bool eligible(const Workspace& w,int id){
    if(!w.coordinateMap(id))return false;
    auto& f=w.arrows.at(id);return coordinateDimension(w.objects.at(f.from))+coordinateDimension(w.objects.at(f.to))>=3;
}
inline bool supportedFormula(const Group& g,const Group& h){return coordinateFormulaEndpoints(g,h);}
struct Sample{
    std::array<double,3> xyz{};
    std::vector<double> input,output;
    bool valid=false;
};
struct Chart{
    int inputDim=1,outputDim=1;
    std::array<int,3> axes{0,1,2};
    std::vector<int> varied;
    std::array<double,3> low{-1,-1,-1},high{1,1,1};
    std::vector<Sample> samples;
    std::vector<std::pair<size_t,size_t>> edges;
    std::vector<std::array<size_t,3>> faces;
    bool continuous=false;
    float yaw=0,pitch=0,panX=0,panY=0;
    S caption;
};
inline double fixedValue(const Group& g,double x,int denominator){
    if(!std::isfinite(x))x=0;
    x=std::clamp(x,-100000.,100000.);
    if(!g.abstract())return std::clamp(std::round(x),0.,double(std::max(0,g.size()-1)));
    if(g.base=="N")return std::max(0.,std::round(x));
    if(g.base=="Z")return g.integerStep?std::round(x/g.integerStep)*g.integerStep:0.;
    if(g.base=="Q")return std::round(x*denominator)/denominator;
    if(g.form==Form::Interval)return std::clamp(x,g.lo,g.hi);
    return x;
}
inline std::vector<double> grid(const Group& g,double center,double radius,int count,int denominator){
    center=std::clamp(std::isfinite(center)?center:0.,-100000.,100000.);
    radius=std::clamp(std::isfinite(radius)?radius:3.,.00001,100000.);
    double lo=center-radius,hi=center+radius;
    if(g.form==Form::Interval){
        double width=std::min(hi-lo,g.hi-g.lo);
        if(width<=0)return {g.lo};
        auto mid=std::clamp(center,g.lo+width/2,g.hi-width/2);lo=mid-width/2;hi=mid+width/2;
    }
    if(!g.abstract()){
        lo=std::clamp(lo,0.,double(std::max(0,g.size()-1)));hi=std::clamp(hi,0.,double(std::max(0,g.size()-1)));
    }
    if(g.base=="N"&&lo<0){hi=std::max(hi-lo,1.);lo=0;}
    std::vector<double> v;
    if(!realCoordinates(g)){
        double step=g.base=="Q"?1./denominator:g.base=="Z"?double(g.integerStep):1.;
        if(step==0)return {0};
        auto first=std::ceil(lo/step),last=std::floor(hi/step);
        double stride=std::max(1.,std::ceil((last-first+1)/count));
        for(double k=first;k<=last&&v.size()<size_t(count+1);k+=stride)v.push_back(k*step);
        if(v.empty()&&lo<=hi)v.push_back(fixedValue(g,(lo+hi)/2,denominator));
    }else{
        for(int i=0;i<count;i++)v.push_back(lo+(hi-lo)*i/std::max(1,count-1));
    }
    return v;
}
inline bool continuousMap(const Workspace& w,int id,int depth=0){
    if(depth>64||!w.coordinateMap(id,depth))return false;
    auto& f=w.arrows.at(id);
    if(!realCoordinates(w.objects.at(f.from))||!realCoordinates(w.objects.at(f.to)))return false;
    if(f.first)return continuousMap(w,f.first,depth+1)&&continuousMap(w,f.second,depth+1);
    // Floor/if etc. are displayed only as samples, not interpolated surfaces;
    // division and trig poles are handled by internal continuity probes below.
    auto safe=[](const RealMath::Formula& p){return !std::any_of(p.terms.begin(),p.terms.end(),[](auto t){
        using F=RealMath::Formula;return t.op==F::Rem||t.op==F::Sign||t.op==F::Floor||t.op==F::Ceil||t.op==F::Round||t.op>=F::Less;
    });};
    if(f.formula.valid()&&!safe(f.formula))return false;
    return std::all_of(f.coordinateFormulas.begin(),f.coordinateFormulas.end(),safe);
}
inline Chart build(const Workspace& w,int id,const State& opt,double center,double radius,int denominator){
    Chart c;if(!eligible(w,id))return c;
    auto& f=w.arrows.at(id);auto& g=w.objects.at(f.from);auto& h=w.objects.at(f.to);
    int n=c.inputDim=coordinateDimension(g),m=c.outputDim=coordinateDimension(h);
    c.axes=validAxes(opt.axes,n+m);c.varied=variedAxes(c.axes,n);
    c.yaw=opt.yaw;c.pitch=opt.pitch;c.panX=opt.panX;c.panY=opt.panY;
    c.continuous=continuousMap(w,id)&&c.varied.size()<3;
    denominator=std::clamp(denominator,1,16);
    std::vector<double> fixed(n);for(int i=0;i<n;i++)fixed[i]=fixedValue(g,opt.fixed[i],denominator);
    auto point=[&](const std::vector<double>& x){
        Sample p;p.input=x;auto y=w.evaluateCoordinates(id,x);if(!y)return p;
        p.output=*y;
        for(int k=0;k<3;k++){
            int a=c.axes[k];double v=a<n?x[a]:(*y)[a-n];
            if(!std::isfinite(v)||std::abs(v)>1e100)return p;
            p.xyz[k]=v;
        }
        p.valid=true;return p;
    };
    int dim=int(c.varied.size()),count=dim==1?161:dim==2?25:10;
    std::array<std::vector<double>,3> vals;
    for(int d=0;d<3;d++)vals[d]=d<dim?grid(g,center,radius,count,denominator):std::vector<double>{0};
    for(double a:vals[0])for(double b:vals[1])for(double z:vals[2]){
        auto x=fixed;x[c.varied[0]]=a;if(dim>1)x[c.varied[1]]=b;if(dim>2)x[c.varied[2]]=z;
        c.samples.push_back(point(x));
    }
    for(int a=0;a<3;a++){
        std::vector<double> values;
        for(auto& p:c.samples)if(p.valid)values.push_back(p.xyz[a]);
        if(values.empty())continue;
        std::sort(values.begin(),values.end());
        size_t trim=c.continuous&&c.axes[a]>=n&&values.size()>50?values.size()/50:0;
        double l=values[trim],r=values[values.size()-1-trim];
        if(!(r>l)){double pad=std::max(1.,std::abs(l)*.01);l-=pad;r+=pad;}
        double margin=(r-l)*.07;c.low[a]=l-margin;c.high[a]=r+margin;
    }
    auto inside=[&](const Sample& p){
        if(!p.valid)return false;
        for(int j=0;j<3;j++)if(p.xyz[j]<c.low[j]||p.xyz[j]>c.high[j])return false;
        return true;
    };
    if(c.continuous){
        auto safeEdge=[&](size_t a,size_t b){
            auto& p=c.samples[a];auto& q=c.samples[b];
            if(!inside(p)||!inside(q))return false;
            for(int j=0;j<3;j++)if(std::abs(p.xyz[j]-q.xyz[j])>(c.high[j]-c.low[j])*.42)return false;
            for(double t:{.25,.5,.75}){
                auto x=p.input;for(int j=0;j<n;j++)x[j]+=(q.input[j]-x[j])*t;
                auto mid=point(x);if(!inside(mid))return false;
                for(int j=0;j<3;j++)if(std::abs(mid.xyz[j]-(p.xyz[j]+(q.xyz[j]-p.xyz[j])*t))>(c.high[j]-c.low[j])*.05)return false;
            }
            return true;
        };
        if(dim==1){for(size_t i=1;i<c.samples.size();i++)if(safeEdge(i-1,i))c.edges.emplace_back(i-1,i);}
        else if(dim==2){
            size_t cols=vals[1].size(),rows=vals[0].size();
            for(size_t i=0;i<rows;i++)for(size_t j=0;j<cols;j++){
                size_t a=i*cols+j;
                if(i+1<rows&&safeEdge(a,a+cols))c.edges.emplace_back(a,a+cols);
                if(j+1<cols&&safeEdge(a,a+1))c.edges.emplace_back(a,a+1);
                if(i+1<rows&&j+1<cols){
                    size_t b=a+1,z=a+cols,d=z+1;
                    // Triangles also need safe diagonals; do not bridge holes or jumps.
                    if(safeEdge(a,b)&&safeEdge(a,z)&&safeEdge(b,z))c.faces.push_back({a,b,z});
                    if(safeEdge(b,d)&&safeEdge(z,d)&&safeEdge(b,z))c.faces.push_back({b,d,z});
                }
            }
        }
    }
    c.caption=n+m>3?"Projection of "+std::to_string(n+m)+"D graph | ":"";
    c.caption+=c.continuous?(dim==1?"Sampled curve":"Sampled surface"):"Sampled points";
    if(dim<n){
        c.caption+=" | fixed ";
        bool first=true;
        for(int i=0;i<n;i++)if(std::find(c.varied.begin(),c.varied.end(),i)==c.varied.end()){
            if(!first)c.caption+=", ";first=false;c.caption+="x"+std::to_string(i+1)+"="+RibbonVisual::decimal(fixed[i]);
        }
    }
    return c;
}
inline bool visible(const Chart& c,const Sample& p){
    if(!p.valid)return false;
    for(int j=0;j<3;j++)if(p.xyz[j]<c.low[j]||p.xyz[j]>c.high[j])return false;
    return true;
}
struct Projection {
    float x,y,depth;
};
inline Projection project(const Chart& c,float cx,float cy,float width,float height,std::array<double,3> xyz){
    float p[3];
    for(int k=0;k<3;k++)p[k]=float(2*(xyz[k]-c.low[k])/(c.high[k]-c.low[k])-1);
    float sn=std::sin(c.yaw),cs=std::cos(c.yaw),st=std::sin(c.pitch),ct=std::cos(c.pitch);
    float u=cs*p[0]-sn*p[1],v=sn*p[0]+cs*p[1];
    float scale=.29f*std::min(width,height);
    return {cx+c.panX*width+scale*u,cy+c.panY*height-scale*(ct*p[2]-st*v),
        ct*v+st*p[2]};
}
inline S evaluation(const Sample& p){
    auto vec=[](const std::vector<double>& x){S s="(";for(size_t i=0;i<x.size();i++){if(i)s+=", ";s+=RibbonVisual::decimal(x[i]);}return s+")";};
    return vec(p.input)+" -> "+vec(p.output);
}
}
