#pragma once
#include "../Algebra.h"
#include "../imgui/imgui.h"
#include <array>
#include <cmath>

// Each chart is a ball of reduced words on at most three consecutive
// generators. A vertex in one chart indexes the origin of the next chart.
namespace FreeCayley {
using Word=Algebra::Map;
using P=ImVec2;
using C=ImU32;
constexpr C colors[]={IM_COL32(225,143,166,255),IM_COL32(127,168,217,255),IM_COL32(255,208,99,255)};
constexpr C ink=IM_COL32(235,240,254,255);
inline C alpha(C c,int a){return (c&0xffffff)|IM_COL32(0,0,0,a);}
struct Vertex {
    int parent=-1,letter=0,depth=0;
    float xyz[3]{};
};
using Tree=std::vector<Vertex>;
inline Tree build(int dim){
    Tree out(1);
    float step=1;
    size_t start=0;
    for(int depth=1;depth<=5;depth++,step/=2.4f){
        size_t end=out.size();
        for(size_t i=start;i<end;i++)for(int j=0;j<dim;j++)for(int sign:{1,-1}){
            int letter=sign*(j+1);
            if(letter==-out[i].letter)continue;
            Vertex v=out[i];
            v.parent=int(i);v.letter=letter;v.depth=depth;
            v.xyz[j]+=step*sign;
            out.push_back(v);
        }
        start=end;
    }
    return out;
}
inline Word wordAt(const Tree& tree,int i,int base){
    Word word;
    for(;i>0;i=tree[i].parent){
        int k=tree[i].letter;
        word.push_back(k>0?k+base:k-base);
    }
    std::reverse(word.begin(),word.end());
    return word;
}
inline void ribbon(auto& c,P a,P b,float half,C col){
    auto old=c.dl->Flags;
    c.dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    auto left=c.at(a.x,a.y),right=left;
    for(int i=1;i<=26;i++){
        float t=i/26.f,u=t*t*(3-2*t);
        float x=a.x+(b.x-a.x)*u,y=a.y+(b.y-a.y)*t;
        P l=c.at(x-half*u,y),r=c.at(x+half*u,y);
        c.dl->AddQuadFilled(left,right,r,l,col);
        left=l;right=r;
    }
    c.dl->Flags=old;
}
inline void draw(auto& c,auto& view,const Algebra::Group& g,int id,
                 float top,float bottom,const std::vector<P>& strip={},float half=0,
                 const std::vector<std::optional<Word>>* images=nullptr){
    Algebra::WordSubgroup subgroup;
    if(images)for(auto& x:*images)if(x)subgroup.add(*x);
    static const std::array<Tree,3> trees={build(1),build(2),build(3)};
    int count=(g.rank+2)/3;
    float w=(c.width-32)/count,mid=(top+bottom)*.5f;
    if(g.rank>=3&&c.hover&&c.mouse.y>=top&&c.mouse.y<=bottom&&ImGui::IsMouseDragging(1)){
        auto delta=ImGui::GetIO().MouseDelta;
        view.yaw+=delta.x*.009f;
        view.tilt=std::clamp(view.tilt+delta.y*.009f,-1.45f,1.45f);
    }
    const float sn=sinf(view.yaw),cs=cosf(view.yaw),st=sinf(view.tilt),ct=cosf(view.tilt);
    Word prefix;
    P anchor{};
    auto& chosen=view.prefixes[id];
    for(int block=0;block<count;block++){
        int base=block*3,dim=std::min(3,g.rank-base);
        const auto& tree=trees[dim-1];
        float center=(block-(count-1)*.5f)*w;
        float scale=std::min((w-26)/3.48f,(bottom-top-50)/(dim==1?1.65f:3.48f));
        scale=std::max(12.f,scale);
        auto project=[&](const Vertex& v){
            auto& d=v.xyz;
            if(dim<3)return P{center+scale*d[0],mid-scale*d[1]};
            return P{center+scale*(cs*d[0]-sn*d[2]),mid-scale*(ct*d[1]+st*(sn*d[0]+cs*d[2]))};
        };
        std::vector<P> points;
        points.reserve(tree.size());
        float best=8.f/c.z;
        int hover=-1;
        for(int i=0;i<int(tree.size());i++){
            auto p=project(tree[i]);points.push_back(p);
            if(c.hover){
                float dist=std::hypot(c.mouse.x-p.x,c.mouse.y-p.y);
                if(dist<best){best=dist;hover=i;}
            }
        }
        if(hover>=0){
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            if(ImGui::IsMouseClicked(0)){
                chosen[block]=wordAt(tree,hover,base);
                for(int j=block+1;j<count;j++)chosen[j].clear();
            }
        }
        if(block){
            if(!prefix.empty()){
                for(int i=0;i<42;i+=2){
                    auto at=[&](float t){return c.at(anchor.x+t*(center-anchor.x),anchor.y+t*(mid-anchor.y));};
                    c.dl->AddLine(at(i/42.f),at((i+1)/42.f),alpha(ink,145),1.2f);
                }
            }
            float x=center-w*.5f;
            c.dl->AddLine(c.at(x,top+24),c.at(x,bottom-24),IM_COL32(113,144,192,50));
        }
        for(int k=0;k<dim;k++){
            P source=points[2*k+1];
            if(!strip.empty())ribbon(c,source,strip[base+k],half,alpha(colors[k],64));
            float x=center+(k-(dim-1)*.5f)*38;
            c.dl->AddLine(c.at(x-12,top+10),c.at(x-2,top+10),colors[k],1.7f);
            c.formula(x+7,top+10,std::string(1,char('a'+base+k)),colors[k],18);
        }
        // Tiny outer vertices use a small filled mark until magnification
        // makes individual circles resolvable.
        for(int i=1;i<int(tree.size());i++){
            auto& v=tree[i];auto p=points[i],a=points[v.parent];
            C color=colors[std::abs(v.letter)-1];
            c.dl->AddLine(c.at(a.x,a.y),c.at(p.x,p.y),alpha(color,v.depth==5?85:v.depth==4?164:238),
                          std::clamp(c.z*(v.depth<3?1.25f:.94f),.65f,2.1f));
        }
        int focus=0;
        for(int letter:chosen[block]){
            for(int i=focus+1;i<int(tree.size());i++)if(tree[i].parent==focus&&
                tree[i].letter==(letter>0?letter-base:letter+base)){focus=i;break;}
        }
        anchor=points[focus];
        std::vector<int> states;
        std::vector<bool> direct;
        if(images){
            states.resize(tree.size());direct.resize(tree.size());
            for(int x:prefix)states[0]=subgroup.follow(states[0],x);
            for(size_t i=1;i<tree.size();i++){
                auto& v=tree[i];
                states[i]=subgroup.follow(states[v.parent],v.letter+(v.letter>0?base:-base));
            }
            for(auto& image:*images)if(image&&image->size()>=prefix.size()&&image->size()<=prefix.size()+5&&
                std::equal(prefix.begin(),prefix.end(),image->begin())){
                int current=0;
                for(size_t j=prefix.size();j<image->size();j++){
                    bool found=false;
                    for(int i=current+1;i<int(tree.size());i++)if(tree[i].parent==current&&
                        tree[i].letter+(tree[i].letter>0?base:-base)==image->at(j)){
                        current=i;found=true;break;
                    }
                    if(!found){current=-1;break;}
                }
                if(current>=0)direct[current]=true;
            }
        }
        int path=hover>=0?hover:focus;
        for(int i=path;i>0;i=tree[i].parent){
            P p=points[i],a=points[tree[i].parent];
            c.dl->AddLine(c.at(a.x,a.y),c.at(p.x,p.y),ink,2.1f);
        }
        for(int i=int(tree.size())-1;i>=0;i--){
            auto& v=tree[i];auto p=points[i];
            P q=c.at(p.x,p.y);
            float r=std::clamp(c.z*(v.depth<2?3.5f:v.depth==2?2.15f:v.depth==3?1.43f:v.depth==4?.94f:.68f),.5f,6.f);
            C color=ink;
            if(images&&states[i]==0){
                color=direct[i]?IM_COL32(95,222,178,255):IM_COL32(165,231,214,255);
                r*=direct[i]?1.7f:1.15f;
            }
            C col=alpha(color,v.depth==5?96:v.depth==4?183:250);
            if(r<1)c.dl->AddRectFilled({q.x-r,q.y-r},{q.x+r,q.y+r},col);
            else c.dl->AddCircleFilled(q,r,col,10);
            if(v.depth==1&&v.letter>0)c.dl->AddCircle(q,r+2,colors[v.letter-1],12,1.4f);
            if((focus&&i==focus)||i==hover)c.dl->AddCircle(q,r+4,ink,14,1.5f);
        }
        Word display=prefix;
        auto local=wordAt(tree,path,base);
        display.insert(display.end(),local.begin(),local.end());
        auto label=Algebra::element(g,display);
        c.formula(center,bottom-10,label,ink,std::clamp((w-20)/std::max(1.f,float(display.size())),10.f,18.f));
        prefix.insert(prefix.end(),chosen[block].begin(),chosen[block].end());
    }
}
}
