#pragma once
#include "MathSceneIO.h"

// A finite indexing category is a model, not just a collection of node labels.
// Free path categories are generated only on DAGs. A finite cyclic presentation
// is admitted only through an explicit known relation table (the presets below).
namespace CategoryDiagram {
using Algebra::Map;
using Algebra::Morph;
using Algebra::Workspace;
using S=std::string;
constexpr int maxObjects=12,maxGenerators=24,maxMorphisms=128,maxRecords=24;
struct Generator {S name;int from=0,to=0;bool operator==(const Generator&)const=default;};
enum Presentation {FreeDAG,Idempotent,Involution};
struct Category {
    S name="J";
    std::vector<S> objects{"0","1"};
    std::vector<Generator> generators;
    int presentation=FreeDAG;
    bool operator==(const Category&)const=default;
};
struct Path {int from=0,to=0;Map word;S name;};
struct Table {
    std::vector<Path> arrows;
    Map identities,generators;
    std::vector<Map> composition; // composition[f][g] = g after f, -1 if not composable
    bool lawful()const{
        int n=int(arrows.size()),o=int(identities.size());
        if(composition.size()!=arrows.size())return false;
        for(auto& row:composition)if(row.size()!=arrows.size())return false;
        for(int i=0;i<o;i++){
            int e=identities[i];if(e<0||e>=n||arrows[e].from!=i||arrows[e].to!=i)return false;
        }
        for(int f=0;f<n;f++){
            auto a=arrows[f];if(a.from<0||a.to<0||a.from>=o||a.to>=o)return false;
            if(composition[identities[a.from]][f]!=f||composition[f][identities[a.to]]!=f)return false;
            for(int g=0;g<n;g++){
                int k=composition[f][g];
                if(a.to!=arrows[g].from){if(k!=-1)return false;continue;}
                if(k<0||k>=n||arrows[k].from!=a.from||arrows[k].to!=arrows[g].to)return false;
            }
        }
        for(int f=0;f<n;f++)for(int g=0;g<n;g++)if(composition[f][g]>=0)
            for(int h=0;h<n;h++)if(composition[g][h]>=0&&
                composition[composition[f][g]][h]!=composition[f][composition[g][h]])return false;
        return true;
    }
};
inline Table build(const Category& c){
    int n=int(c.objects.size());
    if(n>maxObjects||c.generators.size()>maxGenerators||c.presentation<FreeDAG||c.presentation>Involution)
        throw std::invalid_argument("Index category exceeds supported bounds");
    if(c.presentation!=FreeDAG){
        if(n!=1||c.generators.size()!=1||c.generators[0].from||c.generators[0].to)
            throw std::invalid_argument("Invalid one-object relation category");
        Table t;
        t.arrows={{0,0,{},"id_{"+c.objects[0]+"}"},{0,0,{0},c.generators[0].name}};
        t.identities={0};t.generators={1};t.composition={{0,1},{1,c.presentation==Idempotent?1:0}};return t;
    }
    std::vector<Map> outgoing(n);Map indegree(n);
    for(int i=0;i<int(c.generators.size());i++){
        auto& e=c.generators[i];if(e.from<0||e.to<0||e.from>=n||e.to>=n)throw std::invalid_argument("Missing generator endpoint");
        outgoing[e.from].push_back(i);indegree[e.to]++;
    }
    Map queue;for(int i=0;i<n;i++)if(!indegree[i])queue.push_back(i);
    for(size_t j=0;j<queue.size();j++)for(int e:outgoing[queue[j]])if(!--indegree[c.generators[e].to])queue.push_back(c.generators[e].to);
    if(int(queue.size())!=n)throw std::invalid_argument("A free category on a directed cycle is infinite; use a relation preset");
    Table t;
    auto add=[&](Path p){
        if(t.arrows.size()>=maxMorphisms)throw std::invalid_argument("Too many paths in finite index category");
        int id=int(t.arrows.size());t.arrows.push_back(std::move(p));return id;
    };
    for(int i=0;i<n;i++)t.identities.push_back(add({i,i,{},"id_{"+c.objects[i]+"}"}));
    std::map<Map,int> paths;
    for(int i=0;i<int(c.generators.size());i++){
        auto& e=c.generators[i];int k=add({e.from,e.to,{i},e.name});t.generators.push_back(k);paths[{i}]=k;
    }
    for(size_t j=0;j<t.arrows.size();j++){
        auto p=t.arrows[j];if(p.word.empty())continue;
        for(int i:outgoing[p.to]){
            auto word=p.word;word.push_back(i);if(paths.contains(word))continue;
            auto& e=c.generators[i];int k=add({p.from,e.to,word,e.name+"\\circ "+p.name});paths[std::move(word)]=k;
        }
    }
    t.composition.assign(t.arrows.size(),Map(t.arrows.size(),-1));
    for(int f=0;f<int(t.arrows.size());f++)for(int g=0;g<int(t.arrows.size());g++){
        auto& a=t.arrows[f];auto& b=t.arrows[g];if(a.to!=b.from)continue;
        if(a.word.empty())t.composition[f][g]=g;
        else if(b.word.empty())t.composition[f][g]=f;
        else{auto word=a.word;word.insert(word.end(),b.word.begin(),b.word.end());t.composition[f][g]=paths.at(word);}
    }
    return t;
}
inline Category preset(int shape){
    Category c;
    switch(shape){
        case 0:c.objects={};break;
        case 1:c.objects={"0","1"};break;
        case 2:c.objects={"0","1","2"};c.generators={{"a",0,2},{"b",1,2}};break;
        case 3:c.objects={"0","1","2"};c.generators={{"a",0,1},{"b",0,2}};break;
        case 4:c.objects={"0","1"};c.generators={{"a",0,1},{"b",0,1}};break;
        case 5:c.objects={"0","1","2"};c.generators={{"a",0,1},{"b",1,2}};break;
        case 6:c.objects={"*"};c.generators={{"e",0,0}};c.presentation=Idempotent;break;
        case 7:c.objects={"*"};c.generators={{"s",0,0}};c.presentation=Involution;break;
        default:throw std::invalid_argument("Unknown index shape");
    }
    return c;
}
struct Functor {
    S name="F";
    int index=0;
    Morph target=Morph::Function;
    int targetIndex=-1; // -1: mathematical workspace; otherwise another finite category
    Map objects,arrows; // indexed positions, not a set; identical images permitted
    bool operator==(const Functor&)const=default;
};
struct Records {
    std::vector<Category> categories;
    std::vector<Functor> functors;
    bool operator==(const Records&)const=default;
    void reset(int i){
        for(auto& f:functors)if(f.index==i||f.targetIndex==i){f.objects.assign(categories[f.index].objects.size(),0);f.arrows.assign(categories[f.index].generators.size(),0);}
    }
    void deleteCategory(int i){
        categories.erase(categories.begin()+i);
        std::erase_if(functors,[&](auto& f){return f.index==i||f.targetIndex==i;});
        for(auto& f:functors){if(f.index>i)f.index--;if(f.targetIndex>i)f.targetIndex--;}
    }
    void prune(const Workspace& w){
        for(auto& f:functors)if(f.targetIndex<0){
            for(int& id:f.objects)if(id&&!w.objects.contains(id))id=0;
            for(int& id:f.arrows)if(id&&!w.arrows.contains(id))id=0;
        }
    }
};
inline Functor createFunctor(const Category& c,int index){
    Functor f;f.index=index;f.objects.resize(c.objects.size());f.arrows.resize(c.generators.size());return f;
}
enum Evidence {Incomplete,Invalid,Symbolic,Checked};
struct Status {Evidence evidence=Incomplete;S message;};
inline const char* evidenceName(Evidence e){
    switch(e){case Checked:return "Checked";case Symbolic:return "Typed, symbolic / unchecked";case Invalid:return "Invalid";default:return "Incomplete";}
}
inline bool exactArrow(const Workspace& w,int id,Morph target){
    auto& a=w.arrows.at(id);auto& x=w.objects.at(a.from);auto& y=w.objects.at(a.to);
    return (!a.image.empty()||a.emptyMap)&&!x.abstract()&&!y.abstract()&&Algebra::validMap(x,y,a.image,target);
}
inline bool typedObject(const Workspace& w,const Functor& f,int id){
    if(!w.objects.contains(id)||f.target==Morph::Formal)return false;
    auto& g=w.objects.at(id);
    const Algebra::Group* module=&g;
    if(f.target==Morph::Module)for(int k:f.objects)if(k&&w.objects.contains(k)){module=&w.objects.at(k);break;}
    return Categorical::supports(g,f.target,module);
}
inline bool typedArrow(const Workspace& w,const Category& c,const Functor& f,int j,int id){
    if(!w.arrows.contains(id)||j<0||j>=int(c.generators.size()))return false;
    auto& e=c.generators[j];auto& a=w.arrows.at(id);
    return f.objects.at(e.from)==a.from&&f.objects.at(e.to)==a.to&&Categorical::forgets(a.type,f.target);
}
inline Status validate(const Workspace& w,const Category& c,const Functor& f){
    if(f.objects.size()!=c.objects.size()||f.arrows.size()!=c.generators.size()||f.target==Morph::Formal)
        return {Invalid,"Functor assignment dimensions or target category are invalid"};
    try{build(c);}catch(const std::exception& e){return {Invalid,e.what()};}
    bool exact=true;
    for(int i:f.objects){
        if(!i)return {Incomplete,"Assign all index objects"};
        if(!typedObject(w,f,i))return {Invalid,"Object is missing or not in the selected target category"};
        exact&=!w.objects.at(i).abstract();
    }
    if(f.target==Morph::Module&&f.objects.empty())
        return {Invalid,"An empty module diagram needs a specified scalar ring"};
    for(int j=0;j<int(f.arrows.size());j++){
        int id=f.arrows[j];
        if(!id)return {Incomplete,"Assign all generating morphisms"};
        if(!typedArrow(w,c,f,j,id))return {Invalid,"Generating morphism has wrong endpoints or type"};
        auto& a=w.arrows.at(id);
        bool finite=exactArrow(w,id,f.target);
        if((!a.image.empty()||a.emptyMap)&&!finite)return {Invalid,"Assigned finite map does not preserve the target structure"};
        if(!finite&&a.image.empty()&&a.path.empty()&&a.from!=a.to)return {Invalid,"Non-endomorphism cannot be an identity"};
        exact&=finite;
    }
    // A free path category has no relations beyond identity and composition;
    // images of longer paths are forced composites of the assigned generators.
    // The cyclic presets impose an extra non-free relation which must hold.
    if(c.presentation!=FreeDAG){
        auto& a=w.arrows.at(f.arrows[0]);
        if(!exact){
            if(a.path.empty()&&a.from==a.to)return {Symbolic,"Identity satisfies the relation; carrier is symbolic"};
            return {Invalid,"Cannot verify the category relation for a symbolic generator"};
        }
        for(int i=0;i<int(a.image.size());i++){
            int twice=a.image[a.image[i]],want=c.presentation==Idempotent?a.image[i]:i;
            if(twice!=want)return {Invalid,c.presentation==Idempotent?"F(e) is not idempotent":"F(s) is not an involution"};
        }
    }
    return exact?Status{Checked,"All identities, compositions and assigned finite maps are valid"}:
        Status{Symbolic,"Generator types are valid; arbitrary symbolic rules are unchecked"};
}
// Materialize the assigned image of an index morphism, without creating an
// identity/composite arrow in the workspace merely to preview a functor.
inline std::optional<Map> finiteImage(const Workspace& w,const Category& c,const Functor& f,int k){
    auto status=validate(w,c,f);if(status.evidence!=Checked)return {};
    auto t=build(c);auto& a=t.arrows.at(k);
    Map value(w.objects.at(f.objects[a.from]).size());std::iota(value.begin(),value.end(),0);
    for(int j:a.word)for(int& x:value)x=w.arrows.at(f.arrows[j]).image.at(x);
    return value;
}
// Images in a second finite category are one-based indices (zero unset).
inline std::optional<Map> categoryImages(const Category& src,const Category& dst,const Functor& f,Status& status){
    auto a=build(src),b=build(dst);
    if(f.objects.size()!=src.objects.size()||f.arrows.size()!=src.generators.size()){
        status={Invalid,"Functor assignment dimensions are wrong"};return {};
    }
    for(int id:f.objects)if(!id){status={Incomplete,"Assign all index objects"};return {};}
        else if(id<1||id>int(dst.objects.size())){status={Invalid,"Missing target object"};return {};}
    for(int j=0;j<int(f.arrows.size());j++){
        int id=f.arrows[j]-1;
        if(id==-1){status={Incomplete,"Assign all generating morphisms"};return {};}
        if(id<0||id>=int(b.arrows.size())||b.arrows[id].from!=f.objects[src.generators[j].from]-1||
            b.arrows[id].to!=f.objects[src.generators[j].to]-1){status={Invalid,"Wrong target morphism endpoints"};return {};}
    }
    Map image;
    for(auto& p:a.arrows){
        int k=b.identities[f.objects[p.from]-1];
        for(int j:p.word){k=b.composition[k][f.arrows[j]-1];if(k<0){status={Invalid,"Uncomposable image"};return {};}}
        image.push_back(k);
    }
    for(int i=0;i<int(a.arrows.size());i++)for(int j=0;j<int(a.arrows.size());j++)if(a.composition[i][j]>=0&&
        b.composition[image[i]][image[j]]!=image[a.composition[i][j]]){
        status={Invalid,"Functor does not preserve the composition table"};return {};
    }
    status={Checked,"Identity and every composable pair checked in the target category"};return image;
}
struct Cone {int apex=0;Map legs;};
struct ConeResult {std::optional<Cone> universal;bool exhaustive=false;S message;};
inline ConeResult findCone(const Category& src,const Category& dst,const Functor& f,bool colimit){
    Status status;auto im=categoryImages(src,dst,f,status);
    if(!im)return {{},false,status.message};
    auto a=build(src),b=build(dst);std::vector<Cone> cones;int budget=120000;
    auto commute=[&](const Map& legs){
        for(int j=0;j<int(src.generators.size());j++){
            auto& e=src.generators[j];int k=(*im)[a.generators[j]];
            if(!colimit&&b.composition[legs[e.from]][k]!=legs[e.to])return false;
            if(colimit&&b.composition[k][legs[e.to]]!=legs[e.from])return false;
        }
        return true;
    };
    for(int apex=0;apex<int(dst.objects.size());apex++){
        Map legs;auto enumerate=[&](auto&& self,int i)->void{
            if(--budget<0)return;
            if(i==int(src.objects.size())){
                if(commute(legs))cones.push_back({apex,legs});return;
            }
            int target=f.objects[i]-1;
            for(int k=0;k<int(b.arrows.size())&&budget>=0;k++){
                auto& p=b.arrows[k];if(p.from!=(colimit?target:apex)||p.to!=(colimit?apex:target))continue;
                legs.push_back(k);self(self,i+1);legs.pop_back();
            }
        };
        enumerate(enumerate,0);if(budget<0)return {{},false,"Cone search exceeded its budget; no conclusion"};
    }
    for(auto& candidate:cones){
        bool universal=true;
        for(auto& test:cones){
            int count=0;
            for(int k=0;k<int(b.arrows.size());k++){
                if(--budget<0)return {{},false,"Universality search exceeded its budget; no conclusion"};
                auto& p=b.arrows[k];if(p.from!=(colimit?candidate.apex:test.apex)||p.to!=(colimit?test.apex:candidate.apex))continue;
                bool compatible=true;
                for(size_t i=0;i<candidate.legs.size();i++){
                    int value=colimit?b.composition[candidate.legs[i]][k]:b.composition[k][candidate.legs[i]];
                    if(value!=test.legs[i]){compatible=false;break;}
                }
                if(compatible&&++count>1)break;
            }
            if(count!=1){universal=false;break;}
        }
        if(universal)return {candidate,true,"All cones and unique mediators verified"};
    }
    return {{},true,colimit?"No colimit exists in this finite target category":"No limit exists in this finite target category"};
}
using Json=nlohmann::json;
inline Json encode(Records r,const Workspace& w){
    r.prune(w);Json cats=Json::array(),fs=Json::array();
    for(auto& c:r.categories){
        Json edges=Json::array();for(auto& a:c.generators)edges.push_back({a.name,a.from,a.to});
        cats.push_back({{"name",c.name},{"objects",c.objects},{"generators",edges},{"presentation",c.presentation}});
    }
    for(auto& f:r.functors)fs.push_back({{"name",f.name},{"index",f.index},{"target",int(f.target)},{"targetIndex",f.targetIndex},{"objects",f.objects},{"arrows",f.arrows}});
    return {{"categories",cats},{"functors",fs}};
}
inline Records decode(const Json& j,const Workspace& w){
    using namespace MathSceneIO;
    Records out;
    auto& cs=j.at("categories");require(cs.is_array()&&cs.size()<=maxRecords,"Too many index categories");
    for(auto& row:cs){
        Category c;text(row.at("name"),256);c.name=row.at("name").get<S>();
        auto& os=row.at("objects");require(os.is_array()&&os.size()<=maxObjects,"Too many category objects");
        c.objects.clear();for(auto& name:os){text(name,256);c.objects.push_back(name.get<S>());}
        c.presentation=integer(row.at("presentation"),FreeDAG,Involution);
        auto& es=row.at("generators");require(es.is_array()&&es.size()<=maxGenerators,"Too many category generators");
        for(auto& e:es){require(e.is_array()&&e.size()==3,"Invalid category generator");text(e.at(0),256);
            c.generators.push_back({e.at(0).get<S>(),integer(e.at(1),0,int(c.objects.size())-1),integer(e.at(2),0,int(c.objects.size())-1)});}
        require(build(c).lawful(),"Category axioms failed");out.categories.push_back(std::move(c));
    }
    auto& fs=j.at("functors");require(fs.is_array()&&fs.size()<=maxRecords,"Too many functors");
    for(auto& row:fs){
        Functor f;text(row.at("name"),256);f.name=row.at("name").get<S>();
        f.index=integer(row.at("index"),0,int(out.categories.size())-1);
        f.target=Morph(integer(row.at("target"),0,int(Morph::Module)));
        if(row.contains("targetIndex"))f.targetIndex=integer(row.at("targetIndex"),-1,int(out.categories.size())-1);
        auto& c=out.categories[f.index];integers(row.at("objects"),maxObjects,0,100000000);integers(row.at("arrows"),maxGenerators,0,100000000);
        f.objects=row.at("objects").get<Map>();f.arrows=row.at("arrows").get<Map>();
        require(f.objects.size()==c.objects.size()&&f.arrows.size()==c.generators.size(),"Invalid functor assignment size");
        if(f.targetIndex<0){
            for(int id:f.objects)require(!id||w.objects.contains(id),"Missing functor object");
            for(int id:f.arrows)require(!id||w.arrows.contains(id),"Missing functor arrow");
        }else{
            auto& dst=out.categories[f.targetIndex];auto table=build(dst);
            for(int id:f.objects)require(id>=0&&id<=int(dst.objects.size()),"Missing category functor object");
            for(int id:f.arrows)require(id>=0&&id<=int(table.arrows.size()),"Missing category functor arrow");
        }
        // Invalid or incomplete user drafts are durable, but never promoted to
        // checked functors. A changed map is revalidated against the category.
        out.functors.push_back(std::move(f));
    }
    return out;
}
}
