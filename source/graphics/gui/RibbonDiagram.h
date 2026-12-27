#pragma once
#include "../Algebra.h"
#include "../GroupConstructions.h"
#include "../FiniteDiagram.h"
#include "StudyVisual.h"
#include "FreeCayley.h"
#include "GroupRibbon.h"
#include "MapPlot.h"
#include "ElementProbes.h"
#include "AnalysisLabVisual.h"
#include "../imgui/imgui_internal.h"
#include <set>

namespace RibbonVisual {
using namespace Algebra;
struct Slice {
    std::set<int> objects,arrows;
    bool chain=false;
    void include(const Workspace& w,int i){
        const auto& f=w.arrows.at(i);
        objects.insert(f.from);objects.insert(f.to);arrows.insert(i);
    }
};
// No duplicate construction is kept in the view. Grouped inclusions
// follow the actual diagram, so deletion also breaks the displayed chain.
inline Slice scope(const Workspace& w,int object,int arrow,const std::set<int>& nodes,
                   const std::set<int>& edges,bool whole,bool expand,auto hidden){
    Slice s;
    auto visible=[&](const Arrow& f){return !hidden(f.from)&&!hidden(f.to);};
    if(whole){
        for(auto& [i,g]:w.objects)if(!hidden(i))s.objects.insert(i);
    }else if(nodes.size()+edges.size()>1){
        for(int i:nodes)if(w.objects.contains(i)&&!hidden(i))s.objects.insert(i);
        for(int i:edges)if(w.arrows.contains(i)&&visible(w.arrows.at(i)))s.include(w,i);
        if(nodes.empty()&&!s.arrows.empty())return s;
    }else{
        if(nodes.size()==1&&edges.empty()&&!arrow&&w.objects.contains(*nodes.begin())&&!hidden(*nodes.begin())){
            s.objects.insert(*nodes.begin());return s;
        }
        if(w.objects.contains(object)&&!hidden(object))s.objects.insert(object);
        if(arrow&&visible(w.arrows.at(arrow)))s.include(w,arrow);
        if(!expand||(arrow&&w.arrows.at(arrow).relation!=Relation::Inclusion))return s;
        size_t n;
        do{
            n=s.objects.size();
            for(auto& [i,f]:w.arrows)if(f.relation==Relation::Inclusion&&visible(f)&&
                (s.objects.contains(f.from)||s.objects.contains(f.to)))s.include(w,i);
        }while(n<s.objects.size());
        s.chain=!s.arrows.empty();
        return s;
    }
    for(auto& [i,f]:w.arrows)if(s.objects.contains(f.from)&&s.objects.contains(f.to))s.arrows.insert(i);
    return s;
}

inline std::vector<S> elements(const Group& g){
    if(!g.abstract()){
        std::vector<S> out;
        for(int i=0;i<g.size();++i)out.push_back(g.label(i));
        return out;
    }
    if(g.graphOf)return {"(x,f(x))","\\cdots"};
    S d=g.divisor.empty()?"N":g.divisor;
    switch(g.form){
    case Form::Category:return {};
    case Form::Zero:return {"0"};
    case Form::Interval:return {decimal(g.lo),"\\cdots","x","\\cdots",decimal(g.hi)};
    case Form::Cyclic:return {"e","a","a^2","a^3","\\cdots","a^{n-1}"};
    case Form::Quotient:case Form::Cosets:
        if(g.set()&&g.divisor.empty())return {"[x]","[y]","\\cdots","[z]"};
        if(g.module()||g.ring())return {d,"x+"+d,"\\cdots","y+"+d};
        return {d,"g"+d,"\\cdots","h"+d};
    case Form::Group:return {"e","g","g^{-1}","\\cdots","h"};
    case Form::Module:return {"0","u","v","\\cdots","u+v"};
    case Form::Ring:return {"0","1","a","\\cdots","b"};
    case Form::Product:return {"(x,y)","(u,v)","\\cdots","(s,t)"};
    default:break;
    }
    if(g.freeWord){
        std::vector<S> out{"e"};
        for(int i=0;i<g.rank;i++)out.emplace_back(1,char('a'+i));
        out.push_back("\\cdots");return out;
    }
    if(g.base=="R")return {"\\cdots","-1","0","1","\\cdots"};
    if(g.base=="N")return {"1","2","3","\\cdots","n"};
    if(g.strips())return {"\\cdots","-2","-1","0","1","2","\\cdots"};
    if(g.ring())return {"0","1","x","\\cdots","y"};
    if(g.module())return {"0","u","\\cdots","v"};
    return {"x_1","x_2","\\cdots","x_n"};
}

// Topological layers for chains. Break cycles once at the leftmost
// remaining object. Within a layer preserve the diagram's horizontal order.
inline std::vector<Map> layers(const Workspace& w,const Slice& s){
    std::set<int> left=s.objects;
    std::vector<Map> result;
    auto less=[&](int a,int b){
        auto& x=w.objects.at(a);auto& y=w.objects.at(b);
        return x.x!=y.x?x.x<y.x:x.y<y.y;
    };
    while(!left.empty()){
        auto ready=left;
        for(int i:s.arrows){
            auto& f=w.arrows.at(i);
            if(f.from!=f.to&&left.contains(f.from))ready.erase(f.to);
        }
        if(ready.empty())ready.insert(*std::min_element(left.begin(),left.end(),less));
        Map row(ready.begin(),ready.end());
        std::sort(row.begin(),row.end(),less);
        for(int id:row)left.erase(id);
        result.push_back(std::move(row));
    }
    return result;
}

inline void intervals(auto& c,auto& view,const Workspace& w,const Slice& s,auto name,auto edge,const std::vector<ElementProbes::Trace>& probes,auto pin){
    double lo=INFINITY,hi=-INFINITY;
    Map order;
    for(int id:s.objects){
        auto& g=w.objects.at(id);lo=std::min(lo,g.lo);hi=std::max(hi,g.hi);
        order.push_back(id);
    }
    std::stable_sort(order.begin(),order.end(),[&](int a,int b){
        auto& x=w.objects.at(a);auto& y=w.objects.at(b);
        return x.hi-x.lo>y.hi-y.lo;
    });
    float width=c.width-188,step=std::min(69.f,(c.height-46)/order.size());
    std::map<int,ImVec2> shifts;
    bool hot=false;double probe=0;
    for(int j=0;j<int(order.size());j++){
        float y=(j-(order.size()-1)*.5f)*step;
        auto d=view.detailShift(c,order[j],47-c.width/2,y,84);
        shifts[order[j]]=d;
        if(c.hit(20+d.x,y+d.y,width/2,step*.5f)){
            hot=true;view.ribbonClaimed=true;probe=lo+(hi-lo)*((c.mouse.x-20-d.x)/width+.5);
        }
    }
    for(int j=0;j<int(order.size());j++){
        auto id=order[j];auto& g=w.objects.at(id);
        auto delta=shifts.at(id);
        auto at=[&](double x){return delta.x+20+width*float((x-lo)/std::max(1e-14,hi-lo)-.5);};
        float y=delta.y+(j-(order.size()-1)*.5f)*step,a=at(g.lo),b=at(g.hi);
        if(hot)c.dl->AddLine(c.at(at(probe),y-step*.5f),c.at(at(probe),y+step*.5f),gold,1.3f);
        C col=hot&&probe>=g.lo&&probe<=g.hi&&!(g.tex.starts_with("(")&&probe==g.lo)&&!(g.tex.ends_with(")")&&probe==g.hi)?gold:j%2?mint:blue;
        c.formula(delta.x+47-c.width/2,y,name(id),white,16);
        c.dl->AddLine(c.at(at(lo),y),c.at(at(hi),y),fade(muted,75));
        c.dl->AddLine(c.at(a,y),c.at(b,y),col,4*c.z);
        bool openL=g.tex.starts_with("("),openR=g.tex.ends_with(")");
        if(openL)c.dl->AddCircle(c.at(a,y),4*c.z,col);else c.dl->AddCircleFilled(c.at(a,y),4*c.z,col);
        if(openR)c.dl->AddCircle(c.at(b,y),4*c.z,col);else c.dl->AddCircleFilled(c.at(b,y),4*c.z,col);
        c.formula((a+b)*.5f,y-15,S(openL?"(":"[")+decimal(g.lo)+","+decimal(g.hi)+(openR?")":"]"),col,15);
        if(hot&&c.hit(c.mouse.x,y,width*.5f,11)&&ElementProbes::pinGesture())if(auto value=ElementProbes::scalar(w,id,probe))pin(id,*value);
        for(auto& trace:probes)if(auto it=trace.nodes.find(id);it!=trace.nodes.end())for(auto& h:it->second)if(auto x=ElementProbes::asScalar(h.value))
            if(*x>=g.lo&&*x<=g.hi)ElementProbes::marker(c,at(*x),y,6+trace.pin.slot*.8f,trace.pin.slot,h.numerical);
        for(int k:s.arrows){
            auto& f=w.arrows.at(k);
            if(f.from!=id)continue;
            int dest=int(std::find(order.begin(),order.end(),f.to)-order.begin());
            auto other=shifts.at(f.to);
            float x=c.width*.5f-42+delta.x,t=y+(dest-j)*step+other.y-delta.y;
            float u=c.width*.5f-42+other.x;
            c.dl->AddLine(c.at(x,y),c.at(u,t),muted);
            c.tip(u,t,u-x,t-y,muted);
            c.formula((x+u)*.5f-15,(t+y)*.5f,edge(k),muted,15);
        }
    }
    if(hot)c.formula(c.mouse.x,step*order.size()*.5f+10,decimal(probe),gold,16);
}
// Only products certified by construction metadata (including limits
// of discrete diagrams) or the explicit cyclic-product representation are
// decomposed. A tuple-looking label on an arbitrary carrier is not evidence.
struct ProductSpec {
    Map factors,legs,sizes;
    bool finite=false,coordinate=false,cyclic=false;
    int count()const{return int(sizes.size());}
    int projection(int arrow)const{
        auto i=std::find(legs.begin(),legs.end(),arrow);
        return i==legs.end()?-1:int(i-legs.begin());
    }
};
inline std::optional<ProductSpec> productSpec(const Workspace& w,int id){
    auto it=w.objects.find(id);if(it==w.objects.end())return {};
    const auto& g=it->second;ProductSpec p;
    bool explicitProduct=g.constructionKind==Categorical::Product||
        (g.constructionKind==FiniteDiagram::Limit&&g.constructionEdges.empty());
    if(!explicitProduct){
        // Kind::Product explicitly stores the componentwise additive/group
        // operation on C_n x C_m, unlike a guessed pair from arbitrary labels.
        if(g.constructionKind||g.detachedConstruction||g.kind!=Kind::Product||
           g.ring()||g.set()||g.n<1||g.m<2)return {};
        p.finite=p.cyclic=true;p.sizes={g.n,g.m};return p;
    }
    if(g.rank<0||g.form==Form::Category||g.constructionFactors.size()<2||
       g.constructionFactors.size()!=g.constructionArrows.size())return {};
    p.factors=g.constructionFactors;p.legs=g.constructionArrows;p.finite=g.constructionExact&&!g.abstract();
    long long total=1;int rank=0;bool coordinates=g.abstract()&&g.rank>0&&!g.base.empty();
    for(int j=0;j<int(p.factors.size());++j){
        auto h=w.objects.find(p.factors[j]);auto leg=w.arrows.find(p.legs[j]);
        if(h==w.objects.end()||leg==w.arrows.end()||leg->second.from!=id||leg->second.to!=p.factors[j])return {};
        const auto& a=h->second;p.sizes.push_back(a.size());
        if(p.finite){
            if(a.abstract()||leg->second.image.size()!=size_t(g.size()))return {};
            if(total>4096||a.size()>4096)return {};
            total*=a.size();
        }
        coordinates=coordinates&&a.abstract()&&a.rank>0&&a.base==g.base&&!a.freeWord&&a.integerStep==g.integerStep;
        rank+=std::max(0,a.rank);
    }
    if(p.finite&&total!=g.size())return {};
    // Projected coordinates come from the actual canonical maps, verified
    // against the same tuple ordering used by Categorical/FiniteDiagram.
    if(p.finite)for(int x=0;x<g.size();++x){
        auto tuple=Categorical::decodeTuple(x,p.sizes);
        for(int j=0;j<p.count();++j)if(w.arrows.at(p.legs[j]).image[x]!=tuple[j])return {};
    }
    p.coordinate=coordinates&&rank==g.rank;
    return p;
}
inline Map productTuple(const Workspace& w,const ProductSpec& spec,int value){
    if(spec.cyclic)return Categorical::decodeTuple(value,spec.sizes);
    Map tuple;for(int arrow:spec.legs)tuple.push_back(w.arrows.at(arrow).image.at(value));return tuple;
}
inline std::pair<int,int> productWindow(int total,int extent,int start){
    int length=std::min(total,std::max(1,extent));return {std::clamp(start,0,std::max(0,total-length)),length};
}
// An individual cell on a factor's projected circular rail. The front
// half is near the viewer (positive y); the back half is darker but remains
// readable and selectable. The ellipsis is not an element or a link target.
struct ProductSlot {
    int value=-1,tuple=-1;
    S label;
    float x=0,y=0,depth=0,alpha=1,hw=0,hh=0;
};
struct DrumGeometry {
    float radius=0,depth=0;
    std::vector<ProductSlot> slots;
};
inline int wrapProduct(int i,int n){return (i%n+n)%n;}
// Only the horizontal radius grows with the number of visible slots.
// The full rise from front to back is two vertical radii, capped at hh
// (half the cell height). A singleton stays flat.
inline constexpr int drumMaxSlots=10;
inline float productPitch(float width){return std::min(52.f,std::max(12.f,width/7.6f));}
inline float productRowPitch(float hh){return 2*hh+4;}
inline float drumScale(int n){
    if(n<=1)return 0;
    int divisions=n>drumMaxSlots?drumMaxSlots+2:n;
    return .70710678118f/std::sin(3.14159265359f/divisions);
}
inline float drumDepth(int n,float hh){return n>1?hh*.5f:0.f;}
inline DrumGeometry productDrum(int n,int center,float phase,float x,float y,float width,float hh){
    DrumGeometry out;
    if(n<=0)return out;
    constexpr float tau=6.28318530718f;
    // Small finite carriers populate the entire circumference. Larger
    // carriers reserve the center of the far arc for an omission marker.
    const bool truncated=n>drumMaxSlots;
    int divisions=truncated?drumMaxSlots+2:n;
    float pitch=productPitch(width);
    out.radius=drumScale(n)*pitch;
    out.depth=drumDepth(n,hh);
    auto add=[&](int value,float angle){
        float depth=std::cos(angle),opacity=.62f+.38f*(depth+1)*.5f;
        ProductSlot slot;slot.value=value;slot.x=x+out.radius*std::sin(angle);
        slot.y=y+out.depth*depth;slot.depth=depth;slot.alpha=opacity;
        slot.hw=pitch*.47f;
        slot.hh=hh;
        out.slots.push_back(slot);
    };
    if(n==1){
        // A singleton degenerates to one ordinary cell.
        add(0,0);
    }else if(!truncated){
        for(int j=0;j<n;++j)add(wrapProduct(center+j,n),tau*(j-phase)/n);
    }else{
        // The intermediate long arc is not enumerated. The far center has
        // exactly one noninteractive omission mark rather than a fake value.
        for(int j=-4;j<=4;++j)add(wrapProduct(center+j,n),tau*(j-phase)/divisions);
        add(-1,tau*.5f);
    }
    // Draw and hit-test in physical depth order, even while rotating.
    std::stable_sort(out.slots.begin(),out.slots.end(),[](auto& a,auto& b){return a.depth<b.depth;});
    return out;
}
struct Strip {
    std::vector<S> cells;
    std::vector<double> samples;
    NumberDomain numeric=NumberDomain::None;
    double numericalCenter=0,numericalStep=1;
    struct Position {float x,y,alpha;};
    std::vector<Position> positions;
    std::vector<Map> values;
    Map coordinates;
    std::vector<std::pair<float,int>> rows;
    std::set<int> sampleWitnesses; // exact evaluated images, not additional grid cells
    bool freeGraph=false,symbolicGraph=false,schematicGraph=false,rollingBasis=false,basisIndexed=false;
    bool realAxis=false,boundedAxis=false,openLeft=false,openRight=false,excludeZero=false;
    double axisLo=0,axisHi=1;
    float axisLeft=0,axisRight=1;
    std::vector<std::pair<double,double>> axisHighlights;
    std::optional<ProductSpec> product;
    std::optional<GroupRibbon::Preview> groupPresentation;
    std::vector<float> presentationWidths;
    bool symbolicPresentation()const{return groupPresentation&&!groupPresentation->finiteCarrier;}
    struct ProductLayer{
        int factor;S title;float y;bool continuous=false,horizontal=false;
        double center=0;float radius=0,depth=0;
        S sampleCaption;
        std::vector<ProductSlot> slots;
        const ProductSlot* cell(int value)const{
            auto it=std::find_if(slots.begin(),slots.end(),[&](const auto& s){return s.value>=0&&s.value==value;});
            return it==slots.end()?nullptr:&*it;
        }
    };
    std::vector<ProductLayer> productLayers;
    // Each actual finite tuple has one model index even though its
    // components live on several differently sized circular rails.
    Map productIndex,productFocus;
    std::vector<Map> productComponents;
    std::vector<bool> productSamples;
    float productHH=0,productWidth=0,productCenter=0,productRowStep=0;
    int productFirst=0,productTotal=0,productLayerFirst=0,chosenTuple=-1;
    const ProductSlot* productCell(int tuple,int factor=-1)const{
        if(tuple<0||tuple>=int(productComponents.size()))return nullptr;
        const auto& components=productComponents[tuple];
        const ProductSlot* result=nullptr;
        for(auto& row:productLayers){
            if(factor>=0&&row.factor!=factor)continue;
            if(auto slot=row.cell(components[row.factor])){
                if(factor>=0)return slot;
                // General-map endpoints prefer a changed coordinate;
                // canonical projections always use their own factor.
                if(!result||components[row.factor]!=productFocus[row.factor])result=slot;
            }
        }
        return result;
    }
    bool productStack=false;
    bool functionGraph=false; int graphSource=0; std::vector<double> graphY;
    std::vector<std::vector<double>> graphInputs,graphOutputs;
    bool realCoordinates=false; // R-valued module coordinate rows, evaluator may only support integer probes
    std::vector<std::pair<float,float>> axisRows; // row y, opacity
    float coordinateWidth=0;
    float xAt(double u)const{return axisLeft+float((u-axisLo)/std::max(1e-14,axisHi-axisLo))*(axisRight-axisLeft);}
    double valueAt(float px)const{return axisLo+double((px-axisLeft)/std::max(1.f,axisRight-axisLeft))*(axisHi-axisLo);}
    bool containsReal(double u)const{
        return std::isfinite(u)&&u>=axisLo&&u<=axisHi&&!(openLeft&&u==axisLo)&&!(openRight&&u==axisHi)&&!(excludeZero&&u==0);
    }
    int realAnchor(double u,bool witness=false){
        if(!realAxis||!containsReal(u))return -1;
        double tolerance=std::numeric_limits<double>::epsilon()*16*std::max({std::abs(axisLo),std::abs(axisHi),1e-12});
        for(int i=0;i<int(samples.size());i++)if(std::abs(samples[i]-u)<=tolerance){
            if(witness)sampleWitnesses.insert(i);return i;
        }
        if(samples.size()>=128&&!witness)return -1;
        if(samples.size()>=256)return -1;
        int i=int(samples.size());samples.push_back(u);cells.push_back(decimal(u));positions.push_back({xAt(u),y,1});
        if(witness)sampleWitnesses.insert(i);return i;
    }
    float graphWidth=0;
    FreeCayley::Preview freePreview;
    std::vector<bool> generatorPorts;
    float x=0,y=0,pitch=0,half=0;
    Position pos(int i)const{return positions.empty()?Position{at(i),y,1}:positions.at(i);}
    float at(int i)const{return x+pitch*(i-(int(cells.size())-1)*.5f);}
};
struct Pair {int from,to;C color;bool projected=false;};
struct Flow {
    int id;
    std::vector<Pair> paths;
    explicit Flow(int i):id(i){}
};
inline bool symbolicProjection(const Workspace& w,const Arrow& f){
    return w.objects.at(f.from).abstract()&&f.relation==Relation::Projection&&
        (w.objects.at(f.to).form==Form::Quotient||w.objects.at(f.to).form==Form::Cosets);
}
inline void fibers(Strip& a,const Group& h){
    if(h.set()&&h.divisor.empty())a.cells={"x","x'","\\cdots","y","y'","\\cdots","z"};
    else if(h.ring()||h.module())a.cells={"0","n","\\cdots","x","x+n","\\cdots","y"};
    else a.cells={"e","n","\\cdots","g","gn","\\cdots","h"};
}
inline Flow connect(const Workspace& w,int i,const Strip& a,const Strip& b){
    auto& f=w.arrows.at(i);
    Flow flow(i);
    if((a.productStack&&a.product&&!a.product->finite)||(b.productStack&&b.product&&!b.product->finite))
        return flow; // factor strips are schematic, not enumerated tuple witnesses
    if(a.productStack&&a.product){
        int factor=a.product->projection(i);
        if(factor>=0&&std::none_of(a.productLayers.begin(),a.productLayers.end(),[&](const auto& r){return r.factor==factor;}))
            return flow; // projection row outside visible vertical window
    }
    auto link=[&](int x,int y,C color){
        if(x>=0&&y>=0&&x<int(a.cells.size())&&y<int(b.cells.size()))flow.paths.push_back({x,y,color});
    };
    // A structured symbolic group uses representative words rather than
    // element indices. Only canonical legs and evaluable representative
    // images get paths; a guessed positional bijection would be false.
    if(a.symbolicPresentation()||b.symbolicPresentation()){
        const auto& src=w.objects.at(f.from);const auto& dst=w.objects.at(f.to);
        auto point=[&](const Strip& row,const Group& group,int k)->std::optional<Map>{
            if(k<0||k>=int(row.cells.size())||row.cells[k]=="\\cdots"||row.symbolicGraph)return {};
            if(row.symbolicPresentation())return {};
            if(k<int(row.values.size()))return row.values[k];
            if(!group.abstract())return Map{k};
            return {};
        };
        auto identity=[&](int k){
            if(auto x=point(a,src,k)){
                if(src.freeWord)return x->empty();
                return !x->empty()&&std::all_of(x->begin(),x->end(),[](int v){return v==0;});
            }
            return a.cells[k]=="1"&&a.freeGraph||a.cells[k]=="e"||a.cells[k]=="0"||
                a.symbolicPresentation()&&k==0&&
                    (a.groupPresentation->kind==GroupRibbon::Kind::FreeProduct||a.groupPresentation->kind==GroupRibbon::Kind::GroupColimit||
                     a.groupPresentation->kind==GroupRibbon::Kind::GroupLimit||a.groupPresentation->kind==GroupRibbon::Kind::Presentation||
                     a.groupPresentation->kind==GroupRibbon::Kind::NormalClosure);
        };
        if(b.symbolicPresentation()){
            const auto& preview=*b.groupPresentation;
            if(preview.kind==GroupRibbon::Kind::FreeProduct||preview.kind==GroupRibbon::Kind::GroupColimit){
                auto leg=std::find(preview.legs.begin(),preview.legs.end(),i);
                if(leg!=preview.legs.end()){
                    int factor=int(leg-preview.legs.begin());
                    for(int k=0;k<int(a.cells.size());++k){
                        if(identity(k)){link(k,0,gold);continue;}
                        for(int j=1;j<int(preview.samples.size());++j){
                            const auto& sample=preview.samples[j];
                            if(sample.syllables.size()!=1)continue;
                            const auto& term=sample.syllables.front();if(term.factor!=factor)continue;
                            auto x=point(a,src,k);
                            if(term.value&&x&&*term.value==*x)link(k,j,mint);
                            // The symbolic free graph's generator names and
                            // the syllable text come from the same basis.
                            else if(src.symbolicFree&&term.label==a.cells[k])link(k,j,mint);
                        }
                    }
                }
            }else if(preview.kind==GroupRibbon::Kind::Presentation&&GroupRibbon::canonicalProject(w,i)){
                for(int k=0;k<int(a.cells.size());++k)if(auto x=point(a,src,k)){
                    bool relator=x->empty();
                    for(const auto& r:dst.relators){
                        auto word=GroupRibbon::reduced(r);
                        Map inv;for(auto it=word.rbegin();it!=word.rend();++it)inv.push_back(-*it);
                        relator|=*x==word||*x==inv;
                    }
                    if(relator){link(k,0,gold);continue;}
                    for(int j=1;j<int(preview.samples.size());++j)
                        if(preview.samples[j].word==x)link(k,j,mint);
                }
            }else if(f.from==f.to&&f.path.empty()){
                for(int k=0;k<int(a.cells.size());++k)if(a.cells[k]!="\\cdots"&&a.cells[k]==b.cells[k])link(k,k,mint);
            }
        }else if(a.symbolicPresentation()){
            const auto& preview=*a.groupPresentation;
            if(preview.kind==GroupRibbon::Kind::NormalClosure&&f.type==Morph::Group&&f.relation==Relation::Inclusion&&
               w.arrows.contains(preview.sourceProjection)&&w.arrows.at(preview.sourceProjection).from==f.to&&dst.freeWord){
                for(int k=0;k<int(preview.samples.size());++k)if(auto word=preview.samples[k].word)
                    for(int j=0;j<int(b.values.size());++j)if(b.values[j]==*word)link(k,j,word->empty()?gold:mint);
            }else if(preview.kind==GroupRibbon::Kind::Presentation&&!dst.abstract()&&f.type==Morph::Group){
                // The finite homomorphism specified on the presented
                // generators is valid only when all defining relations vanish.
                bool valid=f.columns.size()==size_t(src.presentationRank)&&
                    std::all_of(f.columns.begin(),f.columns.end(),[&](const Map& x){return x.size()==1&&x[0]>=0&&x[0]<dst.size();});
                if(valid)for(auto& r:src.relators)if(w.evaluate(i,r)!=std::optional<Map>{Map{0}}){valid=false;break;}
                if(valid)for(int k=0;k<int(preview.samples.size());++k)if(auto word=preview.samples[k].word)
                    if(auto x=w.evaluate(i,*word);x&&x->size()==1)
                        for(int j=0;j<int(b.cells.size());++j)
                            if(point(b,dst,j)==x)link(k,j,x->front()==0?gold:mint);
            }
        }
        return flow;
    }
    if(f.generatorInclusion&&w.objects.at(f.to).symbolicFree){
        for(int k=0;k<int(a.cells.size());++k){
            auto j=std::find(b.cells.begin(),b.cells.end(),"["+a.cells[k]+"]");
            if(j!=b.cells.end())link(k,int(j-b.cells.begin()),mint);
        }
    }else if(a.functionGraph&&w.objects.at(f.from).constructionArrows.size()==3&&
             (i==w.objects.at(f.from).constructionArrows[0]||i==w.objects.at(f.from).constructionArrows[1])&&w.objects.at(f.from).abstract()){
        auto& p=w.objects.at(f.from).constructionArrows;auto& probes=i==p[0]?a.samples:a.graphY;
        auto& vectors=i==p[0]?a.graphInputs:a.graphOutputs;
        auto& target=w.objects.at(f.to);
        if(Algebra::coordinateDimension(target)>1){
            for(int k=0;k<int(vectors.size());k++)for(int j=0;j<int(b.values.size());j++){
                auto& v=vectors[k];auto& u=b.values[j];if(v.size()!=u.size()||v.empty())continue;
                if(std::equal(v.begin(),v.end(),u.begin()))link(k,j,mint);
                else if(j<int(b.coordinates.size())&&b.coordinates[j]>=0&&b.coordinates[j]<int(v.size())&&
                    v[b.coordinates[j]]==u[b.coordinates[j]])flow.paths.push_back({k,j,mint,true});
            }
        }else for(int k=0;k<int(probes.size());k++)for(int j=0;j<int(b.samples.size());j++)
            if(std::abs(probes[k]-b.samples[j])<1e-10*(1+std::abs(probes[k])))link(k,j,mint);
    }else if((a.realAxis||b.realAxis)&&(MapPlot::scalarMap(w,i)||MapPlot::indexedMap(w,i))){
        bool scalarMap=MapPlot::scalarMap(w,i);
        auto same=[&](double x,double y){
            double scale=b.realAxis?std::max(std::abs(b.axisLo),std::abs(b.axisHi)):0;
            return std::abs(x-y)<=32*std::numeric_limits<double>::epsilon()*std::max({std::abs(x),std::abs(y),scale,1e-12});
        };
        for(int k=0;k<int(a.cells.size());k++){
            if(scalarMap){
                if(k>=int(a.samples.size()))continue;
                auto y=MapPlot::evaluateScalar(w,i,a.samples[k]);if(!y)continue;
                for(int j=0;j<int(b.samples.size());j++)if(same(b.samples[j],*y))link(k,j,mint);
            }else{
                Map x;
                if(a.realAxis){
                    double u=a.samples[k];if(std::floor(u)!=u||std::abs(u)>1e8)continue;x={int(u)};
                }else if(k<int(a.values.size()))x=a.values[k];
                else if(!w.objects.at(f.from).abstract())x={k};
                if(x.empty())continue;
                auto y=w.evaluate(i,x);if(!y||y->empty())continue;
                if(b.realAxis&&y->size()==1){
                    for(int j=0;j<int(b.samples.size());j++)if(same(b.samples[j],y->front()))link(k,j,mint);
                }else if(!w.objects.at(f.to).abstract()&&y->size()==1)link(k,y->front(),mint);
                else for(int j=0;j<int(b.values.size());j++){
                    if(b.values[j]==*y)link(k,j,mint);
                    else if(j<int(b.coordinates.size())&&b.coordinates[j]<int(y->size())&&
                            b.coordinates[j]<int(b.values[j].size())&&(*y)[b.coordinates[j]]==b.values[j][b.coordinates[j]])
                        flow.paths.push_back({k,j,mint,true});
                }
            }
        }
    }else if(a.realAxis||b.realAxis){
        // No numeric evaluator: keep only the ordinary arrow, never
        // manufacture maps between the displayed real-line tick samples.
    }else if(!f.image.empty()){
        for(int k=0;k<int(a.cells.size());k++){
            int source=a.basisIndexed&&k<int(a.values.size())&&!a.values[k].empty()?a.values[k][0]:k;
            if(source<0||source>=int(f.image.size()))continue;
            int y=f.image[source];C color=y==0&&f.type!=Morph::Function?gold:mint;
            if(b.productStack&&b.product&&b.product->finite){
                if(y>=0&&y<int(b.productIndex.size()))link(k,b.productIndex[y],color);
            }else if(b.basisIndexed){for(int j=0;j<int(b.values.size());j++)if(b.values[j]==Map{y})link(k,j,color);}
            else link(k,y,color);
        }
    }else if(w.objects.at(f.from).form==Form::Zero&&f.type!=Morph::Function){
        if(b.values.empty())link(0,0,gold);
        else for(int j=0;j<int(b.values.size());j++)
            if(std::all_of(b.values[j].begin(),b.values[j].end(),[](int n){return !n;}))link(0,j,gold);
    }else if(w.objects.at(f.to).form==Form::Zero&&f.type!=Morph::Function){
        for(int j=0;j<int(a.cells.size());j++)if(a.cells[j]!="\\cdots")link(j,0,gold);
    }else if(!a.samples.empty()&&!b.samples.empty()&&(w.realMap(i)||f.relation==Relation::Inclusion||f.formula.valid())){
        for(int k=0;k<int(a.samples.size());k++){
            std::optional<double> y=f.relation==Relation::Inclusion?std::optional<double>(a.samples[k]):w.evaluateReal(i,a.samples[k]);
            if(!y)continue;
            for(int j=0;j<int(b.samples.size());j++)if(std::abs(b.samples[j]-*y)<1e-10)link(k,j,mint);
        }
    }else if((!a.values.empty()||!b.values.empty())&&f.representatives.empty()){
        for(int k=0;k<int(a.cells.size());++k){
            if(w.objects.at(f.from).abstract()&&a.values.empty())break;
            auto y=w.evaluate(i,a.values.empty()?Map{k}:a.values[k]);
            if(!y)continue;
            C color=f.type!=Morph::Function&&std::all_of(y->begin(),y->end(),[](int v){return !v;})?gold:mint;
            if(b.values.empty()){
                if(!w.objects.at(f.to).abstract()&&y->size()==1)link(k,y->front(),color);
            }else{
                for(int j=0;j<int(b.values.size());++j){
                    if(w.objects.at(f.to).rank<0&&b.values[j].size()==2){
                        // A countable vector stores (coefficient, row) pairs.
                        // A row of zeros represents the same vector on every strip.
                        for(size_t t=0;t+1<y->size();t+=2){
                            if(b.values[j][0]!=(*y)[t]||((*y)[t]&&b.values[j][1]!=(*y)[t+1]))continue;
                            if(y->size()==2)link(k,j,color);
                            else flow.paths.push_back({k,j,color,true});
                            break;
                        }
                        continue;
                    }
                    if(b.values[j]==*y){link(k,j,color);continue;}
                    // Coordinate strips show the individual components of
                    // a vector. They must not become separate vector inputs.
                    if(!b.coordinates.empty()&&w.objects.at(f.to).rank>1){
                        int dim=b.coordinates[j];
                        if(dim<int(y->size())&&(*y)[dim]==b.values[j][dim])
                            flow.paths.push_back({k,j,color,true});
                    }
                }
            }
        }
    }else if(!f.representatives.empty()){
        for(auto& [x,y]:f.representatives){
            int src=int(std::find(a.cells.begin(),a.cells.end(),x)-a.cells.begin());
            int dst=int(std::find(b.cells.begin(),b.cells.end(),y)-b.cells.begin());
            link(src,dst,y=="e"||y=="0"?gold:mint);
        }
    }else if(f.projection&&w.arrows.contains(f.projection)){
        auto& projection=w.arrows.at(f.projection);
        if(f.from==projection.from){
            link(0,0,gold);link(1,0,gold);link(3,1,mint);link(4,1,mint);link(6,3,blue);
        }else{link(0,0,gold);link(1,1,mint);link(3,3,blue);}
    }else if(symbolicProjection(w,f)&&a.cells.size()==7){
        link(0,0,gold);link(1,0,gold);link(3,1,mint);link(4,1,mint);link(6,3,blue);
    }else if(f.relation==Relation::Inclusion){
        for(int k=0;k<int(a.cells.size());++k)if(a.cells[k]!="\\cdots"){
            auto j=std::find(b.cells.begin(),b.cells.end(),a.cells[k]);
            if(j!=b.cells.end())link(k,int(j-b.cells.begin()),mint);
        }
    }else if(w.realMap(i)&&w.objects.at(f.from).realLine()){
        for(int k=0;k<int(a.samples.size());++k){
            auto y=w.evaluateReal(i,a.samples[k]);
            if(!y)continue;
            auto at=std::find(b.samples.begin(),b.samples.end(),*y);
            if(at!=b.samples.end())link(k,int(at-b.samples.begin()),mint);
        }
    }else if(w.objects.at(f.from).abstract()&&w.objects.at(f.to).abstract()){
        bool hom=f.type==Morph::Group||f.type==Morph::Module||f.type==Morph::Ring;
        if(hom&&a.numeric==NumberDomain::None&&b.numeric==NumberDomain::None)link(0,0,gold);
        if(f.path.empty()&&a.numeric==NumberDomain::None&&b.numeric==NumberDomain::None)for(int k=hom?1:0;k<int(a.cells.size());++k)if(a.cells[k]!="\\cdots")link(k,k,mint);
    }
    if(a.product&&a.product->coordinate){
        int factor=a.product->projection(i);
        if(factor>=0){
            int offset=0;for(int j=0;j<factor;j++)offset+=w.objects.at(a.product->factors[j]).rank;
            int rank=w.objects.at(a.product->factors[factor]).rank;
            flow.paths.erase(std::remove_if(flow.paths.begin(),flow.paths.end(),[&](const auto& p){
                return p.from<int(a.coordinates.size())&&(a.coordinates[p.from]<offset||a.coordinates[p.from]>=offset+rank);
            }),flow.paths.end());
        }
    }
    return flow;
}

using Cell=std::pair<int,int>;
struct Trace {
    std::map<Cell,int> intensity;
    std::map<std::pair<int,int>,int> beams;
};
// Trace in each direction separately. Reversing direction at intermediate
// vertices would erroneously light siblings in the same fibre.
inline Trace trace(const Workspace& w,const std::vector<Flow>& flows,Cell seed,bool loop=false){
    Trace out;
    if(seed.second<0)return out;
    out.intensity[seed]=2;
    for(bool reverse:{false,true}){
        struct Hop {Cell end;int id,index;bool projected;};
        std::map<Cell,std::vector<Hop>> next;
        for(auto& flow:flows){
            auto& f=w.arrows.at(flow.id);
            for(int j=0;j<int(flow.paths.size());j++){
                auto p=flow.paths[j];
                Cell a{f.from,p.from},b{loop?0:f.to,p.to};
                if(reverse)std::swap(a,b);
                next[a].push_back({b,flow.id,j,p.projected});
            }
        }
        std::vector<Cell> todo{seed};
        std::set<Cell> seen{seed};
        for(size_t n=0;n<todo.size();n++){
            for(auto& hop:next[todo[n]]){
                int strength=n||w.arrows.at(hop.id).first?1:2;
                auto& beam=out.beams[{hop.id,hop.index}];beam=std::max(beam,strength);
                auto& cell=out.intensity[hop.end];cell=std::max(cell,strength);
                if((reverse||!hop.projected)&&seen.insert(hop.end).second)todo.push_back(hop.end);
            }
        }
    }
    return out;
}
inline void scroll(auto& state,bool hold,bool wheel){
    auto& io=ImGui::GetIO();
    if(!hold)state.goal=0;
    else if(wheel&&io.MouseWheel)state.goal=std::clamp(state.goal-io.MouseWheel,-100000.f,100000.f);
    state.offset+=(state.goal-state.offset)*(1-std::exp(-26*io.DeltaTime));
    if(std::abs(state.goal-state.offset)<.002f)state.offset=state.goal;
}
using MapPlot::puncturedReal;
inline bool realCarrier(const Group& g,NumberDomain label=NumberDomain::None,const S& name=""){
    return g.abstract()&&!g.freeWord&&!g.symbolicFree&&g.form!=Form::Category&&
           (g.form==Form::Interval||g.realLine()||label==NumberDomain::Real||puncturedReal(g.tex)||puncturedReal(name));
}
inline void realRow(auto& c,auto& v,Strip& a,int id,float width,float hh,const Group* interval=nullptr,bool excludeZero=false){
    a.realAxis=true;a.excludeZero=excludeZero;a.boundedAxis=interval!=nullptr;a.numeric=NumberDomain::Real;
    a.cells.clear();a.values.clear();a.samples.clear();a.positions.clear();a.sampleWitnesses.clear();
    float extent=std::max(10.f,width*.5f-9);
    a.axisLeft=a.x-extent;a.axisRight=a.x+extent;a.half=hh;a.pitch=extent/4;
    if(interval){
        a.axisLo=interval->lo;a.axisHi=interval->hi;
        a.openLeft=interval->tex.starts_with("(");a.openRight=interval->tex.ends_with(")");
        if(a.axisHi==a.axisLo){
            a.axisLeft=a.axisRight=a.x;if(!a.openLeft&&!a.openRight)a.realAnchor(a.axisLo);return;
        }
        for(int j=0;j<=8;j++)a.realAnchor(a.axisLo+(a.axisHi-a.axisLo)*j/8.);
        return;
    }
    auto& offset=v.scroll[{id,-10}];auto& scale=v.scroll[{id,-12}];auto& io=ImGui::GetIO();
    bool over=c.hit(a.x,a.y,extent,hh);v.rowHover|=over;
    auto denom=[](float x){return 1<<std::clamp(1+int(std::round(x)),1,13);};
    int before=denom(scale.offset);
    if(over&&io.MouseWheel){
        if(io.KeyCtrl)scale.goal=std::clamp(scale.goal-io.MouseWheel,0.f,12.f);
        else offset.goal=std::clamp(offset.goal-io.MouseWheel,-100000.f,100000.f);
    }
    for(auto* q:{&offset,&scale}){
        q->offset+=(q->goal-q->offset)*(1-std::exp(-26*io.DeltaTime));
        if(std::abs(q->goal-q->offset)<.002f)q->offset=q->goal;
    }
    int after=denom(scale.offset);
    if(before!=after){
        float factor=float(after)/before;
        offset.offset=std::clamp(offset.offset*factor,-100000.f,100000.f);
        offset.goal=std::clamp(offset.goal*factor,-100000.f,100000.f);
    }
    a.numericalStep=1./after;a.numericalCenter=offset.offset*a.numericalStep;
    a.axisLo=a.numericalCenter-4*a.numericalStep;a.axisHi=a.numericalCenter+4*a.numericalStep;
    int first=int(std::ceil(a.axisLo/a.numericalStep)),last=int(std::floor(a.axisHi/a.numericalStep));
    for(int k=first;k<=last;k++)a.realAnchor(k*a.numericalStep);
}
inline void numericalRow(auto& c,auto& v,Strip& a,int id,float width,float hh){
    if(a.numeric==NumberDomain::Real){realRow(c,v,a,id,width,hh);return;}
    const auto kind=a.numeric;auto& state=v.scroll[{id,-10}];auto& imag=v.scroll[{id,-11}];auto& scale=v.scroll[{id,-12}];
    bool over=c.hit(a.x,a.y,width*.5f,hh);auto& io=ImGui::GetIO();v.rowHover|=over;
    bool dense=kind==NumberDomain::Rational||kind==NumberDomain::Real;
    auto& active=kind==NumberDomain::Complex&&io.KeyCtrl?imag:dense&&io.KeyCtrl?scale:state;
    if(over&&io.MouseWheel)active.goal=std::clamp(active.goal-io.MouseWheel,-100000.f,100000.f);
    scale.goal=std::clamp(scale.goal,0.f,12.f);
    if(kind==NumberDomain::Natural)state.goal=std::max(0.f,state.goal);
    for(auto* q:{&state,&imag,&scale}){
        q->offset+=(q->goal-q->offset)*(1-std::exp(-26*io.DeltaTime));
        if(std::abs(q->goal-q->offset)<.002f)q->offset=q->goal;
    }
    bool integer=kind==NumberDomain::Natural||kind==NumberDomain::Integer;
    a.pitch=std::min(62.f,width/7.6f);a.half=hh;
    a.cells.clear();a.values.clear();a.samples.clear();a.positions.clear();
    int center=int(std::floor(state.offset)),j=int(std::round(imag.offset));
    int denominator=integer?1:2+int(std::round(scale.offset)); // every denominator reachable within current UI precision
    if(kind==NumberDomain::Real)denominator=1<<std::clamp(1+int(std::round(scale.offset)),1,13);
    a.numericalStep=1.0/denominator;a.numericalCenter=state.offset*a.numericalStep;
    for(int k=center-4;k<=center+4;k++){
        if(kind==NumberDomain::Natural&&k<0)continue;
        float dx=k-state.offset,alpha=std::clamp((3.8f-std::abs(dx))*.85f,0.f,1.f);
        if(alpha<.01f)continue;
        double x=k*a.numericalStep;
        int divisor=std::gcd(std::abs(k),denominator);
        S label=kind==NumberDomain::Rational&&k%denominator?std::to_string(k/divisor)+"/"+std::to_string(denominator/divisor):decimal(x);
        if(kind==NumberDomain::Complex&&j)label+=(j>0?"+":"-")+std::to_string(std::abs(j))+"i";
        a.cells.push_back(label);a.positions.push_back({a.x+dx*a.pitch,a.y,alpha});
        if(integer)a.values.push_back({k});
        if(kind!=NumberDomain::Complex)a.samples.push_back(x);
    }
    // A continuation mark is outside the actual sampled cells, so it
    // can't be mistaken for an element or a link endpoint.
    c.text(a.x+3.75f*a.pitch,a.y,"...",muted,14);
    if(kind!=NumberDomain::Natural||state.offset>4)c.text(a.x-3.75f*a.pitch,a.y,"...",muted,14);
    if(!integer)c.text(a.x,a.y+hh+11,kind==NumberDomain::Complex?"complex sample slice":"sample window",muted,11);
}
inline void moduleRows(auto& c,auto& v,Strip& a,int id,const Group& g,float width,float hh){
    const int count=g.rank<0?5:std::max(g.rank,1);
    a.realCoordinates=g.base=="R";a.coordinateWidth=width;
    float dy=hh*2+4;
    a.half=(count-1)*dy/2+hh;
    a.pitch=std::min(40.f,width/(count>1?8:7));
    bool over=c.hit(a.x,a.y,width/2,a.half);
    bool vertical=g.rank<0&&ImGui::GetIO().KeyCtrl;
    auto& first=v.scroll[{id,-1}];
    scroll(first,over&&vertical,over&&vertical);
    first.goal=std::max(first.goal,0.f);first.offset=std::max(first.offset,0.f);
    v.rowHover|=over;
    a.cells.clear();
    for(int row=int(first.offset);row<int(first.offset)+count+(g.rank<0);row++){
        float y=a.y+(row-first.offset-(count-1)*.5f)*dy;
        float alpha=g.rank<0?std::clamp((3.f-std::abs(y-a.y)/dy)*.56f,0.f,1.f):1;
        if(alpha<.01f)continue;
        if(count>1)a.rows.emplace_back(y,row+1);
        if(a.realCoordinates)a.axisRows.emplace_back(y,alpha);
        auto& offset=v.scroll[{id,row}];
        bool here=over&&std::abs(c.mouse.y-y)<dy*.5f;
        scroll(offset,a.realCoordinates||here,here&&!vertical);
        for(int k=int(offset.offset)-4;k<=int(offset.offset)+4;k++){
            if((!g.integerStep&&k)||(g.base=="N"&&k<0))continue;
            float dx=k-offset.offset;
            float opacity=alpha*std::clamp((3.9f-std::abs(dx))*.62f,0.f,1.f);
            if(opacity<.02f)continue;
            a.positions.push_back({a.x+(dx+(count>1?.5f:0))*a.pitch,y,opacity});
            a.cells.push_back(std::to_string(k*g.integerStep));
            Map value(g.rank<0?2:g.rank,0);
            if(g.rank<0)value[1]=row; // Only a window onto a countable basis.
            value[g.rank<0?0:row]=k*g.integerStep;
            a.values.push_back(std::move(value));a.coordinates.push_back(row);
        }
    }
}
// Separate finite factor drums. The front cells form the current tuple;
// a clicked component replaces just that coordinate. All represented
// tuples are indexed by their actual mixed-radix carrier elements.
inline void stackedRow(auto& c,auto& v,Strip& a,const Workspace& w,int id,int key,
                       const ProductSpec& spec,float width,float hh,float height,auto name){
    a.product=spec;a.productStack=true;a.basisIndexed=spec.finite;a.numeric=NumberDomain::None;
    a.cells.clear();a.values.clear();a.positions.clear();a.samples.clear();a.coordinates.clear();
    auto& io=ImGui::GetIO();
    a.productWidth=std::clamp(width-68.f,42.f,420.f);
    a.productCenter=a.x+std::min(22.f,width*.09f);
    a.productHH=std::max(5.f,hh);a.pitch=productPitch(a.productWidth);
    float maxDepth=0;
    std::vector<float> depths(spec.count());
    for(int j=0;j<spec.count();++j)if(spec.cyclic||!w.objects.at(spec.factors[j]).abstract()||w.objects.at(spec.factors[j]).form==Form::Zero){
        depths[j]=drumDepth(spec.sizes[j],a.productHH);
        maxDepth=std::max(maxDepth,depths[j]);
    }
    // The front cells of each factor align with the ordinary module row
    // pitch, even when factors have different radii or are infinite.
    // Rear cells can extend behind the preceding row. Upper factor
    // cells paint on top with matching hit priority.
    float rowStep=productRowPitch(a.productHH);
    a.productRowStep=rowStep;
    int shown=std::clamp(1+int((height-2*(a.productHH+maxDepth))/rowStep),std::min(2,spec.count()),std::min(8,spec.count()));
    a.half=(shown-1)*rowStep*.5f+a.productHH+maxDepth;
    bool over=c.hit(a.x,a.y+6,width*.5f,a.half+19);v.rowHover|=over;
    auto ease=[&](auto& step){
        step.offset+=(step.goal-step.offset)*(1-std::exp(-18.f*io.DeltaTime));
        if(std::abs(step.goal-step.offset)<.001f)step.offset=step.goal;
    };
    auto& rows=v.scroll[{id,-81}];
    if(over&&io.KeyCtrl&&io.MouseWheel)rows.goal-=io.MouseWheel;
    auto [first,length]=productWindow(spec.count(),shown,int(std::round(rows.goal)));
    rows.offset=rows.goal=float(first);a.productLayerFirst=first;
    auto frontY=[&](int factor){return a.y+maxDepth+(factor-first-(length-1)*.5f)*rowStep;};
    auto axisY=[&](int factor){return frontY(factor)-depths[factor];};
    const auto& g=w.objects.at(key);
    const int total=spec.finite?g.size():0;
    a.productTotal=total;
    int hot=-1;
    // Wheel events use the currently drawn cell, not merely its axis y.
    // The exposed part of a rear cell belongs to its own drum.
    Map priorFocus;
    if(spec.finite&&total)priorFocus=productTuple(w,spec,wrapProduct(int(std::round(v.scroll[{id,-80}].offset)),total));
    for(int j=first;j<first+length&&hot<0;j++){
        float y=axisY(j);
        const Group* factor=spec.cyclic?nullptr:&w.objects.at(spec.factors[j]);
        if(!factor||!factor->abstract()||factor->form==Form::Zero){
            int n=spec.sizes[j];
            if(!n)continue;
            float offset=v.scroll[{id,-100-j}].offset;
            int integer=int(std::round(offset));
            int center=wrapProduct((priorFocus.empty()?0:priorFocus[j])+integer,n);
            auto ring=productDrum(n,center,offset-integer,a.productCenter,y,a.productWidth,a.productHH);
            if(std::any_of(ring.slots.rbegin(),ring.slots.rend(),[&](const auto& cell){
                return c.hit(cell.x,cell.y,cell.hw,cell.hh);
            }))hot=j;
        }else if(c.hit(a.productCenter,y,a.productWidth*.5f,a.productHH))hot=j;
    }
    // Empty space along the axis also rotates its own layer. Outside the
    // stack (the tuple footer) wheel still steps through actual tuples.
    if(hot<0)for(int j=first;j<first+length;j++){
        float y=frontY(j);
        if(c.hit(a.productCenter,y,a.productWidth*.5f,rowStep*.5f-2)){hot=j;break;}
    }
    Map turn(spec.count());
    std::vector<float> drift(spec.count());
    if(spec.finite&&total){
        auto& offset=v.scroll[{id,-80}];
        auto& selected=v.scroll[{id,-82}];
        if(over&&hot<0&&!io.KeyCtrl&&io.MouseWheel){
            offset.goal=std::clamp(offset.goal-io.MouseWheel,-99999.f,99999.f);
            selected.offset=selected.goal=0;
        }
        ease(offset);
        a.productFocus=productTuple(w,spec,wrapProduct(int(std::round(offset.offset)),total));
        for(int j=0;j<spec.count();j++){
            auto& wheel=v.scroll[{id,-100-j}];
            if(hot==j&&!io.KeyCtrl&&io.MouseWheel){
                wheel.goal=std::clamp(wheel.goal-io.MouseWheel,-99999.f,99999.f);
                selected.offset=selected.goal=0;
            }
            ease(wheel);turn[j]=int(std::round(wheel.offset));drift[j]=wheel.offset-turn[j];
            a.productFocus[j]=wrapProduct(a.productFocus[j]+turn[j],spec.sizes[j]);
        }
        a.productFirst=Categorical::encodeTuple(a.productFocus,spec.sizes);
        a.chosenTuple=int(selected.goal)-1;
        if(a.chosenTuple>=total)a.chosenTuple=-1;
    }
    for(int j=first;j<first+length;j++){
        float y=axisY(j);
        S title=spec.cyclic?"C_{"+std::to_string(spec.sizes[j])+"}":name(spec.factors[j]);
        Strip::ProductLayer layer{j,std::move(title),y};
        const Group* factor=spec.cyclic?nullptr:&w.objects.at(spec.factors[j]);
        if(!factor||!factor->abstract()||factor->form==Form::Zero){
            int n=spec.sizes[j],center=0;float phase=0;
            if(spec.finite&&total){center=a.productFocus[j];phase=drift[j];}
            else if(n){
                auto& shift=v.scroll[{id,-100-j}];
                if(hot==j&&!io.KeyCtrl&&io.MouseWheel)shift.goal=std::clamp(shift.goal-io.MouseWheel,-99999.f,99999.f);
                ease(shift);int step=int(std::round(shift.offset));center=wrapProduct(step,n);phase=shift.offset-step;
            }
            auto drum=productDrum(n,center,phase,a.productCenter,y,a.productWidth,a.productHH);
            layer.radius=drum.radius;layer.depth=drum.depth;layer.slots=std::move(drum.slots);
            for(auto& s:layer.slots)s.label=s.value<0?"\\cdots":factor?(factor->form==Form::Zero?"0":factor->label(s.value)):std::to_string(s.value);
        }else{
            // Infinite and non-enumerable factors use horizontal ribbons,
            // not a fabricated finite circle. Real factors remain continuous.
            layer.horizontal=true;
            auto domain=factor->numbers(layer.title);
            layer.continuous=realCarrier(*factor,domain,layer.title);
            auto& shift=v.scroll[{id,-100-j}];
            if(hot==j&&!io.KeyCtrl&&io.MouseWheel)shift.goal=std::clamp(shift.goal-io.MouseWheel,-100000.f,100000.f);
            int factorId=spec.factors[j];
            auto generatorRail=factor->symbolicFree?FreeCayley::railSpec(w,factorId):std::nullopt;
            if(domain==NumberDomain::Natural||generatorRail){
                float hi=generatorRail&&generatorRail->total>=0?float(generatorRail->total):100000.f;
                shift.goal=std::clamp(shift.goal,0.f,hi);shift.offset=std::clamp(shift.offset,0.f,hi);
            }
            ease(shift);layer.center=shift.offset;
            if(layer.continuous&&factor->form==Form::Interval){
                layer.center=(factor->lo+factor->hi)*.5;
            }else if(!layer.continuous){
                auto add=[&](S label,float dx,float alpha){
                    ProductSlot slot;slot.label=std::move(label);slot.x=a.productCenter+dx*a.pitch;slot.y=y;
                    slot.hw=a.pitch*.47f;slot.hh=a.productHH;slot.alpha=alpha;layer.slots.push_back(std::move(slot));
                };
                if(domain!=NumberDomain::None||factor->lattice()){
                    int start=int(std::floor(shift.offset));
                    for(int i=start-4;i<=start+4;++i){
                        if(domain==NumberDomain::Natural&&i<0)continue;
                        float dx=i-shift.offset,alpha=std::clamp((3.8f-std::abs(dx))*.85f,0.f,1.f);
                        if(alpha<.01f)continue;
                        S label=domain==NumberDomain::Rational&&i%2?std::to_string(i)+"/2":
                            decimal(domain==NumberDomain::Rational?i*.5:i*(factor->lattice()?factor->integerStep:1));
                        if(domain==NumberDomain::Complex)label+="+0i";
                        if(factor->lattice()&&(factor->rank>1||factor->rank<0))
                            label=i?label+"e_1":"0";
                        add(std::move(label),dx,alpha);
                    }
                }else if(factor->symbolicFree){
                    // A free group on a known countable/finite basis
                    // has actual generating symbols. Scroll the same
                    // enumeration as its ordinary basis ribbon. For a
                    // generic abstract basis, show formal word patterns
                    // only: there is no fabricated enumeration of S.
                    int start=int(std::floor(shift.offset));
                    auto basis=w.objects.find(factor->freeBasis);
                    auto basisDomain=basis==w.objects.end()?NumberDomain::None:basis->second.numbers();
                    bool numericSample=basisDomain==NumberDomain::Real||basisDomain==NumberDomain::Complex;
                    layer.sampleCaption=generatorRail||numericSample?"generator samples":"schematic words";
                    for(int i=start-4;i<=start+4;++i){
                        float dx=i-shift.offset,alpha=std::clamp((3.8f-std::abs(dx))*.85f,0.f,1.f);
                        if(alpha<.01f)continue;
                        S label;
                        if(generatorRail){
                            if(i<0||(generatorRail->total>=0&&i>generatorRail->total))continue;
                            label=i==0?"1":FreeCayley::railName(w,*generatorRail,i-1,true);
                        }else if(numericSample){
                            label="["+std::to_string(i)+(basisDomain==NumberDomain::Complex?"+0i":"")+"]";
                        }else{
                            label=i==0?"1":i==1?"[s]":"[s]^{"+std::to_string(i)+"}";
                        }
                        add(std::move(label),dx,alpha);
                    }
                }else if(factor->freeWord&&factor->rank>0){
                    layer.sampleCaption="generator powers (sample)";
                    // A horizontal moving window of real reduced words
                    // (powers of the first generator), not periodic cells.
                    int start=int(std::floor(shift.offset));
                    for(int i=start-4;i<=start+4;++i){
                        float dx=i-shift.offset,alpha=std::clamp((3.8f-std::abs(dx))*.85f,0.f,1.f);
                        if(alpha<.01f)continue;
                        S label=!i?"e":i==1?"a":"a^{"+std::to_string(i)+"}";
                        add(std::move(label),dx,alpha);
                    }
                }else{
                    auto labels=elements(*factor);if(labels.size()>7){labels.resize(6);labels.push_back("\\cdots");}
                    for(int i=0;i<int(labels.size());++i){
                        float dx=i-(labels.size()-1)*.5f;
                        add(labels[i],dx,std::clamp((4.f-std::abs(dx))*.64f,0.f,1.f));
                    }
                }
            }
        }
        a.productLayers.push_back(std::move(layer));
    }
    if(!spec.finite||!total)return;
    // Enumerate only tuples whose displayed components occur on these
    // visible drums. Offscreen factor coordinates stay at the focus.
    // The existing 4096-element model bound caps this traversal.
    a.productIndex.assign(total,-1);
    auto represent=[&](int element){
        if(element<0||element>=total||a.productIndex[element]>=0)return;
        auto tuple=productTuple(w,spec,element);
        // Keep the focus first for keyboard/wheel state and stable labels.
        for(int j=0;j<spec.count();++j){
            auto row=std::find_if(a.productLayers.begin(),a.productLayers.end(),[&](auto& r){return r.factor==j;});
            if(row==a.productLayers.end()){if(tuple[j]!=a.productFocus[j])return;}
            else if(!row->cell(tuple[j]))return;
        }
        int index=int(a.cells.size());
        a.productIndex[element]=index;
        a.cells.push_back(g.label(element));a.values.push_back({element});a.productComponents.push_back(std::move(tuple));
        const auto* cell=a.productCell(index);
        a.positions.push_back(cell?Strip::Position{cell->x,cell->y,cell->alpha}:Strip::Position{a.productCenter,a.y,1});
        a.productSamples.push_back(false);
    };
    represent(a.productFirst);
    a.productSamples.front()=true;
    // Each front-relative component selection has an exact model tuple.
    for(auto& row:a.productLayers)for(auto& cell:row.slots)if(cell.value>=0){
        auto tuple=a.productFocus;tuple[row.factor]=cell.value;
        int element=Categorical::encodeTuple(tuple,spec.sizes);
        represent(element);cell.tuple=a.productIndex[element];a.productSamples[cell.tuple]=true;
    }
    for(int i=0;i<total;++i)represent(i);
}
inline int wordAnchor(Strip& a,const FreeCayley::Anchor& anchor){
    for(int k=0;k<int(a.values.size());k++)if(a.values[k]==anchor.word){
        if(!a.generatorPorts[k]&&anchor.opacity>a.positions[k].alpha){
            a.positions[k]={anchor.position.x,anchor.position.y,anchor.opacity};
        }
        return k;
    }
    a.values.push_back(anchor.word);a.cells.push_back(anchor.label);
    a.positions.push_back({anchor.position.x,anchor.position.y,anchor.opacity});a.generatorPorts.push_back(anchor.generator);
    return int(a.cells.size())-1;
}
inline int addVisibleWord(Strip& a,const Workspace& w,int id,const Map& word){
    if(!a.freeGraph||a.symbolicGraph)return -1;
    float opacity=1;auto p=a.freePreview.locate(word,&opacity);if(!p)return -1;
    return wordAnchor(a,{word,*p,Algebra::element(w.objects.at(id),word),false,opacity});
}
inline void basisRow(auto& c,auto& view,Strip& a,const Workspace& w,const FreeCayley::RailSpec& spec,float width,float hh){
    bool over=c.hit(a.x,a.y,width*.5f,hh+7);
    auto rail=FreeCayley::railWindow(spec,FreeCayley::advanceRail(view,spec,over),width);
    a.pitch=rail.pitch;a.half=hh;a.basisIndexed=spec.domain!=NumberDomain::Rational;
    a.cells.clear();a.values.clear();a.positions.clear();a.samples.clear();
    for(auto cell:rail.cells){
        a.cells.push_back(FreeCayley::railName(w,spec,cell.index,false));
        a.positions.push_back({a.x+cell.x,a.y,cell.opacity});
        if(auto value=FreeCayley::railScalar(spec,cell.index)){
            a.samples.push_back(*value);
            if(spec.domain!=NumberDomain::Rational)a.values.push_back({int(*value)});
        }else a.values.push_back({cell.index});
    }
    if(!rail.cells.empty()){
        if(rail.cells.front().index>0)c.text(a.x-6.75f*rail.pitch,a.y,"...",muted,14);
        if(spec.total<0||rail.cells.back().index<spec.total-1)c.text(a.x+6.75f*rail.pitch,a.y,"...",muted,14);
    }
}
inline void freeRow(auto& c,auto& view,Strip& a,const Workspace& w,int id,int key,
                    float width,float height,int selectedMap=0,float hh=12.f){
    const auto& g=w.objects.at(key);auto opt=FreeCayley::overviewOptions(w,key);
    opt.compact=true;
    int rank=opt.names.empty()?g.rank:int(opt.names.size());
    if(rank<1)return;
    const int slots=(rank+2)/3+int(opt.continuation);
    float chartWidth=width/slots;
    opt.depth=std::min(chartWidth*c.z,height*c.z)<110?3:std::min(chartWidth*c.z,height*c.z)<250?4:5;
    a.freeGraph=true;a.symbolicGraph=opt.symbolic;a.schematicGraph=opt.schematic;a.graphWidth=width;
    a.half=height/2;a.pitch=std::clamp(chartWidth/3,10.f,54.f);
    a.cells.clear();a.values.clear();a.positions.clear();a.samples.clear();a.generatorPorts.clear();
    FreeCayley::Region region(c,a.x,a.y,width,height);
    std::vector<std::optional<Map>> images;
    if(g.freeWord&&w.arrows.contains(selectedMap)){
        const auto& f=w.arrows.at(selectedMap);const auto& source=w.objects.at(f.from);
        if(f.to==key&&source.freeWord&&f.type==Morph::Group){
            for(int j=1;j<=source.rank;j++)images.push_back(w.evaluate(selectedMap,{j}));
            if(std::any_of(images.begin(),images.end(),[](auto& x){return !x;}))images.clear();
        }
    }
    if(auto spec=FreeCayley::railSpec(w,key)){
        a.rollingBasis=true;
        float yRail=height/2-11;
        bool over=c.hit(a.x,a.y+yRail,width/2,24);
        auto rail=FreeCayley::railWindow(*spec,FreeCayley::advanceRail(view,*spec,over),width);
        a.pitch=rail.pitch;
        c.dl->PushClipRect(region.at(-width/2,-height/2),region.at(width/2,height/2),true);
        FreeCayley::rollingDraw(region,view,w,key,id,*spec,rail,-height/2+12,height/2-35,yRail,a.freePreview,images.empty()?nullptr:&images,hh);
        c.dl->PopClipRect();
        a.freePreview.translate(a.x,a.y);
        for(auto& anchor:a.freePreview.anchors)wordAnchor(a,anchor);
        if(a.freePreview.hover)wordAnchor(a,*a.freePreview.hover);
        if(!rail.cells.empty()){
            if(rail.cells.front().index>0)c.text(a.x-6.75f*rail.pitch,a.y+yRail,"...",muted,14);
            if(spec->total<0||rail.cells.back().index<spec->total-1)c.text(a.x+6.75f*rail.pitch,a.y+yRail,"...",muted,14);
        }
        return;
    }
    std::vector<ImVec2> ports;
    float plotWidth=(width-10)/slots;
    for(int k=0;k<rank;k++){
        int block=k/3,dim=std::min(3,rank-block*3),j=k%3;
        float center=(block-(slots-1)*.5f)*plotWidth;
        float pitch=std::min(40.f,plotWidth/(dim+1));
        ports.push_back({center+(j-(dim-1)*.5f)*pitch,height/2-20});
    }
    auto lo=region.at(-width/2,-height/2),hi=region.at(width/2,height/2);
    c.dl->PushClipRect(lo,hi,true);
    FreeCayley::draw(region,view,g,id,-height/2+10,height/2-25,ports,
                    std::min(8.f,a.pitch*.28f),images.empty()?nullptr:&images,&a.freePreview,opt);
    c.dl->PopClipRect();
    a.freePreview.translate(a.x,a.y);
    for(auto& anchor:a.freePreview.anchors){
        if(anchor.generator)anchor.position.y+=10;
        wordAnchor(a,anchor);
    }
    if(a.freePreview.hover)wordAnchor(a,*a.freePreview.hover);
}
// Hit targets use canvas coordinates, except for the screen-space distance
// to the actual curve. Resolve overlapping targets after all strips are drawn.
struct Hits {
    int node=0,header=0,label=0,band=0;
    float nearest=FLT_MAX;
    struct Bounds {int id;float x,y,rx,ry;bool edge;};
    std::vector<Bounds> boxes;
    void curve(int id,const FreeCayley::Transfer& mark){
        auto mouse=ImGui::GetIO().MousePos;
        auto p=ImBezierCubicClosestPoint(mark.a,mark.b,mark.c,mark.d,mouse,24);
        float distance=std::hypot(mouse.x-p.x,mouse.y-p.y);
        if(distance<=std::max(4.f,mark.half)&&distance<=nearest){nearest=distance;band=id;}
    }
};
inline void diagram(auto& c,const Workspace& w,const Slice& s,int selected,int selectedMap,
                    auto name,auto edge,auto tint,auto choose,auto& view,auto interact,auto pickMap,
                    const std::vector<ElementProbes::Trace>& probes,auto pin,const AnalysisLab::State* dynamics=nullptr,
                    const std::map<int,std::pair<int,bool>>* derived=nullptr,
                    const std::set<int>& selectedNodes={},const std::set<int>& selectedEdges={},Hits* hits=nullptr){
    std::set<int> active;
    for(int id:selectedEdges)if(s.arrows.contains(id))active.insert(id);
    if(selectedEdges.empty()&&s.arrows.contains(selectedMap))active.insert(selectedMap);
    bool pickCurve=hits&&c.hover&&(ImGui::IsMouseClicked(0)||ImGui::IsMouseClicked(1));
    auto mapTarget=[&](int id,float x,float y,float rx,float ry){
        if(hits&&view.boxing)hits->boxes.push_back({id,x,y,rx,ry,true});
        if(!c.hit(x,y,rx,ry))return;
        if(hits)hits->label=id;
        if(ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture())pickMap(id);
    };
    bool whole=view.whole;
    if(s.objects.empty())return;
    if(!whole&&std::all_of(s.objects.begin(),s.objects.end(),[&](int i){return w.objects.at(i).form==Form::Interval;})&&
       std::all_of(s.arrows.begin(),s.arrows.end(),[&](int i){return w.arrows.at(i).relation==Relation::Inclusion;})){
        view.realAxesDrawn=int(s.objects.size());intervals(c,view,w,s,name,edge,probes,pin);return;
    }
    auto levels=layers(w,s);
    std::map<int,FreeCayley::RailSpec> railBases;
    for(int id:s.objects)if(auto rail=FreeCayley::railSpec(w,id))if(rail->basis!=id)railBases.emplace(rail->basis,*rail);
    std::map<int,Strip> strips;
    for(int id:s.objects){
        auto& g=w.objects.at(id);
        strips[id].cells=elements(g);
        strips[id].numeric=g.numbers(name(id));
        strips[id].groupPresentation=GroupRibbon::preview(w,id);
        if(derived&&derived->contains(id)){
            auto [key,kernel]=derived->at(id);
            if(kernel&&w.arrows.contains(key)){
                auto& map=w.arrows.at(key);auto& quotient=w.objects.at(map.to);
                if(map.relation==Relation::Projection&&w.objects.at(map.from).freeWord&&quotient.presentationRank){
                    auto& cells=strips[id].cells;cells={"1"};
                    for(auto& word:quotient.relators){
                        auto label=GroupConstructions::wordLabel(word);
                        if(std::find(cells.begin(),cells.end(),label)==cells.end())cells.push_back(label);
                        if(cells.size()>=6)break;
                    }
                    if(cells.size()>1)cells.push_back("\\cdots");
                    if(g.abstract()&&GroupRibbon::canonicalProject(w,key))
                        strips[id].groupPresentation=GroupRibbon::normalClosure(w,key);
                }
            }
        }
        if(g.form==Form::Cosets&&g.subgroup&&w.objects.contains(g.subgroup)){
            auto d=name(g.subgroup);
            if(g.abstract())strips[id].cells={d,"g"+d,"\\cdots","h"+d};
        }
    }
    // Propagate witnesses through inclusion arrows. Shared witnesses
    // retain their names through both sides of an intersection square.
    std::set<int> included;
    for(int i:s.arrows){
        auto& f=w.arrows.at(i);
        if(f.relation==Relation::Inclusion&&w.objects.at(f.from).form==Form::Set&&
           w.objects.at(f.to).form==Form::Set&&w.objects.at(f.from).abstract()&&w.objects.at(f.to).abstract()&&
           !w.objects.at(f.from).graphOf&&!w.objects.at(f.to).graphOf){
            included.insert(f.from);included.insert(f.to);
        }
    }
    for(auto& row:levels)for(int id:row)if(included.contains(id)){
        auto& cells=strips[id].cells;cells.clear();
        for(int i:s.arrows){
            auto& inc=w.arrows.at(i);
            if(inc.relation!=Relation::Inclusion||inc.to!=id||inc.from==id||!included.contains(inc.from))continue;
            for(auto& x:strips[inc.from].cells)if(x!="\\cdots"&&std::find(cells.begin(),cells.end(),x)==cells.end())cells.push_back(x);
        }
        if(!w.objects.at(id).unionSet||cells.empty())cells.push_back("x_{"+std::to_string(id)+"}");
        cells.push_back("\\cdots");
    }
    std::set<int> prepared;
    for(int i:s.arrows){
        auto& f=w.arrows.at(i);
        if(f.relation==Relation::Inclusion&&!w.objects.at(f.from).abstract()&&!f.image.empty()){
            for(size_t j=0;j<f.image.size();j++)if(j<strips[f.from].cells.size())
                strips[f.from].cells[j]=strips[f.to].cells[f.image[j]];
        }
        if(!f.representatives.empty()){
            auto& a=strips[f.from].cells;auto& b=strips[f.to].cells;
            if(prepared.insert(f.from).second)a.clear();
            if(prepared.insert(f.to).second)b.clear();
            for(auto& [x,y]:f.representatives){
                if(std::find(a.begin(),a.end(),x)==a.end())a.push_back(x);
                if(std::find(b.begin(),b.end(),y)==b.end())b.push_back(y);
            }

        }
        const Arrow* q=symbolicProjection(w,f)?&f:f.projection&&w.arrows.contains(f.projection)?&w.arrows.at(f.projection):nullptr;
        if(!q)continue;
        const auto& quotient=w.objects.at(q->to);
        bool additive=quotient.module()||quotient.ring();
        if(strips.contains(q->from)){
            if(w.objects.at(q->from).form==Form::Quotient){
                auto& d=w.objects.at(q->from).divisor;
                strips[q->from].cells={d,"h"+d,"\\cdots","g"+d,"gh"+d,"\\cdots","k"+d};
                if(strips.contains(q->to))strips[q->to].cells={quotient.divisor,"g"+d+quotient.divisor,"\\cdots","k"+d+quotient.divisor};
            }else fibers(strips[q->from],quotient);
        }
        if(quotient.subgroup&&strips.contains(quotient.subgroup)){
            strips[quotient.subgroup].cells={additive?"0":"e","n","\\cdots"};
        }
        if(f.projection)strips[f.to].cells={additive?"0":"e",additive?"f(x)":"f(g)","\\cdots",additive?"f(y)":"f(h)"};
    }
    // Display samples of real-valued arrows in the whole diagram, with
    // matching sample coordinates on a shared intermediate object.
    for(auto& row:levels)for(int id:row)if(w.objects.at(id).realLine()){
        for(int i:s.arrows){
            auto& f=w.arrows.at(i);
            if(f.from!=id||!w.realMap(i)||!w.objects.at(f.to).realLine())continue;
            auto& a=strips[id];auto& b=strips[f.to];
            if(a.samples.empty())a.samples={-1,-.5,0,.5,1};
            auto inputs=a.samples;
            for(double x:inputs){
                auto y=w.evaluateReal(i,x);
                if(y&&b.samples.size()<12&&std::find(b.samples.begin(),b.samples.end(),*y)==b.samples.end())b.samples.push_back(*y);
            }
        }
    }
    for(auto& [key,strip]:strips)if(!strip.samples.empty()){
        std::sort(strip.samples.begin(),strip.samples.end());
        strip.cells.clear();
        for(double x:strip.samples)strip.cells.push_back(decimal(x));
    }
    // For an abstract chain carry the actual symbol through the next
    // arrow. No inverse or injectivity is inferred from sample names.
    std::map<int,Flow> symbolic;
    std::set<int> generated;
    std::set<int> usedSources;
    for(auto& row:levels)for(int id:row)for(int k:s.arrows){
        auto& f=w.arrows.at(k);
        if(f.from!=id||f.from==f.to||!f.representatives.empty()||f.projection||
           f.relation!=Relation::Map||f.type==Morph::Formal||f.path.empty()||
           (f.first&&s.arrows.contains(f.first)&&s.arrows.contains(f.second)))continue;
        auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
        auto simple=[](const Group& g){
            return g.abstract()&&!g.rank&&(g.form==Form::Set||g.form==Form::Group||
                g.form==Form::Ring||g.form==Form::Module||g.form==Form::Zero);
        };
        if(strips[id].symbolicPresentation()||strips[f.to].symbolicPresentation()||
           strips[id].numeric!=NumberDomain::None||strips[f.to].numeric!=NumberDomain::None||!simple(a)||!simple(b)||prepared.contains(f.to)||a.form==Form::Zero||b.form==Form::Zero)continue;
        auto& src=strips.at(id).cells;auto& dst=strips.at(f.to).cells;
        usedSources.insert(id);
        if(generated.insert(f.to).second&&!usedSources.contains(f.to)){
            if(b.form==Form::Set)dst.clear();
            else dst.resize(1);
        }
        auto& flow=symbolic.emplace(k,Flow(k)).first->second;
        for(int j=0;j<int(src.size());j++){
            auto& x=src[j];
            if(x=="\\cdots")continue;
            bool zero=!dst.empty()&&f.type!=Morph::Function&&(x=="e"||x=="0");
            S y=zero?dst.front():edge(k)+"("+x+")";
            auto it=std::find(dst.begin(),dst.end(),y);
            int index=int(it-dst.begin());
            if(it==dst.end()){
                if(dst.size()>=12)continue;
                dst.push_back(y);
            }
            flow.paths.push_back({j,index,zero?gold:mint});
        }
    }
    for(int id:generated)if(w.objects.at(id).form!=Form::Zero)strips[id].cells.push_back("\\cdots");
    for(int id:prepared){
        auto& row=strips[id].cells;
        if(w.objects.at(id).form==Form::Cyclic&&!row.empty())row.insert(row.end()-1,"\\cdots");
        else row.push_back("\\cdots");
    }
    for(auto& [id,row]:strips)if(row.symbolicPresentation()){
        row.cells.clear();row.samples.clear();
        for(auto& sample:row.groupPresentation->samples)row.cells.push_back(sample.label);
    }
    // A selected endomorphism needs distinct source and target bands.
    bool loop=!whole&&s.arrows.size()==1&&s.objects.size()==1;
    if(loop){
        strips[0]=strips.at(*s.objects.begin());
        levels.push_back({0});
    }
    auto key=[&](int i){return i?i:*s.objects.begin();};
    bool countableMap=std::any_of(s.arrows.begin(),s.arrows.end(),[&](int k){
        auto& f=w.arrows.at(k);return basisEndpoints(w.objects.at(f.from),w.objects.at(f.to));
    });
    bool single=!whole&&levels.size()<=2&&s.objects.size()<=2;
    bool hasFreeGraph=std::any_of(s.objects.begin(),s.objects.end(),[&](int i){auto& g=w.objects.at(i);return g.freeWord||g.symbolicFree;});
    float dy=std::min(hasFreeGraph?320.f:single?215.f:148.f,(c.height-20)/levels.size());
    const float hh=single?18.f:whole?12.f:14.f;
    float left=single?54.f:0.f;
    int hover=-1,index=-1;
    auto& coords=whole?view.ribbonPositions:view.focusPositions;
    if(whole&&view.ribbonDrag>0&&coords.contains(view.ribbonDrag)&&ImGui::IsMouseDragging(0,2.f)){
        auto prev=coords.at(view.ribbonDrag);
        float dx=.5f+(c.mouse.x-view.ribbonOffset.x)/c.width-prev.x;
        float dy=.5f+(c.mouse.y-view.ribbonOffset.y)/c.height-prev.y;
        for(int id:selectedNodes)if(id!=view.ribbonDrag&&coords.contains(id)){
            coords[id].x+=dx;coords[id].y+=dy;
        }
    }
    for(int j=0;j<int(levels.size());j++){
        auto& row=levels[j];
        float space=(c.width-left*2-30)/row.size();
        for(int k=0;k<int(row.size());k++){
            int id=row[k];
            auto& a=strips[id];
            a.y=dy*(j-(levels.size()-1)*.5f)+8;
            a.x=left+(k-(row.size()-1)*.5f)*space;
            auto& g=w.objects.at(key(id));
            a.half=hh;
            int slot=id?id:-key(id);
            if(whole)coords.try_emplace(slot,ImVec2{g.x,g.y});
            if(view.ribbonDrag==slot&&ImGui::IsMouseDragging(0,2.f)){
                coords[slot]={.5f+(c.mouse.x-view.ribbonOffset.x)/c.width,
                              .5f+(c.mouse.y-view.ribbonOffset.y)/c.height};
            }
            if(auto it=coords.find(slot);it!=coords.end()){
                a.x=(it->second.x-.5f)*c.width;a.y=(it->second.y-.5f)*c.height;
            }
            if(whole){
                space=g.freeWord||g.symbolicFree?std::max(310.f,156.f*((g.rank+2)/3)):
                    a.groupPresentation?std::max(410.f,60.f*std::min<size_t>(8,a.cells.size())):
                    productSpec(w,key(id))?434.f:std::max(314.f,36.f*std::min(16,g.size())+14);
            }
            float width=std::max(48.f,space-(whole?14:24));
            a.pitch=std::min(single?72.f:whole&&a.cells.size()>=6?39.f:48.f,width/std::max<size_t>(1,a.cells.size()));
            if(a.groupPresentation){
                // Reserve enough room for both factor-tagged words and their
                // semantic caption. Large exact carriers retain their real indices.
                if(a.symbolicPresentation()){
                    const auto& preview=*a.groupPresentation;
                    std::vector<float> weights;float total=0;
                    for(const auto& sample:preview.samples){
                        // Longer reduced words have more physical room per
                        // syllable instead of squeezing all syllables into
                        // an identical element box.
                        float weight=sample.label=="\\cdots"?.65f:
                            sample.syllables.empty()?std::max(.9f,std::min(2.4f,MathNotation::label(nullptr,{},16,white,sample.label)/42.f)):
                            std::max(1.05f,float(sample.syllables.size()));
                        weights.push_back(weight);total+=weight;
                    }
                    a.pitch=std::min(single?65.f:46.f,width/std::max(1.f,total));
                    a.presentationWidths.clear();a.positions.clear();
                    float x=a.x-total*a.pitch*.5f;
                    for(float weight:weights){
                        float w=weight*a.pitch;a.presentationWidths.push_back(w);
                        a.positions.push_back({x+w*.5f,a.y,1});x+=w;
                    }
                }
                a.graphWidth=width;a.half=hh+20.f;
            }
            if(g.form==Form::Category){a.cells.clear();a.half=17;continue;}
            if(g.graphOf&&w.arrows.contains(g.graphOf)&&MapPlot::kind(w,g.graphOf)!=MapPlot::Kind::None){
                auto& f=w.arrows.at(g.graphOf);
                float h=whole?190.f:std::min(250.f,std::max(95.f,dy*.82f));
                float wid=std::min(width,340.f);
                if(wid>=90&&h>=95){
                    a.functionGraph=true;a.graphSource=g.graphOf;a.graphWidth=wid;a.half=h/2;a.pitch=8;
                    MapPlot::Box box{a.x,a.y,wid,h};
                    auto& opt=view.plotOptions.try_emplace(g.graphOf,MapPlot::defaults(w,g.graphOf)).first->second;
                    auto data=MapPlot::build(w,g.graphOf,opt);
                    if(MapPlot::navigate(c,w,data,box,opt,view))data=MapPlot::build(w,g.graphOf,opt);
                    MapPlot::draw(c,w,data,box,name(f.from),name(f.to),name(key(id)),key(id)==selected,true);
                    if(!data.spatial)AnalysisLab::drawOverlay(c,w,data,box,dynamics);
                    ElementProbes::plot(c,w,data,box,probes,pin,key(id));
                    a.cells.clear();a.samples.clear();a.values.clear();a.positions.clear();
                    a.basisIndexed=!g.abstract();
                    for(auto& point:data.points)if(MapPlot::visible(point,data)){
                        a.cells.push_back(!g.abstract()&&!point.input.empty()?g.label(point.input[0]):"("+decimal(point.x)+","+decimal(point.y)+")");
                        a.samples.push_back(point.x);a.graphY.push_back(point.y);
                        a.graphInputs.push_back(point.realInput.empty()?std::vector<double>(point.input.begin(),point.input.end()):point.realInput);
                        a.graphOutputs.push_back(point.realOutput.empty()?std::vector<double>(point.output.begin(),point.output.end()):point.realOutput);
                        Map tuple=point.input;
                        if(g.abstract()&&(data.xdim>1||data.ydim>1)){
                            if(int(point.input.size())==data.xdim&&int(point.output.size())==data.ydim)tuple.insert(tuple.end(),point.output.begin(),point.output.end());
                            else tuple.clear();
                        }
                        a.values.push_back(std::move(tuple));
                        auto q=MapPlot::screenPoint(data,box,point);a.positions.push_back({q.x,q.y,1});
                    }
                    if(c.hit(a.x,a.y,wid/2,h/2)){
                        auto nearest=MapPlot::nearest(data,box,c.mouse.x,c.mouse.y,10/std::max(.3f,c.z));
                        if(nearest){auto& point=data.points[*nearest];for(int j=0;j<int(a.positions.size());j++)
                            if(data.spatial?std::hypot(a.positions[j].x-MapPlot::screenPoint(data,box,point).x,a.positions[j].y-MapPlot::screenPoint(data,box,point).y)<1e-4f:a.samples[j]==point.x&&a.graphY[j]==point.y){hover=id;index=j;break;}}
                        if(ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture())choose(key(id));
                    }
                    ++view.plottedArrows;view.plottedPoints+=int(data.points.size());continue;
                }
            }
            if(view.stackedProducts)if(auto p=productSpec(w,key(id))){
                if(p->coordinate){
                    a.product=*p;
                    a.samples.clear();a.values.clear();a.positions.clear();a.coordinates.clear();
                    moduleRows(c,view,a,id,g,width,hh);
                    // The existing numeric coordinate renderer owns wheel,
                    // evaluation and pin semantics. Skip the following
                    // alternative layout branches but reuse cell interaction.
                }else{
                    float height=whole?340.f:
                        std::min(360.f,std::max(96.f,dy*.93f));
                    if(!whole&&s.objects.size()==1)height=std::min(340.f,c.height-48);
                    stackedRow(c,view,a,w,id,key(id),*p,width,hh,height,name);
                    // Reverse drawing order so the frontmost physical
                    // cell wins any overlap with a cell on the back rail.
                    for(auto& row:a.productLayers){
                        auto hit=std::find_if(row.slots.rbegin(),row.slots.rend(),[&](const auto& cell){
                            return cell.alpha>.21f&&c.hit(cell.x,cell.y,cell.hw,cell.hh);
                        });
                        if(hit==row.slots.rend())continue;
                        // An omitted rear cell still occludes the lower
                        // drum. It is not an element or a link target.
                        if(hit->tuple<0)break;
                        hover=id;index=hit->tuple;
                        if(ImGui::IsMouseClicked(0)&&(ImGui::GetIO().KeyCtrl||ImGui::GetIO().KeyShift)){
                            choose(key(id));break;
                        }
                        bool taken=interact(key(id),a.values[index],hit->x,hit->y,loop?(id?1:2):0,-1);
                        if(!taken&&ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture()){
                            auto& focus=view.scroll[{id,-82}];a.chosenTuple=a.values[index][0];
                            focus.offset=focus.goal=float(a.chosenTuple+1);
                            // Select the clicked component, then make it
                            // the new front so later row choices compose.
                            int n=p->sizes[row.factor],delta=wrapProduct(hit->value-a.productFocus[row.factor],n);
                            if(delta>n/2)delta-=n;
                            auto& shift=view.scroll[{id,-100-row.factor}];
                            shift.goal=std::round(shift.offset)+delta;
                        }
                        break;
                    }
                    if(a.cells.empty()&&c.hit(a.x,a.y,width*.5f,a.half)&&ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture())choose(key(id));
                    continue;
                }
            }
            if(g.freeWord||g.symbolicFree){
                float height=whole?256.f:std::min(290.f,std::max(90.f,dy*.83f));
                if(!whole&&s.objects.size()==1)height=std::min(440.f,c.height-42);
                freeRow(c,view,a,w,id,key(id),width,height,selectedMap,hh);
                if(a.freePreview.hover){
                    auto& hit=*a.freePreview.hover;
                    hover=id;index=wordAnchor(a,hit);
                    // Vertices are read-only samples. Editing stays on the basis strip.
                }
                for(int k=0;k<int(a.positions.size());k++)if(a.generatorPorts[k]&&c.hit(a.positions[k].x,a.positions[k].y,a.pitch*.4f,11)){
                    hover=id;index=k;
                    bool taken=!a.symbolicGraph&&interact(key(id),a.values[k],a.positions[k].x,a.positions[k].y,loop?(id?1:2):0,-1);
                    if(!taken&&ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture())choose(key(id));
                }
                continue;
            }
            if(a.product&&a.product->coordinate){
                // Coordinate stack already prepared by the product branch.
            }else if(railBases.contains(key(id))){
                basisRow(c,view,a,w,railBases.at(key(id)),width,hh);
            }else if(realCarrier(g,a.numeric,name(key(id)))){
                realRow(c,view,a,id,width,hh,g.form==Form::Interval?&g:nullptr,puncturedReal(g.tex)||puncturedReal(name(key(id))));
                if(c.hit((a.axisLeft+a.axisRight)*.5f,a.y,std::max(5.f,(a.axisRight-a.axisLeft)*.5f),hh)){
                    double value=a.axisRight==a.axisLeft?a.axisLo:a.valueAt(c.mouse.x);
                    // Exact probe of the coordinate at the pointer, not a grid index.
                    if(a.containsReal(value)){
                        hover=id;index=a.realAnchor(value,true);
                        if(ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture())choose(key(id));
                    }
                }
                continue;
            }else if(a.numeric!=NumberDomain::None){
                numericalRow(c,view,a,id,width,hh);
            }else if(g.base=="R"&&g.strips()&&g.form!=Form::Interval){
                a.samples.clear();a.values.clear();a.positions.clear();a.coordinates.clear();
                moduleRows(c,view,a,id,g,width,hh);
            }else if((whole||!single||countableMap||view.plotMode==MapPlot::Hybrid)&&g.strips()&&g.form!=Form::Interval&&(!g.realLine()||g.module())&&a.samples.empty()&&!prepared.contains(id)){
                moduleRows(c,view,a,id,g,width,hh);
            }
            for(int i=0;i<int(a.cells.size());i++){
                auto p=a.pos(i);
                float hitWidth=a.symbolicPresentation()&&i<int(a.presentationWidths.size())?a.presentationWidths[i]:a.pitch;
                if(!c.hit(p.x,p.y,hitWidth*.5f,hh)||a.cells[i]=="\\cdots")continue;
                hover=id;index=i;
                bool taken=false;
                if(!g.abstract()||!a.values.empty())
                    taken=interact(key(id),a.values.empty()?Map{i}:a.values.at(i),p.x,p.y,loop?(id?1:2):0,a.coordinates.empty()?-1:a.coordinates[i]);
                if(!taken&&ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture())choose(key(id));
            }
        }
    }
    for(auto& row:levels)for(int src:row)for(int k:s.arrows){
        auto& f=w.arrows.at(k);if(f.from!=src)continue;
        auto& a=strips.at(src);auto& b=strips.at(loop?0:f.to);
        if(b.realAxis){
            if(a.functionGraph&&w.objects.at(f.from).constructionArrows.size()==3){
                auto& p=w.objects.at(f.from).constructionArrows;
                if(k==p[0]||k==p[1]){
                    auto& probes=k==p[0]?a.samples:a.graphY;
                    size_t step=std::max<size_t>(1,(probes.size()+11)/12);
                    for(size_t j=0;j<probes.size();j+=step)b.realAnchor(probes[j],true);
                    if(hover==src&&index>=0&&index<int(probes.size()))b.realAnchor(probes[index],true);
                }
            }
            if(MapPlot::scalarMap(w,k)){
                auto inputs=a.samples;
                for(double x:inputs)if(auto y=MapPlot::evaluateScalar(w,k,x))b.realAnchor(*y,true);
            }else if(MapPlot::indexedMap(w,k)){
                int n=int(a.cells.size());
                for(int j=0;j<n;j++){
                    Map input;
                    if(a.realAxis){
                        double x=a.samples[j];
                        if(std::floor(x)!=x||std::abs(x)>1e8)continue;
                        input={int(x)};
                    }else if(j<int(a.values.size()))input=a.values[j];
                    else if(!w.objects.at(f.from).abstract())input={j};
                    if(input.empty())continue;
                    if(auto y=w.evaluate(k,input);y&&y->size()==1)b.realAnchor(y->front(),true);
                }
            }
        }
        if(f.generatorInclusion&&w.objects.at(f.to).symbolicFree&&!b.freeGraph){
            b.cells.clear();b.values.clear();b.positions.clear();b.samples.clear();
            b.cells.push_back("1");
            for(auto& label:a.cells)if(label!="\\cdots")b.cells.push_back("["+label+"]");
            b.cells.push_back("\\cdots");
            b.pitch=std::min(b.pitch,48.f);
        }
    }
    auto cellValue=[&](int id,int n)->std::optional<ElementProbes::Value>{
        auto& a=strips.at(id);auto& g=w.objects.at(key(id));
        if(n<0||n>=int(a.cells.size())||a.cells[n]=="\\cdots"||a.symbolicGraph)return {};
        if(a.functionGraph){ // plot hook pins graph object (not its local sample index)
            auto& f=w.arrows.at(g.graphOf);std::optional<ElementProbes::Value> param;
            if(n<int(a.graphInputs.size())&&!a.graphInputs[n].empty())param=ElementProbes::realTuple(w,f.from,a.graphInputs[n]);
            else if(Algebra::coordinateDimension(w.objects.at(f.from))==1&&n<int(a.samples.size()))param=ElementProbes::scalar(w,f.from,a.samples[n]);
            return param?ElementProbes::graphPoint(w,key(id),*param):std::nullopt;
        }
        if(n<int(a.samples.size())&&(a.realAxis||a.numeric!=NumberDomain::None))return ElementProbes::scalar(w,key(id),a.samples[n]);
        if(n<int(a.values.size()))return ElementProbes::discrete(w,key(id),a.values[n]);
        if(!g.abstract())return ElementProbes::discrete(w,key(id),{n});
        return {};
    };
    if(hover>=0&&index>=0&&strips.contains(hover)&&!strips.at(hover).functionGraph&&ElementProbes::pinGesture()){
        auto& a=strips.at(hover);int best=index;
        if(a.realAxis){float distance=3/std::max(.3f,c.z);for(int j:a.sampleWitnesses)if(j!=index){float dist=std::abs(a.pos(j).x-c.mouse.x);if(dist<distance){distance=dist;best=j;}}}
        if(a.realCoordinates&&best<int(a.coordinates.size())&&best<int(a.values.size())){
            const auto& g=w.objects.at(key(hover));int k=a.coordinates[best];
            if(g.rank>0&&k>=0&&k<g.rank&&g.integerStep&&a.pitch>0){
                std::vector<double> tuple(g.rank,0.);tuple[k]=a.values[best][k]+double(c.mouse.x-a.pos(best).x)/a.pitch*g.integerStep;
                if(auto v=ElementProbes::realTuple(w,key(hover),std::move(tuple)))pin(key(hover),*v);
            }
        }else if(auto v=cellValue(hover,best))pin(key(hover),*v);
    }
    // Real axis points follow exact positions rather than cell indices. Free
    // word witnesses are located in the currently visible Cayley charts.
    for(auto& [id,a]:strips)for(auto& t:probes)if(auto hits=t.nodes.find(key(id));hits!=t.nodes.end())for(auto& h:hits->second){
        if(a.realAxis){if(auto x=ElementProbes::asScalar(h.value))a.realAnchor(*x,true);}
        else if(a.freeGraph&&!a.symbolicGraph&&!h.value.scalar)addVisibleWord(a,w,key(id),h.value.coordinates);
    }
    std::map<int,std::vector<Pair>> inverseWitnesses;
    if(hover>=0&&index>=0&&strips.contains(hover)&&strips.at(hover).realAxis){
        auto& axis=strips.at(hover);
        if(index<int(axis.samples.size())){
            // A visible image dot is a precise value. Prefer its exact
            // coordinate if the pointer is on it, never a nearby tick.
            int best=index;float distance=3/std::max(.3f,c.z);
            for(int j:axis.sampleWitnesses)if(j!=index){
                float d=std::abs(axis.pos(j).x-c.mouse.x);
                if(d<distance){distance=d;best=j;}
            }
            index=best;
            int inverseBudget=10;
            for(bool reverse:{false,true}){
                std::vector<std::pair<int,int>> todo{{hover,index}};std::set<std::pair<int,int>> seen{{hover,index}};
                auto add=[&](int id,int n){if(n>=0&&seen.insert({id,n}).second&&todo.size()<48)todo.push_back({id,n});};
                for(size_t n=0;n<todo.size();n++){
                    auto [id,j]=todo[n];auto& row=strips.at(id);
                    if(j>=int(row.samples.size()))continue;
                    double u=row.samples[j];
                    for(int k:s.arrows){
                        auto& f=w.arrows.at(k);if(!MapPlot::scalarMap(w,k))continue;
                        int dst=loop?0:f.to;
                        if(!reverse&&f.from==id){
                            auto& b=strips.at(dst);auto y=MapPlot::evaluateScalar(w,k,u);if(!y)continue;
                            if(b.realAxis)add(dst,b.realAnchor(*y,true));
                            else for(int i=0;i<int(b.samples.size());i++)if(b.samples[i]==*y)add(dst,i);
                        }else if(reverse&&dst==id){
                            auto& a=strips.at(f.from);
                            if(a.realAxis&&a.axisHi>a.axisLo&&inverseBudget>0){
                                --inverseBudget;
                                double lo=a.openLeft?std::nextafter(a.axisLo,a.axisHi):a.axisLo;
                                double hi=a.openRight?std::nextafter(a.axisHi,a.axisLo):a.axisHi;
                                auto evaluate=[&](double x){return a.containsReal(x)?MapPlot::evaluateScalar(w,k,x).value_or(NAN):NAN;};
                                RealMath::Samples samples(evaluate,lo,hi,768);
                                auto spans=samples.inverse(evaluate,u);
                                auto verified=[&](double x){
                                    double y=evaluate(x);return std::isfinite(y)&&std::abs(y-u)<=1e-8*(1+std::abs(u));
                                };
                                for(auto span:spans){
                                    if(span.hi>span.lo+(hi-lo)*1e-8){
                                        double l=span.openLeft?std::nextafter(span.lo,span.hi):span.lo;
                                        double r=span.openRight?std::nextafter(span.hi,span.lo):span.hi;
                                        a.axisHighlights.push_back({l,r});
                                        for(int m=0;m<=6;m++){
                                            double x=l+(r-l)*m/6.;if(!verified(x))continue;
                                            int i=a.realAnchor(x,true);if(i<0)continue;
                                            inverseWitnesses[k].push_back({i,j,mint});add(f.from,i);
                                        }
                                    }else{
                                        if(!verified(span.lo))continue;
                                        int i=a.realAnchor(span.lo,true);if(i<0)continue;
                                        inverseWitnesses[k].push_back({i,j,mint});add(f.from,i);
                                    }
                                    if(inverseWitnesses[k].size()>=32)break;
                                }
                            }else{
                                // Discrete domains have only their visible,
                                // actual sampled indices; no inverse is guessed.
                                for(int i=0;i<int(a.samples.size());i++){
                                    auto y=MapPlot::evaluateScalar(w,k,a.samples[i]);
                                    if(y&&*y==u){inverseWitnesses[k].push_back({i,j,mint});add(f.from,i);}
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    for(int k:s.arrows){
        auto& f=w.arrows.at(k);auto& a=strips.at(f.from);auto& b=strips.at(loop?0:f.to);
        // Make canonical relators visible in the actual Cayley chart when
        // they fall within the displayed depth. The quotient then shows
        // the collapse to identity without requiring a mouse hover.
        if(a.freeGraph&&!a.symbolicGraph&&b.groupPresentation&&
           b.groupPresentation->kind==GroupRibbon::Kind::Presentation&&GroupRibbon::canonicalProject(w,k)){
            for(const auto& sample:b.groupPresentation->samples)if(sample.word)addVisibleWord(a,w,f.from,*sample.word);
            const auto& quotient=w.objects.at(f.to);
            for(size_t j=0;j<std::min<size_t>(8,quotient.relators.size());++j)
                addVisibleWord(a,w,f.from,GroupRibbon::reduced(quotient.relators[j]));
        }
        // A normal-closure representative is a genuine free-group word
        // in its recorded ambient group. Add only visible anchors.
        if(b.freeGraph&&!b.symbolicGraph&&a.symbolicPresentation()&&a.groupPresentation->kind==GroupRibbon::Kind::NormalClosure&&
           f.relation==Relation::Inclusion&&f.type==Morph::Group&&w.arrows.contains(a.groupPresentation->sourceProjection)&&
           w.arrows.at(a.groupPresentation->sourceProjection).from==f.to){
            for(const auto& sample:a.groupPresentation->samples)if(sample.word)addVisibleWord(b,w,f.to,*sample.word);
        }
        // Add only mathematically evaluated images that lie on visible charts.
        if(b.freeGraph&&!b.symbolicGraph&&!a.symbolicGraph){
            int count=std::min(96,int(a.cells.size()));
            auto inputs=a.values; // also safe for an endomorphism
            for(int j=0;j<count;j++){
                if(w.objects.at(f.from).abstract()&&inputs.empty())break;
                auto y=w.evaluate(k,inputs.empty()?Map{j}:inputs[j]);
                if(y)addVisibleWord(b,w,f.to,*y);
            }
            if(hover==f.from&&index>=count&&index<int(inputs.size())){
                auto y=w.evaluate(k,inputs[index]);if(y)addVisibleWord(b,w,f.to,*y);
            }
        }
        // Inverse lookup is a finite window on the displayed reduced words,
        // never an assertion that the whole infinite preimage is enumerated.
        if(a.freeGraph&&!a.symbolicGraph&&!b.symbolicGraph&&hover==(loop?0:f.to)&&index>=0&&index<int(b.cells.size())){
            if(w.objects.at(f.to).abstract()&&b.values.empty())continue;
            Map target=b.values.empty()?Map{index}:b.values[index];
            int added=0;
            for(auto& chart:a.freePreview.charts){
                for(int j=0;j<int(chart.tree->size())&&added<24;j++){
                    Map word=chart.prefix,part=FreeCayley::wordAt(*chart.tree,j,chart.base);
                    word.insert(word.end(),part.begin(),part.end());
                    auto y=w.evaluate(k,word);
                    if(y&&*y==target){size_t n=a.values.size();addVisibleWord(a,w,f.from,word);added+=a.values.size()>n;}
                }
            }
        }
    }
    auto text=[&](float x,float y,const S& value,float width,C color,float px){
        float size=MathNotation::label(nullptr,{},px,color,value);
        c.formula(x,y,value,color,px*std::min(1.f,width/std::max(1.f,size)));
    };
    std::vector<Flow> flows;
    std::map<Cell,Map> groups;
    for(int id:s.arrows){
        auto& f=w.arrows.at(id);
        groups[{f.from,f.to}].push_back(id);
        Flow next=symbolic.contains(id)&&!strips.at(f.from).productStack&&!strips.at(loop?0:f.to).productStack?symbolic.at(id):connect(w,id,strips.at(f.from),strips.at(loop?0:f.to));
        if(f.first&&s.arrows.contains(f.first)&&s.arrows.contains(f.second)&&f.image.empty()&&!w.realMap(id)&&!strips.at(f.from).productStack&&!strips.at(loop?0:f.to).productStack&&strips.at(f.from).values.empty()&&strips.at(f.to).values.empty()){
            const Flow *leftFlow=nullptr,*rightFlow=nullptr;
            for(auto& flow:flows){
                if(flow.id==f.first)leftFlow=&flow;
                if(flow.id==f.second)rightFlow=&flow;
            }
            if(leftFlow&&rightFlow&&!leftFlow->paths.empty()&&!rightFlow->paths.empty()){
                next.paths.clear();
                for(auto& p:leftFlow->paths)for(auto& q:rightFlow->paths)
                    if(!p.projected&&p.to==q.from)next.paths.push_back({p.from,q.to,q.color,q.projected});
            }
        }
        if(inverseWitnesses.contains(id))for(auto p:inverseWitnesses[id]){
            if(std::none_of(next.paths.begin(),next.paths.end(),[&](auto q){return q.from==p.from&&q.to==p.to;}))next.paths.push_back(p);
        }
        flows.push_back(std::move(next));
    }
    // Projection cards live in unused diagram space, while source and
    // target strips remain the real graph nodes and retain existing flows.
    struct GraphCard {MapPlot::Position pos;MapPlot::Data data;};
    std::vector<GraphCard> graphCards;
    if(view.plotMode!=MapPlot::Bands){
        std::vector<MapPlot::Box> blocked;
        for(auto& [id,a]:strips){
            if(a.freeGraph||a.functionGraph||a.groupPresentation){blocked.push_back({a.x,a.y-15,a.graphWidth+12,2*a.half+54});continue;}
            if(a.realAxis){blocked.push_back({a.x,a.y,a.axisRight-a.axisLeft+20,64});continue;}
            // The samples' bounds already include row displacement;
            // don't add the full stack half-height to every displaced cell.
            float xmin=a.x-24,xmax=a.x+24,ymin=a.y-a.half-24,ymax=a.y+a.half+15;
            for(int j=0;j<int(a.cells.size());j++){
                auto p=a.pos(j);float rx=a.sampleWitnesses.contains(j)?5.f:std::min(40.f,a.pitch*.5f);
                float ry=a.sampleWitnesses.contains(j)?15.f:hh;
                xmin=std::min(xmin,p.x-rx);xmax=std::max(xmax,p.x+rx);
                ymin=std::min(ymin,p.y-ry);ymax=std::max(ymax,p.y+ry);
            }
            blocked.push_back({(xmin+xmax)*.5f,(ymin+ymax)*.5f,xmax-xmin,ymax-ymin});
        }
        std::vector<MapPlot::Candidate> candidates;
        for(int id:s.arrows)if(MapPlot::kind(w,id)!=MapPlot::Kind::None&&std::none_of(strips.begin(),strips.end(),[&](auto& p){return p.second.graphSource==id;})){
            auto& f=w.arrows.at(id);auto& a=strips.at(f.from);auto& b=strips.at(loop?0:f.to);
            candidates.push_back({id,a.x,a.y,b.x,b.y});
        }
        if(view.plotMode==MapPlot::Hybrid&&candidates.size()>1){
            auto found=std::find_if(candidates.begin(),candidates.end(),[&](auto& p){return p.id==selectedMap;});
            auto one=found==candidates.end()?candidates.front():*found;candidates={one};
        }
        for(auto pos:MapPlot::place(c.width,c.height,std::move(candidates),std::move(blocked),selectedMap)){
            auto& o=view.plotOptions.try_emplace(pos.id,MapPlot::defaults(w,pos.id)).first->second;
            auto data=MapPlot::build(w,pos.id,o);
            if(MapPlot::navigate(c,w,data,pos.box,o,view))data=MapPlot::build(w,pos.id,o);
            if(c.hit(pos.box.x,pos.box.y,pos.box.w*.5f,pos.box.h*.5f)){
                hover=-1;index=-1;
                // When a plotted probe also occurs on the displayed source
                // strip, route the normal image/preimage trace from that
                // exact element; never highlight a different sampled value.
                auto hit=MapPlot::nearest(data,pos.box,c.mouse.x,c.mouse.y,12/std::max(.3f,c.z));
                if(hit){
                    auto& f=w.arrows.at(pos.id);auto& a=strips.at(f.from);auto& q=data.points[*hit];
                    for(int j=0;j<int(a.cells.size());j++){
                        bool match=!q.input.empty()&&j<int(a.values.size())&&a.values[j]==q.input;
                        if(q.input.empty()&&data.xdim==1&&j<int(a.samples.size()))match=std::abs(a.samples[j]-q.x)<=1e-10*(1+std::abs(q.x));
                        if(!a.values.size()&&!q.input.empty()&&!w.objects.at(f.from).abstract())match=q.input==Map{j};
                        if(match){hover=f.from;index=j;break;}
                    }
                }
            }
            view.plottedPoints+=int(data.points.size());graphCards.push_back({pos,std::move(data)});
        }
        view.plottedArrows+=int(graphCards.size());
    }
    Cell seed{hover,index};
    if(index<0)for(auto& [id,a]:strips)if(a.productStack&&a.chosenTuple>=0){
        auto it=std::find(a.values.begin(),a.values.end(),Map{a.chosenTuple});
        if(it!=a.values.end()){seed={id,int(it-a.values.begin())};break;}
    }
    auto lit=trace(w,flows,seed,loop);
    std::map<Cell,C> colors;
    std::vector<FreeCayley::Transfer> marks;
    std::set<Cell> imageCells;
    for(int mapId:active){
        auto& f=w.arrows.at(mapId);auto& g=w.objects.at(f.from);auto& h=w.objects.at(f.to);
        if(!h.abstract()&&!h.emptySet){
            std::set<int> image(f.image.begin(),f.image.end());
            if(g.freeWord&&f.type==Morph::Group){
                Map generators;
                for(int j=1;j<=g.rank;j++)if(auto v=w.evaluate(mapId,{j});v&&v->size()==1)generators.push_back(v->front());
                if(int(generators.size())==g.rank){
                    Map queue{0};image.insert(0);
                    for(size_t j=0;j<queue.size();++j)for(int r:generators){
                        int y=h.mul(queue[j],r);if(image.insert(y).second)queue.push_back(y);
                    }
                }
            }
            int to=loop?0:f.to;auto& row=strips.at(to);
            for(int j=0;j<int(row.cells.size());++j){
                int y=row.basisIndexed&&j<int(row.values.size())&&!row.values[j].empty()?row.values[j][0]:j;
                if(image.contains(y))imageCells.emplace(to,j);
            }
        }
    }
    struct Label {float x,y;int id;bool hom;};
    std::vector<Label> labels;
    for(auto& flow:flows){
        int i=flow.id;
        auto& f=w.arrows.at(i);
        int src=f.from,dst=loop?0:f.to;
        auto& a=strips.at(src);auto& b=strips.at(dst);
        auto& bundle=groups.at({f.from,f.to});
        bool hom=w.objects.at(f.from).form==Form::Category||w.objects.at(f.to).form==Form::Category;
        if(hom&&i!=bundle.front())continue;
        bool focused=active.contains(i)||(hom&&std::any_of(bundle.begin(),bundle.end(),[&](int id){return active.contains(id);}));
        bool dim=!active.empty()&&!focused;
        auto opacity=[&](C color){return dim?fade(color,(color>>24)/5):color;};
        auto markPath=[&](FreeCayley::Transfer mark,bool draw=true){
            if(pickCurve)hits->curve(i,mark);
            if(dim)mark.markAlpha=51;
            if(draw)marks.push_back(mark);
        };
        float lane=hom?0:float(std::find(bundle.begin(),bundle.end(),i)-bundle.begin())-(bundle.size()-1)*.5f;
        bool projection=symbolicProjection(w,f)||f.projection;
        bool adjacent=b.y>a.y&&b.y-a.y<dy*1.1f;
        bool arch=src==dst||std::abs(a.y-b.y)<a.half+b.half+36||(!whole&&!adjacent);
        float side=a.x<b.x?1.f:-1.f;
        float bend=(a.y+b.y<0?-1.f:1.f);
        float margin=c.height*.5f-std::abs(a.y+b.y)*.5f;
        float reserve=hom?50.f:30.f;
        if(margin<reserve+42) {bend=-bend;margin=c.height-margin;}
        if(src!=dst&&groups.contains({f.to,f.from}))bend=side;
        if(arch&&lane<0)bend=-bend;
        float lift=bend*std::min((hom?126.f:96.f)+std::abs(lane)*66,
                                  std::max(52.f,(margin-reserve)/.75f));
        float dir=arch?bend:b.y>a.y?1.f:-1.f;
        float x=(a.x+b.x)*.5f,y=(a.y+b.y)*.5f;
        if(arch)y+=lift*.75f+dir*hh;
        else x+=lane*56;
        C col=opacity(focused?gold:muted);
        bool cardOnly=view.plotMode==MapPlot::Plot&&std::any_of(graphCards.begin(),graphCards.end(),[&](auto& a){return a.pos.id==i;});
        if(flow.paths.empty()&&!cardOnly){
            float u=a.x+lane*45,v=b.x+lane*45;
            if(src==dst){u-=17;v+=17;}
            float p=a.y+dir*a.half,q=b.y+(arch?dir:-dir)*b.half;
            if(arch){
                float dx=src==dst?65.f:0;
                if(f.universalKind)c.dashedBezier({u,p},{u-dx,p+lift},{v+dx,q+lift},{v,q},col,1.5f);
                else c.dl->AddBezierCubic(c.at(u,p),c.at(u-dx,p+lift),c.at(v+dx,q+lift),c.at(v,q),col,1.5f*c.z);
                markPath({c.at(u,p),c.at(u-dx,p+lift),c.at(v+dx,q+lift),c.at(v,q),4*c.z,col});
            }else{
                if(f.universalKind)c.dashedBezier({u,p},{u,p},{v,q},{v,q},col,1.5f);
                else c.dl->AddLine(c.at(u,p),c.at(v,q),col,1.5f*c.z);
                markPath({c.at(u,p),c.at(u,p),c.at(v,q),c.at(v,q),4*c.z,col});
            }
        }
        for(int j=0;j<int(flow.paths.size());j++){
            auto path=flow.paths[j];
            Cell u{src,path.from},v{dst,path.to};
            int strength=lit.beams[{i,j}];
            if(active.empty()||focused){
                if(projection||path.color==gold)colors[u]=path.color;
                colors[v]=projection?path.color:mint;
            }
            auto av=cellValue(src,path.from),bv=cellValue(dst,path.to);
            std::vector<std::pair<int,bool>> pinned;
            if(av&&bv)for(auto& t:probes)if(auto it=t.arrows.find(i);it!=t.arrows.end())for(auto& l:it->second)
                if(ElementProbes::match(*av,l.from)&&ElementProbes::match(*bv,l.to)){pinned.push_back({t.pin.slot,l.numerical});break;}
            bool sparseMap=basisEndpoints(w.objects.at(f.from),w.objects.at(f.to));
            // Keep every path for hover traversal, but only draw generator
            // images by default for these large, multi-row bundles.
            if(sparseMap&&!strength&&pinned.empty()){
                if(path.from>=int(a.values.size()))continue;
                auto& input=a.values[path.from];
                if(w.objects.at(f.from).rank<0?input.empty()||input[0]!=1:std::count(input.begin(),input.end(),1)!=1)continue;
                if(path.color==gold&&path.to<int(b.coordinates.size())&&b.coordinates[path.to]!=0)continue;
            }
            if(cardOnly&&!strength&&pinned.empty())continue; // keep exact hover/probe traversal, omit the unselected beam bundle
            if((a.functionGraph||b.functionGraph)&&!strength&&pinned.empty()&&j%std::max(1,int((flow.paths.size()+9)/10)))continue;
            float width=std::min(a.pitch,b.pitch)*.27f/bundle.size();
            if((a.freeGraph&&!a.generatorPorts[path.from])||(b.freeGraph&&!b.generatorPorts[path.to]))width=std::min(2.5f,width);
            const ProductSlot* sourceCell=a.productStack&&a.product&&a.product->finite?
                a.productCell(path.from,a.product->projection(i)):nullptr;
            const ProductSlot* targetCell=b.productStack&&b.product&&b.product->finite?b.productCell(path.to):nullptr;
            // Keep every real tuple path for exact forward/inverse hover.
            // Draw the front-relative sample for ordinary, unhighlighted
            // beams; otherwise many paths would overpaint one factor cell.
            bool projectedFactor=sourceCell&&a.product->projection(i)>=0;
            if(!strength&&pinned.empty()&&
               ((sourceCell&&(projectedFactor?sourceCell->tuple!=path.from:!a.productSamples[path.from]))||
                (targetCell&&!b.productSamples[path.to])))continue;
            auto p=a.pos(path.from),q=b.pos(path.to);
            auto trim=[&](const Strip& row,int cell,auto& pos,float side,const ProductSlot* anchor){
                if(row.productStack){
                    if(anchor){pos={anchor->x,anchor->y+side*(anchor->hh+1),anchor->alpha};}
                    else pos.y+=side*(row.half+1);
                }else if(row.freeGraph){
                    pos.y+=side*(row.generatorPorts[cell]?(row.rollingBasis?hh:9.f)+1:4.f);
                }else if(!row.functionGraph&&!row.realAxis&&!row.realCoordinates&&!row.sampleWitnesses.contains(cell)){
                    pos.x+=lane*width*2;pos.y+=side*(hh+1.f);
                }
            };
            trim(a,path.from,p,dir,sourceCell);trim(b,path.to,q,arch?dir:-dir,targetCell);
            if(sourceCell||targetCell)width=std::min(width,strength?6.f:3.5f);
            if(sparseMap)width=std::min(width,strength?3.f:1.75f);
            if(a.functionGraph||b.functionGraph)width=std::min(width,.7f);
            if(a.realAxis||b.realAxis||a.realCoordinates||b.realCoordinates||a.sampleWitnesses.contains(path.from)||b.sampleWitnesses.contains(path.to))width=std::min(width,4.f);
            auto color=opacity(fade(strength?gold:path.color,int((strength?strength*98:index>=0?18:72)*p.alpha*q.alpha)));
            if(f.universalKind){
                float dx=arch&&src==dst?32.f:0;
                c.dashedBezier({p.x,p.y},{p.x-dx,p.y+(arch?lift:0)},{q.x+dx,q.y+(arch?lift:0)},{q.x,q.y},color,1.5f);
            }else if(arch){
                float dx=src==dst?32.f:0;
                c.dl->AddBezierCubic(c.at(p.x,p.y),c.at(p.x-dx,p.y+lift),c.at(q.x+dx,q.y+lift),c.at(q.x,q.y),
                    color,std::max(1.f,2*std::min(8.f,width)*c.z));
            }else c.beam(p.x,p.y,q.x,q.y,width,1,color);
            if((color>>24)>0&&(!f.universalKind||pickCurve)){
                float dx=src==dst?32.f:0;
                if(arch||f.universalKind)markPath({c.at(p.x,p.y),c.at(p.x-dx,p.y+(arch?lift:0)),c.at(q.x+dx,q.y+(arch?lift:0)),c.at(q.x,q.y),std::min(8.f,width)*c.z,color},!f.universalKind);
                else markPath(FreeCayley::transfer(c.at(p.x,p.y),c.at(q.x,q.y),width*c.z,color));
            }
            for(int z=0;z<int(pinned.size());z++){
                auto [slot,numerical]=pinned[z];C col=opacity(ElementProbes::faded(ElementProbes::color(slot),numerical));
                float offset=(z-(int(pinned.size())-1)*.5f)*3.f,dx=arch&&src==dst?32.f:0.f;
                if(arch)c.dl->AddBezierCubic(c.at(p.x+offset,p.y),c.at(p.x-dx+offset,p.y+lift),c.at(q.x+dx+offset,q.y+lift),c.at(q.x+offset,q.y),col,2.1f*c.z);
                else c.beam(p.x+offset,p.y,q.x+offset,q.y,1.1f,1,col);
            }
        }
        if(single&&!hom&&bundle.size()==1){
            x=52-c.width*.5f;
            static const char* types[]={"Grp","Set","Ring","Mod",""};
            c.text(x,y+21,types[int(f.type)],muted,13);
            if(flow.paths.empty()&&f.relation!=Relation::Inclusion){
                S term=f.rules.empty()?edge(i)+"(x)":f.rules.front();
                text(left+56,y,"x\\mapsto "+term,c.width*.4f,white,19);
            }
        }
        if(!cardOnly)labels.push_back({x,y,i,hom});
    }
    for(auto& mark:marks)mark.draw(c.dl);
    for(auto cell:imageCells)colors[cell]=mint;
    for(auto [x,y,i,hom]:labels){
        auto& f=w.arrows.at(i);
        if(hom){
            auto& ids=groups.at({f.from,f.to});
            float width=std::min(c.width*.72f,std::max(116.f,48.f*(ids.size()+1)));
            c.box(x,y,width/2,31,MathCanvasStyle::card,fade(blue,130));
            text(x,y-14,"\\mathrm{Hom}("+name(f.from)+","+name(f.to)+")",width-6,white,18);
            float pitch=(width-8)/(ids.size()+1);
            for(int j=0;j<int(ids.size());j++){
                float u=x+(j-ids.size()*.5f)*pitch;
                bool hot=c.hit(u,y+13,pitch/2,13);
                C col=hot||active.contains(ids[j])?gold:mint;
                c.box(u,y+13,pitch*.45f,12,fade(col,36),fade(col,120));
                text(u,y+13,edge(ids[j]),pitch*.85f,col,17);
                mapTarget(ids[j],u,y+13,pitch/2,13);
            }
            text(x+pitch*ids.size()*.5f,y+13,"\\cdots",pitch,muted,17);
        }else{
            C col=active.contains(i)?gold:muted;
            if(!single||x>0)c.box(x,y,24,11,MathCanvasStyle::shade(246),fade(col,62));
            text(x,y,edge(i),single?94.f:46.f,col,single?21.f:16.f);
            mapTarget(i,x,y,single?47.f:24.f,11);
        }
    }
    for(auto& [id,a]:strips){
        int real=key(id);
        C head=(selectedNodes.contains(real)||real==selected)?blue:white;
        if(hits&&view.boxing){
            float width=std::max({48.f,a.productWidth,a.graphWidth});
            if(!a.productStack&&!a.freeGraph)width=std::max(width,a.pitch*float(a.cells.size())/std::max(1,int(a.rows.size())));
            hits->boxes.push_back({real,a.x,a.y-22,width*.5f,a.half+22,false});
        }
        auto handle=[&](float x,float y,float width,float height=11.f){
            if(!c.hit(x,y,width/2,height))return;
            if(hits)hits->header=real;
            view.ribbonClaimed=true;
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
            if(ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture()){
                view.ribbonDrag=id?id:-real;
                view.ribbonOffset={c.mouse.x-a.x,c.mouse.y-a.y};
                if(whole)choose(real);
            }
        };
        if(hover==id){view.ribbonClaimed=true;if(hits)hits->node=real;}
        if(a.productStack){
            auto& spec=*a.product;
            float labelWidth=std::min(std::max(65.f,a.productWidth),MathNotation::label(nullptr,{},17,head,name(real))+14);
            float titleY=a.y-a.half-24;
            c.box(a.x,titleY,labelWidth/2,10,MathCanvasStyle::shade(247),fade(head,0));
            text(a.x,titleY,name(real),labelWidth,head,17);
            int selected=seed.first==id?seed.second:-1;
            // A tuple is highlighted by its precise component in every
            // factor, not a column of repeated copies of that factor.
            std::vector<std::map<int,int>> intensities(spec.count());
            std::vector<std::set<int>> images(spec.count());
            if(spec.finite){
                for(auto& [cell,strength]:lit.intensity)if(cell.first==id&&cell.second>=0&&cell.second<int(a.productComponents.size())){
                    auto& tuple=a.productComponents[cell.second];
                    for(int k=0;k<spec.count();++k)intensities[k][tuple[k]]=std::max(intensities[k][tuple[k]],strength);
                }
                for(auto cell:imageCells)if(cell.first==id&&cell.second>=0&&cell.second<int(a.productComponents.size())){
                    auto& tuple=a.productComponents[cell.second];
                    for(int k=0;k<spec.count();++k)images[k].insert(tuple[k]);
                }
            }
            // Reserve a shared label column outside the widest visible
            // factor. A lower drum of larger radius may extend behind
            // a smaller upper factor, but never covers its name.
            float leftmost=a.productCenter;
            for(const auto& row:a.productLayers){
                if(row.continuous)leftmost=std::min(leftmost,a.productCenter-a.productWidth*.5f);
                for(const auto& slot:row.slots)leftmost=std::min(leftmost,slot.x-slot.hw);
            }
            float labelX=leftmost-32.f;
            // Paint the lower drum first; cells of the upper drum
            // occlude it. Within each drum, back cells are painted first.
            for(auto layer=a.productLayers.rbegin();layer!=a.productLayers.rend();++layer){
                auto& row=*layer;
                text(labelX,row.y+row.depth,row.title,54,head,13);
                C base=spec.cyclic?tint(real):tint(spec.factors[row.factor]);
                if(!row.sampleCaption.empty())c.text(labelX,row.y+13,row.sampleCaption,muted,9);
                if(row.continuous){
                    float l=a.productCenter-a.productWidth*.5f,r=a.productCenter+a.productWidth*.5f;
                    auto& factor=w.objects.at(spec.factors[row.factor]);
                    if(factor.form==Form::Interval){
                        // The bounded interval is a horizontal segment,
                        // with its real endpoints (never an endless rail).
                        c.dl->AddLine(c.at(l,row.y),c.at(r,row.y),base,3*c.z);
                        if(factor.tex.starts_with("("))c.dl->AddCircle(c.at(l,row.y),4*c.z,base);
                        else c.dl->AddCircleFilled(c.at(l,row.y),4*c.z,base);
                        if(factor.tex.ends_with(")"))c.dl->AddCircle(c.at(r,row.y),4*c.z,base);
                        else c.dl->AddCircleFilled(c.at(r,row.y),4*c.z,base);
                        text(l,row.y+10,decimal(factor.lo),44,muted,11);
                        text(r,row.y+10,decimal(factor.hi),44,muted,11);
                    }else drawRealRibbon(c.dl,c.at(l,row.y),c.at(r,row.y),base,6*c.z);
                    for(int i=-2;i<=2;++i){
                        float x=a.productCenter+i*a.productWidth/6;
                        double value=factor.form==Form::Interval?factor.lo+(factor.hi-factor.lo)*(i+3)/6.:row.center+i;
                        c.dl->AddLine(c.at(x,row.y-4),c.at(x,row.y+4),base,1*c.z);
                        text(x,row.y+10,decimal(value),40,muted,11);
                    }
                    continue;
                }
                if(row.slots.empty()&&!row.horizontal)text(a.productCenter,row.y,"\\varnothing",45,muted,14);
                for(auto it=row.slots.begin();it!=row.slots.end();++it){
                    auto& slot=*it;
                    float x=slot.x,y=slot.y,opacity=slot.alpha;
                    bool omitted=slot.value<0&&!row.horizontal;
                    int strength=spec.finite&&!omitted?intensities[row.factor][slot.value]:0;
                    bool focus=spec.finite&&selected>=0&&selected<int(a.productComponents.size())&&
                        slot.value==a.productComponents[selected][row.factor];
                    bool image=spec.finite&&!omitted&&images[row.factor].contains(slot.value);
                    C col=strength?gold:image?mint:base;
                    // The rear ring is dimmer, not translucent through
                    // the front cell. Neutral backing also keeps math text
                    // readable when its morphism ribbon passes behind it.
                    c.dl->AddRectFilled(c.at(x-slot.hw,y-slot.hh),c.at(x+slot.hw,y+slot.hh),MathCanvasStyle::shade(row.horizontal?int(opacity*255):255),3*c.z);
                    // Center text in the exposed band. Never leave clipped
                    // fragments behind a nearer cell as the drum rotates.
                    auto caption=[&](const S& label,C color){
                        if(row.horizontal){text(x,y,label,slot.hw*1.88f,color,13);return;}
                        float top=y-slot.hh,bottom=y+slot.hh;
                        float halfText=std::min(slot.hw*.94f,MathNotation::label(nullptr,{},13,color,label)*.5f);
                        auto overlaps=[&](const ProductSlot& s){return std::abs(x-s.x)<s.hw+halfText+1;};
                        for(auto front=std::next(it);front!=row.slots.end();++front)
                            if(overlaps(*front))bottom=std::min(bottom,front->y-front->hh);
                        if(auto upper=std::next(layer);upper!=a.productLayers.rend())
                            for(auto& s:upper->slots)if(overlaps(s))top=std::max(top,s.y+s.hh);
                        if(bottom-top>=9.f)text(x,(top+bottom)*.5f,label,slot.hw*1.88f,color,std::min(13.f,bottom-top-2));
                    };
                    if(omitted){
                        c.box(x,y,slot.hw,slot.hh,fade(base,20),fade(base,70));
                        caption("\\cdots",fade(white,160));
                        continue;
                    }
                    c.box(x,y,slot.hw,slot.hh,fade(col,int(opacity*(strength?120:45))),fade(col,int(opacity*(strength?255:185))));
                    caption(slot.label,fade(white,int(255*opacity)));
                    if(focus)c.dl->AddRect(c.at(x-slot.hw-2,y-slot.hh-2),c.at(x+slot.hw+2,y+slot.hh+2),gold,4*c.z,0,1.8f*c.z);
                    if(spec.finite&&slot.value>=0){
                        // Preserve exact pinned tuple markers on each
                        // component, even if it is not the front-relative
                        // tuple obtained by clicking that component now.
                        int layers=0;
                        for(auto& tr:probes)if(auto it=tr.nodes.find(real);it!=tr.nodes.end()){
                            for(auto& h:it->second)if(h.value.coordinates.size()==1&&!h.value.scalar){
                                int element=h.value.coordinates.front();
                                if(element<0||element>=a.productTotal)continue;
                                auto tuple=productTuple(w,spec,element);
                                if(tuple[row.factor]==slot.value){
                                    ElementProbes::marker(c,x,y,std::min(slot.hh,slot.hw)+2,tr.pin.slot,h.numerical,layers++);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if(spec.finite&&a.productTotal){
                int value=selected>=0&&selected<int(a.values.size())?a.values[selected][0]:a.chosenTuple;
                if(value<0||value>=a.productTotal)value=a.productFirst;
                auto& group=w.objects.at(real);
                text(a.x,a.y+a.half+12,group.label(value),a.productWidth,selected>=0?gold:muted,14);
            }
            handle(a.x,titleY,labelWidth);
            continue;
        }
        if(a.freeGraph){
            float labelWidth=std::min(a.graphWidth,std::max(65.f,MathNotation::label(nullptr,{},18,head,name(real))+14));
            c.box(a.x,a.y-a.half-8,labelWidth/2,10,MathCanvasStyle::shade(247),fade(head,0));
            text(a.x,a.y-a.half-8,name(real),labelWidth,head,18);
            for(int i=0;i<int(a.cells.size());i++){
                auto p=a.pos(i);int strength=lit.intensity[{id,i}];
                C col=strength?gold:colors.contains({id,i})?colors.at({id,i}):tint(real);
                if(a.generatorPorts[i]){
                    float hw=a.rollingBasis?a.pitch*.47f:std::min(18.f,a.pitch*.43f);
                    float rh=a.rollingBasis?hh:9.f;
                    c.box(p.x,p.y,hw,rh,fade(col,int((strength?125:45)*p.alpha)),fade(col,int(185*p.alpha)));
                    text(p.x,p.y,a.cells[i],hw*1.8f,fade(white,int(255*p.alpha)),a.rollingBasis?16.f:13.f);
                }else if(strength||colors.contains({id,i})){
                    c.dl->AddCircle(c.at(p.x,p.y),std::max(3.f,4*c.z),fade(col,strength?255:170),12,1.6f);
                }
            }
            handle(a.x,a.y-a.half-8,labelWidth);
            continue;
        }
        if(a.functionGraph){
            handle(a.x,a.y-a.half+12,std::min(180.f,a.graphWidth));
            for(int i=0;i<int(a.positions.size());i++)if(lit.intensity[{id,i}]){
                auto p=a.positions[i];c.dl->AddCircle(c.at(p.x,p.y),4*c.z,gold,12,1.3f*c.z);
            }
            continue;
        }
        if(a.realAxis){
            ++view.realAxesDrawn;
            float labelWidth=std::min(std::max(65.f,a.axisRight-a.axisLeft),
                MathNotation::label(nullptr,{},18,head,name(real))+14);
            if(single){float x=a.x-left+52-c.width*.5f;text(x,a.y,name(real),90,head,21);handle(x,a.y,90);}
            else {text(a.x,a.y-23,name(real),labelWidth,head,18);handle(a.x,a.y-23,labelWidth);}
            C axisColor=tint(real);
            if(a.boundedAxis){
                c.dl->AddLine(c.at(a.axisLeft,a.y),c.at(a.axisRight,a.y),axisColor,3*c.z);
                for(bool right:{false,true}){
                    float x=right?a.axisRight:a.axisLeft;
                    bool open=a.axisHi==a.axisLo?(a.openLeft||a.openRight):(right?a.openRight:a.openLeft);
                    if(open){c.dl->AddCircleFilled(c.at(x,a.y),4*c.z,MathCanvasStyle::shade(255));c.dl->AddCircle(c.at(x,a.y),4*c.z,axisColor,14,1.5f*c.z);}
                    else c.dl->AddCircleFilled(c.at(x,a.y),3.7f*c.z,axisColor);
                }
            }else{
                drawRealRibbon(c.dl,c.at(a.axisLeft,a.y),c.at(a.axisRight,a.y),axisColor,6*c.z);
            }
            // Tick labels are graduated positions, not carrier elements.
            double step=(a.axisHi-a.axisLo)/4.;
            if(step>0){
                double magnitude=std::pow(10.,std::floor(std::log10(step)));
                double f=step/magnitude;step=(f<=1?1:f<=2?2:f<=5?5:10)*magnitude;
                if(a.pitch>50&&!a.boundedAxis)step=a.numericalStep;
                double start=std::ceil(a.axisLo/step)*step;
                float previous=-1e30f;
                for(int j=0;j<20;j++){
                    double u=start+j*step;if(u>a.axisHi+step*1e-8)break;float x=a.xAt(u);
                    if(a.boundedAxis&&(std::abs(x-a.axisLeft)<24||std::abs(x-a.axisRight)<24))continue;
                    if(!a.boundedAxis&&(std::abs(x-a.axisLeft)<12||std::abs(x-a.axisRight)<12))continue;
                    float alpha=a.boundedAxis?1.f:realRibbonOpacity(c.at(x,a.y).x,c.at(a.axisLeft,a.y).x,c.at(a.axisRight,a.y).x);
                    if(alpha<.03f)continue;
                    c.dl->AddLine(c.at(x,a.y-4),c.at(x,a.y+4),realRibbonColor(axisColor,alpha),1*c.z);
                    if(x-previous>35){text(x,a.y+15,decimal(u),55,realRibbonColor(head,alpha),13);previous=x;}
                }
            }
            if(a.boundedAxis){
                text(a.axisLeft,a.y+15,decimal(a.axisLo),62,head,13);
                if(a.axisHi!=a.axisLo)text(a.axisRight,a.y+15,decimal(a.axisHi),62,head,13);
            }
            for(auto [lo,hi]:a.axisHighlights)c.dl->AddLine(c.at(a.xAt(lo),a.y),c.at(a.xAt(hi),a.y),gold,4*c.z);
            if(a.excludeZero&&a.axisLo<=0&&a.axisHi>=0){
                float x=a.xAt(0);c.dl->AddCircleFilled(c.at(x,a.y),4.5f*c.z,MathCanvasStyle::shade(255));
                c.dl->AddCircle(c.at(x,a.y),4.5f*c.z,axisColor,14,1.5f*c.z);
            }
            bool shown=false;
            for(int i=0;i<int(a.samples.size());i++){
                int strength=lit.intensity[{id,i}];bool direct=id==hover&&i==index;
                if(!strength&&!a.sampleWitnesses.contains(i))continue;
                auto p=a.pos(i);C col=strength?gold:colors.contains({id,i})?colors.at({id,i}):axisColor;
                c.dl->AddCircleFilled(c.at(p.x,p.y),std::max(2.f,c.z*(strength?4.f:2.5f)),fade(col,strength?255:175),12);
                if(direct||strength&&!shown&&hover!=id){
                    shown=true;text(p.x,p.y-12,decimal(a.samples[i]),80,gold,14);
                }
            }
            continue;
        }
        if(a.cells.empty()){
            float width=std::max(48.f,MathNotation::label(nullptr,{},22,head,name(real))+18);
            c.box(a.x,a.y,width/2,17,MathCanvasStyle::card,fade(head,128));
            text(a.x,a.y,name(real),width,head,22);
            handle(a.x,a.y,width,17);
            continue;
        }
        if(a.groupPresentation){
            const auto& preview=*a.groupPresentation;
            float width=std::max(70.f,a.graphWidth-12);
            float titleWidth=std::min(width,MathNotation::label(nullptr,{},17,head,name(real))+14);
            text(a.x,a.y-hh-40,name(real),width,head,17);handle(a.x,a.y-hh-40,titleWidth);
            text(a.x,a.y-hh-17,preview.formula,width,muted,15);
            // The caption is informational, never another mathematical object
            // or an element that can be pinned.
            float size=12.f;auto measured=ImGui::GetFont()->CalcTextSizeA(size,FLT_MAX,0,preview.caption.c_str());
            c.text(a.x,a.y+hh+14,preview.caption,muted,size*std::min(1.f,width/std::max(measured.x,1.f)));
            if(a.symbolicPresentation()){
                static constexpr C factorColors[]={
                    IM_COL32(122,201,181,255),IM_COL32(184,158,225,255),IM_COL32(231,181,111,255),
                    IM_COL32(128,184,224,255),IM_COL32(225,150,178,255),IM_COL32(182,201,132,255)};
                for(int i=0;i<int(preview.samples.size());++i){
                    auto& sample=preview.samples[i];auto p=a.pos(i);
                    int strength=lit.intensity[{id,i}];
                    C col=strength?gold:colors.contains({id,i})?colors.at({id,i}):tint(real);
                    if(sample.label=="\\cdots"){
                        c.formula(p.x,p.y,sample.label,muted,18);continue;
                    }
                    float wordWidth=i<int(a.presentationWidths.size())?a.presentationWidths[i]:a.pitch;
                    c.box(p.x,p.y,wordWidth*.47f,hh,fade(col,strength?100:23),fade(col,strength?255:105));
                    if(sample.syllables.empty()){
                        text(p.x,p.y,sample.label,wordWidth*.85f,white,single?19.f:16.f);continue;
                    }
                    float cellW=wordWidth*.88f/sample.syllables.size();
                    for(int j=0;j<int(sample.syllables.size());++j){
                        auto& term=sample.syllables[j];C band=factorColors[term.factor%IM_ARRAYSIZE(factorColors)];
                        float x=p.x+(j-(sample.syllables.size()-1)*.5f)*cellW;
                        c.box(x,p.y,cellW*.47f,hh-3,fade(band,46),fade(band,strength?255:135));
                        // iota_i is shown as a colored factor tag; a small
                        // numeral beside the syllable also disambiguates it
                        // without relying on color alone.
                        text(x-2,p.y,term.label,cellW*.74f,white,single?18.f:15.f);
                        float right=x+cellW*.33f;
                        text(right,p.y+hh-7,std::to_string(term.factor+1),cellW*.25f,band,10);
                    }
                    // A quotient class is depicted with an overline; it is
                    // not a distinct normal word by construction.
                    if(preview.quotient)c.dl->AddLine(c.at(p.x-wordWidth*.42f,p.y-hh+1),c.at(p.x+wordWidth*.42f,p.y-hh+1),white,std::max(1.f,c.z));
                }
                continue;
            }
        }else if(single){float x=a.x-left+52-c.width*.5f;text(x,a.y,name(real),90,head,21);handle(x,a.y,90);}
        else{
            float labelWidth=std::min(std::max(a.pitch*a.cells.size(),60.f),MathNotation::label(nullptr,{},17,head,name(real))+14);
            c.box(a.x,a.y-a.half-34,labelWidth/2,11,MathCanvasStyle::shade(247),fade(head,0));
            text(a.x,a.y-a.half-34,name(real),labelWidth,head,17);handle(a.x,a.y-a.half-34,labelWidth);
        }
        for(auto [y,j]:a.rows){
            int blocks=w.objects.at(real).basisBlocks;
            S label=blocks==1?"e_{"+std::to_string(j)+"}":
                "e_{"+std::to_string((j-1)%blocks+1)+","+std::to_string((j-1)/blocks+1)+"}";
            if(a.product&&a.product->coordinate){
                int k=j-1;for(int factor:a.product->factors){
                    int rank=w.objects.at(factor).rank;
                    if(k<rank){label=name(factor)+(rank>1?"_{"+std::to_string(k+1)+"}":"");break;}k-=rank;
                }
            }
            text(a.x-3.5f*a.pitch,y,label,a.pitch,muted,15);
        }
        if(a.realCoordinates)for(auto [y,alpha]:a.axisRows){
            ++view.realAxesDrawn;
            float l=a.x-a.coordinateWidth*.5f+8,r=a.x+a.coordinateWidth*.5f-8;
            C col=fade(tint(real),int(220*alpha));
            drawRealRibbon(c.dl,c.at(l,y),c.at(r,y),col,6*c.z);
        }
        bool witnessLabel=false;
        for(int i=0;i<int(a.cells.size());++i){
            Cell cell{id,i};
            int strength=lit.intensity[cell];
            C col=strength?gold:colors.contains(cell)?colors.at(cell):tint(real);
            auto p=a.pos(i);
            if(a.sampleWitnesses.contains(i)){
                float radius=std::max(2.f,c.z*(strength?4.f:2.8f));
                c.dl->AddCircleFilled(c.at(p.x,p.y),radius,fade(col,strength?255:190),12);
                bool direct=id==hover&&i==index;
                if(direct||strength&&!witnessLabel&&hover!=id){
                    witnessLabel=true;
                    float labelWidth=std::max(44.f,MathNotation::label(nullptr,{},13,white,a.cells[i])+10);
                    c.box(p.x,p.y-13,labelWidth/2,8,MathCanvasStyle::shade(247),fade(col,160));
                    text(p.x,p.y-13,a.cells[i],labelWidth-8,white,13);
                }
                continue;
            }
            if(a.realCoordinates){
                float l=c.at(a.x-a.coordinateWidth*.5f+8,p.y).x,r=c.at(a.x+a.coordinateWidth*.5f-8,p.y).x;
                float alpha=p.alpha*realRibbonOpacity(c.at(p.x,p.y).x,l,r);
                if(alpha>.03f){
                    c.dl->AddLine(c.at(p.x,p.y-4),c.at(p.x,p.y+4),realRibbonColor(col,alpha));
                    text(p.x,p.y+14,a.cells[i],a.pitch*.9f,realRibbonColor(white,alpha),12);
                }
                if(strength)c.dl->AddCircleFilled(c.at(p.x,p.y),4*c.z,gold,12);
                continue;
            }
            bool inImage=imageCells.contains(cell);
            c.box(p.x,p.y,a.pitch*.47f,hh,fade(col,int((strength?80*strength:inImage?106:42)*p.alpha)),
                fade(col,int((strength?127*strength:190)*p.alpha)));
            if(inImage)c.dl->AddLine(c.at(p.x-a.pitch*.31f,p.y+hh-2),c.at(p.x+a.pitch*.31f,p.y+hh-2),fade(mint,int(250*p.alpha)),2*c.z);
            text(p.x,p.y,a.cells[i],a.pitch*.87f,fade(white,int(p.alpha*255)),single?18.f:15.f);
        }
    }
    if(dynamics&&s.arrows.contains(dynamics->arrow)&&AnalysisLab::supports(w,dynamics->arrow,dynamics->mode)){
        const auto& f=w.arrows.at(dynamics->arrow);
        for(auto& [id,row]:strips)AnalysisLab::drawAxis(c,*dynamics,row,key(id)==f.from&&(!loop||id!=0),key(id)==f.to&&(!loop||id==0));
    }
    for(auto& [id,a]:strips)if(!a.functionGraph&&!a.productStack){
        for(int i=0;i<int(a.cells.size())&&!a.realCoordinates;i++)if(auto v=cellValue(id,i)){
            auto pos=a.pos(i);if(pos.alpha<.12f)continue;
            ElementProbes::highlight(c,probes,key(id),*v,pos.x,pos.y,a.freeGraph&&!a.generatorPorts[i]?5.f:a.realAxis?6.f:std::min(hh,a.pitch*.45f)+2);
        }
        // Module ribbons show coordinates of a tuple; keep each coordinate
        // lit even if other coordinates differ from the displayed unit slice.
        if(a.realCoordinates){
            std::set<int> rowsDone;const auto& g=w.objects.at(key(id));
            for(int i=0;i<int(a.coordinates.size())&&i<int(a.values.size());i++){
                int k=a.coordinates[i];if(k<0||k>=int(a.values[i].size())||!rowsDone.insert(k).second)continue;
                auto origin=a.pos(i);double value=a.values[i][k];float left=a.x-a.coordinateWidth*.5f+8,right=a.x+a.coordinateWidth*.5f-8;
                for(auto& t:probes)if(auto it=t.nodes.find(key(id));it!=t.nodes.end())for(auto& h:it->second){
                    auto values=ElementProbes::components(h.value);if(k>=int(values.size())||!g.integerStep)continue;
                    float x=origin.x+float((values[k]-value)/g.integerStep)*a.pitch;
                    if(x>=left&&x<=right&&realRibbonOpacity(c.at(x,origin.y).x,c.at(left,origin.y).x,c.at(right,origin.y).x)>.12f){
                        ElementProbes::marker(c,x,origin.y,6+t.pin.slot*.8f,t.pin.slot,h.numerical);
                        text(x,origin.y-12,decimal(values[k]),70,ElementProbes::color(t.pin.slot),12);
                    }
                }
            }
        }else if(!a.coordinates.empty())for(int i=0;i<int(a.coordinates.size());i++)if(i<int(a.values.size())){
            int k=a.coordinates[i];if(k<0||k>=int(a.values[i].size()))continue;int layer=0;
            for(auto& t:probes)if(auto it=t.nodes.find(key(id));it!=t.nodes.end())for(auto& h:it->second)
                if(k<int(h.value.coordinates.size())&&h.value.coordinates[k]==a.values[i][k]){auto pos=a.pos(i);ElementProbes::marker(c,pos.x,pos.y,std::min(hh,a.pitch*.45f)+2,t.pin.slot,h.numerical,layer++);break;}
        }
    }
    for(auto& item:graphCards){
        auto id=item.pos.id;auto& b=item.pos.box;auto& f=w.arrows.at(id);
        auto& from=strips.at(f.from);auto& to=strips.at(loop?0:f.to);
        // Colored association lines are not extra morphisms; the actual
        // flow remains drawn between its original source/target strips.
        auto anchor=[&](float x,float y){
            float dx=x-b.x,dy=y-b.y;
            float t=1/std::max({std::abs(dx)/(b.w*.5f),std::abs(dy)/(b.h*.5f),1.f});
            return c.at(b.x+t*dx,b.y+t*dy);
        };
        c.dl->AddLine(c.at(from.x,from.y),anchor(from.x,from.y),fade(blue,95),1.2f*c.z);
        c.dl->AddLine(c.at(to.x,to.y),anchor(to.x,to.y),fade(mint,95),1.2f*c.z);
        MapPlot::draw(c,w,item.data,b,name(f.from),name(f.to),edge(id),active.contains(id));
        if(!item.data.spatial)AnalysisLab::drawOverlay(c,w,item.data,b,dynamics);
        ElementProbes::plot(c,w,item.data,b,probes,pin);
        mapTarget(id,b.x,b.y,b.w*.5f,b.h*.5f);
    }
}
}
