#pragma once
#include "MathDocumentModel.h"
#include "GroupConstructions.h"
#include "MathText.h"

// Shared mathematical captions and decoration policy. A label is a view of
// the typed document, never a source of carrier semantics. No ImGui API.
namespace MathPresentation {
struct Labels {
    using Group=Algebra::Group;
    using Kind=Algebra::Kind;
    using Map=Algebra::Map;
    using Str=std::string;
    using Morph=Algebra::Morph;
    using Structure=Algebra::Structure;
    using Form=Algebra::Form;
    using Relation=Algebra::Relation;
    static constexpr int Plain=MathDocumentModel::Plain,Mono=MathDocumentModel::Mono,Epi=MathDocumentModel::Epi,Iso=MathDocumentModel::Iso;
    const Algebra::Workspace& w;
    const std::map<int,Str>& names;
    const std::map<int,Str>& nodeTex;
    const std::map<int,Str>& edgeTex;
    const std::map<int,std::pair<int,bool>>& derived;
    const std::map<int,int>& properties;
    const std::map<int,MathDocumentModel::Ends>& ends;
    const std::set<int>& historicalEnds;
    bool computed;
    Labels(const MathDocumentModel& d,bool computed=true):
        w(d.w),names(d.names),nodeTex(d.nodeTex),edgeTex(d.edgeTex),derived(d.derived),properties(d.properties),ends(d.ends),historicalEnds(d.historicalEnds),computed(computed){}
    static Str id(int i) { return "X"+std::to_string(i); }
    static Str fid(int i) { return "f"+std::to_string(i); }
    Str name(int i) const {
        auto& g=w.objects.at(i);
        if(names.contains(i)&&!names.at(i).empty())return names.at(i)+"   "+g.type();
        if(g.alias.empty()&&g.abstract()&&g.tex.empty()&&!nodeTex.contains(i))return id(i);
        return g.type();
    }
    Str title(int i) const {
        auto& f = w.arrows.at(i);
        return fid(i)+"   "+name(f.from)+" -> "+name(f.to);
    }
    Str rawSymbol(int i)const{
        auto it=names.find(i);
        if(it!=names.end()&&!it->second.empty())return it->second;
        if(w.objects.contains(i)){
            auto& g=w.objects.at(i);
            if(g.rank==1&&g.integerStep==1&&g.structure==Structure::Group&&!g.base.empty())
                return "\\mathbb{"+g.base+"}";
            if(nodeTex.contains(i)&&!nodeTex.at(i).empty())return nodeTex.at(i);
            if(!g.abstract()||!g.tex.empty())return groupFormula(g);
        }
        return "X_{"+std::to_string(i)+"}";
    }
    Str closureDisplay(int i,const Str& label)const{
        const Str prefix="\\langle\\!\\langle",suffix="\\rangle\\!\\rangle";
        if(!label.starts_with(prefix)||!label.ends_with(suffix))return label;
        int ambient=0;
        for(const auto& [key,f]:w.arrows)if(f.from==i&&f.to!=i&&f.relation==Relation::Inclusion&&f.type==Morph::Group&&w.objects.contains(f.to)){
            if(ambient&&ambient!=f.to)return label;
            ambient=f.to;
        }
        if(!ambient)return label;
        auto body=label.substr(prefix.size(),label.size()-prefix.size()-suffix.size());
        auto first=body.find_first_not_of(' ');if(first!=Str::npos)body.erase(0,first);
        return GroupConstructions::normalClosureLabel(body,rawSymbol(ambient));
    }
    Str symbol(int i)const{return closureDisplay(i,rawSymbol(i));}
    static bool numberGroup(const Group& g){
        return g.abstract()&&g.rank==1&&g.structure==Structure::Group&&!g.freeWord&&g.integerStep==1&&
            (g.base=="Z"||g.base=="Q"||g.base=="R"||g.base=="C");
    }
    Str notation(int i){
        auto& current=w.objects.at(i);
        if(historicalEnds.contains(i)){
            if(names.contains(i)&&!names.at(i).empty())return names.at(i)+"^{\\mathrm{old}}";
            Str label=nodeTex.contains(i)&&!nodeTex.at(i).empty()?nodeTex.at(i):groupFormula(current);
            return "\\mathrm{snapshot}("+label+")";
        }
        if(current.fullDefinition){
            if(current.presentationRank)return GroupConstructions::presentationLabel(current.presentationRank,current.relators);
            if(numberGroup(current))return "(\\mathbb{"+current.base+"},+)";
            auto def=definition(i);
            if(def.empty())def=symbol(i);
            if(current.homKind||derived.contains(i))return def;
            if(current.set()){
                if(!current.abstract()){
                    if(!current.size())return "\\varnothing";
                    Str members;
                    for(int j=0;j<current.size();j++){
                        if(j)members+=",";
                        if(j==5&&current.size()>7){members+="\\ldots,";j=current.size()-1;}
                        members+=current.label(j);
                    }
                    return "\\{"+members+"\\}";
                }
                if(current.form==Form::Interval)return def;
                if(current.base=="Z"&&current.rank==1)return "\\{\\ldots,-1,0,1,\\ldots\\}";
                if(current.base=="N"&&current.rank==1)return "\\{1,2,3,\\ldots\\}";
                return def+"\\in\\mathrm{Set}";
            }
            if(current.ring())return "("+def+",+,\\cdot)";
            if(current.module()){
                Str ring=current.base.empty()?"R":"\\mathbb{"+current.base+"}";
                if(current.scalars>0){
                    ring="\\mathbb{Z}/"+std::to_string(current.scalars);
                    if(current.action)ring="("+ring+")^2";
                }
                Str op=current.action?"\\pi_{"+std::to_string(current.action)+"}\\cdot":"\\cdot";
                return "("+def+",+,"+op+")_{"+ring+"}";
            }
            if(current.form!=Form::Category)return "("+def+","+(current.lattice()?"+":"\\cdot")+")";
            return def;
        }
        if(names.contains(i)&&!names.at(i).empty())return closureDisplay(i,names.at(i))+(w.objects.at(i).detachedConstruction?Str("^{\\mathrm{old}}"):Str{});
        auto def=definition(i);
        return def.empty()?symbol(i):def;
    }
    Str definition(int i) const {
        auto& g=w.objects.at(i);
        if(g.detachedConstruction){
            Str label=nodeTex.contains(i)&&!nodeTex.at(i).empty()?nodeTex.at(i):groupFormula(g);
            return "\\mathrm{snapshot}("+label+")";
        }
        if(derived.contains(i)){
            auto [key,ker]=derived.at(i);
            if(ker&&w.arrows.contains(key)){
                auto& map=w.arrows.at(key);auto& quotient=w.objects.at(map.to);
                if(map.relation==Relation::Projection&&w.objects.at(map.from).freeWord&&quotient.presentationRank){
                    if(quotient.relators.empty())return "\\{1\\}";
                    Str words;
                    for(auto& r:quotient.relators){
                        if(!words.empty())words+=",";
                        words+=GroupConstructions::wordLabel(r);
                    }
                    return GroupConstructions::normalClosureLabel(words,symbol(map.from));
                }
            }
            if(w.arrows.contains(key)&&(!computed||g.abstract())){
                if(computed){
                    if(auto pair=latticeEnds(key))return ker?pair->first:pair->second;
                    if(morphism(key)&(ker?Mono:Epi))return "0";
                }
                return (ker?"\\ker ":"\\coker ")+edge(key);
            }
        }
        if(numberGroup(g)&&!derived.contains(i)&&(!nodeTex.contains(i)||nodeTex.at(i)=="(\\mathbb{"+g.base+"},+)"))
            return "\\mathbb{"+g.base+"}";
        if(g.abstract()&&g.module()&&g.freeBasis&&g.rank&&!g.base.empty())
            return "\\mathbb{"+g.base+"}"+(g.rank<0?Str("^{\\oplus\\mathbb{N}}"):Str("^{\\oplus ")+std::to_string(g.rank)+"}");
        if(nodeTex.contains(i) && !nodeTex.at(i).empty()) return closureDisplay(i,nodeTex.at(i));
        if(g.form==Form::Cosets&&w.objects.contains(g.subgroup)&&w.objects.contains(g.ambient))
            return symbol(g.ambient)+"/"+symbol(g.subgroup);
        if(g.emptySet)return g.graphOf?g.tex+"=\\varnothing":"\\varnothing";
        if(g.abstract() && g.tex.empty())return "";
        return closureDisplay(i,groupFormula(g));
    }
    static Str groupFormula(const Group& g){
        if(!g.tex.empty())return g.tex;
        if(g.size()==1) return "0";
        auto cyclic=[](int n){return "C_{"+std::to_string(n)+"}";};
        if(g.kind==Kind::Dihedral) return "D_{"+std::to_string(g.n)+"}";
        return cyclic(g.n)+(g.m>1?"\\times "+cyclic(g.m):"");
    }
    Str edgeName(int j) const {
        if(edgeTex.contains(j) && !edgeTex.at(j).empty()) return edgeTex.at(j);
        return "f_{"+std::to_string(j)+"}";
    }
    Str edge(int j) const {
        return (w.arrows.contains(j)&&w.arrows.at(j).universalKind?Str("\\exists! "):Str{})+edgeName(j);
    }
    std::optional<std::pair<Str,Str>> latticeEnds(int id)const{
        auto& f=w.arrows.at(id);
        auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
        if(f.type==Morph::Function||f.type==Morph::Formal)return {};
        if(a.lattice()&&a.rank==1&&!b.abstract()&&b.kind==Kind::Cyclic){
            auto gen=w.evaluate(id,{a.integerStep});
            if(gen&&gen->size()==1){
                int d=std::gcd(b.n,gen->front());
                int step=a.integerStep*(b.n/d);
                Str ker=!step?"0":(step==1?"":std::to_string(step))+Str("\\mathbb{Z}");
                return std::pair{ker,d==1?Str("0"):"C_{"+std::to_string(d)+"}"};
            }
        }
        if(!a.abstract()&&b.lattice()&&b.rank>0&&!f.columns.empty()){
            Str ker=a.size()==1?"0":a.kind==Kind::Cyclic?"C_{"+std::to_string(a.n)+"}":a.kind==Kind::Dihedral?"D_{"+std::to_string(a.n)+"}":
                a.kind==Kind::Product?"C_{"+std::to_string(a.n)+"}\\times C_{"+std::to_string(a.m)+"}":a.tex;
            return std::pair{ker,!b.integerStep?Str("0"):b.rank==1?Str("\\mathbb{Z}"):"\\mathbb{Z}^{"+std::to_string(b.rank)+"}"};
        }
        if(!a.lattice()||!b.lattice()||
           a.rank<1||b.rank<1)return {};
        std::vector<Map> matrix;
        for(int i=0;i<a.rank;i++){
            Map x(a.rank);x[i]=a.integerStep;
            auto col=w.evaluate(id,x);
            if(!col)return {};
            for(int& y:*col){
                if(b.integerStep?y%b.integerStep:y)return {};
                if(b.integerStep)y/=b.integerStep;
            }
            matrix.push_back(*col);
        }
        auto factors=Algebra::smith(matrix);if(!factors)return {};
        auto freePart=[](int rank)->Str{
            if(!rank)return "0";
            return rank==1?"\\mathbb{Z}":"\\mathbb{Z}^{"+std::to_string(rank)+"}";
        };
        int rank=int(factors->size());
        auto cok=freePart(b.integerStep?b.rank-rank:0);
        for(int n:*factors)if(n>1){
            auto part="C_{"+std::to_string(n)+"}";
            cok=cok=="0"?part:cok+"\\oplus "+part;
        }
        return std::pair{freePart(a.integerStep?a.rank-rank:0),cok};
    }
    int morphism(int id) const {
        auto& f=w.arrows.at(id);
        if(!f.image.empty()){
            int n=int(Algebra::image(f).size());
            bool mono=n==int(f.image.size()),epi=n==w.objects.at(f.to).size();
            return mono&&epi?Iso:mono?Mono:epi?Epi:Plain;
        }
        if(f.emptyMap)return w.objects.at(f.to).emptySet?Iso:Mono;
        if(f.path.empty()&&f.from==f.to)return Iso;
        if(f.type==Morph::Function&&!w.objects.at(f.from).abstract()&&!f.columns.empty()&&w.objects.at(f.to).abstract()){
            std::set<Map> images(f.columns.begin(),f.columns.end());
            return images.size()==f.columns.size()?Mono:Plain;
        }
        if(auto ends=latticeEnds(id)){
            bool mono=ends->first=="0",epi=ends->second=="0";
            return mono&&epi?Iso:mono?Mono:epi?Epi:Plain;
        }
        if(properties.contains(id))return properties.at(id);
        if(f.first && f.second && w.arrows.contains(f.first) && w.arrows.contains(f.second))
            return morphism(f.first)&morphism(f.second);
        return Plain;
    }
    // Only an open mathematical hypothesis belongs in the editable Property
    // selector. Typed inclusions/projections already carry a canonical role,
    // even when a carrier cannot be enumerated. In a purely formal category,
    // however, product projections and coproduct injections need not be epi
    // or mono respectively. Keep hypotheses editable there. The inspector
    // remains the source of evidence; a role alone proves no stronger property.
    bool canDeclareMorphismProperty(int id) const {
        const auto& f=w.arrows.at(id);
        if(f.type==Morph::Function||!f.image.empty()||f.emptyMap||f.path.empty()||latticeEnds(id))return false;
        if(f.type!=Morph::Formal&&(f.relation==Relation::Inclusion||f.relation==Relation::Projection))return false;
        // Symbolic kernel/cokernel links in existing saved scenes can have
        // Relation::Map; their canonical role is recorded in Ends instead.
        for(const auto& [map,e]:ends)if(w.arrows.contains(map)&&(e.kernel==id||e.cokernel==id))return false;
        return true;
    }
};
}
