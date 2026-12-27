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
inline Tree build(int dim,int maxDepth=5){
    Tree out(1);
    float step=1;
    size_t start=0;
    for(int depth=1;depth<=maxDepth;depth++,step/=2.4f){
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
// A chart is a view onto genuine reduced words; it is not a finite group.
// For an infinite basis names identify the displayed generators only.
struct Options {
    std::vector<std::string> names;
    bool continuation=false, compact=false, symbolic=false, schematic=false;
    int depth=5,firstGenerator=0;
};
struct Anchor {
    Word word;P position;std::string label;bool generator=false;float opacity=1;
};
struct Chart {
    int base,dim;Word prefix;const Tree* tree=nullptr;
    std::vector<P> points;float opacity=1;
};
struct Preview {
    std::vector<Anchor> anchors;
    std::vector<Chart> charts;
    std::optional<Anchor> hover;
    std::optional<P> locate(const Word& word,float* opacity=nullptr)const{
        for(auto& c:charts){
            if(word.size()<c.prefix.size()||!std::equal(c.prefix.begin(),c.prefix.end(),word.begin()))continue;
            int k=0;
            for(size_t j=c.prefix.size();j<word.size();j++){
                int next=-1,letter=word[j]>0?word[j]-c.base:word[j]+c.base;
                if(std::abs(word[j])<=c.base||std::abs(word[j])>c.base+c.dim||!letter||std::abs(letter)>c.dim){k=-1;break;}
                for(int x=k+1;x<int(c.tree->size());x++)if((*c.tree)[x].parent==k&&(*c.tree)[x].letter==letter){next=x;break;}
                k=next;if(k<0)break;
            }
            if(k>=0){if(opacity)*opacity=c.opacity;return c.points[k];}
        }
        return {};
    }
    void translate(float x,float y){
        for(auto& a:anchors){a.position.x+=x;a.position.y+=y;}
        if(hover){hover->position.x+=x;hover->position.y+=y;}
        for(auto& c:charts)for(auto& p:c.points){p.x+=x;p.y+=y;}
    }
};
inline std::string generatorName(const Options& o,int index){
    int local=index-o.firstGenerator;
    return local>=0&&local<int(o.names.size())?o.names[local]:std::string(1,char('a'+index));
}
inline std::string displayWord(const Word& word,const Options& options){
    std::string result;
    for(int k:word){result+=generatorName(options,std::abs(k)-1);if(k<0)result+="^{-1}";}
    return result.empty()?"1":result;
}
inline Options overviewOptions(const Algebra::Workspace& w,int id,int first=0){
    const auto& g=w.objects.at(id);Options o;
    if(g.freeWord)return o;
    o.symbolic=true;o.continuation=true;
    const auto* basis=g.freeBasis&&w.objects.contains(g.freeBasis)?&w.objects.at(g.freeBasis):nullptr;
    o.schematic=!basis||(basis->abstract()&&basis->numbers()==Algebra::NumberDomain::None);
    int count=basis&&!basis->abstract()?std::min(6,basis->size()):6;
    if(basis&&!basis->abstract())o.continuation=basis->size()>count;
    for(int i=0;i<count;i++){
        std::string label="s_{"+std::to_string(first+i+1)+"}";
        if(basis){
            if(!basis->abstract())label=basis->label(i);
            else switch(basis->numbers()){
                case Algebra::NumberDomain::Natural:label=std::to_string(first+i);break;
                case Algebra::NumberDomain::Integer:label=std::to_string(first+i==0?0:(first+i)%2?(first+i+1)/2:-(first+i)/2);break;
                case Algebra::NumberDomain::Rational:label=i==0?"0":std::to_string(i)+"/7";break;
                case Algebra::NumberDomain::Real:label=std::to_string(i);break;
                case Algebra::NumberDomain::Complex:label=i%2?std::to_string(i/2)+"+i":std::to_string(i/2);break;
                default:break;
            }
        }
        o.names.push_back("["+label+"]");
    }
    return o;
}
inline std::vector<P> silhouette(std::vector<P> points){
    // Convex outline of the projected 3D reduced-word tree itself.
    std::sort(points.begin(),points.end(),[](P a,P b){return a.x==b.x?a.y<b.y:a.x<b.x;});
    auto cross=[](P a,P b,P c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);};
    std::vector<P> hull;
    for(auto p:points){while(hull.size()>=2&&cross(hull[hull.size()-2],hull.back(),p)<=0)hull.pop_back();hull.push_back(p);}
    auto lower=hull.size();
    for(auto it=points.rbegin();it!=points.rend();++it){while(hull.size()>lower&&cross(hull[hull.size()-2],hull.back(),*it)<=0)hull.pop_back();hull.push_back(*it);}
    if(hull.size()>1)hull.pop_back();return hull;
}
inline std::vector<P> treeSilhouette(const std::vector<P>& points,P center){
    // Trace an angular envelope rather than a convex box: the valleys between
    // the projected generator branches are part of the 3D tree's silhouette.
    constexpr int bins=48;
    std::array<float,bins> radius{};
    for(auto p:points){
        float x=p.x-center.x,y=p.y-center.y,r=std::hypot(x,y);
        int bin=std::clamp(int((std::atan2(y,x)+3.14159265f)*bins/6.2831853f),0,bins-1);
        radius[bin]=std::max(radius[bin],r);
    }
    auto original=radius;
    for(int i=0;i<bins;i++)radius[i]=std::max({original[i],original[(i+bins-1)%bins]*.82f,original[(i+1)%bins]*.82f});
    std::vector<P> outline;
    const float minimum=*std::max_element(radius.begin(),radius.end())*.22f;
    for(int i=0;i<bins;i++){
        float theta=(i+.5f)*6.2831853f/bins-3.14159265f,r=std::max(minimum,radius[i]);
        outline.push_back({center.x+r*std::cos(theta),center.y+r*std::sin(theta)});
    }
    return outline;
}
// Both the original single-object pane and an embedded Whole chart use the
// identical renderer. Region translates node-local coordinates into its canvas.
template<class Canvas> struct Region {
    Canvas& parent;float x,y,width,height,z;P mouse;bool hover;ImDrawList* dl;
    Region(Canvas& c,float x,float y,float width,float height):parent(c),x(x),y(y),width(width),height(height),z(c.z),
        mouse{c.mouse.x-x,c.mouse.y-y},hover(c.hit(x,y,width/2,height/2)),dl(c.dl){}
    P at(float a,float b)const{return parent.at(x+a,y+b);}
    bool hit(float a,float b,float w,float h)const{return hover&&std::abs(mouse.x-a)<w&&std::abs(mouse.y-b)<h;}
    void formula(float a,float b,const std::string& s,C col,float size){parent.formula(x+a,y+b,s,col,size);}
};
// Screen-space pickup bar and drop arrow. Sample the same cubic as the
// ribbon, so both marks stay on the path even on a steep or looping link.
struct Transfer {
    P a,b,c,d;
    float half;
    C color;
    bool tapered=false;
    int markAlpha=255;
    void draw(ImDrawList* dl)const{
        if(half<.72f||!(color>>24))return;
        auto at=[&](float t){
            float u=1-t;
            auto coord=[&](float p,float q,float r,float s){return u*u*u*p+3*t*u*u*q+3*t*t*u*r+t*t*t*s;};
            return P{coord(a.x,b.x,c.x,d.x),coord(a.y,b.y,c.y,d.y)};
        };
        auto mark=[&](bool drop){
            P end=drop?d:a;
            float radius=std::clamp(half*.73f,1.3f,7.f);
            float inset=radius*1.6f+2;
            float lo=0,hi=.32f;
            for(int j=0;j<9;++j){
                float t=(lo+hi)*.5f;auto p=at(drop?1-t:t);
                if(std::hypot(p.x-end.x,p.y-end.y)<inset)lo=t;else hi=t;
            }
            float t=drop?1-hi:hi;
            auto p=at(t),l=at(t-.005f),r=at(t+.005f);
            float dx=r.x-l.x,dy=r.y-l.y,len=std::hypot(dx,dy);
            if(len<.001f)return;
            dx/=len;dy/=len;
            radius=std::min(radius,std::hypot(p.x-end.x,p.y-end.y)*.45f);
            if(!drop&&tapered)radius*=.48f;
            auto uv=[&](float x,float y){return P{p.x+radius*(dx*x-dy*y),p.y+radius*(dy*x+dx*y)};};
            C ink=alpha(color,markAlpha);
            if(drop)dl->AddTriangleFilled(uv(1,0),uv(-.72f,1),uv(-.72f,-1),ink);
            else dl->AddLine(uv(0,-1),uv(0,1),ink,std::clamp(radius*.53f,1.1f,3.3f));
        };
        mark(false);mark(true);
    }
};
inline Transfer transfer(P a,P b,float half,C col,bool tapered=false){
    float dy=(b.y-a.y)/3;
    return {a,{a.x,a.y+dy},{b.x,b.y-dy},b,half,col,tapered};
}
inline void bridges(auto& c,const Chart& left,const Chart& right){
    if(!left.tree||right.points.empty())return;
    constexpr int opacity[]={85,108,38,12,4,2};
    auto q=right.points.front();
    for(size_t j=0;j<left.points.size();++j){
        auto& v=left.tree->at(j);auto p=left.points[j];
        int strength=int(std::ceil(opacity[std::min(v.depth,5)]*left.opacity*right.opacity));
        c.dl->AddLine(c.at(p.x,p.y),c.at(q.x,q.y),alpha(IM_COL32(114,164,218,255),strength),v.depth<2?1.12f:.55f);
    }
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
    transfer(c.at(a.x,a.y),c.at(b.x,b.y),half*c.z,col,true).draw(c.dl);
}
inline void draw(auto& c,auto& view,const Algebra::Group& g,int id,
                 float top,float bottom,const std::vector<P>& strip={},float half=0,
                 const std::vector<std::optional<Word>>* images=nullptr,
                 Preview* preview=nullptr,const Options& options={},float shiftX=0){
    if(preview)*preview=Preview{};
    Algebra::WordSubgroup subgroup;
    if(images)for(auto& x:*images)if(x)subgroup.add(*x);
    static const std::array<Tree,3> trees={build(1),build(2),build(3)};
    static const std::array<Tree,3> shortTrees={build(1,3),build(2,3),build(3,3)};
    static const std::array<Tree,3> mediumTrees={build(1,4),build(2,4),build(3,4)};
    int rank=options.names.empty()?g.rank:int(options.names.size());
    if(rank<=0)return;
    int count=(rank+2)/3, slots=count+int(options.continuation);
    float w=(c.width-(options.compact?10.f:32.f))/slots,mid=(top+bottom)*.5f;
    if(rank>=3&&c.hover&&c.mouse.y>=top&&c.mouse.y<=bottom&&ImGui::IsMouseDragging(1)){
        auto delta=ImGui::GetIO().MouseDelta;
        view.yaw+=delta.x*.009f;
        view.tilt=std::clamp(view.tilt+delta.y*.009f,-1.45f,1.45f);
    }
    // Face the positive horizontal/depth generators toward the lower pair
    // of branches at the default camera angle. This is a half-turn about the
    // vertical axis, not a relabeling of words: the vertical generator stays
    // at the same endpoint and the positive basis ports follow their vertices.
    const float sn=-sinf(view.yaw),cs=-cosf(view.yaw),st=sinf(view.tilt),ct=cosf(view.tilt);
    Word prefix;
    auto& chosen=view.prefixes[id];
    Chart previous;
    for(int block=0;block<count;block++){
        int localBase=block*3,base=options.firstGenerator+localBase,dim=std::min(3,rank-localBase);
        const auto& tree=(options.depth<=3?shortTrees:options.depth==4?mediumTrees:trees)[dim-1];
        float center=shiftX+(block-(slots-1)*.5f)*w;
        float pad=options.compact?8.f:26.f;
        float scale=std::min((w-pad)/3.48f,(bottom-top-(options.compact?30.f:50.f))/(dim==1?1.65f:3.48f));
        scale=std::max(options.compact?2.f:12.f,scale);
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
        if(block||count>1){
            Chart current{base,dim,{},&tree,points};
            if(block)bridges(c,previous,current);
            previous=std::move(current);
        }
        if(preview){
            preview->charts.push_back({base,dim,prefix,&tree,points});
            if(block==0)preview->anchors.push_back({{},points[0],"1",false});
            for(int k=0;k<dim;k++){
                Word gen=prefix;gen.push_back(base+k+1);
                P port=localBase+k<int(strip.size())?strip[localBase+k]:points[2*k+1];
                preview->anchors.push_back({gen,port,displayWord(gen,options),true});
            }
            if(hover>=0){Word word=prefix;auto local=wordAt(tree,hover,base);word.insert(word.end(),local.begin(),local.end());preview->hover=Anchor{word,points[hover],displayWord(word,options),false};}
        }
        chosen[block].clear();
        for(int k=0;k<dim;k++){
            P source=points[2*k+1];
            if(localBase+k<int(strip.size()))ribbon(c,source,strip[localBase+k],half,alpha(colors[k],64));
            if(!strip.empty())continue;
            float labelStep=std::min(38.f,w/std::max(1,dim));
            float x=center+(k-(dim-1)*.5f)*labelStep;
            c.dl->AddLine(c.at(x-9,top+8),c.at(x-2,top+8),colors[k],1.7f);
            c.formula(x+5,top+8,generatorName(options,base+k),colors[k],options.compact?std::clamp(labelStep*.66f,7.f,15.f):18);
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
            float factor=options.compact?std::clamp(scale/26.f,.45f,1.f):1.f;
            float r=std::clamp(c.z*factor*(v.depth<2?3.5f:v.depth==2?2.15f:v.depth==3?1.43f:v.depth==4?.94f:.68f),.4f,6.f);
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
        auto label=displayWord(display,options);
        if(strip.empty()||hover>=0)c.formula(center,bottom-(options.compact?7.f:10.f),label,ink,std::clamp((w-10)/std::max(1.f,float(label.size())*.55f),options.compact?7.f:10.f,options.compact?14.f:18.f));
        auto selectedWord=wordAt(tree,focus,base);prefix.insert(prefix.end(),selectedWord.begin(),selectedWord.end());
    }
    if(options.continuation){
        float center=shiftX+(count-(slots-1)*.5f)*w;
        float scale=std::max(2.f,std::min((w-(options.compact?8.f:26.f))/3.48f,(bottom-top-(options.compact?30.f:50.f))/3.48f));
        std::vector<P> points;for(auto& vertex:shortTrees[2]){
            auto& d=vertex.xyz;
            points.push_back({center+scale*(cs*d[0]-sn*d[2]),mid-scale*(ct*d[1]+st*(sn*d[0]+cs*d[2]))});
        }
        auto hull=treeSilhouette(points,{center,mid});std::vector<P> canvas;
        for(auto p:hull)canvas.push_back(c.at(p.x,p.y));
        if(canvas.size()>=3){
            auto centerPoint=c.at(center,mid);
            for(size_t k=0;k<canvas.size();k++)c.dl->AddTriangleFilled(centerPoint,canvas[k],canvas[(k+1)%canvas.size()],IM_COL32(71,100,152,42));
            c.dl->AddPolyline(canvas.data(),int(canvas.size()),IM_COL32(153,177,214,220),ImDrawFlags_Closed,std::max(1.f,c.z));
        }
        c.formula(center,mid,"\\cdots",ink,std::clamp(w*.3f,12.f,32.f));
    }
}
// All screen geometries in a rolling view derive from the same semantic
// integer basis index. A finite rail has a real right endpoint; F(N) does not.
struct RailSpec {
    int basis=0,total=0; // total == -1: countably infinite natural basis
    bool symbolic=false,natural=false;
    Algebra::NumberDomain domain=Algebra::NumberDomain::None;
    std::pair<int,int> key()const{return {basis,natural?-10:-20};}
};
inline std::optional<RailSpec> railSpec(const Algebra::Workspace& w,int id){
    auto& g=w.objects.at(id);
    int basis=g.freeBasis&&w.objects.contains(g.freeBasis)?g.freeBasis:id;
    if(g.freeWord&&g.rank>3)return RailSpec{basis,g.rank,false,false};
    if(g.symbolicFree&&basis!=id){
        auto& b=w.objects.at(basis);
        auto domain=b.numbers();
        if(domain==Algebra::NumberDomain::Natural||domain==Algebra::NumberDomain::Integer||domain==Algebra::NumberDomain::Rational)
            return RailSpec{basis,-1,true,domain==Algebra::NumberDomain::Natural,domain};
        if(!b.abstract()&&b.size()>3)return RailSpec{basis,b.size(),true,false};
    }
    return {};
}
inline float smooth(float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);}
struct RailSlot { int index;float x,opacity; };
struct RailBlock { int base,dimension;float x,body,outline; };
struct RailWindow {
    float offset=0,pitch=0;
    std::vector<RailSlot> cells;
    std::vector<RailBlock> blocks;
};
inline std::pair<float,float> railBounds(int total){
    if(total<0)return {4.f,100000.f};
    float center=std::min(4.f,(total-1)*.5f);
    return {center,std::max(center,total-1-center)};
}
inline RailWindow railWindow(const RailSpec& spec,float offset,float width){
    auto [lo,hi]=railBounds(spec.total);
    RailWindow out;out.offset=std::clamp(offset,lo,hi);out.pitch=std::max(3.f,std::min(62.f,width/(spec.total>0?std::min(14.f,spec.total+.65f):14.f)));
    int first=std::max(0,int(std::floor(out.offset-6.7f))),last=int(std::ceil(out.offset+6.7f));
    if(spec.total>=0)last=std::min(last,spec.total-1);
    for(int i=first;i<=last;i++){
        float dx=i-out.offset,opacity=smooth((6.65f-std::abs(dx))/1.2f);
        if(opacity>.001f)out.cells.push_back({i,dx*out.pitch,opacity});
    }
    int firstBlock=std::max(0,int(std::floor((out.offset-7.5f)/3))),lastBlock=int(std::ceil((out.offset+7.5f)/3));
    if(spec.total>=0)lastBlock=std::min(lastBlock,(spec.total-1)/3);
    for(int b=firstBlock;b<=lastBlock;b++){
        int base=b*3,dim=spec.total<0?3:std::min(3,spec.total-base);
        if(dim<=0)continue;
        float dx=base+(dim-1)*.5f-out.offset,d=std::abs(dx),vis=smooth((7.35f-d)/1.15f);
        float body=smooth((6.f-d)/2.f);
        if(vis>.001f)out.blocks.push_back({base,dim,dx*out.pitch,body*vis,(1-body)*vis});
    }
    return out;
}
inline float advanceRail(auto& view,const RailSpec& spec,bool over){
    auto key=spec.key();auto [lo,hi]=railBounds(spec.total);
    auto [it,inserted]=view.scroll.try_emplace(key);auto& state=it->second;
    if(inserted){state.offset=state.goal=lo;}
    state.offset=std::clamp(state.offset,lo,hi);state.goal=std::clamp(state.goal,lo,hi);
    auto& frames=view.railFrames[key];int frame=ImGui::GetFrameCount()+1;
    auto& io=ImGui::GetIO();
    if(over&&io.MouseWheel&&frames.second!=frame){state.goal=std::clamp(state.goal-io.MouseWheel,lo,hi);frames.second=frame;}
    // A visible basis and its chart use this exact same state. Smooth once
    // per frame, even when both are drawn. A later wheel updates next frame.
    if(frames.first!=frame){
        state.offset+=(state.goal-state.offset)*(1-std::exp(-20*io.DeltaTime));
        if(std::abs(state.goal-state.offset)<.002f)state.offset=state.goal;
        frames.first=frame;
    }
    view.rowHover|=over;
    return state.offset;
}
// A countable non-natural basis can use an explicit enumeration without
// pretending that Z or Q is a finite carrier. Calkin-Wilf yields each
// positive rational exactly once; signs alternate, and zero is first.
inline std::pair<int,int> rationalIndex(int index){
    if(!index)return {0,1};
    unsigned k=unsigned((index+1)/2);int numerator=1,denominator=1;
    unsigned highest=1;while(highest<=k/2)highest*=2;
    for(unsigned bit=highest/2;bit;bit/=2){
        if(k&bit)numerator+=denominator;else denominator+=numerator;
    }
    return {index%2?numerator:-numerator,denominator};
}
inline std::optional<double> railScalar(const RailSpec& spec,int index){
    using Algebra::NumberDomain;
    if(spec.natural||spec.domain==NumberDomain::Natural)return double(index);
    if(spec.domain==NumberDomain::Integer)return double(index%2?(index+1)/2:-index/2);
    if(spec.domain==NumberDomain::Rational){auto [n,d]=rationalIndex(index);return double(n)/d;}
    return {};
}
inline std::string railName(const Algebra::Workspace& w,const RailSpec& spec,int index,bool generator){
    if(!generator){
        auto& b=w.objects.at(spec.basis);
        if(spec.natural)return std::to_string(index);
        if(spec.domain==Algebra::NumberDomain::Integer)return std::to_string(index%2?(index+1)/2:-index/2);
        if(spec.domain==Algebra::NumberDomain::Rational){auto [n,d]=rationalIndex(index);return std::to_string(n)+(d==1?"":"/"+std::to_string(d));}
        if(!b.abstract())return b.label(index);
        return std::string(1,char('a'+index));
    }
    if(!spec.symbolic)return std::string(1,char('a'+index));
    return "["+railName(w,spec,index,false)+"]";
}
inline void fadeVertices(ImDrawList* dl,int start,float opacity){
    for(int i=start;i<dl->VtxBuffer.Size;i++){
        auto& col=dl->VtxBuffer[i].col;
        col=alpha(col,int(float(col>>24)*std::clamp(opacity,0.f,1.f)));
    }
}
inline void rollingDraw(auto& region,auto& view,const Algebra::Workspace& w,int groupId,int chartId,
                        const RailSpec& spec,const RailWindow& rail,float top,float bottom,float railY,
                        Preview& preview,const std::vector<std::optional<Word>>* images=nullptr,float portHalf=12.f){
    preview=Preview{};
    auto& g=w.objects.at(groupId);
    for(auto block:rail.blocks){
        float width=std::max(8.f,block.dimension*rail.pitch);
        Region chart(region,block.x,0,width,region.height);
        Options opt;opt.compact=true;opt.symbolic=spec.symbolic;opt.firstGenerator=block.base;
        opt.depth=block.body<.15f||width*chart.z<110?3:width*chart.z<250?4:5;
        for(int j=0;j<block.dimension;j++)opt.names.push_back(railName(w,spec,block.base+j,true));
        std::vector<P> ports;
        for(int j=0;j<block.dimension;j++)ports.push_back({(block.base+j-rail.offset)*rail.pitch-block.x,railY});
        struct ChartView {
            float& yaw;float& tilt;std::map<int,std::map<int,Word>> prefixes;
        } local{view.yaw,view.tilt,{}};
        auto& selected=view.prefixes[chartId][block.base/3];
        local.prefixes[0][0]=selected;
        Preview one;int start=region.dl->VtxBuffer.Size;
        // Every chart is rooted at the identity of its own generator subset.
        // Unlike a prefix-rebased chart, its ports always represent literal
        // basis generators even after selecting a reduced word.
        chart.hover=chart.hover&&block.body>.22f;
        for(auto& p:ports)p.y-=portHalf+1;
        draw(chart,local,g,0,top,bottom,ports,std::min(8.f,rail.pitch*.28f),images,&one,opt);
        selected=local.prefixes[0][0];fadeVertices(region.dl,start,block.body);
        one.translate(block.x,0);
        if(block.outline>.002f&&!one.charts.empty()){
            P mid{block.x,(top+bottom)*.5f};
            auto hull=treeSilhouette(one.charts.front().points,mid);
            std::vector<P> canvas;for(auto p:hull)canvas.push_back(region.at(p.x,p.y));
            auto c=region.at(mid.x,mid.y);C fill=alpha(IM_COL32(71,100,152,42),int(42*block.outline));
            for(size_t j=0;j<canvas.size();j++)region.dl->AddTriangleFilled(c,canvas[j],canvas[(j+1)%canvas.size()],fill);
            if(canvas.size()>=3)region.dl->AddPolyline(canvas.data(),int(canvas.size()),alpha(ink,int(210*block.outline)),ImDrawFlags_Closed,std::max(1.f,region.z));
            if(spec.total<0)region.formula(mid.x,mid.y,"\\cdots",alpha(ink,int(255*block.outline)),std::clamp(width*.22f,12.f,32.f));
        }
        if(block.body>.05f){
            if(!preview.charts.empty()&&!one.charts.empty()){
                one.charts.front().opacity=block.body;
                bridges(region,preview.charts.back(),one.charts.front());
            }
            for(auto& c:one.charts){c.opacity=block.body;preview.charts.push_back(std::move(c));}
            if(one.hover){one.hover->opacity=block.body;preview.hover=std::move(one.hover);}
            for(auto& a:one.anchors)if(!a.generator){a.opacity=block.body;preview.anchors.push_back(std::move(a));}
        }
    }
    // Rail cells remain the exact basis even while a chart is a silhouette.
    // Map trace links attach to these stable ports, never to a fake vertex.
    for(auto item:rail.cells)preview.anchors.push_back({{item.index+1},{item.x,railY},railName(w,spec,item.index,true),true,item.opacity});
}

}
