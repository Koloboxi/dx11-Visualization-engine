#pragma once
#include "MathNotation.h"
#include "UiTheme.h"
#include "../Algebra.h"
#include <cmath>

namespace ProofMotion {
using P=ImVec2;
using C=ImU32;
using S=std::string;
constexpr C cyan=IM_COL32(92,230,242,255),amber=IM_COL32(255,195,95,255),
    pink=IM_COL32(254,119,164,255),violet=IM_COL32(179,142,255,255),
    white=IM_COL32(242,246,255,255),mint=IM_COL32(111,245,177,255);
constexpr C colors[]={cyan,amber,pink,violet,mint};
inline float unit(float x){return std::clamp(x,0.f,1.f);}
inline float ease(float x){x=unit(x);return x*x*(3-2*x);}
inline C alpha(C c,float a){return (c&0xffffffu)|(unsigned(255*unit(a))<<24);}
inline P mix(P a,P b,float t){return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};}

// One clock per sandbox. Several Animation panes must not advance twice
// or fight the proof reader for selection.
struct Clock {
    S scene;
    int index=-1,frame=-1,speed=1;
    float phase=0;
    bool playing=false,loop=false,preview=false;
    static constexpr float rates[]={.5f,1,1.5f,2};
    void seek(int step,float t=0){index=step;phase=unit(t);}
    void toggle(int count){
        if(!playing&&phase>=1&&index+1==count)seek(0);
        else if(preview)phase=0;
        preview=false;playing=!playing;
    }
    void tick(float dt,int count){
        if(preview&&!playing){phase=std::min(.89f,phase+dt*rates[speed]/3.f);return;}
        if(!playing||count<=0)return;
        phase+=dt*rates[speed]/5.f;
        if(phase<1)return;
        if(index+1<count||loop)seek((index+1)%count,phase-1);
        else{playing=false;phase=1;}
    }
    void controls(const S& key,int current,int count){
        if(scene!=key||index!=current){
            scene=key;seek(current,.08f);playing=false;preview=true;
        }
        if(frame!=ImGui::GetFrameCount()){
            frame=ImGui::GetFrameCount();tick(std::min(ImGui::GetIO().DeltaTime,.15f),count);
        }
        if(ImGui::GetContentRegionAvail().x<230)ImGui::NewLine();
        if(UiTheme::toolButton(playing?"Pause":"Play"))toggle(count);
        ImGui::SameLine();
        if(UiTheme::toolButton("Restart")){seek(0);playing=true;preview=false;}
        ImGui::SameLine();
        if(UiTheme::toolButton("Loop",loop))loop=!loop;
        ImGui::SameLine();
        const char* names[]={"0.5x","1x","1.5x","2x"};
        if(UiTheme::toolButton(names[speed]))speed=(speed+1)%4;
        P p=ImGui::GetCursorScreenPos();
        float width=std::max(10.f,ImGui::GetContentRegionAvail().x-58);
        ImGui::InvisibleButton("##time",{width,17});
        if(ImGui::IsItemActive()){
            float t=unit((ImGui::GetIO().MousePos.x-p.x)/width)*count;
            int k=std::min(count-1,int(t));seek(k,t-k);playing=preview=false;
        }
        auto dl=ImGui::GetWindowDrawList();
        float span=width/count;
        for(int i=0;i<count;i++){
            float x=p.x+i*span,r=x+std::max(.5f,span-std::min(3.f,span*.1f));
            dl->AddRectFilled({x,p.y+6},{r,p.y+10},alpha(white,.22f),2);
            if(i<=index)dl->AddRectFilled({x,p.y+6},{x+(r-x)*(i==index?phase:1.f),p.y+10},i==index?amber:cyan,2);
        }
        dl->AddCircleFilled({p.x+(index+phase)*span,p.y+8},4,white);
        ImGui::SameLine();ImGui::Text("%d / %d",index+1,count);
    }
};

