#pragma once
#include "../GroupConstructions.h"
#include "../FiniteDiagram.h"
#include "FreeCayley.h"

// Structured views of constructions already present in the workspace.
// These are word *representatives* rather than new indexed carriers. In
// particular, a presentation/colimit does not acquire a decidable word
// problem merely because some words are drawable.
namespace GroupRibbon {
using namespace Algebra;
using S=std::string;
enum class Kind { FreeProduct, GroupColimit, GroupLimit, Presentation, NormalClosure, MapFamily };
struct Syllable {
    int factor=0;  // position in the indexed factor family, not object ID
    S label;
    std::optional<Map> value;  // only when the factor has an actual evaluator
};
struct Sample {
    S label;
    std::vector<Syllable> syllables;
    std::optional<Map> word; // free-word representative of a presented class
};
struct Preview {
    Kind kind;
    S formula,caption;
    std::vector<Sample> samples;
    Map factors,legs;
    int sourceProjection=0;
    bool finiteCarrier=false, quotient=false;
};
inline S tag(const Syllable& s) {
    return "\\iota_{"+std::to_string(s.factor+1)+"}("+s.label+")";
}
inline Sample wordSample(std::vector<Syllable> syllables,bool quotient=false){
    S label;
    for(const auto& term:syllables){if(!label.empty())label+="\\,";label+=tag(term);}
    if(label.empty())label="1";
    if(quotient&&label!="1")label="\\overline{"+label+"}";
    return {std::move(label),std::move(syllables),{}};
}
inline Sample omitted(){return {"\\cdots",{},{}};}
inline bool canonicalProject(const Workspace& w,int k){
    auto it=w.arrows.find(k);if(it==w.arrows.end())return false;
    auto& a=it->second;auto& source=w.objects.at(a.from);auto& target=w.objects.at(a.to);
    if(a.relation!=Relation::Projection||a.type!=Morph::Group||!source.freeWord||
        source.rank!=target.presentationRank||source.rank<1||a.first||a.second||!a.image.empty())return false;
    if(target.abstract()){
        if(!a.columns.empty()||a.rules.size()!=size_t(source.rank))return false;
        for(int i=0;i<source.rank;i++)
            if(a.rules[i]!="\\bar{"+S(1,char('a'+i))+"}")return false;
    }else{
        if(target.presentedGenerators.size()!=size_t(source.rank)||a.columns.size()!=size_t(source.rank))return false;
        for(int i=0;i<source.rank;i++)if(a.columns[i]!=Map{target.presentedGenerators[i]})return false;
    }
    return true;
}
inline Map reduced(const Map& word){
    Map result;
    for(int k:word)if(k){if(!result.empty()&&result.back()==-k)result.pop_back();else result.push_back(k);}
    return result;
}
inline S quotientFormula(int rank,const std::vector<Map>& relators){
    S result="F_{"+std::to_string(rank)+"} / \\langle ";
    for(size_t i=0;i<std::min<size_t>(4,relators.size());++i){
        if(i)result+=",";
        result+=GroupConstructions::wordLabel(relators[i]);
    }
    if(relators.empty())result+="1";
    if(relators.size()>4)result+=",\\ldots";
    return result+"\\rangle^{F_{"+std::to_string(rank)+"}}";
}
inline std::optional<Syllable> firstSyllable(const Workspace& w,int factor,int number,bool inverse=false){
    auto& g=w.objects.at(factor);
    Syllable s;s.factor=number;
    // The group (including the forgetful additive group of a ring or
    // module) uses identity index 0. Never invent a nonidentity syllable
    // from a known trivial group.
    if(!g.abstract()){
        if(g.size()<2)return {};
        int n=inverse?g.power(1,g.order(1)-1):1;
        s.label=g.label(n);s.value=Map{n};return s;
    }
    if(g.form==Form::Zero)return {};
    if(g.freeWord&&g.rank>0){
        s.label=inverse?"a^{-1}":"a";s.value=Map{inverse?-1:1};return s;
    }
    if(g.symbolicFree){
        auto options=FreeCayley::overviewOptions(w,factor);
        if(options.names.empty())return {};
        s.label=options.names.front()+(inverse?"^{-1}":"");return s;
    }
    if(g.lattice()&&g.rank>0&&g.integerStep!=0){
        Map v(g.rank);v[0]=g.integerStep*(inverse?-1:1);
        s.label=Algebra::element(g,v);s.value=std::move(v);return s;
    }
    // An arbitrary factor need not have a nonidentity element. These
    // variables are conditional on the nonidentity hypothesis in the
    // normal-form caption rather than claiming the group is nontrivial.
    s.label="g_{"+std::to_string(number+1)+"}"+(inverse?"^{-1}":"");
    return s;
}
inline std::optional<Preview> groupProduct(const Workspace& w,int id){
    auto& g=w.objects.at(id);
    if(!g.abstract()||g.constructionCategory!=int(Morph::Group)||g.detachedConstruction)return {};
    bool diagram=g.constructionKind==FiniteDiagram::Colimit||g.constructionKind==FiniteDiagram::Limit;
    bool colimit=g.constructionKind==FiniteDiagram::Colimit;
    if(g.constructionKind!=Categorical::Coproduct&&!colimit&&g.constructionKind!=FiniteDiagram::Limit)return {};
    if(g.constructionFactors.empty()||g.constructionArrows.size()!=g.constructionFactors.size())return {};
    if(!std::all_of(g.constructionFactors.begin(),g.constructionFactors.end(),[&](int factor){
        return factor!=id&&w.objects.contains(factor)&&!w.objects.at(factor).set();
    }))return {};
    // Avoid re-running finite diagram solvers here; only existing, live
    // indexed legs can justify a symbolic construction preview.
    bool limit=diagram&&!colimit;
    for(size_t k=0;k<g.constructionFactors.size();++k){
        auto it=w.arrows.find(g.constructionArrows[k]);
        if(it==w.arrows.end()||it->second.type!=Morph::Group||
            it->second.from!=(limit?id:g.constructionFactors[k])||
            it->second.to!=(limit?g.constructionFactors[k]:id))return {};
    }
    if(limit){
        if(g.constructionEdges.empty())return {}; // a discrete limit is a product; the product renderer owns it
        Preview p{Kind::GroupLimit,
            "\\{(g_i)\\in G_1\\times G_2\\times\\ldots : F(a)(g_i)=g_j\\}",
            "Compatible tuples; the equations hold along every diagram arrow."};
        p.samples={{"1",{},{}},{"(g_i)",{},{}},{"(h_i)",{},{}},{"(g_i^{-1})",{},{}},
            {"(g_i h_i)",{},{}},omitted()};
        return p;
    }
    bool quotient=colimit&&!g.constructionEdges.empty();
    Preview p{quotient?Kind::GroupColimit:Kind::FreeProduct,
        quotient?"(G_1*G_2*\\ldots)/\\langle \\iota_j(F(a)(g))\\iota_i(g)^{-1}\\rangle^{G_1*G_2*\\ldots}":
            "g_1\\cdots g_m,\\;g_k\\in G_{i_k},\\ g_k\\ne1,\\ i_k\\ne i_{k+1}",
        quotient?"Word classes; diagram relations may identify representatives.":
            "Reduced words; factor tags are the canonical injections."};
    p.factors=g.constructionFactors;p.legs=g.constructionArrows;p.quotient=quotient;
    std::vector<Syllable> reps;
    for(int i=0;i<int(p.factors.size());++i)if(auto s=firstSyllable(w,p.factors[i],i))reps.push_back(*s);
    p.samples.push_back(wordSample({},quotient));
    // Cap the visible sample, not the underlying factor family. Preserve
    // occurrence order even for two copies of the same factor.
    for(size_t i=0;i<std::min<size_t>(3,reps.size());++i)p.samples.push_back(wordSample({reps[i]},quotient));
    if(reps.size()>=2){
        p.samples.push_back(wordSample({reps[0],reps[1]},quotient));
        p.samples.push_back(wordSample({reps[1],reps[0]},quotient));
        auto last=firstSyllable(w,p.factors[reps[0].factor],reps[0].factor,true).value_or(reps[0]);
        p.samples.push_back(wordSample({reps[0],reps[1],last},quotient));
    }else if(!reps.empty()){
        auto& remaining=w.objects.at(p.factors[reps[0].factor]);
        if(!remaining.abstract()){
            // A free product with one nontrivial finite factor has no
            // alternating words. Show its actual elements, with an
            // ellipsis only when the visible sample is incomplete.
            int shown=std::min(5,remaining.size()-1);
            for(int j=2;j<=shown;++j)
                p.samples.push_back(wordSample({Syllable{reps[0].factor,remaining.label(j),Map{j}}},quotient));
            if(shown<remaining.size()-1)p.samples.push_back(omitted());
            return p;
        }
        auto inverse=firstSyllable(w,p.factors[reps[0].factor],reps[0].factor,true);
        if(inverse&&inverse->label!=reps[0].label)p.samples.push_back(wordSample({*inverse},quotient));
    }
    if(!reps.empty())p.samples.push_back(omitted());
    else p.caption="All factors are trivial; only the identity remains.";
    return p;
}
inline std::optional<Preview> presentation(const Group& g){
    if(g.presentationRank<1||g.presentationRank>26)return {};
    Preview p{Kind::Presentation,quotientFormula(g.presentationRank,g.relators),
        g.abstract()?"Word representatives; distinct expressions need not be distinct classes.":
            "Finite quotient computed from the defining relations."};
    p.finiteCarrier=!g.abstract();p.quotient=true;
    if(p.finiteCarrier)return p;
    std::vector<Map> terms{{},{1},{-1},{1,1}};
    if(g.presentationRank>1){terms.push_back({2});terms.push_back({1,2});}
    for(auto& t:terms)p.samples.push_back({t.empty()?"1":"\\overline{"+GroupConstructions::wordLabel(t)+"}",{},t});
    p.samples.push_back(omitted());return p;
}
inline std::optional<Preview> normalClosure(const Workspace& w,int arrow){
    if(!canonicalProject(w,arrow))return {};
    const auto& g=w.objects.at(w.arrows.at(arrow).to);
    Preview p{Kind::NormalClosure,"\\langle R\\rangle^{F_{"+std::to_string(g.presentationRank)+"}}",
        "Products of conjugates of the defining relators and their inverses."};
    p.sourceProjection=arrow;
    p.samples.push_back({"1",{},Map{}});
    // Relators that simplify to the identity are not nontrivial generators.
    std::vector<Map> words;
    for(auto& r:g.relators){auto t=reduced(r);if(!t.empty()&&std::find(words.begin(),words.end(),t)==words.end())words.push_back(t);}
    if(words.empty()){p.caption="No nontrivial relators; the normal closure is trivial.";return p;}
    auto add=[&](Map word){
        word=reduced(word);
        if(std::none_of(p.samples.begin(),p.samples.end(),[&](auto& s){return s.word==word;}))
            p.samples.push_back({GroupConstructions::wordLabel(word),{},word});
    };
    add(words[0]);Map inverse;for(auto it=words[0].rbegin();it!=words[0].rend();++it)inverse.push_back(-*it);add(inverse);
    Map conjugate{g.presentationRank>1?2:1};conjugate.insert(conjugate.end(),words[0].begin(),words[0].end());conjugate.push_back(-conjugate.front());add(conjugate);
    if(words.size()>1){add(words[1]);Map product=words[0];product.insert(product.end(),words[1].begin(),words[1].end());add(product);}
    p.samples.push_back(omitted());return p;
}
inline std::optional<Preview> family(const Workspace& w,const Group& g){
    using namespace GroupConstructions;
    if(!g.abstract()||!g.homKind||!w.objects.contains(g.homSource)||!w.objects.contains(g.homTarget))return {};
    Preview p{Kind::MapFamily,"",""};
    switch(g.homKind){
    case Aut:
        p.formula="\\alpha:G\\to G,\\;\\alpha^{-1}\\in\\mathrm{Hom}(G,G)";
        p.caption="Automorphisms under composition.";
        p.samples={{"\\mathrm{id}",{},{}},{"\\alpha",{},{}},{"\\alpha^{-1}",{},{}},{"\\alpha\\circ\\beta",{},{}},omitted()};break;
    case Inn:
        p.formula="c_g(x)=gxg^{-1}";
        p.caption="Inner automorphisms; different conjugators can induce the same map.";
        p.samples={{"\\mathrm{id}",{},{}},{"c_g",{},{}},{"c_{g^{-1}}",{},{}},{"c_h",{},{}},{"c_{gh}",{},{}},omitted()};break;
    case Out:
        p.formula="\\mathrm{Aut}(G)/\\mathrm{Inn}(G)";
        p.caption="Cosets modulo inner automorphisms; representatives may coincide.";
        p.samples={{"\\mathrm{Inn}(G)",{},{}},{"[\\alpha]",{},{}},{"[\\alpha^{-1}]",{},{}},{"[\\alpha\\circ\\beta]",{},{}},omitted()};break;
    case Hom:case End:
        p.formula=g.homKind==End?"f:G\\to G":"f:X\\to Y";
        p.caption=g.homKind==End?"Endomorphisms; composition is defined.":"Morphism family; the elements are maps.";
        p.samples={{"f",{},{}},{"g",{},{}},{"h",{},{}},omitted()};
        if(g.homKind==End)p.samples={{"\\mathrm{id}",{},{}},{"f",{},{}},{"f\\circ f",{},{}},{"f\\circ g",{},{}},omitted()};
        break;
    default:return {};
    }
    return p;
}
inline std::optional<Preview> preview(const Workspace& w,int id){
    const auto& g=w.objects.at(id);
    if(auto p=presentation(g))return p;
    if(auto p=groupProduct(w,id))return p;
    return family(w,g);
}
}
