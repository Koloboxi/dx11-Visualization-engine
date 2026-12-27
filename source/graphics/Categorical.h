#pragma once
#include "Algebra.h"

// Products/coproducts and their universal maps are model operations, not
// patterns inferred from the user's LaTeX captions.
namespace Categorical {
using namespace Algebra;
using S=std::string;
constexpr int Product=1,Coproduct=2,QuotientFactor=3,InclusionFactor=4;
inline bool generic(const Group& g){
    return g.form==Form::Category||(g.abstract()&&g.form==Form::Auto&&g.structure==Structure::Group&&
           !g.rank&&!g.freeWord&&!g.symbolicFree&&g.alias.empty()&&g.base.empty());
}
inline bool sameScalars(const Group& a,const Group& b){
    if(!a.module()||!b.module())return false;
    if(a.scalars>0&&b.scalars>0)return a.scalars==b.scalars&&bool(a.action)==bool(b.action)&&
        (a.base.empty()||b.base.empty()||a.base==b.base);
    return a.abstract()&&b.abstract()&&!a.base.empty()&&a.base==b.base&&a.scalars==b.scalars&&bool(a.action)==bool(b.action);
}
inline std::optional<Morph> common(const Workspace& w,const Map& ids){
    if(ids.size()<2||ids.size()>32)return {};
    std::set<int> seen;for(int id:ids)if(!w.objects.contains(id)||!seen.insert(id).second)return {};
    auto test=[&](auto fn){return std::all_of(ids.begin(),ids.end(),[&](int i){return fn(w.objects.at(i));});};
    bool anyGeneric=std::any_of(ids.begin(),ids.end(),[&](int i){return generic(w.objects.at(i));});
    if(anyGeneric)return test(generic)?std::optional<Morph>(Morph::Formal):std::nullopt;
    if(std::any_of(ids.begin(),ids.end(),[&](int i){return w.objects.at(i).set();}))return Morph::Function;
    if(test([](auto& g){return g.ring();}))return Morph::Ring;
    auto& first=w.objects.at(ids.front());
    if(first.module()&&test([&](auto& g){return sameScalars(first,g);}))return Morph::Module;
    return Morph::Group; // forget richer operations; rings/modules use their additive group
}
inline const char* categoryName(Morph c){
    switch(c){case Morph::Function:return "Set";case Morph::Group:return "Grp";
        case Morph::Ring:return "Ring (unital)";case Morph::Module:return "Mod";default:return "abstract category";}
}
inline bool supports(const Group& g,Morph c,const Group* module=nullptr){
    if(c==Morph::Formal)return generic(g);
    if(generic(g))return false;
    if(c==Morph::Function)return true;
    if(c==Morph::Group)return !g.set();
    if(c==Morph::Ring)return g.ring();
    return module&&sameScalars(g,*module);
}
inline bool forgets(Morph from,Morph to){
    if(from==to)return true;
    if(to==Morph::Function)return from!=Morph::Formal;
    return to==Morph::Group&&(from==Morph::Ring||from==Morph::Module);
}
inline bool residue(const Group& g){return g.ring()&&!g.abstract()&&g.kind==Kind::Cyclic&&g.m==1&&g.ringProducts.empty();}
inline Map sizes(const Workspace& w,const Map& factors){Map n;for(int k:factors)n.push_back(w.objects.at(k).size());return n;}
inline int productSize(const Map& n,int cap=128){
    int total=1;for(int v:n){if(v<1||total>cap/v)return 0;total*=v;}return total;
}
inline Map decodeTuple(int value,const Map& n){Map a;for(int size:n){a.push_back(value%size);value/=size;}return a;}
inline int encodeTuple(const Map& a,const Map& n){int value=0,m=1;for(size_t i=0;i<n.size();i++){value+=m*a.at(i);m*=n[i];}return value;}
inline Map finiteLeg(const Workspace& w,const Group& result,size_t index){
    auto n=sizes(w,result.constructionFactors);auto cat=Morph(result.constructionCategory);Map out;
    if(result.constructionKind==Product){
        for(int x=0;x<result.size();x++)out.push_back(decodeTuple(x,n)[index]);
    }else if(cat==Morph::Function){
        int offset=std::accumulate(n.begin(),n.begin()+index,0);for(int x=0;x<n[index];x++)out.push_back(offset+x);
    }else if(cat==Morph::Ring){
        for(int x=0;x<n[index];x++)out.push_back(x%result.size());
    }else if(cat==Morph::Module){
        Map v(n.size(),0);for(int x=0;x<n[index];x++){v[index]=x;out.push_back(encodeTuple(v,n));}
    }
    return out;
}
inline void generatorsFor(Group& g){
    if(g.set())return;
    std::set<int> have{0};
    for(int a=1;a<g.size();a++)if(!have.contains(a)){
        g.generators.push_back(a);Map queue{0};have={0};
        for(size_t i=0;i<queue.size();i++)for(int b:g.generators){
            int x=g.mul(queue[i],b);if(have.insert(x).second)queue.push_back(x);
        }
    }
}
inline Group cartesian(const Workspace& w,const Map& factors,Morph cat,int total){
    auto n=sizes(w,factors);Group out{cat==Morph::Function?Kind::Cyclic:Kind::Tabulated,std::max(1,total),1};
    out.emptySet=total==0;
    out.structure=cat==Morph::Function?Structure::Set:cat==Morph::Ring?Structure::Ring:cat==Morph::Module?Structure::Module:Structure::Group;
    std::vector<Map> tuples;
    for(int x=0;x<total;x++){
        auto a=decodeTuple(x,n);S label="(";
        for(size_t j=0;j<a.size();j++){if(j)label+=",";label+=w.objects.at(factors[j]).label(a[j]);}
        out.labels.push_back(label+")");tuples.push_back(std::move(a));
    }
    if(cat!=Morph::Function){
        for(int x=0;x<total;x++)for(int y=0;y<total;y++){
            Map a=n;for(size_t j=0;j<n.size();j++)a[j]=w.objects.at(factors[j]).mul(tuples[x][j],tuples[y][j]);
            out.products.push_back(encodeTuple(a,n));
        }
        generatorsFor(out);
    }
    if(cat==Morph::Ring){
        Map unit;for(int i:factors)unit.push_back(w.objects.at(i).ringOne());
        out.ringUnit=encodeTuple(unit,n);
        for(int x=0;x<total;x++)for(int y=0;y<total;y++){
            Map a=n;for(size_t j=0;j<n.size();j++)a[j]=w.objects.at(factors[j]).ringMul(tuples[x][j],tuples[y][j]);
            out.ringProducts.push_back(encodeTuple(a,n));
        }
    }
    if(cat==Morph::Module){
        auto& first=w.objects.at(factors.front());out.scalars=first.scalars;out.action=first.action;out.base=first.base;
    }
    return out;
}
inline int countableBlocks(const Workspace& w,const Map& factors){
    int total=0;
    for(int id:factors){
        auto& g=w.objects.at(id);
        if(g.rank>=0||!basisEndpoints(g,g))return 0;
        total+=g.basisBlocks;
        if(total>256)return 0;
    }
    return total;
}
inline BasisRule basisLeg(const Workspace& w,const Group& p,size_t j){
    int offset=0;
    for(size_t k=0;k<j;k++)offset+=w.objects.at(p.constructionFactors[k]).basisBlocks;
    BasisRule rule;
    for(int i=1;i<=w.objects.at(p.constructionFactors[j]).basisBlocks;i++){
        rule.push_back(p.constructionKind==Product?BasisTerm{i+offset,i}:BasisTerm{i,i+offset});
    }
    return rule;
}
inline std::vector<Map> coordinateLeg(const Workspace& w,const Group& result,size_t index){
    int offset=0;for(size_t j=0;j<index;j++)offset+=w.objects.at(result.constructionFactors[j]).rank;
    auto& factor=w.objects.at(result.constructionFactors[index]);std::vector<Map> columns;
    if(result.constructionKind==Product){
        for(int i=0;i<result.rank;i++){Map v(factor.rank,0);if(i>=offset&&i<offset+factor.rank)v[i-offset]=1;columns.push_back(std::move(v));}
    }else{
        for(int i=0;i<factor.rank;i++){Map v(result.rank,0);v[offset+i]=1;columns.push_back(std::move(v));}
    }
    return columns;
}
struct Result {int object=0;Map arrows;Morph category=Morph::Formal;bool exact=false;};
inline Result construct(Workspace& w,Map factors,int construction,std::vector<S> names={}){
    auto cat=common(w,factors);if(!cat||!(construction==Product||construction==Coproduct))throw std::invalid_argument("No common category");
    bool cop=construction==Coproduct;
    auto all=[&](auto fn){return std::all_of(factors.begin(),factors.end(),[&](int i){return fn(w.objects.at(i));});};
    auto n=sizes(w,factors);int total=productSize(n);bool finite=all([](auto& g){return !g.abstract();});
    bool sameAction=*cat!=Morph::Module||all([&](auto& g){return g.action==w.objects.at(factors.front()).action;});
    bool exact=false,coordinate=false;
    Group out{Kind::Abstract,1,1};
    if(finite&&(total||*cat==Morph::Function&&std::find(n.begin(),n.end(),0)!=n.end())&&sameAction&&(!cop||*cat==Morph::Module)){
        out=cartesian(w,factors,*cat,total);exact=true;
    }else if(finite&&cop&&*cat==Morph::Function){
        int count=std::accumulate(n.begin(),n.end(),0);
        if(count<=256){
            out={Kind::Cyclic,std::max(1,count),1};out.structure=Structure::Set;out.emptySet=count==0;exact=true;
            for(size_t i=0;i<factors.size();i++)for(int k=0;k<n[i];k++)
                out.labels.push_back("("+std::to_string(i+1)+","+w.objects.at(factors[i]).label(k)+")");
        }
    }else if(cop&&*cat==Morph::Ring&&finite&&all(residue)){
        int modulus=0;for(int size:n)modulus=std::gcd(modulus,size);
        out={Kind::Cyclic,modulus,1};out.structure=Structure::Ring;exact=true;
    }
    if(!exact){
        out.structure=*cat==Morph::Function?Structure::Set:*cat==Morph::Ring?Structure::Ring:*cat==Morph::Module?Structure::Module:Structure::Group;
        if(*cat==Morph::Module){
            auto& first=w.objects.at(factors.front());out.scalars=first.scalars;out.action=first.action;out.base=first.base;
            if(all([](auto& g){return g.abstract()&&g.rank>0&&g.integerStep==1&&!g.freeWord;})){
                int rank=0;for(int k:factors)rank+=w.objects.at(k).rank;
                if(rank<=26){out.rank=rank;coordinate=true;}
            }else if(int blocks=countableBlocks(w,factors)){
                out.rank=-1;out.basisBlocks=blocks;coordinate=true;
            }
        }
    }
    out.form=*cat==Morph::Formal?Form::Category:
        *cat==Morph::Module&&coordinate?Form::Module:!cop?Form::Product:
        *cat==Morph::Function?Form::Set:*cat==Morph::Ring?Form::Ring:*cat==Morph::Module?Form::Module:Form::Group;
    S join=!cop?"\\times ":*cat==Morph::Function?"\\sqcup ":*cat==Morph::Module?"\\oplus ":*cat==Morph::Group?"*":"\\coprod ";
    for(size_t i=0;i<factors.size();i++){
        if(i)out.tex+=join;
        S name=i<names.size()?names[i]:w.objects.at(factors[i]).tex;
        if(name.empty())name=w.objects.at(factors[i]).type();
        out.tex+="("+name+")";
    }
    if(coordinate&&out.rank>0&&cop&&!out.base.empty())out.tex="\\mathbb{"+out.base+"}^{\\oplus "+std::to_string(out.rank)+"}";
    out.alias=S(cop?*cat==Morph::Group?"Free product":*cat==Morph::Module?"Direct sum":"Coproduct":"Product")+
        " in "+categoryName(*cat)+(exact?" (finite)":coordinate?" (coordinate rule)":" (symbolic)");
    out.constructionKind=construction;out.constructionCategory=int(*cat);out.constructionFactors=factors;out.constructionExact=exact;
    Workspace backup=w;
    try{
        int node=w.add(out);auto& result=w.objects.at(node);float x=0,y=0;
        for(int i:factors){x+=w.objects.at(i).x;y+=w.objects.at(i).y;}
        result.x=x/factors.size();result.y=std::clamp(y/factors.size()+(y/factors.size()>.5f?-.29f:.29f),.06f,.94f);
        Result answer{node,{},*cat,exact};
        for(size_t i=0;i<factors.size();i++){
            int a=cop?factors[i]:node,b=cop?node:factors[i],key;
            if(exact)key=w.link(a,b,finiteLeg(w,result,i),false,*cat);
            else if(coordinate&&result.rank<0)key=w.byBasis(a,b,*cat,basisLeg(w,result,i));
            else if(coordinate)key=w.byRule(a,b,*cat,coordinateLeg(w,result,i));
            else key=w.byRule(a,b,*cat,{}, {cop?"x\\mapsto i_{"+std::to_string(i+1)+"}(x)":"(x_j)\\mapsto x_{"+std::to_string(i+1)+"}"});
            w.arrows.at(key).relation=!cop?Relation::Projection:*cat==Morph::Ring?Relation::Map:Relation::Inclusion;
            answer.arrows.push_back(key);
        }
        result.constructionArrows=answer.arrows;return answer;
    }catch(...){w=std::move(backup);throw;}
}
inline bool validConstruction(const Workspace& w,int id){
    auto it=w.objects.find(id);if(it==w.objects.end())return false;auto& p=it->second;
    if(!p.constructionKind)return p.constructionCategory==0&&p.constructionFactors.empty()&&p.constructionArrows.empty()&&!p.constructionExact;
    auto cat=common(w,p.constructionFactors);
    if(!cat||int(*cat)!=p.constructionCategory||p.constructionArrows.size()!=p.constructionFactors.size()||
       (p.constructionKind!=Product&&p.constructionKind!=Coproduct)||
       !supports(p,*cat,&w.objects.at(p.constructionFactors.front())))return false;
    if((*cat==Morph::Function&&!p.set())||(*cat==Morph::Group&&(p.set()||p.module()||p.ring())))return false;
    if(std::find(p.constructionFactors.begin(),p.constructionFactors.end(),id)!=p.constructionFactors.end())return false;
    auto n=sizes(w,p.constructionFactors);bool cop=p.constructionKind==Coproduct;
    if(p.constructionExact){
        if(p.abstract()||std::any_of(p.constructionFactors.begin(),p.constructionFactors.end(),[&](int i){return w.objects.at(i).abstract();}))return false;
        int expected=!cop||*cat==Morph::Module?productSize(n):*cat==Morph::Function?std::accumulate(n.begin(),n.end(),0):0;
        if(cop&&*cat==Morph::Ring){for(int x:n)expected=std::gcd(expected,x);}
        if(expected!=p.size()||(*cat==Morph::Group&&cop))return false;
        if(*cat==Morph::Ring&&cop&&(!residue(p)||std::any_of(p.constructionFactors.begin(),p.constructionFactors.end(),[&](int i){return !residue(w.objects.at(i));})))return false;
        if(*cat!=Morph::Function&&(!cop||*cat==Morph::Module)){
            auto actual=cartesian(w,p.constructionFactors,*cat,p.size());
            if(p.products!=actual.products||p.ringProducts!=actual.ringProducts||p.ringUnit!=actual.ringUnit||
               p.structure!=actual.structure||p.scalars!=actual.scalars||p.action!=actual.action)return false;
        }
    }else if(!p.abstract())return false;
    std::set<int> seen;
    for(size_t j=0;j<p.constructionArrows.size();j++){
        int k=p.constructionArrows[j];if(!seen.insert(k).second||!w.arrows.contains(k))return false;
        auto& f=w.arrows.at(k);
        if(f.type!=*cat||f.from!=(cop?p.constructionFactors[j]:id)||f.to!=(cop?id:p.constructionFactors[j]))return false;
        if(p.constructionExact&&f.image!=finiteLeg(w,p,j))return false;
        if(!p.constructionExact&&!f.image.empty())return false;
        if(p.rank<0&&*cat==Morph::Module){
            if(p.basisBlocks!=countableBlocks(w,p.constructionFactors)||f.basisRule!=basisLeg(w,p,j))return false;
        }
        if(!p.constructionExact&&p.rank>0&&*cat==Morph::Module){
            if(w.objects.at(p.constructionFactors[j]).rank<=0||f.columns!=coordinateLeg(w,p,j))return false;
        }
    }
    return true;
}
struct Mediation {
    int kind=0,object=0,from=0,to=0;Morph category=Morph::Formal;Map legs,image;
    std::vector<Map> columns;
    bool emptyExact=false;
    bool exact()const{return !image.empty()||emptyExact;}
};
inline bool commutes(const Workspace& w,const Mediation& m,const Map& values){
    if(m.kind>2)return false;
    auto& p=w.objects.at(m.object);
    for(size_t j=0;j<m.legs.size();j++){
        auto& f=w.arrows.at(m.legs[j]);auto& k=w.arrows.at(p.constructionArrows[j]);
        if(f.image.empty()&&!f.emptyMap||k.image.empty()&&!k.emptyMap)return false;
        if(m.kind==Product){
            for(size_t x=0;x<values.size();x++)if(k.image.at(values[x])!=f.image.at(x))return false;
        }else for(size_t x=0;x<k.image.size();x++)if(values.at(k.image[x])!=f.image.at(x))return false;
    }
    return true;
}
inline std::optional<Mediation> universal(const Workspace& w,int object,const Map& selected){
    if(!w.objects.contains(object)||!validConstruction(w,object))return {};
    auto& p=w.objects.at(object);if(!p.constructionKind||selected.size()!=p.constructionFactors.size())return {};
    bool cop=p.constructionKind==Coproduct;auto cat=Morph(p.constructionCategory);Map legs;
    int vertex=0;std::set<int> used;
    for(int i:p.constructionFactors){
        int found=0;
        for(int key:selected)if(w.arrows.contains(key)&&!used.contains(key)){
            auto& f=w.arrows.at(key);
            if((cop?f.from:f.to)==i&&forgets(f.type,cat)){if(found)return {};found=key;}
        }
        if(!found)return {};used.insert(found);legs.push_back(found);
        auto& f=w.arrows.at(found);int other=cop?f.to:f.from;
        if(vertex&&vertex!=other)return {};vertex=other;
    }
    if(!vertex||!supports(w.objects.at(vertex),cat,&p))return {};
    Mediation out{p.constructionKind,object,cop?object:vertex,cop?vertex:object,cat,legs};
    bool concrete=p.constructionExact&&!w.objects.at(vertex).abstract();
    for(int k:legs){
        auto& f=w.arrows.at(k);if(f.image.empty()&&!f.emptyMap)concrete=false;
        else if(!validMap(w.objects.at(f.from),w.objects.at(f.to),f.image,cat))return {};
    }
    if(concrete){
        auto n=sizes(w,p.constructionFactors);
        if(!cop){
            for(int x=0;x<w.objects.at(vertex).size();x++){Map tuple;for(int k:legs)tuple.push_back(w.arrows.at(k).image[x]);out.image.push_back(encodeTuple(tuple,n));}
        }else if(cat==Morph::Function){
            for(int k:legs){auto& a=w.arrows.at(k).image;out.image.insert(out.image.end(),a.begin(),a.end());}
        }else if(cat==Morph::Module){
            auto& target=w.objects.at(vertex);
            for(int x=0;x<p.size();x++){auto tuple=decodeTuple(x,n);int sum=0;for(size_t j=0;j<tuple.size();j++)sum=target.mul(sum,w.arrows.at(legs[j]).image[tuple[j]]);out.image.push_back(sum);}
        }else if(cat==Morph::Ring){
            auto& target=w.objects.at(vertex);for(int x=0;x<p.size();x++)out.image.push_back(target.power(target.ringOne(),x));
        }
        if(!validMap(w.objects.at(out.from),w.objects.at(out.to),out.image,cat)||!commutes(w,out,out.image))return {};
        out.emptyExact=w.objects.at(out.from).emptySet;
    }
    return out;
}
inline Morph commonMorph(Morph a,Morph b){
    if(a==b)return a;
    if(a==Morph::Formal||b==Morph::Formal)return Morph::Formal;
    if(a==Morph::Function||b==Morph::Function)return Morph::Function;
    return Morph::Group;
}
inline std::optional<Mediation> factorization(const Workspace& w,int k,int leg,int kind){
    if(!w.arrows.contains(k)||!w.arrows.contains(leg)||k==leg)return {};
    auto& q=w.arrows.at(k);auto& f=w.arrows.at(leg);
    if(q.image.empty()||f.image.empty())return {};
    auto cat=commonMorph(q.type,f.type);if(cat==Morph::Formal)return {};
    Mediation m;
    if(kind==QuotientFactor){
        if(q.relation!=Relation::Projection||q.from!=f.from||int(image(q).size())!=w.objects.at(q.to).size())return {};
        m={kind,q.to,q.to,f.to,cat,{k,leg}};m.image.assign(w.objects.at(q.to).size(),-1);
        for(size_t i=0;i<q.image.size();i++){
            int& y=m.image[q.image[i]];if(y>=0&&y!=f.image[i])return {};y=f.image[i];
        }
    }else if(kind==InclusionFactor){
        if(q.relation!=Relation::Inclusion||q.to!=f.to||image(q).size()!=q.image.size())return {};
        m={kind,q.from,f.from,q.from,cat,{k,leg}};
        for(int y:f.image){auto at=std::find(q.image.begin(),q.image.end(),y);if(at==q.image.end())return {};m.image.push_back(int(at-q.image.begin()));}
    }else return {};
    if(!validMap(w.objects.at(m.from),w.objects.at(m.to),m.image,cat))return {};
    return m;
}
inline std::vector<Mediation> mediations(const Workspace& w,const Map& selected){
    std::vector<Mediation> out;
    for(auto& [id,p]:w.objects)if(p.constructionKind==Product||p.constructionKind==Coproduct)if(auto m=universal(w,id,selected))out.push_back(*m);
    if(selected.size()==2)for(int kind:{QuotientFactor,InclusionFactor})for(int i=0;i<2;i++)
        if(auto m=factorization(w,selected[i],selected[1-i],kind))out.push_back(*m);
    return out;
}
inline BasisRule mediatorBasis(const Workspace& w,const Mediation& m){
    if(m.category!=Morph::Module||m.kind>2||w.objects.at(m.object).rank>=0)return {};
    int offset=0;
    BasisRule rule;
    for(int k:m.legs){
        auto& f=w.arrows.at(k);
        auto terms=f.basisRule;
        if(f.path.empty()&&f.from==f.to){
            for(int j=1;j<=w.objects.at(f.from).families();++j)terms.push_back({j,j});
        }
        if(terms.empty())return {};
        for(auto t:terms){
            (m.kind==Product?t.target:t.source)+=offset;
            rule.push_back(t);
        }
        offset+=w.objects.at(m.kind==Product?f.to:f.from).families();
    }
    return validBasisRule(w.objects.at(m.from),w.objects.at(m.to),rule)?rule:BasisRule{};
}
inline int addMediator(Workspace& w,const Mediation& m){
    for(auto& [id,f]:w.arrows)if(f.universalKind==m.kind&&f.universalObject==m.object&&f.universalLegs==m.legs)return id;
    int key;
    if(m.exact())key=w.link(m.from,m.to,m.image,false,m.category);
    else if(auto rule=mediatorBasis(w,m);!rule.empty())key=w.byBasis(m.from,m.to,m.category,std::move(rule));
    else{
        std::vector<S> rules;
        for(size_t i=0;i<m.legs.size();i++)rules.push_back((m.kind==Product?"\\pi_{"+std::to_string(i+1)+"}\\circ u":"u\\circ i_{"+std::to_string(i+1)+"}")+"=f_{"+std::to_string(m.legs[i])+"}");
        key=w.byRule(m.from,m.to,m.category,{},std::move(rules));
    }
    auto& f=w.arrows.at(key);f.universalKind=m.kind;f.universalObject=m.object;f.universalLegs=m.legs;
    return key;
}
inline bool validMediator(const Workspace& w,int id){
    auto& f=w.arrows.at(id);if(!f.universalKind)return !f.universalObject&&f.universalLegs.empty();
    std::optional<Mediation> m;
    if(f.universalKind<=2)m=universal(w,f.universalObject,f.universalLegs);
    else if(f.universalLegs.size()==2)m=factorization(w,f.universalLegs[0],f.universalLegs[1],f.universalKind);
    return m&&m->kind==f.universalKind&&m->object==f.universalObject&&m->from==f.from&&m->to==f.to&&
        m->category==f.type&&m->image==f.image&&m->legs==f.universalLegs&&(f.basisRule.empty()||mediatorBasis(w,*m)==f.basisRule);
}
}