struct Stage {
    ImDrawList* dl;
    P o;
    float w,h,t;
    int step;
    P pt(float x,float y)const{return {o.x+w*x,o.y+h*y};}
    void label(P p,const S& value,float size,float maxWidth,C col=white)const{
        if(value.empty())return;
        float len=MathNotation::label(nullptr,{},size,col,value);
        MathNotation::label(dl,p,size*std::min(1.f,maxWidth/std::max(1.f,len)),col,value);
    }
    void title(const S& title)const{
        auto font=MathNotation::reader;
        if(!font||title.empty())return;
        float size=std::clamp(h*.067f,13.f,20.f);
        std::vector<std::pair<S,float>> parts;
        float width=0;std::istringstream input(title);
        for(S s;std::getline(input,s,'$');){
            float len=parts.size()%2?MathNotation::label(nullptr,{},size,amber,s):font->CalcTextSizeA(size,FLT_MAX,0,s.c_str()).x;
            parts.emplace_back(s,len);width+=len;
        }
        float scale=std::min(1.f,w*.93f/std::max(1.f,width));
        auto pos=pt(.5f,.087f);pos.x-=width*scale*.5f;
        for(int j=0;j<int(parts.size());j++){
            auto& [s,len]=parts[j];
            if(j%2)MathNotation::label(dl,{pos.x+len*scale*.5f,pos.y},size*scale,amber,s);
            else dl->AddText(font,size*scale,{pos.x,pos.y-size*scale*.5f},white,s.c_str());
            pos.x+=len*scale;
        }
    }
    void ball(P p,float r,C col)const{
        for(int i=4;i>=1;--i)dl->AddCircleFilled(p,r*(1+.57f*i),alpha(col,.033f*i),24);
        dl->AddCircleFilled(p,r,col,24);
        dl->AddCircleFilled({p.x-.2f*r,p.y-.25f*r},.63f*r,alpha(white,.22f),18);
        dl->AddCircleFilled({p.x-.32f*r,p.y-.4f*r},.23f*r,white,12);
    }
    void line(P a,P b,C color,float width=1.6f)const{
        dl->AddLine(a,b,alpha(color,.09f),width+5);
        dl->AddLine(a,b,color,width);
    }
    // Move matching pieces of the actual typeset expression. Use cropped
    // atlas UVs, retaining all subscripts, fractions and accent positioning.
    void equation(const S& old,const S& next,float y=.852f,float scale=1.f)const{
        if(next.empty())return;
        P dest=pt(.5f,y);
        float size=scale*std::clamp(h*.117f,17.f,36.f);
        auto glyphs=[&](const S& tex){
            struct Tile {P p,uv0,uv1;float w,h;unsigned shape;int iw,ih;};
            std::vector<Tile> out;
            auto it=MathNotation::formulae.find(tex);
            if(it==MathNotation::formulae.end()||!MathNotation::ink.contains(it->second))return out;
            auto atlas=ImGui::GetIO().Fonts;auto rect=atlas->GetCustomRectByIndex(it->second);
            float s=std::min({size/30,w*.92f/rect->Width,h*.225f/rect->Height});
            auto uv=[&](int x,int y){return P{(rect->X+x)/float(atlas->TexWidth),(rect->Y+y)/float(atlas->TexHeight)};};
            for(auto& run:MathNotation::ink.at(it->second)){
                P p{dest.x+(run.x+.5f*(run.w-rect->Width))*s,dest.y+(run.y+.5f*(run.h-rect->Height))*s};
                out.push_back({p,uv(run.x,run.y),uv(run.x+run.w,run.y+run.h),s*run.w,s*run.h,run.shape,run.w,run.h});
            }
            return out;
        };
        auto a=glyphs(old),b=glyphs(next);
        if(b.empty()){label(dest,next,size,w*.92f);return;}
        auto draw=[&](const auto& g,P p,float width,float height,C col){
            dl->AddImage(ImGui::GetIO().Fonts->TexID,{p.x-width*.5f,p.y-height*.5f},{p.x+width*.5f,p.y+height*.5f},g.uv0,g.uv1,col);
        };
        float move=ease((t-.05f)/.46f);
        std::vector<bool> used(a.size());
        for(int j=0;j<int(b.size());++j){
            auto& g=b[j];int best=-1;
            for(int i=0;i<int(a.size());++i)if(!used[i]&&a[i].shape==g.shape&&a[i].iw==g.iw&&a[i].ih==g.ih&&
                (best<0||std::abs(a[i].p.x-g.p.x)<std::abs(a[best].p.x-g.p.x)))best=i;
            if(best>=0){
                auto& f=a[best];used[best]=true;P p=mix(f.p,g.p,move);
                p.y-=h*.055f*4*move*(1-move);
                draw(g,p,f.w+(g.w-f.w)*move,f.h+(g.h-f.h)*move,white);
            }else{
                float reveal=ease((t-.32f*j/b.size()-(a.empty()?0:.15f))/.18f);
                draw(g,{g.p.x,g.p.y+(1-reveal)*h*.05f},g.w,g.h,alpha(step?amber:white,reveal));
            }
        }
        for(int i=0;i<int(a.size());++i)if(!used[i]){
            float fade=ease(t/.27f);auto& g=a[i];draw(g,{g.p.x,g.p.y+fade*11},g.w,g.h,alpha(white,1-fade));
        }
    }
    void background()const{
        dl->AddRectFilledMultiColor(o,pt(1,1),IM_COL32(9,12,25,255),IM_COL32(16,12,35,255),IM_COL32(6,9,17,255),IM_COL32(6,18,28,255));
        for(int i=0;i<80;i++){
            float x=std::fmod(i*.618034f,1.f),y=std::fmod(i*.3171f+.04f,1.f);
            dl->AddCircleFilled(pt(x,y),i%4?.73f:1.15f,alpha(white,.10f+.07f*std::sin(i+6.283f*t)),6);
        }
    }
    void orbit(bool reflect,bool fixed,const std::vector<S>& labels)const{
        float a=ease((t-.08f)/.68f),theta=6.283185f/6;
        auto at=[&](float angle,float z=1.f){return pt(.5f+std::min(.28f,.37f*h/w)*std::cos(angle),.435f+.193f*z*std::sin(angle));};
        P prev=at(0);
        for(int i=1;i<=72;++i){
            P p=at(i*theta/12);dl->AddLine(prev,p,alpha(cyan,.36f),1.6f);prev=p;
        }
        float tilt=reflect&&step==1?std::cos(3.141593f*a):1.f;
        int offset=step%6;
        for(int i=0;i<6;i++){
            float q=(i+offset+(fixed?0:reflect&&step==1?0:a))*theta;
            if(reflect)line(at(q,tilt),at(q+theta,tilt),violet);
            ball(at(q,tilt),i?4.5f:8,i?cyan:amber);
        }
        auto p=at(offset*theta);
        dl->AddCircle(p,10,alpha(amber,.55f),32,1.6f);
        ball(pt(.5f,.435f),4,mint);
        if(!labels.empty())label(pt(.5f,.315f),labels.front(),19,w*.25f);
    }
    void nested(bool cover)const{
        float p=ease(t/.8f);
        if(cover){
            line(pt(.13f,.52f),pt(.87f,.52f),white,3);
            for(int j=0;j<5;++j){
                float x=.18f+j*.16f,r=std::min(w*.124f,h*.18f);
                P c=pt(x,.52f-(1-ease(p*2-j*.22f))*.19f);
                dl->AddCircleFilled(c,r,alpha(colors[j],.1f),48);
                dl->AddCircle(c,r,colors[j],48,1.6f);
                label({c.x,c.y-r-12},"U_{"+std::to_string(j+1)+"}",16,48,colors[j]);
            }
            return;
        }
        for(int j=0;j<5;j++){
            float r=.36f*std::pow(.66f,float(j)),y=.23f+j*.099f;
            float time=ease((p*5-j)*1.3f);
            float x=.52f+((j%2)?-.16f:.16f)*r;
            auto a=pt(x-r*time,y),b=pt(x+r*time,y);
            line(a,b,colors[j],2);ball(a,3,colors[j]);ball(b,3,colors[j]);
        }
        dl->AddLine(pt(.52f,.18f),pt(.52f,.7f),white,1);
        label(pt(.52f,.704f),"x",17,40);
    }
    void sequence(const S& id)const{
        float p=ease(t/.82f),gap=.16f-.034f*std::min(step,3)-.035f*p;
        dl->AddRectFilled(pt(.09f,.44f-gap),pt(.93f,.44f+gap),alpha(cyan,.092f));
        for(int j:{-1,1})dl->AddLine(pt(.09f,.44f+j*gap),pt(.93f,.44f+j*gap),alpha(cyan,.58f));
        line(pt(.09f,.44f),pt(.93f,.44f),alpha(white,.52f),1);
        label(pt(.055f,.44f),"L",18,35);
        for(int i=0;i<28;i++){
            float x=.12f+.029f*i,d=.22f/(1+.24f*i);
            if(id=="A.2.3"){ball(pt(x,.44f+d),2.3f,violet);ball(pt(x,.44f-d),2.3f,mint);}
            float y=id=="A.2.4"?d:(i%2?1:-1)*d*(id=="A.2.3"?.62f:1);
            if(i<=p*28||step)ball(pt(x,.44f+y),i==int(p*27)?5.f:3.f,std::abs(y)<gap?cyan:amber);
        }
    }
    void curve(bool intermediate)const{
        float p=ease(t/.78f),x=intermediate?.15f+p*.7f:.49f+.31f*(1-p);
        auto f=[&](float u){return .445f-.165f*std::sin((u-.49f)*6.f);};
        auto at=[&](float u){return pt(u,f(u));};
        float delta=.17f-.134f*p;
        if(!intermediate){
            dl->AddRectFilled(pt(.49f-delta,.2f),pt(.49f+delta,.695f),alpha(amber,.12f));
            dl->AddRectFilled(pt(.1f,.445f-delta),pt(.9f,.445f+delta),alpha(cyan,.12f));
        }
        line(pt(.10f,.445f),pt(.9f,.445f),alpha(cyan,.65f),1);
        for(int i=0;i<80;i++)dl->AddLine(at(.1f+.01f*i),at(.11f+.01f*i),cyan,2.4f);
        line(pt(x,.68f),at(x),amber);line(at(x),pt(.1f,f(x)),amber);
        ball(at(x),6,amber);ball(at(.49f),4,white);
        label(pt(x,.71f),"x",16,45,amber);label(pt(.055f,f(x)),intermediate?"y":"f(x)",15,.10f*w,cyan);
    }
    void exterior()const{
        // Orthographic projection of a parallelogram spanned by two vectors.
        float angle=.45f+.55f*(step+t),s=std::min(w*.23f,h*.245f);
        P p=pt(.5f,.6f);
        auto project=[&](float x,float y){return P{p.x+s*(x*std::cos(angle)-y*std::sin(angle)),p.y-s*.70f*(x*std::sin(angle)+y*std::cos(angle))};};
        float d=step?1.f:1.f-ease(t/.85f);
        P a=project(1,0),b=project(.7f*(1-d),d),c=project(1+.7f*(1-d),d);
        if(d>.001f)dl->AddQuadFilled(p,b,c,a,alpha(violet,.3f));
        line(a,c,alpha(cyan,.5f));line(b,c,alpha(amber,.5f));
        line(p,a,amber,3);line(p,b,cyan,3);
        ball(a,5,amber);ball(b,5,cyan);ball(p,3,white);
        label({a.x+12,a.y-15},"v_1",18,45,amber);
        label({b.x-14,b.y-15},"v_2",18,45,cyan);
    }

