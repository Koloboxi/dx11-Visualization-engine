// Versioned, pointer-free scene documents. Only model data crosses disk;
// transient GUI state and arbitrary code execution are never deserialized.
#pragma once
#include "AtlasSemantics.h"
#include "AtlasMapEdits.h"
#include "FiniteDiagram.h"
#include "GroupConstructions.h"
#include "../external/json.hpp"
#include <fstream>
#include <filesystem>
#include <limits>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace Algebra {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Group,kind,n,m,a,b,x,y,alias,structure,scalars,action,parent,
    embedding,products,generators,labels,tex,rank,freeWord,freeBasis,symbolicFree,integerStep,base,form,
    lo,hi,divisor,subgroup,ambient,unionSet,ringProducts,ringUnit,constructionKind,constructionCategory,
    constructionFactors,constructionArrows,constructionExact,constructionEdges,emptySet,graphOf,detachedConstruction,basisBlocks,fullDefinition,
    presentationRank,relators,presentedGenerators,homSource,homTarget,homCategory,homKind,domainRestrictions)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(BasisTerm,source,target,coefficient,stride,shift,only)
inline void to_json(nlohmann::json& j,const Arrow& f){
    std::vector<std::string> coordinates;for(auto& p:f.coordinateFormulas)coordinates.push_back(p.source);
    j={{"from",f.from},{"to",f.to},{"image",f.image},{"path",f.path},{"first",f.first},{"second",f.second},
       {"type",int(f.type)},{"basisRule",f.basisRule},{"columns",f.columns},{"rules",f.rules},{"polynomial",f.polynomial},
       {"formula",f.formula.source},{"coordinateFormulas",coordinates},{"relation",int(f.relation)},{"regular",f.regular},
       {"representatives",f.representatives},{"projection",f.projection},{"generatorInclusion",f.generatorInclusion},
       {"emptyMap",f.emptyMap},{"universalKind",f.universalKind},{"universalObject",f.universalObject},{"universalLegs",f.universalLegs}};
}
inline void from_json(const nlohmann::json& j,Arrow& f){
    j.at("from").get_to(f.from);j.at("to").get_to(f.to);j.at("image").get_to(f.image);j.at("path").get_to(f.path);
    j.at("first").get_to(f.first);j.at("second").get_to(f.second);j.at("type").get_to(f.type);
    if(j.contains("basisRule"))j.at("basisRule").get_to(f.basisRule);
    j.at("columns").get_to(f.columns);j.at("rules").get_to(f.rules);j.at("polynomial").get_to(f.polynomial);
    auto formula=j.at("formula").get<std::string>();if(!formula.empty()){
        f.formula=RealMath::Formula(formula);if(!f.formula.valid())throw std::runtime_error("Invalid real formula");
    }
    if(j.contains("coordinateFormulas"))for(auto& item:j.at("coordinateFormulas")){
        auto p=RealMath::Formula(item.get<std::string>(),26);
        if(!p.valid())throw std::runtime_error("Invalid coordinate formula");
        f.coordinateFormulas.push_back(std::move(p));
    }
    j.at("relation").get_to(f.relation);j.at("regular").get_to(f.regular);
    j.at("representatives").get_to(f.representatives);j.at("projection").get_to(f.projection);
    j.at("generatorInclusion").get_to(f.generatorInclusion);
    f.emptyMap=j.value("emptyMap",false);f.universalKind=j.value("universalKind",0);f.universalObject=j.value("universalObject",0);
    f.universalLegs=j.value("universalLegs",Map{});
}
}
namespace MathSceneIO {
using Json=nlohmann::json;
using namespace Algebra;
inline void require(bool test,const char* why){if(!test)throw std::runtime_error(why);}
inline int integer(const Json& j,int lower,int upper){
    require(j.is_number_integer(),"Expected integer");
    if(j.is_number_unsigned())require(j.get<uint64_t>()<=uint64_t(std::max(0,upper)),"Integer out of range");
    auto n=j.get<int64_t>();require(n>=lower&&n<=upper,"Integer out of range");return int(n);
}
inline float number(const Json& j,float lower,float upper){
    require(j.is_number(),"Expected number");double n=j.get<double>();
    require(std::isfinite(n)&&n>=lower&&n<=upper,"Number out of range");return float(n);
}
inline void text(const Json& j,size_t limit=65536){require(j.is_string()&&j.get_ref<const std::string&>().size()<=limit,"Invalid text");}
inline void integers(const Json& j,size_t limit,int low,int high){
    require(j.is_array()&&j.size()<=limit,"Invalid integer array");
    for(auto& n:j)integer(n,low,high);
}
inline void validateGroup(const Json& j,Group& g){
    for(auto key:{"n","m"})integer(j.at(key),1,4096);
    integer(j.at("kind"),0,int(Kind::Tabulated));integer(j.at("structure"),0,int(Structure::Ideal));
    integer(j.at("form"),0,int(Form::Category));integer(j.at("rank"),-1,128);
    for(auto key:{"parent","freeBasis","subgroup","ambient"})integer(j.at(key),0,100000000);
    integer(j.at("integerStep"),0,1000000);integer(j.at("action"),0,2);integer(j.at("scalars"),0,4096);
    for(auto key:{"alias","tex","base","divisor"})text(j.at(key));
    number(j.at("x"),-100000,100000);number(j.at("y"),-100000,100000);
    number(j.at("lo"),-1e9f,1e9f);number(j.at("hi"),-1e9f,1e9f);
    require(int64_t(j.at("n").get<int>())*j.at("m").get<int>()<=4096,"Carrier too large");
    if(j.contains("basisBlocks"))integer(j.at("basisBlocks"),1,256);
    if(j.contains("presentationRank"))integer(j.at("presentationRank"),0,26);
    if(j.contains("homKind"))integer(j.at("homKind"),0,5);
    if(j.contains("homCategory"))integer(j.at("homCategory"),0,int(Morph::Formal));
    for(auto key:{"homSource","homTarget"})if(j.contains(key))integer(j.at(key),0,100000000);
    if(j.contains("relators"))require(j.at("relators").is_array()&&j.at("relators").size()<=32,"Too many relations");
    if(j.contains("domainRestrictions"))integer(j.at("domainRestrictions"),0,OpenLower|OpenUpper|ExcludeZero);
    g=j.get<Group>();
    // Version 1 archives before typed bounds stored closure in original TeX.
    // Normalize once at import. New archives retain explicit flags even
    // when TeX is a non-descriptive display name.
    g.migrateLegacyNumberCarrier();
    int n=g.size();
    integer(j.at("a"),0,std::max(0,n-1));integer(j.at("b"),0,std::max(0,n-1));
    require(!g.emptySet||(g.kind==Kind::Cyclic&&g.n==1&&g.m==1&&g.set()&&g.labels.empty()),"Invalid empty set");
    require(!g.abstract()||n==1,"Invalid abstract carrier");
    require(g.kind!=Kind::Dihedral||g.m==2,"Invalid dihedral carrier");
    require(g.abstract()||g.set()||n<=512,"Finite algebraic carrier exceeds supported size");
    require(g.abstract()||!g.ring()||(g.kind==Kind::Cyclic&&g.m==1&&g.ringProducts.empty())||
        (g.kind==Kind::Tabulated&&!g.ringProducts.empty()),"Unsupported finite ring structure");
    if(j.contains("ringUnit"))integer(j.at("ringUnit"),-1,n-1);
    if(j.contains("ringProducts"))integers(j.at("ringProducts"),128*128,0,n-1);
    if(j.contains("constructionKind"))integer(j.at("constructionKind"),0,5);
    if(j.contains("detachedConstruction"))integer(j.at("detachedConstruction"),0,5);
    require(!g.detachedConstruction||!g.constructionKind,"A detached snapshot cannot retain current construction metadata");
    if(j.contains("constructionCategory"))integer(j.at("constructionCategory"),0,int(Morph::Formal));
    if(j.contains("constructionFactors"))integers(j.at("constructionFactors"),32,1,100000000);
    if(j.contains("constructionArrows"))integers(j.at("constructionArrows"),32,1,100000000);
    require(g.constructionKind>2||!g.constructionKind||g.constructionFactors.size()>=2,"Invalid categorical construction");
    if(j.contains("constructionEdges"))integers(j.at("constructionEdges"),1536,0,100000000);
    if(j.contains("graphOf"))integer(j.at("graphOf"),0,100000000);
    require(g.constructionKind>2||g.constructionEdges.empty()&&!g.graphOf,"Unexpected indexed diagram metadata");
    require(!g.freeWord||(g.abstract()&&g.rank>0&&g.rank<=26),"Invalid free group rank");
    require(!g.symbolicFree||(g.abstract()&&!g.freeWord),"Invalid symbolic free group");
    require(!g.module()||g.abstract()||g.scalars>0,"Invalid scalar ring");
    require(g.lo<=g.hi,"Reversed interval");
    if(g.presentationRank){
        require(g.structure==Structure::Group&&(g.abstract()||g.kind==Kind::Tabulated),"Invalid presented group");
        for(auto& relation:j.at("relators")){
            integers(relation,256,-g.presentationRank,g.presentationRank);
            for(auto& k:relation)require(k!=0,"Invalid generator letter");
        }
        integers(j.at("presentedGenerators"),26,0,n-1);
        require(g.presentedGenerators.size()==size_t(g.abstract()?0:g.presentationRank),"Missing generator images");
    }
    integers(j.at("embedding"),4096,0,100000000);
    integers(j.at("generators"),4096,0,std::max(0,n-1));
    require(g.labels.empty()||(!g.abstract()&&g.labels.size()==size_t(n)),"Invalid element labels");
    require(g.embedding.empty()||g.embedding.size()==size_t(n),"Invalid embedding");
    for(auto& label:j.at("labels"))text(label,8192);
    if(g.kind==Kind::Tabulated){
        require(n<=128&&g.products.size()==size_t(n)*n,"Invalid multiplication table size");
        integers(j.at("products"),128*128,0,n-1);
        // All finite group algorithms depend on the identity and termination
        // of order/inverse calculations. Check the actual finite group laws.
        for(int x=0;x<n;x++){
            require(g.mul(0,x)==x&&g.mul(x,0)==x,"Missing identity in table");
            bool inverse=false;for(int y=0;y<n;y++)inverse|=g.mul(x,y)==0&&g.mul(y,x)==0;
            require(inverse,"Missing inverse in table");
            for(int y=0;y<n;y++)for(int z=0;z<n;z++)
                require(g.mul(g.mul(x,y),z)==g.mul(x,g.mul(y,z)),"Nonassociative table");
        }
    }else require(g.products.empty(),"Unexpected multiplication table");
    if(!g.ringProducts.empty()){
        require(!g.abstract()&&g.ring()&&g.kind==Kind::Tabulated&&g.ringUnit>=0&&g.ringProducts.size()==size_t(n)*n,"Invalid finite ring table");
        for(int x=0;x<n;x++){
            require(g.ringMul(g.ringOne(),x)==x&&g.ringMul(x,g.ringOne())==x,"Missing ring unit");
            for(int y=0;y<n;y++){
                require(g.mul(x,y)==g.mul(y,x),"Ring addition is not commutative");
                for(int z=0;z<n;z++){
                    require(g.ringMul(g.ringMul(x,y),z)==g.ringMul(x,g.ringMul(y,z)),"Nonassociative ring multiplication");
                    require(g.ringMul(x,g.mul(y,z))==g.mul(g.ringMul(x,y),g.ringMul(x,z))&&
                            g.ringMul(g.mul(x,y),z)==g.mul(g.ringMul(x,z),g.ringMul(y,z)),"Nondistributive ring multiplication");
                }
            }
        }
    }else require(g.ringUnit==-1,"Unexpected explicit ring unit");
}
inline Workspace graph(const Json& j){
    Workspace w;
    const auto& nodes=j.at("objects");const auto& arrows=j.at("arrows");
    require(nodes.is_array()&&nodes.size()<=512&&arrows.is_array()&&arrows.size()<=4096,"Scene exceeds supported limits");
    uint64_t validationWork=0;
    for(auto& item:nodes){
        int id=integer(item.at("id"),1,100000000);Group g{};auto& data=item.at("data");
        if(integer(data.at("kind"),0,int(Kind::Tabulated))==int(Kind::Tabulated)){
            uint64_t size=uint64_t(integer(data.at("n"),1,4096))*integer(data.at("m"),1,4096);
            require(size<=128,"Multiplication table exceeds supported size");
            validationWork+=size*size*size*(data.contains("ringProducts")&&!data.at("ringProducts").empty()?4:1);require(validationWork<=30000000,"Scene exceeds validation work budget");
        }
        validateGroup(data,g);
        require(w.objects.emplace(id,std::move(g)).second,"Duplicate object ID");
    }
    for(auto& [id,g]:w.objects){
        if(g.homKind){
            require(g.homSource&&g.homTarget&&(g.homKind==1||g.homSource==g.homTarget),"Malformed Hom object");
            if(g.homKind>=4)require(g.homCategory==int(Morph::Group),"Invalid automorphism category");
        }
        if(g.presentationRank&&!g.abstract())for(auto& r:g.relators)
            require(GroupConstructions::substitute(g,g.presentedGenerators,r)==0,"Invalid relation");
        for(int ref:{g.parent,g.freeBasis,g.subgroup,g.ambient,g.homSource,g.homTarget})require(!ref||w.objects.contains(ref),"Missing object reference");
        std::set<int> chain;for(int child=id;child;child=w.objects.at(child).parent)
            require(chain.insert(child).second,"Cyclic subobject tree");
    }
    for(auto& item:arrows){
        int id=integer(item.at("id"),1,100000000);auto& j=item.at("data");
        for(auto key:{"from","to"})integer(j.at(key),1,100000000);
        for(auto key:{"first","second","projection"})integer(j.at(key),0,100000000);
        integer(j.at("type"),0,int(Morph::Formal));integer(j.at("relation"),0,int(Relation::Operation));
        integers(j.at("image"),4096,0,4095);integers(j.at("path"),4096,1,100000000);
        require(j.at("columns").is_array()&&j.at("columns").size()<=4096,"Invalid generator columns");
        for(auto& column:j.at("columns"))integers(column,4096,-1000000,1000000);
        require(j.at("polynomial").is_array()&&j.at("polynomial").size()<=64,"Invalid polynomial");
        for(auto& term:j.at("polynomial"))number(term,-1e9f,1e9f);
        text(j.at("formula"),8192);
        if(j.contains("coordinateFormulas")){
            auto& arr=j.at("coordinateFormulas");require(arr.is_array()&&arr.size()<=26,"Invalid coordinate formulas");
            for(auto& p:arr)text(p,2048);
        }
        require(j.at("rules").is_array()&&j.at("rules").size()<=4096,"Invalid symbolic rules");
        for(auto& v:j.at("rules"))text(v,8192);
        require(j.at("representatives").is_array()&&j.at("representatives").size()<=4096,"Invalid representative pairs");
        for(auto& v:j.at("representatives")){require(v.is_array()&&v.size()==2,"Invalid representative pair");text(v.at(0),8192);text(v.at(1),8192);}
        if(j.contains("universalKind"))integer(j.at("universalKind"),0,6);
        if(j.contains("universalObject"))integer(j.at("universalObject"),0,100000000);
        if(j.contains("universalLegs"))integers(j.at("universalLegs"),32,0,100000000);
        if(j.contains("basisRule")){
            auto& terms=j.at("basisRule");
            require(terms.is_array()&&terms.size()<=256,"Invalid linear rule");
            for(auto& t:terms)for(auto field:{"source","target","coefficient","stride","shift","only"})
                integer(t.at(field),-1000000,1000000);
        }
        Arrow f=j.get<Arrow>();
        require(w.objects.contains(f.from)&&w.objects.contains(f.to),"Missing arrow endpoint");
        auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
        if(!f.basisRule.empty()){
            require((f.type==Morph::Module?Categorical::sameScalars(a,b):f.type==Morph::Group)&&
                !f.first&&!f.second&&f.path==Map{id}&&f.image.empty()&&f.columns.empty()&&f.rules.empty()&&
                f.coordinateFormulas.empty()&&!f.formula.valid()&&f.polynomial.empty()&&validBasisRule(a,b,f.basisRule),
                "Invalid linear map on generators");
        }
        if(!f.coordinateFormulas.empty()){
            require(coordinateFormulaEndpoints(a,b)&&f.type==Morph::Function&&!f.first&&!f.second&&!f.path.empty()&&
                f.image.empty()&&f.columns.empty()&&f.polynomial.empty()&&!f.formula.valid()&&int(f.coordinateFormulas.size())==b.rank&&
                std::all_of(f.coordinateFormulas.begin(),f.coordinateFormulas.end(),[&](auto& p){return p.valid()&&p.variablesUsed()<=a.rank;}),
                "Invalid coordinate-function endpoints or dimension");
        }
        require(!f.emptyMap||(a.emptySet&&!b.abstract()&&f.type==Morph::Function&&f.image.empty()),"Invalid empty function");
        if(!f.image.empty()||f.emptyMap){
            validationWork+=f.type==Morph::Function?a.size():uint64_t(a.size())*a.size();
            require(validationWork<=30000000,"Scene exceeds validation work budget");
            require(validMap(a,b,f.image,f.type),"Invalid finite map");
        }
        for(auto& column:f.columns){
            if(b.freeWord)for(int x:column)require(x&&std::abs(x)<=b.rank,"Invalid word letter");
            if(!b.abstract())require(column.size()==1&&column[0]>=0&&column[0]<b.size(),"Invalid generator image");
            if(b.abstract()&&b.rank>0&&!b.freeWord)require(column.size()==size_t(b.rank),"Invalid vector dimension");
        }
        require(w.arrows.emplace(id,std::move(f)).second,"Duplicate arrow ID");
    }
    for(auto& [id,f]:w.arrows){
        require(!f.projection||w.arrows.contains(f.projection),"Missing quotient projection");
        for(int k:f.path)require(w.arrows.contains(k),"Missing arrow path");
        require((f.first==0)==(f.second==0),"Incomplete composition");
        if(f.first){
            require(f.first<id&&f.second<id&&w.arrows.contains(f.first)&&w.arrows.contains(f.second),"Cyclic or missing composition");
            auto& a=w.arrows.at(f.first);auto& b=w.arrows.at(f.second);
            require(a.from==f.from&&a.to==b.from&&b.to==f.to,"Composition endpoint mismatch");
            auto expected=w.composite(f.first,f.second,id);
            require(expected.image==f.image&&expected.path==f.path,"Stale composition");
        }
        if(f.generatorInclusion)require(f.relation==Relation::Inclusion&&w.objects.at(f.to).freeBasis==f.from,
            "Invalid generator inclusion");
    }
    for(auto& [id,g]:w.objects){
        if(g.constructionKind){
            validationWork+=uint64_t(g.size())*g.size();require(validationWork<=30000000,"Categorical validation exceeds work budget");
        }
        // Older scenes stored countable sums and their canonical legs as text.
        if(!g.rank&&g.constructionCategory==int(Morph::Module)&&(g.constructionKind==Categorical::Product||
            g.constructionKind==Categorical::Coproduct)&&Categorical::validConstruction(w,id)){
            if(int blocks=Categorical::countableBlocks(w,g.constructionFactors)){
                g.rank=-1;g.basisBlocks=blocks;g.form=Form::Module;
                for(size_t i=0;i<g.constructionArrows.size();i++){
                    int k=g.constructionArrows[i];auto& leg=w.arrows.at(k);
                    leg.rules.clear();leg.basisRule=Categorical::basisLeg(w,g,i);
                }
            }
        }
        require(g.constructionKind==FiniteDiagram::Graph?FiniteDiagram::validGraph(w,id):g.constructionKind>=FiniteDiagram::Limit?FiniteDiagram::validDiagramConstruction(w,id):Categorical::validConstruction(w,id),"Invalid categorical construction");
    }
    for(auto& [id,f]:w.arrows){
        if(f.universalKind){
            auto n=w.objects.at(f.from).size();validationWork+=uint64_t(n)*n;
            require(validationWork<=30000000,"Universal-map validation exceeds work budget");
        }
        require(f.universalKind>=FiniteDiagram::LimitMediator?FiniteDiagram::validMediator(w,id):Categorical::validMediator(w,id),"Invalid universal mediator");
    }
    w.nextObject=integer(j.at("nextObject"),1,100000001);w.nextArrow=integer(j.at("nextArrow"),1,100000001);
    require(w.objects.empty()||w.nextObject>w.objects.rbegin()->first,"Invalid next object ID");
    require(w.arrows.empty()||w.nextArrow>w.arrows.rbegin()->first,"Invalid next arrow ID");return w;
}
inline Json graph(const Workspace& w){
    Json j={{"objects",Json::array()},{"arrows",Json::array()},{"nextObject",w.nextObject},{"nextArrow",w.nextArrow}};
    for(auto& [id,g]:w.objects)j["objects"].push_back({{"id",id},{"data",g}});
    for(auto& [id,f]:w.arrows)j["arrows"].push_back({{"id",id},{"data",f}});
    return j;
}
inline Json document(const Workspace& w,Json settings=Json::object()){
    return {{"format","DX11 Math Scene"},{"version",1},{"workspace",graph(w)},{"document",std::move(settings)}};
}
inline Workspace decode(const Json& j){
    require(j.at("format")=="DX11 Math Scene"&&integer(j.at("version"),1,1)==1,"Unsupported scene version");
    require(j.at("document").is_object(),"Invalid document settings");
    return graph(j.at("workspace"));
}
inline Json read(const std::filesystem::path& path){
    require(std::filesystem::file_size(path)<=16u*1024u*1024u,"Scene file too large");
    std::ifstream in(path,std::ios::binary);require(bool(in),"Cannot open scene");
    return Json::parse(in,[](int depth,Json::parse_event_t,Json&){require(depth<=48,"Scene nesting too deep");return true;});
}
inline void write(const std::filesystem::path& path,const Json& j,bool overwrite=false){
    namespace fs=std::filesystem;
    require(overwrite||!fs::exists(path),"Scene already exists");
    auto encoded=j.dump(2);require(encoded.size()<=16u*1024u*1024u,"Scene file too large");
    fs::create_directories(path.parent_path());auto tmp=path;
    tmp+="."+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".tmp";
    try{
        std::ofstream out(tmp,std::ios::binary|std::ios::trunc);out.write(encoded.data(),encoded.size());out.close();
        require(bool(out),"Cannot write scene");
        require(overwrite||!fs::exists(path),"Scene already exists");
#ifdef _WIN32
        DWORD flags=MOVEFILE_WRITE_THROUGH|(overwrite?MOVEFILE_REPLACE_EXISTING:0);
        require(MoveFileExW(tmp.c_str(),path.c_str(),flags)!=0,"Cannot replace saved scene");
#else
        if(overwrite)fs::rename(tmp,path);
        else{fs::create_hard_link(tmp,path);fs::remove(tmp);} // atomic no-clobber publication
#endif
    }catch(...){std::error_code ec;fs::remove(tmp,ec);throw;}
}
inline std::filesystem::path directory(){return AtlasMapEdits::file("scene").parent_path().parent_path()/"Scenes";}
inline std::filesystem::path location(const std::string& name){
    require(!name.empty()&&name.size()<=160&&name!="."&&name!=".."&&name.back()!='.'&&name.back()!=' ',"Invalid scene name");
    require(name.find_first_of("/\\\\:*?\"<>|")==std::string::npos,"Invalid scene name");
    for(unsigned char c:name)require(c>=32&&c!=127,"Invalid scene name");
    std::u8string native;for(unsigned char c:name+".json")native.push_back(char8_t(c));
    return directory()/std::filesystem::path(native);
}
}
