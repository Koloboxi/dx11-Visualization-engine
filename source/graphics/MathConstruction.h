#pragma once
#include "MathDocumentModel.h"
#include "Categorical.h"
#include "GroupConstructions.h"
#include "MathPresentation.h"
#include "MathLiveConstruction.h"

// Typed construction operations shared by controllers. No selection popup,
// canvas, notation renderer or frame state is required.
namespace MathConstruction {
using namespace Algebra;
using Str=std::string;
inline void addBasis(MathDocumentModel& d,int k){
        auto& w=d.w;auto& nodeTex=d.nodeTex;auto& ownedBasis=d.ownedBasis;auto& edgeTex=d.edgeTex;auto& properties=d.properties;
        auto& g=w.objects.at(k);
        if(g.freeBasis||(!g.freeWord&&!g.module()&&!g.symbolicFree&&!g.alias.starts_with("Free abelian"))||!g.abstract()||(!g.rank&&!g.symbolicFree))return;
        Group b{Kind::Cyclic,std::max(1,g.rank),1};b.structure=Structure::Set;b.form=Form::Set;
        if(g.rank<0||g.symbolicFree){b={Kind::Abstract,1,1};b.structure=Structure::Set;b.form=Form::Set;b.base="N";b.rank=1;b.tex="\\mathbb{N}";}
        else for(int i=1;i<=g.rank;i++)b.labels.push_back(g.freeWord&&i<=26?Str(1,char('a'+i-1)):"e_{"+std::to_string(i)+"}");
        int basis=w.add(b);nodeTex[basis]=g.symbolicFree?"\\mathbb{N}":"S_{"+std::to_string(k)+"}";
        auto& base=w.objects.at(basis);base.x=g.x;base.y=g.y+(g.y>.5f?-.32f:.32f);
        g.freeBasis=basis;ownedBasis[basis]=k;
        std::vector<Map> columns;
        if(g.rank>0)for(int j=0;j<g.rank;j++){
            if(g.freeWord)columns.push_back({j+1});
            else {Map v(g.rank);v[j]=1;columns.push_back(std::move(v));}
        }
        int f=w.byRule(basis,k,Morph::Function,std::move(columns),{g.symbolicFree?"s\\mapsto [s]":"s\\mapsto e_s"});
        auto& inc=w.arrows.at(f);inc.generatorInclusion=true;inc.relation=Relation::Inclusion;

        edgeTex[f]="\\iota";properties[f]=MathDocumentModel::Mono;
    }
inline int generateFree(MathDocumentModel& d,int basis,const Str& caption){
        auto& w=d.w;
        if(!w.objects.contains(basis)||w.objects.at(basis).form==Form::Category)return 0;
        int f=w.freeGroup(basis),k=w.arrows.at(f).to;auto& g=w.objects.at(k);
        g.x=w.objects.at(basis).x;g.y=w.objects.at(basis).y+(w.objects.at(basis).y>.5f?-.33f:.33f);
        d.nodeTex[k]="F("+caption+")";d.edgeTex[f]="\\iota";d.properties[f]=MathDocumentModel::Mono;
        return k;
    }
inline int includeObjects(MathDocumentModel& d,int child,int parent){
        auto& w=d.w;
        int i=w.byRule(child,parent,Morph::Function,{});
        w.arrows.at(i).relation=Relation::Inclusion;
        d.properties[i]=MathDocumentModel::Mono;d.edgeTex[i]="\\iota";
        return i;
    }
inline int presentGroup(MathDocumentModel& d,int source,int rank,const std::vector<Map>& relators,float x,float y){
        auto& w=d.w;
        auto p=GroupConstructions::presented(rank,relators);
        if(!source){
            Group free{Kind::Abstract,1,1};free.freeWord=true;free.rank=rank;free.form=Form::Group;
            free.tex="F_{"+std::to_string(rank)+"}";free.alias="Free group";
            source=w.add(free);w.objects.at(source).x=x;
            w.objects.at(source).y=y+(y>.5f?-.32f:.32f);
            addBasis(d,source);
        }
        int quotient=w.add(p);w.objects.at(quotient).x=x;w.objects.at(quotient).y=y;
        std::vector<Map> columns;std::vector<Str> rules;
        for(int x:p.presentedGenerators)columns.push_back({x});
        if(p.abstract())for(int i=0;i<rank;++i)rules.push_back("\\bar{"+Str(1,char('a'+i))+"}");
        int q=w.byRule(source,quotient,Morph::Group,std::move(columns),std::move(rules));
        w.arrows.at(q).relation=Relation::Projection;d.properties[q]=MathDocumentModel::Epi;d.edgeTex[q]="q";
        return quotient;
    }
inline Categorical::Result construct(MathDocumentModel& d,const Map& factors,int kind,std::vector<Str> labels){
        auto& w=d.w;
        auto r=Categorical::construct(w,factors,kind,std::move(labels));
        for(size_t j=0;j<r.arrows.size();j++)d.edgeTex[r.arrows[j]]=
            (kind==Categorical::Product?Str("\\pi_{"):Str("i_{"))+std::to_string(j+1)+"}";
        return r;
    }
inline int createFamily(MathDocumentModel& d,int a,int b,Morph cat,int kind,const Str& label){
        auto& w=d.w;
        auto family=GroupConstructions::family(w,a,b,cat,kind,label);
        int k=w.add(std::move(family.object));auto& g=w.objects.at(k);
        g.x=(w.objects.at(a).x+w.objects.at(b).x)*.5f;
        g.y=(w.objects.at(a).y+w.objects.at(b).y)*.5f;
        g.y+=g.y<.5f?.28f:-.28f;
        return k;
    }
// Actual graph mutation and its affected identities. Presentation-specific
// endpoint refresh is an adapter operation, not a second map replacement.
struct MapChange {std::set<int> changed;AtlasMapEdits::Batch tables;MathLiveConstruction::Report live;};
inline MapChange replaceMap(MathDocumentModel& d,int id,Arrow replacement,bool record=true){
        auto& w=d.w;auto& curried=d.curried;
        auto& original=w.arrows.at(id);
        if(replacement.first||original.first||replacement.from!=original.from||replacement.to!=original.to||replacement.type!=original.type)
            throw std::invalid_argument("Incompatible replacement");
        if((!replacement.image.empty()||replacement.emptyMap)&&
            !validMap(w.objects.at(replacement.from),w.objects.at(replacement.to),replacement.image,replacement.type))
            throw std::invalid_argument("Invalid finite map replacement");
        Workspace before=w;
        if(original.relation==Relation::Sequence)replacement.relation=Relation::Sequence;
        AtlasMapEdits::Batch history;
        if(!original.first&&!original.image.empty()&&original.image!=replacement.image&&
           original.image.size()==replacement.image.size()){
            if(record)history.push_back({id,original.from,original.to,original.type,original.image,replacement.image});
            // A table edit changes the function, not the role of the edge.
            replacement.relation=original.relation;replacement.regular=original.regular;replacement.projection=original.projection;
        }
        std::set<int> changed;
        MathLiveConstruction::Report live;
        try{
            changed=w.replace(id,std::move(replacement));
            // A finite action and its permutation representation share the
            // same data. The latter is the editable generator presentation.
            for(auto [action,key]:curried)if(id==key&&w.arrows.contains(action)){
                auto& rho=w.arrows.at(key);
                if(rho.image.empty())continue;
                auto alpha=w.arrows.at(action);
                int n=w.objects.at(alpha.to).size();
                for(int i=0;i<int(rho.image.size());i++){
                    Map permutation(n);std::iota(permutation.begin(),permutation.end(),0);
                    for(int rank=0;rank<rho.image[i];rank++)std::next_permutation(permutation.begin(),permutation.end());
                    std::copy(permutation.begin(),permutation.end(),alpha.image.begin()+n*i);
                }
                changed.merge(w.replace(action,std::move(alpha)));
            }
            live=MathLiveConstruction::rebuild(before,w,changed);
        }catch(...){
            // Workspace::replace is intentionally a low-level mutator.
            // A document command must not expose a partially materialized
            // direct edit if a composition/recipe throws while applying it.
            w=std::move(before);throw;
        }
        changed.insert(live.changedArrows.begin(),live.changedArrows.end());
        // A pin is an element, not merely an old integer position. If the
        // carrier enumeration changed, a stale pin cannot be transported.
        std::erase_if(d.elementPins,[&](const auto& pin){return live.changedCarriers.contains(pin.object);});
        for(int k:changed)d.properties.erase(k);
        return {std::move(changed),std::move(history),std::move(live)};
    }
inline void normalizeAuthoredCarriers(MathDocumentModel& d){
        auto& w=d.w;MathPresentation::Labels labels(d);
        for(auto& [i,g]:w.objects){
            auto d=g.authoredNumberDomain(labels.notation(i));
            if(Algebra::puncturedRealLabel(labels.notation(i))&&g.abstract()&&!g.freeWord&&!g.rank){g.tex=labels.notation(i);g.base="R";g.rank=1;g.setExcludedZero(true);}
            if(g.abstract()&&g.rank==1&&g.base=="R"&&Algebra::puncturedRealLabel(labels.notation(i)))g.setExcludedZero(true);
            if(d!=Algebra::NumberDomain::None&&!g.rank){
                g.rank=1;
                switch(d){
                    case Algebra::NumberDomain::Natural:g.base="N";break;
                    case Algebra::NumberDomain::Integer:g.base="Z";break;
                    case Algebra::NumberDomain::Rational:g.base="Q";break;
                    case Algebra::NumberDomain::Real:g.base="R";break;
                    case Algebra::NumberDomain::Complex:g.base="C";break;
                    default:break;
                }
            }
        }
        Map ids;for(auto& [i,g]:w.objects)if(g.abstract()&&(g.freeWord||(g.module()&&g.rank!=0&&g.alias.starts_with("Free"))))ids.push_back(i);
        for(int i:ids)addBasis(d,i);
    }
inline int interval(MathDocumentModel& d,double a,double b,float x,float y,Str tex="",int parent=0){
        auto& w=d.w;
        // A caller-supplied authored interval expression may specify open
        // endpoints; after construction its caption cannot modify membership.
        auto g=Group::realInterval(a,b,tex.starts_with("("),tex.ends_with(")"));
        g.parent=parent;g.alias="Interval";
        g.tex=tex.empty()?"["+MathPresentation::decimal(a)+","+MathPresentation::decimal(b)+"]":tex;
        int k=w.add(g);
        w.objects.at(k).x=x;w.objects.at(k).y=y;
        if(parent)includeObjects(d,k,parent);
        return k;
    }
inline void arrangeChain(MathDocumentModel& d){
        auto& w=d.w;auto& chain=d.chain;
        if(chain.empty())return;
        int n=int(chain.size());
        for(int i=0;i<=n;++i){
            auto& g=w.objects.at(i?w.arrows.at(chain[i-1]).to:w.arrows.at(chain[0]).from);
            g.x=.08f+.84f*i/n;g.y=.5f;
        }
    }

}
