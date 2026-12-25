#pragma once
#include "AnalysisLab.h"

namespace AnalysisLab {
using RibbonVisual::C;
using RibbonVisual::fade;
constexpr C cyan=IM_COL32(92,185,253,255),violet=IM_COL32(184,143,255,255),
    yellow=IM_COL32(255,195,103,255),red=IM_COL32(248,102,115,255),green=IM_COL32(95,222,166,255);
inline C statusColor(Evidence e){
    return e==Counterexample||e==FailedCover?red:e==CheckedCover?green:e==Numerical?cyan:yellow;
}
inline void drawOverlay(auto& c,const Workspace& w,const MapPlot::Data& d,MapPlot::Box box,const State* p){
    if(!p||p->arrow!=d.arrow||!supports(w,d.arrow,p->mode))return;
    auto r=MapPlot::axes(box);if(r.r-r.l<=10||r.b-r.t<=10)return;
    auto v=derive(w,*p);
    // Clip large or offscreen values before float projection. The draw clip
    // also confines shaded regions and markers to the mathematical axes.
    auto X=[&](double x){return r.X(std::clamp(x,d.lo,d.hi),d);};
    auto Y=[&](double y){return r.Y(std::clamp(y,d.bottom,d.top),d);};
    auto xx=[&](double x){return x>=d.lo&&x<=d.hi;};
    auto yy=[&](double y){return y>=d.bottom&&y<=d.top;};
    auto line=[&](float x,float y,float a,float b,C col,float width=1.5f){c.dl->AddLine(c.at(x,y),c.at(a,b),col,std::max(.7f,width*c.z));};
    auto region=[&](double a,double b,double l,double h,C col,int opacity){
        if(b<d.lo||a>d.hi||h<d.bottom||l>d.top)return;
        c.dl->AddRectFilled(c.at(X(a),Y(h)),c.at(X(b),Y(l)),fade(col,opacity));
    };
    auto vertical=[&](double x,C col){if(xx(x))line(X(x),r.t,X(x),r.b,col);};
    auto horizontal=[&](double y,C col){if(yy(y))line(r.l,Y(y),r.r,Y(y),col);};
    auto dot=[&](double x,double y,C col,float size=3.7f){
        if(xx(x)&&yy(y))c.dl->AddCircleFilled(c.at(X(x),Y(y)),std::max(1.2f,size*c.z),col);
    };
    c.dl->PushClipRect(c.at(r.l,r.t),c.at(r.r,r.b),true);
    if(p->mode==EpsilonDelta||p->mode==Tail){
        double lo=p->limit-p->epsilon,hi=p->limit+p->epsilon;
        region(d.lo,d.hi,lo,hi,green,28);horizontal(p->limit,fade(green,200));
        horizontal(lo,fade(green,150));horizontal(hi,fade(green,150));
        if(p->mode==EpsilonDelta){
            double a=p->x-p->delta,b=p->x+p->delta;
            region(a,b,d.bottom,d.top,violet,30);
            vertical(a,fade(violet,180));vertical(b,fade(violet,180));vertical(p->x,fade(yellow,210));
            if(xx(p->x)&&yy(p->limit)){
                // The center is punctured in the epsilon-delta condition.
                c.dl->AddCircle(c.at(X(p->x),Y(p->limit)),4.5f*c.z,yellow,18,1.8f*c.z);
            }
        }else{
            region(p->tail,p->tail+p->count-1,d.bottom,d.top,cyan,24);vertical(p->tail,fade(cyan,210));
        }
        for(const auto& s:v.samples)if(s.defined)
            dot(s.x,s.y,s.inside?green:red,p->mode==Tail?4:s.inside?.95f:1.75f);
    }else if(p->mode==Tangent&&v.centralRate&&v.value&&v.samples.size()==3){
        vertical(p->x,fade(yellow,130));
        const auto& a=v.samples[0];const auto& m=v.samples[1];const auto& b=v.samples[2];
        // Clip the candidate tangent to the y bounds before projection.
        auto segment=[&](double x0,double y0,double x1,double y1,C color,float width){
            if(!std::isfinite(y0)||!std::isfinite(y1))return;
            double begin=0,end=1;
            auto cut=[&](double x,double dx,double lo,double hi){
                if(dx==0)return x>=lo&&x<=hi;
                double n=(lo-x)/dx,m=(hi-x)/dx;begin=std::max(begin,std::min(n,m));end=std::min(end,std::max(n,m));return begin<=end;
            };
            if(cut(x0,x1-x0,d.lo,d.hi)&&cut(y0,y1-y0,d.bottom,d.top))
                line(X(x0+(x1-x0)*begin),Y(y0+(y1-y0)*begin),X(x0+(x1-x0)*end),Y(y0+(y1-y0)*end),color,width);
        };
        segment(a.x,a.y,m.x,m.y,cyan,2.1f);segment(m.x,m.y,b.x,b.y,violet,2.1f);
        double slope=*v.centralRate;
        segment(d.lo,*v.value+slope*(d.lo-p->x),d.hi,*v.value+slope*(d.hi-p->x),yellow,1.5f);
        dot(a.x,a.y,cyan);dot(m.x,m.y,yellow,5);dot(b.x,b.y,violet);
    }else if(p->mode==Riemann){
        for(const auto& s:v.slices){
            if(!s.defined){region(s.left,s.right,d.bottom,d.top,red,45);continue;}
            C col=s.height<0?violet:cyan;
            region(s.left,s.right,std::min(0.,s.height),std::max(0.,s.height),col,55);
            if(s.right>=d.lo&&s.left<=d.hi){
                c.dl->AddRect(c.at(X(s.left),Y(std::max(0.,s.height))),c.at(X(s.right),Y(std::min(0.,s.height))),fade(col,185),0,0,std::max(.7f,c.z));
                dot(s.x,s.height,yellow,2.1f);
            }
        }
        horizontal(0,fade(yellow,180));
    }else if(p->mode==Cover){
        // A cover is a family of intervals on the domain, not values of f.
        // Stack intervals along the input axis; open endpoints are circles.
        float y=r.b-10,h=std::min(13.f,(r.b-r.t-24)/std::max<size_t>(1,v.intervals.size()));
        if(p->right>=d.lo&&p->left<=d.hi){
            line(X(p->left),y,X(p->right),y,yellow,3);
            for(double x:{p->left,p->right})if(xx(x))c.dl->AddCircleFilled(c.at(X(x),y),3.7f*c.z,yellow);
        }
        for(size_t i=0;i<v.intervals.size();i++){
            auto s=v.intervals[i];if(s.hi<d.lo||s.lo>d.hi)continue;
            float yy=y-(i+1)*h;
            bool chosen=std::find(v.chosen.begin(),v.chosen.end(),int(i))!=v.chosen.end();
            C col=chosen&&v.evidence==CheckedCover?green:violet;
            line(X(s.lo),yy,X(s.hi),yy,fade(col,220),2.6f);
            for(double x:{s.lo,s.hi})if(xx(x)){
                c.dl->AddCircleFilled(c.at(X(x),yy),3.4f*c.z,IM_COL32(17,26,41,255));
                c.dl->AddCircle(c.at(X(x),yy),3.4f*c.z,col,12,1.3f*c.z);
            }
        }
        if(v.gap&&xx(*v.gap))c.dl->AddCircleFilled(c.at(X(*v.gap),y),4.4f*c.z,red);
    }
    c.dl->PopClipRect();
    // Compact status chip; detailed counts and evidence remain in the editor.
    const S text=modeName(p->mode);
    float width=std::min(box.w-8,float(text.size())*6+16);
    c.dl->AddRectFilled(c.at(r.l+3,r.t+3),c.at(r.l+width,r.t+21),IM_COL32(17,26,41,225),4*c.z);
    c.text(r.l+(width+3)*.5f,r.t+12,text,statusColor(v.evidence),10);
}
// Highlight the same interval on a real ribbon when the graph isn't shown.
inline void drawAxis(auto& c,const State& p,const auto& strip,bool source,bool target){
    if(!strip.realAxis){
        if(source&&p.mode==Tail&&strip.numeric==NumberDomain::Natural){
            for(size_t i=0;i<strip.samples.size()&&i<strip.positions.size();i++){
                double n=strip.samples[i];if(n<p.tail)continue;
                auto q=strip.positions[i];C col=n<p.tail+p.count?cyan:fade(cyan,100);
                c.dl->AddLine(c.at(q.x-strip.pitch*.36f,q.y+strip.half+3),c.at(q.x+strip.pitch*.36f,q.y+strip.half+3),col,2.5f*c.z);
            }
        }
        return;
    }
    if(strip.axisHi<=strip.axisLo)return;
    auto band=[&](double lo,double hi,C col,float offset){
        if(hi<strip.axisLo||lo>strip.axisHi)return;
        float a=strip.xAt(std::max(lo,strip.axisLo)),b=strip.xAt(std::min(hi,strip.axisHi));
        c.dl->AddLine(c.at(a,strip.y+offset),c.at(b,strip.y+offset),col,4*c.z);
        for(double x:{lo,hi})if(x>=strip.axisLo&&x<=strip.axisHi)
            c.dl->AddCircle(c.at(strip.xAt(x),strip.y+offset),3.2f*c.z,col,14,1.2f*c.z);
    };
    auto mark=[&](double x,C col,float y){
        if(x>=strip.axisLo&&x<=strip.axisHi)
            c.dl->AddLine(c.at(strip.xAt(x),strip.y+y-4),c.at(strip.xAt(x),strip.y+y+4),col,1.5f*c.z);
    };
    if(source&&p.mode==EpsilonDelta){band(p.x-p.delta,p.x+p.delta,violet,-6);mark(p.x,yellow,-6);}
    if(target&&(p.mode==EpsilonDelta||p.mode==Tail))band(p.limit-p.epsilon,p.limit+p.epsilon,green,6);
    if(source&&p.mode==Tangent){band(p.x-p.h,p.x+p.h,yellow,-6);mark(p.x,yellow,-6);}
    if(source&&(p.mode==Riemann||p.mode==Cover)&&p.left<p.right){
        band(p.left,p.right,cyan,-6);
        if(p.mode==Riemann)
            for(int i=1;i<p.count;i++)mark(p.left+(p.right-p.left)*i/p.count,cyan,-6);
        else {
            for(int i=0;i<p.coverCount;i++){
                double x=p.coverCount==1?(p.left+p.right)*.5:p.left+(p.right-p.left)*i/(p.coverCount-1);
                band(x-p.coverRadius,x+p.coverRadius,fade(violet,190),-12.f-4.f*(i%3));
            }
        }
    }
}
}
