#pragma once
#include "Categorical.h"

// Index positions are distinct even when their images are the same object.
// Edges specify the actual workspace arrow (including identities/composites).
namespace FiniteDiagram {
using namespace Algebra;
using Categorical::Result;
using S=std::string;
constexpr int Limit=3,Colimit=4,Graph=5;
constexpr int LimitMediator=5,ColimitMediator=6;
struct Edge {int source,target,arrow;};
struct Diagram {Map objects;std::vector<Edge> edges;};
inline Map flatten(const Diagram& d){
    Map result;for(auto e:d.edges)result.insert(result.end(),{e.source,e.target,e.arrow});return result;
}
inline Diagram unpack(const Group& g){
    Diagram d{g.constructionFactors,{}};for(size_t i=0;i+2<g.constructionEdges.size();i+=3)
        d.edges.push_back({g.constructionEdges[i],g.constructionEdges[i+1],g.constructionEdges[i+2]});return d;
}
inline bool finiteMap(const Workspace& w,const Arrow& f){
    const auto& a=w.objects.at(f.from);const auto& b=w.objects.at(f.to);
    return (!f.image.empty()||f.emptyMap)&&validMap(a,b,f.image,f.type);
}
inline std::optional<Morph> category(const Workspace& w,const Diagram& d,std::optional<Morph> requested={}){
    if(d.objects.size()>32||d.edges.size()>512)return {};
    Map distinct;
    for(int id:d.objects){if(!w.objects.contains(id))return {};if(std::find(distinct.begin(),distinct.end(),id)==distinct.end())distinct.push_back(id);}
    Morph c;
    if(requested)c=*requested;
    else if(distinct.empty())return {};
    else if(distinct.size()==1){
        auto& g=w.objects.at(distinct.front());
        c=Categorical::generic(g)?Morph::Formal:g.set()?Morph::Function:g.ring()?Morph::Ring:g.module()?Morph::Module:Morph::Group;
    }else{
        auto common=Categorical::common(w,distinct);if(!common)return {};c=*common;
    }
    // Limits/colimits are known to exist in the implemented concrete algebraic
    // categories. An arbitrary abstract category need not have them.
    if(c==Morph::Formal||d.objects.empty()&&c==Morph::Module)return {};
    const Group* first=distinct.empty()?nullptr:&w.objects.at(distinct.front());
    for(int id:d.objects)if(!Categorical::supports(w.objects.at(id),c,first))return {};
    for(auto e:d.edges){
        if(e.source<0||e.target<0||e.source>=int(d.objects.size())||e.target>=int(d.objects.size())||!w.arrows.contains(e.arrow))return {};
        auto& f=w.arrows.at(e.arrow);
        if(f.from!=d.objects[e.source]||f.to!=d.objects[e.target])return {};
        if(!requested&&!Categorical::forgets(f.type,c)){
            if(Categorical::forgets(c,f.type))c=f.type;
            else if(f.type!=Morph::Formal&&(c==Morph::Ring||c==Morph::Module)&&(f.type==Morph::Ring||f.type==Morph::Module))c=Morph::Group;
            else return {};
        }
    }
    for(int id:d.objects)if(!Categorical::supports(w.objects.at(id),c,first))return {};
    for(auto e:d.edges)if(!Categorical::forgets(w.arrows.at(e.arrow).type,c))return {};
    return c;
}
inline Group carrier(int n,Morph c){
    Group g{Kind::Cyclic,std::max(1,n),1};g.emptySet=n==0;
    g.structure=c==Morph::Function?Structure::Set:c==Morph::Ring?Structure::Ring:c==Morph::Module?Structure::Module:Structure::Group;
    g.form=c==Morph::Function?Form::Set:c==Morph::Ring?Form::Ring:c==Morph::Module?Form::Module:Form::Group;
    if(n<=1)g.a=g.b=0;
    return g;
}
struct Material {Group object;std::vector<Map> legs;bool exact=false;};
inline std::vector<Map> tuples(const Workspace& w,const Diagram& d,int cap=4096){
    auto n=Categorical::sizes(w,d.objects);for(int a:n)if(!a)return {};
    int total=Categorical::productSize(n,65536);if(!total||uint64_t(total)*std::max<size_t>(1,d.edges.size())>4000000)throw std::length_error("Tuple budget");
    std::vector<Map> rows;
    for(int i=0;i<total;i++){
        auto t=Categorical::decodeTuple(i,n);bool ok=true;
        for(auto e:d.edges)if(w.arrows.at(e.arrow).image[t[e.source]]!=t[e.target]){ok=false;break;}
        if(ok){if(int(rows.size())>=cap)throw std::length_error("Carrier budget");rows.push_back(std::move(t));}
    }return rows;
}
inline S tupleLabel(const Workspace& w,const Map& objects,const Map& row){
    S result="(";for(size_t j=0;j<row.size();j++){if(j)result+=",";result+=w.objects.at(objects[j]).label(row[j]);}return result+")";
}
inline Material materialLimit(const Workspace& w,const Diagram& d,Morph c){
    auto rows=tuples(w,d,c==Morph::Function?4096:128);
    Material m{carrier(int(rows.size()),c),std::vector<Map>(d.objects.size()),true};
    auto& p=m.object;
    std::map<Map,int> index;
    for(size_t i=0;i<rows.size();i++){
        index[rows[i]]=int(i);p.labels.push_back(tupleLabel(w,d.objects,rows[i]));
        for(size_t j=0;j<d.objects.size();j++)m.legs[j].push_back(rows[i][j]);
    }
    if(c==Morph::Function)return m;
    if(rows.empty())throw std::logic_error("Algebraic limit lost identity");
    p.kind=Kind::Tabulated;
    auto op=[&](const Map& a,const Map& b,bool ring){
        Map r;for(size_t i=0;i<a.size();i++){
            auto& g=w.objects.at(d.objects[i]);r.push_back(ring?g.ringMul(a[i],b[i]):g.mul(a[i],b[i]));
        }return index.at(r);
    };
    for(auto& a:rows)for(auto& b:rows)p.products.push_back(op(a,b,false));
    Categorical::generatorsFor(p);
    if(c==Morph::Ring){
        Map unit;for(int id:d.objects)unit.push_back(w.objects.at(id).ringOne());p.ringUnit=index.at(unit);
        for(auto& a:rows)for(auto& b:rows)p.ringProducts.push_back(op(a,b,true));
    }
    if(c==Morph::Module){
        auto& g=w.objects.at(d.objects.front());p.scalars=g.scalars;p.action=g.action;p.base=g.base;
    }
    return m;
}
struct DSU{
    Map parent;
    explicit DSU(int n):parent(n){std::iota(parent.begin(),parent.end(),0);}
    int find(int x){while(parent[x]!=x){parent[x]=parent[parent[x]];x=parent[x];}return x;}
    void unite(int a,int b){a=find(a);b=find(b);if(a!=b)parent[std::max(a,b)]=std::min(a,b);}
};
inline Material materialSetColimit(const Workspace& w,const Diagram& d){
    Map offset{0};for(int id:d.objects)offset.push_back(offset.back()+w.objects.at(id).size());
    if(offset.back()>65536)throw std::length_error("Tagged union budget");
    DSU ds(offset.back());for(auto e:d.edges){
        auto& f=w.arrows.at(e.arrow);
        for(int x=0;x<int(f.image.size());x++)ds.unite(offset[e.source]+x,offset[e.target]+f.image[x]);
    }
    std::map<int,int> ids;std::vector<S> labels;
    Material m{carrier(0,Morph::Function),std::vector<Map>(d.objects.size()),true};
    for(size_t j=0;j<d.objects.size();j++)for(int x=offset[j];x<offset[j+1];x++){
        int r=ds.find(x);auto [at,inserted]=ids.emplace(r,int(ids.size()));
        if(inserted){if(ids.size()>4096)throw std::length_error("Quotient carrier budget");
            labels.push_back("["+std::to_string(j+1)+":"+w.objects.at(d.objects[j]).label(x-offset[j])+"]");}
        m.legs[j].push_back(at->second);
    }
    m.object=carrier(int(ids.size()),Morph::Function);m.object.labels=std::move(labels);return m;
}
inline Material materialModuleColimit(const Workspace& w,const Diagram& d){
    auto sizes=Categorical::sizes(w,d.objects);int n=Categorical::productSize(sizes,128);
    if(!n)throw std::length_error("Direct sum budget");
    auto sum=Categorical::cartesian(w,d.objects,Morph::Module,n);
    auto include=[&](int j,int x){Map t(sizes.size(),0);t[j]=x;return Categorical::encodeTuple(t,sizes);};
    Map differences{0};
    for(auto e:d.edges){auto& f=w.arrows.at(e.arrow);
        for(int x=0;x<int(f.image.size());x++){
            int y=include(e.target,f.image[x]);differences.push_back(sum.mul(include(e.source,x),sum.power(y,sum.order(y)-1)));
        }}
    auto normal=normalClosure(sum,differences);auto q=quotient(sum,normal);
    q.group.structure=Structure::Module;q.group.form=Form::Module;q.group.scalars=sum.scalars;q.group.action=sum.action;q.group.base=sum.base;
    Material m{std::move(q.group),std::vector<Map>(sizes.size()),true};
    for(size_t j=0;j<sizes.size();j++)for(int x=0;x<sizes[j];x++)m.legs[j].push_back(q.projection[include(int(j),x)]);
    return m;
}
inline std::optional<Material> material(const Workspace& w,const Diagram& d,Morph c,bool colimit){
    if(std::any_of(d.objects.begin(),d.objects.end(),[&](int id){return w.objects.at(id).abstract();}))return {};
    if(std::any_of(d.edges.begin(),d.edges.end(),[&](Edge e){return !finiteMap(w,w.arrows.at(e.arrow));}))return {};
    if(c==Morph::Module&&!d.objects.empty()){
        int action=w.objects.at(d.objects.front()).action;
        if(std::any_of(d.objects.begin(),d.objects.end(),[&](int id){return w.objects.at(id).action!=action;}))return {};
    }
    try{
        if(!colimit)return materialLimit(w,d,c);
        if(c==Morph::Function)return materialSetColimit(w,d);
        if(c==Morph::Module)return materialModuleColimit(w,d);
        if(c==Morph::Ring&&!d.objects.empty()&&std::all_of(d.objects.begin(),d.objects.end(),[&](int id){return Categorical::residue(w.objects.at(id));})){
            int n=0;for(int id:d.objects)n=std::gcd(n,w.objects.at(id).size());
            Material m{carrier(n,c),std::vector<Map>(d.objects.size()),true};
            for(size_t j=0;j<d.objects.size();j++)for(int x=0;x<w.objects.at(d.objects[j]).size();x++)m.legs[j].push_back(x%n);
            return m;
        }
        if(c==Morph::Group&&d.objects.empty())return Material{carrier(1,c),{},true};
    }catch(const std::length_error&){}
    return {};
}
inline Result build(Workspace& w,const Diagram& d,bool colimit,std::optional<Morph> requested={},std::vector<S> labels={},S caption={}){
    auto c=category(w,d,requested);if(!c)throw std::invalid_argument("No supported target category or inconsistent diagram");
    auto m=material(w,d,*c,colimit);Group g=m?m->object:carrier(1,*c);
    if(!m){
        g.kind=Kind::Abstract;g.form=*c==Morph::Function?Form::Set:*c==Morph::Ring?Form::Ring:*c==Morph::Module?Form::Module:Form::Group;
        if(*c==Morph::Module){auto& a=w.objects.at(d.objects.front());g.scalars=a.scalars;g.action=a.action;g.base=a.base;}
        // An unconstrained product of real-coordinate carriers is a genuine
        // real coordinate space; the ribbon renderer can show its axes.
        if(!colimit&&*c==Morph::Function&&d.edges.empty()&&!d.objects.empty()&&
           std::all_of(d.objects.begin(),d.objects.end(),[&](int id){auto& a=w.objects.at(id);return a.abstract()&&a.base=="R"&&a.rank>0&&a.form!=Form::Interval&&!a.freeWord;})){
            int rank=0;for(int id:d.objects)rank+=w.objects.at(id).rank;
            if(rank<=26){g.base="R";g.rank=rank;g.form=Form::Product;}
        }
    }
    if(caption.empty())caption=colimit?"\\mathrm{colim}\\,F":"\\lim F";
    g.tex=g.emptySet?"\\varnothing":caption;g.alias=S(colimit?"Colimit":"Limit")+" in "+Categorical::categoryName(*c)+(m?" (finite, exact)":" (symbolic)");
    g.constructionKind=colimit?Colimit:Limit;g.constructionCategory=int(*c);g.constructionFactors=d.objects;
    g.constructionEdges=flatten(d);g.constructionExact=bool(m);
    Workspace backup=w;
    try{
        int node=w.add(g);auto& p=w.objects.at(node);
        if(!d.objects.empty()){float x=0,y=0;for(int id:d.objects){x+=w.objects.at(id).x;y+=w.objects.at(id).y;}
            p.x=x/d.objects.size();p.y=std::clamp(y/d.objects.size()+(colimit?.32f:-.32f),.07f,.93f);}
        Result r{node,{},*c,bool(m)};
        for(size_t j=0;j<d.objects.size();j++){
            int a=colimit?d.objects[j]:node,b=colimit?node:d.objects[j];
            std::vector<Map> columns;
            if(!m&&p.form==Form::Product&&p.base=="R"){int before=0;for(size_t i=0;i<j;i++)before+=w.objects.at(d.objects[i]).rank;
                int dim=w.objects.at(b).rank;for(int i=0;i<p.rank;i++){Map v(dim,0);if(i>=before&&i<before+dim)v[i-before]=1;columns.push_back(std::move(v));}}
            int k=m?w.link(a,b,m->legs[j],false,*c):w.byRule(a,b,*c,std::move(columns), {colimit?"x\\mapsto [j,x]":"(x_i)\\mapsto x_j"});
            // General cone legs need not be epi or mono.
            r.arrows.push_back(k);
        }
        p.constructionArrows=r.arrows;return r;
    }catch(...){w=std::move(backup);throw;}
}
inline Result buildLimit(Workspace& w,const Diagram& d,std::optional<Morph> c={},std::vector<S> labels={}){
    return build(w,d,false,c,std::move(labels));
}
inline Result buildColimit(Workspace& w,const Diagram& d,std::optional<Morph> c={},std::vector<S> labels={}){
    return build(w,d,true,c,std::move(labels));
}
inline bool validDiagramConstruction(const Workspace& w,int id){
    auto& g=w.objects.at(id);if(g.constructionKind!=Limit&&g.constructionKind!=Colimit)return false;
    if(g.constructionEdges.size()%3||g.graphOf||g.constructionArrows.size()!=g.constructionFactors.size())return false;
    auto d=unpack(g);auto c=category(w,d,Morph(g.constructionCategory));if(!c)return false;
    if(std::any_of(d.objects.begin(),d.objects.end(),[&](int factor){return factor>=id;}))return false;
    bool colimit=g.constructionKind==Colimit;
    if(!Categorical::supports(g,*c,d.objects.empty()?nullptr:&w.objects.at(d.objects.front())))return false;
    if((*c==Morph::Function&&!g.set())||(*c==Morph::Group&&(g.ring()||g.module()||g.set())))return false;
    auto m=material(w,d,*c,colimit);if(bool(m)!=g.constructionExact)return false;
    if(m){
        auto& p=m->object;
        if(g.size()!=p.size()||g.emptySet!=p.emptySet||g.kind!=p.kind||g.products!=p.products||
           g.ringProducts!=p.ringProducts||g.ringUnit!=p.ringUnit||g.scalars!=p.scalars||g.action!=p.action||
           g.structure!=p.structure)return false;
    }else if(!g.abstract())return false;
    std::set<int> seen;
    for(size_t j=0;j<d.objects.size();j++){
        int k=g.constructionArrows[j];if(!seen.insert(k).second||!w.arrows.contains(k))return false;
        auto& f=w.arrows.at(k);if(f.from!=(colimit?d.objects[j]:id)||f.to!=(colimit?id:d.objects[j])||f.type!=*c)return false;
        if(m&&(!finiteMap(w,f)||f.image!=m->legs[j]))return false;
        if(!m&&(!f.image.empty()||f.emptyMap||f.path.empty()))return false;
    }
    return true;
}
struct Pattern {Diagram diagram;bool colimit;S label,tex;};
inline std::vector<Pattern> patterns(const Workspace& w,const Map& ids){
    std::vector<Pattern> out;if(ids.size()!=2||ids[0]==ids[1]||!w.arrows.contains(ids[0])||!w.arrows.contains(ids[1]))return out;
    auto& a=w.arrows.at(ids[0]);auto& b=w.arrows.at(ids[1]);
    auto maybe=[&](Pattern p){if(category(w,p.diagram))out.push_back(std::move(p));};
    if(a.from==b.from&&a.to==b.to){
        Diagram d{{a.from,a.to},{{0,1,ids[0]},{0,1,ids[1]}}};
        maybe({d,false,"Create equalizer","\\mathrm{Eq}(f,g)"});
        maybe({d,true,"Create coequalizer","\\mathrm{Coeq}(f,g)"});
    }else{
        if(a.to==b.to)maybe({{{a.from,b.from,a.to},{{0,2,ids[0]},{1,2,ids[1]}}},false,"Create pullback","X\\times_Z Y"});
        if(a.from==b.from)maybe({{{a.from,a.to,b.to},{{0,1,ids[0]},{0,2,ids[1]}}},true,"Create pushout","X\\sqcup_Z Y"});
    }
    return out;
}
struct Mediator {
    int kind=0,object=0,from=0,to=0;Morph category=Morph::Function;
    Map legs,image;bool exact=false;
};
inline std::optional<Mediator> universalIndexed(const Workspace& w,int object,const Map& legs,int vertex){
    if(!w.objects.contains(object)||!validDiagramConstruction(w,object)||!vertex||!w.objects.contains(vertex))return {};
    auto& p=w.objects.at(object);auto d=unpack(p);bool colimit=p.constructionKind==Colimit;
    auto c=Morph(p.constructionCategory);
    if(legs.size()!=d.objects.size()||!Categorical::supports(w.objects.at(vertex),c,&p))return {};
    for(size_t j=0;j<legs.size();j++)if(legs[j]){
        if(!w.arrows.contains(legs[j]))return {};
        auto& f=w.arrows.at(legs[j]);if(f.from!=(colimit?d.objects[j]:vertex)||f.to!=(colimit?vertex:d.objects[j])||!Categorical::forgets(f.type,c))return {};
    }
    if(vertex==object)return {}; // canonical cone itself already has the identity
    Mediator out{colimit?ColimitMediator:LimitMediator,object,colimit?object:vertex,colimit?vertex:object,c,legs};
    bool exact=p.constructionExact&&!w.objects.at(vertex).abstract();
    for(int k:legs)if(k){
        auto& f=w.arrows.at(k);
        if(!finiteMap(w,f))exact=false;
        else if(!validMap(w.objects.at(f.from),w.objects.at(f.to),f.image,c))return {};
    }
    if(exact){
        auto& v=w.objects.at(vertex);
        if(!colimit){
            for(int x=0;x<v.size();x++){
                int found=-1;
                for(int y=0;y<p.size();y++){
                    bool ok=true;
                    for(size_t j=0;j<legs.size();j++)if(legs[j]&&w.arrows.at(p.constructionArrows[j]).image[y]!=w.arrows.at(legs[j]).image[x]){ok=false;break;}
                    if(ok){if(found>=0)return {};found=y;}
                }
                if(found<0)return {};out.image.push_back(found);
            }
            // Partial cone legs must determine all compatible tuples, not just
            // accidentally determine the particular values supplied today.
            std::set<Map> projections;
            for(int y=0;y<p.size();y++){
                Map v;for(size_t j=0;j<legs.size();j++)if(legs[j])v.push_back(w.arrows.at(p.constructionArrows[j]).image[y]);
                if(!projections.insert(v).second)return {};
            }
        }else{
            out.image.assign(p.size(),-1);
            // The chosen injections must jointly generate the colimit. For
            // Set each class needs a witness; for modules use additive closure
            // of the chosen image, then the homomorphism extension.
            if(c==Morph::Function||c==Morph::Ring){
                for(size_t j=0;j<legs.size();j++)if(legs[j]){
                    auto& i=w.arrows.at(p.constructionArrows[j]);auto& f=w.arrows.at(legs[j]);
                    for(size_t x=0;x<i.image.size();x++){
                        int& value=out.image[i.image[x]];if(value>=0&&value!=f.image[x])return {};value=f.image[x];
                    }
                }
                if(std::find(out.image.begin(),out.image.end(),-1)!=out.image.end())return {};
            }else{
                Map gens,images;
                for(size_t j=0;j<legs.size();j++)if(legs[j]){
                    auto& i=w.arrows.at(p.constructionArrows[j]);auto& f=w.arrows.at(legs[j]);
                    for(size_t x=0;x<i.image.size();x++){gens.push_back(i.image[x]);images.push_back(f.image[x]);}
                }
                out.image=extend(p,v,gens,images);
                if(int(out.image.size())!=p.size())return {};
            }
        }
        if(!validMap(w.objects.at(out.from),w.objects.at(out.to),out.image,c))return {};
        out.exact=true;
    }else{
        // In the symbolic case require a full family (or a family determining
        // all other legs by forward/backward transport in the index graph).
        std::set<int> covered;for(size_t j=0;j<legs.size();j++)if(legs[j])covered.insert(int(j));
        for(size_t round=0;round<legs.size();round++)for(auto e:d.edges)
            if(covered.contains(colimit?e.target:e.source))covered.insert(colimit?e.source:e.target);
        if(covered.size()!=legs.size())return {};
        // Concrete, fully supplied legs can already contradict a square even
        // when the resulting object exceeded its materialization budget.
        for(auto e:d.edges)if(legs[e.source]&&legs[e.target]){
            auto& f=w.arrows.at(e.arrow);auto& a=w.arrows.at(legs[e.source]);auto& b=w.arrows.at(legs[e.target]);
            if(finiteMap(w,f)&&finiteMap(w,a)&&finiteMap(w,b)){
                if(colimit){for(size_t x=0;x<f.image.size();x++)if(b.image[f.image[x]]!=a.image[x])return {};}
                else for(size_t x=0;x<a.image.size();x++)if(f.image[a.image[x]]!=b.image[x])return {};
            }
        }
    }
    return out;
}
inline std::optional<Mediator> universal(const Workspace& w,int object,const Map& selected,int emptyVertex=0){
    if(!w.objects.contains(object)||!validDiagramConstruction(w,object))return {};
    auto& p=w.objects.at(object);auto d=unpack(p);bool colimit=p.constructionKind==Colimit;
    auto c=Morph(p.constructionCategory);int vertex=emptyVertex;Map legs(d.objects.size(),0);
    // If duplicate image objects make the index assignment ambiguous, decline
    // rather than choosing an arbitrary order. A common leg can serve repeated
    // positions when it is the only chosen map with that endpoint.
    std::set<int> used;
    for(size_t j=0;j<d.objects.size();j++)for(int k:selected){
        if(!w.arrows.contains(k))return {};
        auto& f=w.arrows.at(k);if((colimit?f.from:f.to)!=d.objects[j])continue;
        if(!Categorical::forgets(f.type,c)||legs[j])return {};
        int v=colimit?f.to:f.from;if(vertex&&v!=vertex)return {};vertex=v;legs[j]=k;used.insert(k);
    }
    if(used.size()!=std::set<int>(selected.begin(),selected.end()).size())return {};
    return universalIndexed(w,object,legs,vertex);
}
inline std::vector<Mediator> mediations(const Workspace& w,const Map& selected){
    std::vector<Mediator> out;
    for(auto& [id,p]:w.objects)if(p.constructionKind==Limit||p.constructionKind==Colimit)
        if(auto m=universal(w,id,selected))out.push_back(*m);
    return out;
}
inline int addMediator(Workspace& w,const Mediator& m){
    for(auto& [id,f]:w.arrows)if(f.universalKind==m.kind&&f.universalObject==m.object&&f.universalLegs==m.legs&&f.from==m.from&&f.to==m.to)return id;
    int k;
    if(m.exact)k=w.link(m.from,m.to,m.image,false,m.category);
    else{
        std::vector<S> rules;
        for(size_t j=0;j<m.legs.size();j++)if(m.legs[j])rules.push_back(
            (m.kind==LimitMediator?"p_{"+std::to_string(j+1)+"}\\circ u":"u\\circ i_{"+std::to_string(j+1)+"}")+"=f_{"+std::to_string(m.legs[j])+"}");
        k=w.byRule(m.from,m.to,m.category,{},std::move(rules));
    }
    auto& f=w.arrows.at(k);f.universalKind=m.kind;f.universalObject=m.object;f.universalLegs=m.legs;return k;
}
inline bool validMediator(const Workspace& w,int id){
    auto& f=w.arrows.at(id);if(f.universalKind!=LimitMediator&&f.universalKind!=ColimitMediator)return false;
    Map selected;for(int k:f.universalLegs)if(k&&std::find(selected.begin(),selected.end(),k)==selected.end())selected.push_back(k);
    auto m=universalIndexed(w,f.universalObject,f.universalLegs,f.universalKind==LimitMediator?f.from:f.to);
    return m&&m->kind==f.universalKind&&m->from==f.from&&m->to==f.to&&m->category==f.type&&m->legs==f.universalLegs&&m->image==f.image&&
        (m->exact==finiteMap(w,f));
}
struct GraphResult {int object=0,product=0,first=0,second=0,inclusion=0;bool exact=false;};
inline GraphResult graph(Workspace& w,int arrow,S name="f",S source="X",S target="Y"){
    if(!w.arrows.contains(arrow)||w.arrows.at(arrow).type==Morph::Formal)throw std::invalid_argument("A function or typed morphism is required");
    auto f=w.arrows.at(arrow);bool exact=finiteMap(w,f);
    Workspace backup=w;
    try{
        auto product=build(w,{{f.from,f.to},{}},false,Morph::Function,{},source+"\\times "+target);
        Group g=carrier(exact?w.objects.at(f.from).size():1,Morph::Function);
        g.form=Form::Set;
        if(exact){for(int x=0;x<w.objects.at(f.from).size();x++)g.labels.push_back("("+w.objects.at(f.from).label(x)+","+w.objects.at(f.to).label(f.image[x])+")");}
        else g.kind=Kind::Abstract;
        g.tex="\\Gamma_{"+name+"}";g.alias=exact?"Graph of a function (finite pairs)":"Graph of a function (parameterized subset)";
        g.constructionKind=Graph;g.constructionCategory=int(Morph::Function);g.constructionExact=exact;
        g.constructionFactors={f.from,f.to,product.object};g.graphOf=arrow;
        int node=w.add(g);
        Map first;if(exact){first.resize(g.size());std::iota(first.begin(),first.end(),0);}
        int p=exact?w.link(node,f.from,first,false,Morph::Function):w.byRule(node,f.from,Morph::Function,{},{"(x,f(x))\\mapsto x"});
        int q=exact?w.link(node,f.to,f.image,false,Morph::Function):w.byRule(node,f.to,Morph::Function,{},{"(x,f(x))\\mapsto f(x)"});
        int i;
        if(exact&&product.exact){Map image;auto sizes=Categorical::sizes(w,{f.from,f.to});for(int x=0;x<g.size();x++)image.push_back(Categorical::encodeTuple({x,f.image[x]},sizes));i=w.link(node,product.object,image,false,Morph::Function);}
        else i=w.byRule(node,product.object,Morph::Function,{},{"(x,f(x))\\mapsto (x,f(x))"});
        w.arrows.at(i).relation=Relation::Inclusion;
        auto& result=w.objects.at(node);result.constructionArrows={p,q,i};
        result.x=std::clamp(w.objects.at(product.object).x+.25f,.07f,.93f);result.y=w.objects.at(product.object).y;
        return {node,product.object,p,q,i,exact};
    }catch(...){w=std::move(backup);throw;}
}
inline bool validGraph(const Workspace& w,int id){
    auto& g=w.objects.at(id);
    if(g.constructionKind!=Graph||g.constructionFactors.size()!=3||g.constructionArrows.size()!=3||!g.set()||
       g.constructionCategory!=int(Morph::Function)||!g.constructionEdges.empty()||!w.arrows.contains(g.graphOf))return false;
    auto& f=w.arrows.at(g.graphOf);int product=g.constructionFactors[2];
    if(f.type==Morph::Formal||std::any_of(g.constructionFactors.begin(),g.constructionFactors.end(),[&](int factor){return factor>=id;})||
       std::any_of(g.constructionArrows.begin(),g.constructionArrows.end(),[&](int k){return k<=g.graphOf;})||g.constructionFactors[0]!=f.from||g.constructionFactors[1]!=f.to||!w.objects.contains(product)||
       !validDiagramConstruction(w,product))return false;
    auto& p=w.objects.at(product);if(p.constructionKind!=Limit||p.constructionCategory!=int(Morph::Function)||
        p.constructionFactors!=Map({f.from,f.to})||!p.constructionEdges.empty())return false;
    bool exact=finiteMap(w,f);
    if(g.constructionExact!=exact||g.abstract()==exact||exact&&g.size()!=w.objects.at(f.from).size())return false;
    for(size_t j=0;j<3;j++){
        int k=g.constructionArrows[j];if(!w.arrows.contains(k))return false;auto& a=w.arrows.at(k);
        if(a.from!=id||a.to!=g.constructionFactors[j]||a.type!=Morph::Function)return false;
        if(exact&&(j<2||p.constructionExact)){
            if(!finiteMap(w,a))return false;
            Map expected;
            for(int x=0;x<g.size();x++)expected.push_back(j==0?x:j==1?f.image[x]:Categorical::encodeTuple({x,f.image[x]},Categorical::sizes(w,{f.from,f.to})));
            if(a.image!=expected)return false;
        }else if(!a.image.empty()||a.emptyMap||a.path.empty())return false;
    }
    return w.arrows.at(g.constructionArrows[2]).relation==Relation::Inclusion;
}
inline std::optional<std::pair<double,double>> graphPoint(const Workspace& w,int object,double x){
    if(!w.objects.contains(object))return {};auto& g=w.objects.at(object);
    if(!g.graphOf||!w.arrows.contains(g.graphOf))return {};
    auto& f=w.arrows.at(g.graphOf);auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
    if(!a.abstract()){
        if(std::floor(x)!=x||x<0||x>=a.size())return {};
        if(auto y=w.evaluate(g.graphOf,{int(x)});y&&y->size()==1)return std::pair{x,double(y->front())};
        return {};
    }
    auto domain=[](const Group& g,double t){
        if(!std::isfinite(t))return false;
        if(!g.abstract())return t>=0&&t<g.size()&&std::floor(t)==t;
        if(g.form==Form::Interval)return t>=g.lo&&t<=g.hi;
        if(g.base=="N")return t>=0&&std::floor(t)==t;
        if(g.base=="Z")return std::floor(t)==t;
        if(g.tex=="\\mathbb{R}^{*}"||g.tex=="\\mathbb{R}^*")return t!=0;
        return true;
    };
    if(w.realMap(g.graphOf)&&domain(a,x))if(auto y=w.evaluateReal(g.graphOf,x);y&&domain(b,*y))return std::pair{x,*y};
    return {};
}
}
