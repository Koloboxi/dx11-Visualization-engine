#pragma once
#include "MathNotation.h"
#include "../RealFormula.h"
#include <cmath>
#include <cstdio>
#include <numeric>

// A model describes the mathematical objects, independently of the pane layout.
namespace RibbonVisual {
using S=std::string;
using P=ImVec2;
using C=ImU32;
constexpr C white=IM_COL32(232,239,250,255),blue=IM_COL32(93,187,255,255),
    mint=IM_COL32(101,225,172,255),gold=IM_COL32(255,195,103,255),muted=IM_COL32(133,151,186,255);
constexpr C colors[]={blue,mint,gold};
inline C fade(C c,int a){return (c&0xffffff)|IM_COL32(0,0,0,a);}
struct Paint {
    ImDrawList* dl=ImGui::GetWindowDrawList();
    P origin=ImGui::GetCursorScreenPos();
    float width=ImGui::GetContentRegionAvail().x,height;
    explicit Paint(float h):height(h){
        ImGui::Dummy({width,h});
        dl->AddRectFilled(origin,pt(1,1),IM_COL32(13,22,36,255),7);
        dl->PushClipRect(origin,pt(1,1),true);
    }
    ~Paint(){dl->PopClipRect();}
    P pt(float x,float y)const{return {origin.x+x*width,origin.y+y*height};}
    void line(float x,float y,float a,float b,C c,float w=1.6f){
        dl->AddLine(pt(x,y),pt(a,b),c,w);
    }
    void dot(float x,float y,C c,float r=4){dl->AddCircleFilled(pt(x,y),r,c);}
    void box(float x,float y,float w,float h,C c,int alpha=32,float rounding=6){
        P a=pt(x-w/2,y-h/2),b=pt(x+w/2,y+h/2);
        dl->AddRectFilled(a,b,fade(c,alpha),rounding);
        dl->AddRect(a,b,c,rounding,0,1.3f);
    }
    void tex(float x,float y,const S& value,C c=white,float space=.27f,float size=21){
        float w=MathNotation::label(nullptr,{},size,c,value);
        MathNotation::label(dl,pt(x,y),size*std::min(1.f,width*space/std::max(w,1.f)),c,value);
    }
};
// Bands between graduated number lines. Both the atlas and user-defined
// maps use the same normalized x coordinate, with a separate range scale.
inline S decimal(double x){
    char buf[40];
    std::snprintf(buf,sizeof(buf),"%.4g",std::abs(x)<1.e-9?0.:x);
    return buf;
}
struct Probe {
    int side=0;
    double x=0,y=0;
    std::vector<RealMath::Span> roots;
};
inline Probe realBands(auto f,const S& source,const S& target,const S& label,
                       float height,double center,double radius,double outRadius=0,double outCenter=0){
    Paint p(height);
    RealMath::Samples samples(f,center-radius,center+radius);
    double bound=outRadius;
    if(!bound){
        std::vector<double> absY;
        for(double y:samples.y)if(std::isfinite(y))absY.push_back(std::abs(y-outCenter));
        if(!absY.empty()){
            std::sort(absY.begin(),absY.end());
            // Keep poles from compressing all regular points into one pixel.
            bound=std::min(absY.back(),absY[absY.size()*95/100]*5);
            if(!bound)bound=absY.back();
        }
        if(!bound)bound=1;
    }
    const float top=.18f,bottom=.71f,l=.13f,r=.95f,m=(l+r)*.5f,h=(r-l)*.5f;
    auto X=[&](double x){return m+float((x-center)/radius)*h;};
    auto Y=[&](double y){return m+float(std::clamp((y-outCenter)/bound,-1.,1.))*h;};
    auto inside=[&](double y){return std::isfinite(y)&&std::abs(y-outCenter)<=bound*(1+1e-10);};
    auto trace=[&](double x,double y,C color,float w){
        if(!inside(y))return;
        p.dl->AddBezierCubic(p.pt(X(x),top),p.pt(X(x),.41f),p.pt(Y(y),.48f),p.pt(Y(y),bottom),color,w,24);
    };
    for(int i=0;i<samples.n;i+=8){
        double y=samples.y[i];
        if(inside(y))trace(samples.x(i),y,fade(blue,i%32?32:75),std::clamp(p.width/318.f,1.f,4.f));
    }
    p.tex(.061f,top,source,blue,.11f,21);
    p.tex(.061f,bottom,target,mint,.11f,21);
    p.tex(.061f,.44f,label,gold,.11f,19);
    Probe q;
    auto mouse=ImGui::GetIO().MousePos;
    float mx=(mouse.x-p.origin.x)/p.width;
    double t=std::clamp((mx-m)/h,-1.f,1.f);
    auto snap=[&](double value,double ref,double span){
        return std::abs(value-ref)/span*h*p.width<=3?ref:value;
    };
    for(int i=0;i<2;++i){
        float v=i?bottom:top;C color=i?mint:blue;
        p.line(l,v,r,v,color,2);
        for(int j=-12;j<=12;j++){
            float x=m+h*j/12.f,d=(j%3?3.f:6.f)/height;
            p.line(x,v-d,x,v+d,color,1);
            if(j%3==0&&(p.width>=580||j%6==0)){
                double value=(i?outCenter:center)+(i?bound:radius)*j/12.;
                p.tex(x,v+(i?18:-18)/height,decimal(value),white,p.width>=580?.083f:.15f,15);
            }
        }
        if(ImGui::IsWindowHovered()&&mx>=l-.006f&&mx<=r+.006f&&std::abs(mouse.y-p.pt(m,v).y)<std::min(23.f,height*.135f)){
            q.side=1+i;
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
    }
    S status;
    if(q.side==1){
        q.x=snap(center+radius*t,0,radius);q.y=f(q.x);
        p.dot(X(q.x),top,gold,5);
        if(inside(q.y)){
            trace(q.x,q.y,gold,3);p.dot(Y(q.y),bottom,gold,5);
        }
        status=decimal(q.x)+"\\mapsto "+(std::isfinite(q.y)?decimal(q.y):"\\mathrm{undefined}");
    }else if(q.side==2){
        q.y=snap(outCenter+t*bound,0,bound);
        // Flat pieces, integer levels and extrema can be narrower than a pixel.
        double nearest=3.0*bound/(h*p.width);
        auto consider=[&](double y){
            double d=std::abs(outCenter+t*bound-y);
            if(inside(y)&&d<nearest){nearest=d;q.y=y;}
        };
        consider(std::round(q.y));
        for(int i=1;i<samples.n;i++){
            double a=samples.y[i-1],b=samples.y[i],c=samples.y[i+1];
            if(b==a||b==c)consider(b);
            else if((b>a&&b>c)||(b<a&&b<c)){
                double u=samples.x(i-1),v=samples.x(i+1);
                for(int k=0;k<34;k++){
                    double x=(2*u+v)/3,y=(u+2*v)/3;
                    if((f(x)<f(y))==(b>a))u=x;else v=y;
                }
                consider(f((u+v)/2));
            }
        }
        q.roots=samples.inverse(f,q.y);
        status=label+"^{-1}("+decimal(q.y)+")\\cap I=";
        int n=0;
        for(auto span:q.roots){
            bool segment=span.hi-span.lo>radius*1e-8;
            trace(span.lo,q.y,gold,2.4f);
            if(segment){
                for(int j=1;j<=48;j++)trace(span.lo+(span.hi-span.lo)*j/48.,q.y,fade(gold,84),2.f);
                p.line(X(span.lo),top,X(span.hi),top,gold,6);
            }else p.dot(X(span.lo),top,gold,4);
            if(n<7){
                if(n)status+="\\cup ";
                status+=segment?(span.openLeft?"(":"[")+decimal(span.lo)+","+decimal(span.hi)+(span.openRight?")":"]"):"\\{"+decimal(span.lo)+"\\}";
            }
            ++n;
        }
        if(!n)status+="\\emptyset";
        if(n>7)status+="\\cup\\cdots";
        p.dot(Y(q.y),bottom,gold,5);
    }
    p.tex(.061f,top+24/height,"I",muted,.085f,15);
    if(!status.empty())p.tex(.52f,.923f,status,gold,.91f,19);
    else p.tex(.52f,.923f,"I=["+decimal(center-radius)+","+decimal(center+radius)+"]",muted,.91f,17);
    return q;
}
inline void axis(const S& name,double center,double radius,float height){
    Paint p(height);
    p.tex(.07f,.5f,name,blue,.12f,20);
    p.line(.15f,.5f,.95f,.5f,blue,2);
    for(int j=-12;j<=12;j++){
        float x=.55f+.4f*j/12.f;
        float d=(j%3?4.f:8.f)/height;
        p.line(x,.5f-d,x,.5f+d,blue);
        if(j%(p.width>=600?3:6)==0)p.tex(x,.5f+25/height,decimal(center+radius*j/12),white,.09f,16);
    }
    float t=(ImGui::GetIO().MousePos.x-p.origin.x)/p.width;
    if(ImGui::IsWindowHovered()&&t>=.15f&&t<=.95f){
        p.dot(t,.5f,gold,5);p.tex(t,.5f-25/height,decimal(center+(t-.55f)*radius/.4),gold,.15f,17);
    }
}
inline void sequence(auto f,const S& source,const S& target,float eps,double center=0,bool showLimit=true,bool realTarget=false){
    Paint p(std::clamp(ImGui::GetContentRegionAvail().y-40.f,185.f,360.f));
    double bound=1;
    for(int i=0;i<36;i++)if(std::isfinite(f(i)))bound=std::max(bound,std::abs(f(i)-center));
    if(realTarget){
        const float left=.12f,right=.96f,top=.18f,bottom=.69f;
        auto X=[&](int n){return left+(right-left)*n/35;};
        auto Y=[&](double y){return (left+right)*.5f+float((y-center)/bound)*(right-left)*.5f;};
        p.line(left,top,right,top,blue);p.line(left,bottom,right,bottom,mint,2);
        p.tex(.06f,top,source,blue,.11f);p.tex(.06f,bottom,target,mint,.11f);
        if(showLimit){
            float a=Y(center-eps),b=Y(center+eps);
            p.line(std::max(left,a),bottom,std::min(right,b),bottom,fade(gold,160),5);
            p.tex(Y(center),bottom+30/p.height,decimal(center),gold,.12f,15);
        }
        for(int j=-4;j<=4;j++){
            float x=Y(center+bound*j/4.);
            p.line(x,bottom-4/p.height,x,bottom+4/p.height,mint);
            if(j%2==0)p.tex(x,bottom+18/p.height,decimal(center+bound*j/4.),white,.14f,13);
        }
        auto mouse=ImGui::GetIO().MousePos;int selected=-1;double selectedY=NAN;
        if(ImGui::IsWindowHovered()){
            float mx=(mouse.x-p.origin.x)/p.width,my=(mouse.y-p.origin.y)/p.height;
            if(std::abs(my-top)*p.height<=16&&mx>=left&&mx<=right)selected=int(std::round((mx-left)/(right-left)*35));
            if(std::abs(my-bottom)*p.height<=18&&mx>=left&&mx<=right){
                float best=6/p.width;
                for(int n=0;n<36;n++)if(std::isfinite(f(n))){
                    float distance=std::abs(Y(f(n))-mx);
                    if(distance<best){best=distance;selectedY=f(n);}
                }
            }
        }
        for(int n=0;n<36;n++){
            double y=f(n);if(!std::isfinite(y))continue;
            bool hot=n==selected||std::isfinite(selectedY)&&y==selectedY;
            C col=hot?gold:showLimit&&std::abs(y-center)<eps?mint:blue;
            p.line(X(n),top,Y(y),bottom,fade(col,hot?230:55),hot?2.2f:1.f);
            p.dot(X(n),top,col,hot?4:2);p.dot(Y(y),bottom,col,hot?4:2);
            if(n%5==0)p.tex(X(n),top-18/p.height,std::to_string(n),white,.065f,13);
            if(n==selected)p.tex(.54f,.90f,std::to_string(n)+"\\mapsto "+decimal(y),gold,.75f,16);
        }
        if(std::isfinite(selectedY))p.tex(.54f,.90f,"y="+decimal(selectedY),gold,.75f,16);
        return;
    }
    p.line(.12f,.18f,.96f,.18f,blue);
    p.line(.12f,.65f,.96f,.65f,mint);
    p.tex(.06f,.18f,source,blue,.11f);
    p.tex(.06f,.65f,target,mint,.11f);
    if(showLimit){
        p.box(.54f,.65f,.84f,float(.55*eps/bound),mint,28,2);
        p.tex(.06f,.65f+22/p.height,decimal(center),mint,.1f,13);
    }
    for(int i=0;i<36;i++){
        float x=.12f+.84f*i/35;
        double y=f(i);if(!std::isfinite(y))continue;
        float z=.65f-float(.275*(y-center)/bound);
        bool hot=ImGui::IsWindowHovered()&&std::abs(ImGui::GetIO().MousePos.x-p.pt(x,z).x)<.0119f*p.width;
        C color=hot?gold:showLimit&&std::abs(y-center)<eps?mint:blue;
        p.line(x,.18f,x,z,fade(color,hot?230:64));
        p.dot(x,.18f,color,hot?4.f:2.f);p.dot(x,z,color,hot?5.f:3.f);
        if(i%5==0)p.tex(x,.095f,std::to_string(i),white,.065f,15);
        if(hot)p.tex(.54f,.30f,std::to_string(i)+"\\mapsto "+decimal(y),gold,.6f);
    }
}
}