    void sets(bool overlap,bool chain,const std::vector<S>& labels)const{
        float a=ease(t/.78f),r=std::min(w*.17f,h*.19f);
        auto circle=[&](P p,float rad,C col,const S& name){
            dl->AddCircleFilled(p,rad,alpha(col,.10f),48);dl->AddCircle(p,rad,col,48,1.7f);
            label({p.x,p.y-rad+13},name,17,rad,col);
        };
        P p=pt(.5f,.445f);
        if(overlap){
            float d=r*(.96f-.44f*a);
            circle({p.x-d,p.y},r,cyan,labels.at(0));circle({p.x+d,p.y},r,amber,labels.at(1));
            ball({p.x,p.y+6},5,mint);
        }else{
            float scale=chain?1.38f:1.26f;
            circle(p,r*scale,cyan,labels.size()>1?labels[1]:"T");
            circle({p.x-r*.14f,p.y+r*.17f},r*.77f,violet,labels.empty()?"S":labels.front());
            ball({p.x+r*(.26f-.5f*a),p.y+.40f*r},5,amber);
        }
    }
    void permutation(const S& id)const{
        int n=id=="IV.1.ex3"?3:6;
        float a=ease((t-.05f)/.72f);
        auto pos=[&](int i,float y){return pt(.13f+.74f*i/(n-1),y);};
        for(int i=0;i<n;++i){
            int j=i;
            if(n==3){
                int sigma[]={1,0,2},tau[]={0,2,1};
                j=step==0?sigma[i]:step==1?sigma[tau[i]]:tau[sigma[i]];
            }else if(!step)j=(i+1)%n;
            else {int k=step==1?2:std::min(n-2,int(t*5));if(i==k)j++;if(i==k+1)j--;}
            auto from=pos(i,.295f),to=pos(j,.59f);C col=colors[i%5];
            line(from,to,alpha(col,.55f));ball(from,3,col);ball(to,3,col);ball(mix(from,to,a),6,col);
            for(float y:{.215f,.67f})label(pos(i,y),std::to_string(i+1),17,36,white);
        }
    }
    void residues(bool wilson)const{
        // A labelled finite illustration. The theorem below remains general.
        int n=wilson?6:4;
        float p=ease(t/.79f);
        if(!wilson||step!=2)label(pt(.5f,.20f),wilson?"p=7":"n=10,\\ a=3",17,w*.38f,cyan);
        if(wilson&&step==2){
            // A proper factor of a composite divides the factorial as well.
            label(pt(.50f,.20f),"p=8",17,w*.38f,cyan);
            for(int j=1;j<=7;++j){
                bool even=j%2==0;
                auto q=pt(.5f+.107f*(j-4),.40f+(even?.11f*p:0.f));
                ball(q,even?9.f:4.f,even?pink:cyan);
                label({q.x,q.y+22},std::to_string(j),19,w*.1f);
            }
            label(pt(.5f,.68f),"2\\mid 7!,\\quad 2\\nmid 7!+1",18,w*.70f,amber);
            return;
        }
        const int residues[]={1,3,9,7},inverse[]={0,3,4,1,2,5};
        auto at=[&](int i){float a=6.283185f*i/n;return pt(.5f+.27f*std::cos(a),.475f+.155f*std::sin(a));};
        for(int i=0;i<n;++i){
            int j=wilson?inverse[i]:(i+1)%n;
            auto a=at(i),b=at(j);C color=i==j?amber:colors[(i+j)%5];
            if(i==j){dl->AddCircle(a,13+4*p,amber,36,2);ball(a,5,amber);}
            else{
                line(a,b,alpha(color,.52f));
                if(wilson||i==std::min(3,int(t*4)))ball(mix(a,b,wilson?p:ease(std::fmod(t*4,1.f))),6,color);
                ball(a,3,color);
            }
            label({a.x+(a.x>o.x+w*.5f?20:-20),a.y},std::to_string(wilson?i+1:residues[i]),18,34,i==j?amber:white);
        }
        label(pt(.5f,.475f),wilson?(step?"1,\\ -1":"a\\leftrightarrow a^{-1}"):"\\times 3",17,.22f*w,white);
    }
    void fibers(const std::vector<S>& labels)const{
        // The same colours follow all representatives into their quotient.
        float p=ease((t-.05f)/.75f);
        for(int i=0;i<3;++i){
            float y=.265f+.178f*i;
            P q=pt(.78f,y);
            for(int j=-1;j<=1;++j){
                auto a=pt(.17f+.042f*std::abs(j),y+.051f*j);
                auto b=mix(a,q,p);
                line(a,q,alpha(colors[i],.35f),1);
                ball(a,3,colors[i]);ball(b,4,colors[i]);
            }
            ball(q,6,colors[i]);
            if(i+2<int(labels.size()))label(pt(.38f,y-.043f),labels[i+2],16,w*.26f,colors[i]);
        }
        label(pt(.19f,.695f),labels.front(),16,.26f*w);
        label(pt(.78f,.695f),labels[1],16,.32f*w);
    }
    void tensorPair()const{
        float f=ease(t/.78f),angle=.55f+.5f*(step+f);
        float s=std::min(w*.095f,h*.122f);
        auto at=[&](float x,float y,float z){
            float a=x*std::cos(angle)-z*std::sin(angle),b=x*std::sin(angle)+z*std::cos(angle);
            return P{o.x+w*.5f+s*a,o.y+h*.44f+s*(b*.36f-y*.79f)};
        };
        // Rank-one grid: both input families contribute one coordinate.
        for(int i=0;i<4;i++){
            line(at(i-1.5f,0,-1.5f),at(i-1.5f,0,1.5f),alpha(cyan,.52f),1);
            line(at(-1.5f,0,i-1.5f),at(1.5f,0,i-1.5f),alpha(violet,.52f),1);
            for(int j=0;j<4;j++)ball(at(i-1.5f,0,j-1.5f),2.6f,mint);
        }
        auto a=at(-.5f,0,-1.5f),b=at(-1.5f,0,.5f),c=at(-.5f,0,.5f);
        line(a,c,cyan);line(b,c,violet);
        ball(mix(a,c,f),5,cyan);ball(mix(b,c,f),5,violet);
        label({a.x,a.y-18},"i",17,35,cyan);label({b.x,b.y+18},"j",17,35,violet);
        label({c.x+18,c.y-16},"(i,j)",17,70,amber);
    }
    void derivation(const S& prev,const std::vector<S>& lines)const{
        float pos=t*float(lines.size());
        int k=std::min(int(lines.size())-1,int(pos));
        const auto& from=k?lines[k-1]:prev;
        if(!from.empty())label(pt(.5f,.245f),from,21,w*.86f,alpha(white,.65f));
        if(!from.empty()){
            line(pt(.5f,.338f),pt(.5f,.409f),cyan,1.8f);
            for(int sign:{-1,1})line(pt(.5f,.409f),pt(.5f+sign*.012f,.387f),cyan,1.5f);
        }
        Stage part=*this;part.t=unit(pos-k);part.step=step+k;
        part.equation(from,lines[k],from.empty()?.445f:.54f,.85f);
        auto a=pt(.5f-.25f*ease(t/.68f),.693f),b=pt(.5f+.25f*ease(t/.68f),.693f);
        line(a,b,alpha(cyan,.48f),1);ball(a,2,cyan);ball(b,2,cyan);
    }
    // A concrete map contributes its actual fibres. Limit the number of
    // displayed points, never silently truncate a finite carrier.
    bool finite(const Algebra::Workspace& graph,int id,auto name,auto edge)const{
        auto& f=graph.arrows.at(id);
        if(f.image.empty()||f.image.size()>12)return false;
        auto& a=graph.objects.at(f.from);auto& b=graph.objects.at(f.to);
        if(a.abstract()||b.abstract()||a.size()!=int(f.image.size())||b.size()<1||b.size()>12)return false;
        for(int y:f.image)if(y<0||y>=b.size())return false;
        int n=std::max(a.size(),b.size());
        float pitch=std::min(w*.76f/n,h*.25f);
        if(pitch<16)return false;
        auto src=[&](int i){return P{o.x+.53f*w+pitch*(i-.5f*(a.size()-1)),o.y+h*.31f};};
        auto dst=[&](int i){return P{o.x+.53f*w+pitch*(i-.5f*(b.size()-1)),o.y+h*.605f};};
        label(pt(.08f,.31f),name(f.from),17,w*.13f);
        label(pt(.08f,.605f),name(f.to),17,w*.13f);
        label(pt(.08f,.45f),edge(id),18,w*.13f,amber);
        for(int i=0;i<a.size();++i){
            auto u=src(i),v=dst(f.image[i]);
            C color=colors[f.image[i]%5];
            P one{u.x,u.y+h*.135f},two{v.x,v.y-h*.135f};
            dl->AddBezierCubic(u,one,two,v,alpha(color,.49f),1.6f,28);
            float tick=ease((t-.05f-.28f*i/a.size())/.52f);
            P mid=mix(one,two,tick);
            auto particle=mix(mix(mix(u,one,tick),mid,tick),mix(mid,mix(two,v,tick),tick),tick);
            ball(particle,4.8f,color);ball(u,3.8f,color);
            label({u.x,u.y-18},a.label(i),17,pitch*.90f);
        }
        for(int j=0;j<b.size();++j){
            P p=dst(j);bool mapped=std::find(f.image.begin(),f.image.end(),j)!=f.image.end();
            if(mapped)ball(p,5,colors[j%5]);else dl->AddCircle(p,4,alpha(white,.4f),18);
            label({p.x,p.y+18},b.label(j),17,pitch*.9f,mapped?white:alpha(white,.55f));
        }
        return true;
    }
    void paths(const Algebra::Workspace& wks,const Algebra::Map& refs,auto name,auto edge)const{
        std::vector<int> paths,nodes;
        auto add=[&](int id){
            if(paths.size()>=6||!wks.arrows.contains(id))return;
            auto& f=wks.arrows.at(id);
            if(!wks.objects.contains(f.from)||!wks.objects.contains(f.to))return;
            paths.push_back(id);
            for(int k:{f.from,f.to})if(std::find(nodes.begin(),nodes.end(),k)==nodes.end())nodes.push_back(k);
        };
        for(int k:refs)add(k);
        if(paths.size()==1&&finite(wks,paths.front(),name,edge))return;
        if(paths.empty())for(auto& [k,f]:wks.arrows)add(k);
        if(nodes.empty())for(auto& [k,g]:wks.objects)if(nodes.size()<4)nodes.push_back(k);
        bool chain=paths.size()>1;
        for(int k=1;chain&&k<int(paths.size());++k)
            chain=wks.arrows.at(paths[k-1]).to==wks.arrows.at(paths[k]).from;
        int n=int(nodes.size());
        bool sequence=chain&&n==4&&paths.size()==3;
        std::map<int,P> centers;
        for(int i=0;i<n;i++){
            float x=n==1?.5f:.18f+.64f*i/(n-1),y=.46f;
            if(n==3&&paths.size()>=3&&wks.arrows.at(paths.front()).from!=wks.arrows.at(paths.front()).to)
                y=i==1?.285f:.556f;
            if(n>=4&&!sequence){
                int count=(n+1)/2;
                x=.15f+.70f*(i%count)/(count-1);y=i<count?.29f:.56f;
            }
            centers[nodes[i]]=pt(x,y);
        }
        auto arc=[&](int j,int id){
            auto& f=wks.arrows.at(id);P a=centers[f.from],b=centers[f.to];
            bool loop=f.from==f.to;
            C col=colors[j%5];
            float dx=b.x-a.x,dy=b.y-a.y,len=std::max(1.f,std::hypot(dx,dy));
            int lane=0,total=0;
            for(int k:paths){
                auto& g=wks.arrows.at(k);
                if(std::minmax(f.from,f.to)==std::minmax(g.from,g.to)){
                    if(k==id)lane=total;
                    ++total;
                }
            }
            float sway=(lane-.5f*(total-1))*(f.from<f.to?1:-1)*std::min(.28f*h,.18f*w);
            P c1=mix(a,b,.33f),c2=mix(a,b,.67f);
            for(auto q:{&c1,&c2}){q->x-=sway*dy/len;q->y+=sway*dx/len;}
            if(loop){
                float side=n==1?(lane%2?1.f:-1.f):(a.x<o.x+w*.5f?1.f:-1.f);
                float r=std::min(h*.28f,w*.21f);
                c1={a.x+side*r,a.y-r};c2={a.x+side*r,a.y+.6f*r};
            }
            auto at=[&](float u){
                auto m=mix(c1,c2,u);
                return mix(mix(mix(a,c1,u),m,u),mix(m,mix(c2,b,u),u),u);
            };
            float u=chain?ease((t-.04f)*paths.size()/.83f-j):
                ease((t-.06f-.26f*j/std::max<size_t>(1,paths.size()))/.56f);
            dl->AddBezierCubic(a,c1,c2,b,alpha(col,.28f),1.6f,30);
            for(int i=0;i<28;++i){
                auto p=at(u*i/28),q=at(u*(i+1)/28);
                dl->AddLine(p,q,alpha(col,.53f+.44f*i/28),2);
            }
            P tip=at(.73f),tail=at(.70f);
            float theta=std::atan2(tip.y-tail.y,tip.x-tail.x);
            for(float d:{-.56f,.56f})line(tip,{tip.x-8*std::cos(theta+d),tip.y-8*std::sin(theta+d)},col);
            if(u>0&&u<1)ball(at(u),5.4f,col);
            auto caption=at(.5f);
            if(loop)caption.x+=caption.x>a.x?18:-18;
            else if(std::abs(dx)>std::abs(dy))caption.y+=caption.y>o.y+.47f*h?15:-16;
            else caption.x+=16;
            label(caption,edge(id),18,std::min(w*.25f,115.f),col);
        };
        for(int j=0;j<int(paths.size());++j)arc(j,paths[j]);
        for(int i=0;i<n;++i){
            auto p=centers.at(nodes[i]);
            C color=colors[i%5];
            ball(p,std::min(9.f,h*.04f),color);
            if(paths.empty()){
                float angle=6.283185f*t;float r=std::min(w/(n*3.5f),h*.15f);
                dl->AddCircle(p,r,alpha(color,.35f),48,1.5f);
                ball({p.x+r*std::cos(angle),p.y+r*std::sin(angle)},4,amber);
            }
            float sign=p.y<o.y+.39f*h?-1.f:1.f;
            label({p.x,p.y+sign*std::min(25.f,h*.084f)},name(nodes[i]),20,w*(n<=2?.31f:n<=6?.26f:.13f));
        }
    }
    void render(const S& id,const S& titleText,const S& model,const std::vector<S>& labels,
                const S& prev,const S& tex,const std::vector<S>& details,const Algebra::Workspace& graph,const Algebra::Map& refs,
                auto name,auto edge)const{
        dl->PushClipRect(o,pt(1,1),true);
        background();title(titleText);
        if(h>=124&&w>=152){
            if(model=="nested"||model=="cover")nested(model=="cover");
            else if(id=="A.2.1"||id=="A.2.3"||id=="A.2.4"||id=="A.2.5"||id=="A.2.6")sequence(id);
            else if(id.starts_with("A.3.")&&id!="A.3.4")curve(id=="A.3.5");
            else if(id=="II.4.ex16"||id=="II.8.ex16")residues(id=="II.4.ex16");
            else if(model=="overlap"||id=="I.1.1"||id=="II.6.6"||id=="II.7.1")sets(model=="overlap",true,labels);
            else if(id=="II.7.2"||id=="II.7.3"||id=="I.1.3"||id=="III.3.2")fibers(labels);
            else if(id=="I.5.2"||id=="II.3.4")tensorPair();
            else if(!details.empty()&&(model=="cancel"||model=="word"||model=="blocks"||model=="basis"))derivation(prev,details);
            else if(id=="IV.4.ex7"||id=="IV.1.ex3"||id=="II.2.1")permutation(id);
            else if(id=="VIII.4.ex6")exterior();
            else if(model=="polygon"||model=="action"||id=="II.9.ex6"||id=="II.9.ex7")
                orbit(model=="polygon",id=="II.9.ex7",model=="action"?labels:std::vector<S>{});
            else if(refs.empty()&&!details.empty()&&details.front()!=tex)derivation(prev,details);
            else paths(graph,refs,name,edge);
        }
        equation(prev,tex);
        dl->PopClipRect();
    }
};
}
