#pragma once
#include <cstdint>
#include <climits>
#include "FiniteDiagram.h"
#include <functional>

// Concrete, bounded tensor algebra of standard finite free modules over Z/n
// and finite-rank free Z-modules. Words index the free tensor basis; a quotient
// is not identified with a set of representatives of arbitrary modules.
namespace TensorAlgebra {
using namespace Algebra;
using S=std::string;
enum PowerKind { Tensor, Symmetric, Exterior };
constexpr int maxCarrier=128,maxSource=4096,maxWords=4096,maxDegree=6,maxVisualRank=26;
struct FreeSpec {int modulus=0,rank=0;bool operator==(const FreeSpec&)const=default;};
struct Basis {
    int modulus=0;
    Map ranks;
    PowerKind kind=Tensor;
    std::vector<Map> words;
    bool supported=false;
    int rank()const{return int(words.size());}
};
struct Result {
    int object=0,source=0,arrow=0,tensor=0,tensorArrow=0,projection=0;
    bool exact=false;
    Basis basis;
    Map factors,sourceProjections;
};
inline int residue(int x,int q){int a=x%q;return a<0?a+q:a;}
inline int cardinality(int modulus,int rank,int cap=maxCarrier){
    if(modulus<2||rank<0||cap<1)return 0;int size=1;
    for(int i=0;i<rank;i++){if(size>cap/modulus)return 0;size*=modulus;}return size;
}
inline int encode(const Map& v,int modulus){
    if(modulus<2)throw std::invalid_argument("Finite coordinate modulus must be at least two");
    int64_t n=0;for(auto it=v.rbegin();it!=v.rend();++it){
        if(*it<0||*it>=modulus||n>(INT_MAX-*it)/modulus)throw std::invalid_argument("Invalid or oversized finite coordinates");n=n*modulus+*it;
    }return int(n);
}
inline Map decode(int index,int modulus,int rank){
    if(index<0||modulus<2||rank<0)throw std::invalid_argument("Invalid coordinate index");
    Map out;for(int j=0;j<rank;j++){out.push_back(index%modulus);index/=modulus;}
    if(index)throw std::invalid_argument("Index outside coordinate carrier");return out;
}
inline S tuple(const Map& values){if(values.empty())return "0";if(values.size()==1)return std::to_string(values.front());S s="(";for(size_t i=0;i<values.size();i++){if(i)s+=",";s+=std::to_string(values[i]);}return s+")";}
inline S ringName(int modulus){return modulus?"\\mathbb{Z}/"+std::to_string(modulus):"\\mathbb{Z}";}
inline S freeName(int modulus,int rank){return rank==0?"0":rank==1?ringName(modulus):"("+ringName(modulus)+")^{\\oplus "+std::to_string(rank)+"}";}
inline Group freeModule(int modulus,int rank){
    if(rank<0||rank>maxWords||modulus<0||modulus==1||modulus>4096)throw std::invalid_argument("Invalid free module rank or modulus");
    Group g{Kind::Abstract,1,1};g.structure=Structure::Module;g.form=rank==0?Form::Zero:Form::Module;g.rank=rank;
    g.tex=freeName(modulus,rank);g.alias="Free module of rank "+std::to_string(rank);g.scalars=modulus;
    if(!modulus){g.base="Z";if(rank>maxVisualRank)throw std::length_error("Integer coordinate rank exceeds visual budget");return g;}
    int count=cardinality(modulus,rank);if(!count)throw std::length_error("Finite free carrier exceeds materialization budget");
    g.base="Z/"+std::to_string(modulus);
    if(rank<=1){g.kind=Kind::Cyclic;g.n=count;}
    else if(rank==2){g.kind=Kind::Product;g.n=g.m=modulus;}
    else{g.kind=Kind::Tabulated;g.n=count;}
    for(int x=0;x<count;x++)g.labels.push_back(tuple(decode(x,modulus,rank)));
    for(int k=0;k<rank;k++){Map e(rank,0);e[k]=1;g.generators.push_back(encode(e,modulus));}
    if(g.kind==Kind::Tabulated)for(int a=0;a<count;a++)for(int b=0;b<count;b++){
        auto x=decode(a,modulus,rank),y=decode(b,modulus,rank);for(int k=0;k<rank;k++)x[k]=(x[k]+y[k])%modulus;g.products.push_back(encode(x,modulus));
    }
    return g;
}
// Do not infer freeness from a caption. For finite carriers verify the actual
// standard digit indexing and the additive operation; reject other bases and
// scalar-product actions unless there is an explicit coordinate model.
inline std::optional<FreeSpec> freeSpec(const Group& g){
    if(!g.module()||g.action!=0||g.freeWord||g.symbolicFree||g.emptySet||g.integerStep!=1)return {};
    if(g.abstract()){
        if(g.base=="Z"&&g.scalars==0&&(g.rank>0||g.rank==0&&g.form==Form::Zero)&&g.rank<=maxVisualRank)return FreeSpec{0,g.rank};
        return {};
    }
    int q=g.scalars;if(q<2||g.size()>maxCarrier)return {};
    int rank=g.rank;
    if(rank==0&&g.size()>1){if(g.kind==Kind::Cyclic&&g.m==1&&g.n==q)rank=1;else if(g.kind==Kind::Product&&g.n==q&&g.m==q)rank=2;else return {};}
    if(!cardinality(q,rank)||cardinality(q,rank)!=g.size())return {};
    try{for(int a=0;a<g.size();a++)for(int b=0;b<g.size();b++){
        auto x=decode(a,q,rank),y=decode(b,q,rank);for(int j=0;j<rank;j++)x[j]=(x[j]+y[j])%q;
        if(g.mul(a,b)!=encode(x,q))return {};
    }}catch(const std::exception&){return {};}
    return FreeSpec{q,rank};
}
inline Basis basis(int modulus,Map ranks,PowerKind kind=Tensor){
    Basis b{modulus,std::move(ranks),kind,{},false};
    if(modulus<0||modulus==1||modulus>4096||b.ranks.size()>maxDegree||kind<Tensor||kind>Exterior||
       std::any_of(b.ranks.begin(),b.ranks.end(),[](int r){return r<0||r>maxWords;}))return b;
    if(kind!=Tensor&&!b.ranks.empty()&&std::any_of(b.ranks.begin(),b.ranks.end(),[&](int r){return r!=b.ranks.front();}))return b;
    if(std::find(b.ranks.begin(),b.ranks.end(),0)!=b.ranks.end()){b.supported=true;return b;}
    int raw=1;for(int r:b.ranks){if(raw>maxWords/r)return b;raw*=r;}
    Map word;auto walk=[&](auto&& self,int k)->void{
        if(k==int(b.ranks.size())){b.words.push_back(word);return;}
        int first=k==0||kind==Tensor?0:word.back()+(kind==Exterior?1:0);
        for(int i=first;i<b.ranks[k];i++){word.push_back(i);self(self,k+1);word.pop_back();}
    };walk(walk,0);b.supported=true;return b;
}
struct Reduced {Map word;int sign=1;};
inline Reduced reduceWord(Map word,PowerKind kind){
    int sign=1;if(kind==Exterior){for(size_t i=0;i<word.size();i++)for(size_t j=i+1;j<word.size();j++){
        if(word[i]==word[j])return {{},0};if(word[i]>word[j])sign=-sign;
    }}
    if(kind!=Tensor)std::sort(word.begin(),word.end());return {std::move(word),sign};
}
inline std::optional<int> arithmetic(int a,int b,bool multiply,int modulus){
    int64_t value=multiply?int64_t(a)*b:int64_t(a)+b;
    if(modulus){auto v=value%modulus;return int(v<0?v+modulus:v);}
    if(value<INT_MIN||value>INT_MAX)return {};return int(value);
}
inline std::optional<Map> pure(const Basis& b,const std::vector<Map>& vectors){
    if(!b.supported||vectors.size()!=b.ranks.size())return {};
    for(size_t i=0;i<vectors.size();i++)if(vectors[i].size()!=size_t(b.ranks[i]))return {};
    Map result(b.words.size(),0);std::map<Map,int> index;for(size_t i=0;i<b.words.size();i++)index[b.words[i]]=int(i);
    Map word;bool okay=true;
    auto walk=[&](auto&& self,int k,int coefficient)->void{
        if(!okay||coefficient==0)return;
        if(k==int(vectors.size())){auto reduced=reduceWord(word,b.kind);if(!reduced.sign)return;
            auto it=index.find(reduced.word);if(it==index.end()){okay=false;return;}
            auto signedValue=arithmetic(coefficient,reduced.sign,true,b.modulus);if(!signedValue){okay=false;return;}
            auto next=arithmetic(result[it->second],*signedValue,false,b.modulus);if(!next){okay=false;return;}result[it->second]=*next;return;
        }
        for(int i=0;i<b.ranks[k];i++){
            auto coeff=arithmetic(coefficient,vectors[k][i],true,b.modulus);if(!coeff){okay=false;return;}
            word.push_back(i);self(self,k+1,*coeff);word.pop_back();
        }
    };walk(walk,0,1);return okay?std::optional<Map>(std::move(result)):std::nullopt;
}
inline std::vector<Map> projectionColumns(const Basis& raw,const Basis& quotient){
    if(!raw.supported||!quotient.supported||raw.kind!=Tensor||raw.ranks!=quotient.ranks||raw.modulus!=quotient.modulus)throw std::invalid_argument("Incompatible tensor and quotient bases");
    std::map<Map,int> index;for(size_t i=0;i<quotient.words.size();i++)index[quotient.words[i]]=int(i);
    std::vector<Map> columns;for(auto& word:raw.words){
        auto reduced=reduceWord(word,quotient.kind);Map v(quotient.rank(),0);
        if(reduced.sign)v.at(index.at(reduced.word))=quotient.modulus?residue(reduced.sign,quotient.modulus):reduced.sign;
        columns.push_back(std::move(v));
    }return columns;
}
inline std::optional<Map> applyColumns(const std::vector<Map>& columns,const Map& coefficients,int targetRank,int modulus){
    if(targetRank<0||coefficients.size()!=columns.size())return {};Map out(targetRank,0);
    for(size_t i=0;i<columns.size();i++){
        if(columns[i].size()!=size_t(targetRank))return {};
        for(int j=0;j<targetRank;j++){
            auto term=arithmetic(coefficients[i],columns[i][j],true,modulus);if(!term)return {};
            auto value=arithmetic(out[j],*term,false,modulus);if(!value)return {};out[j]=*value;
        }
    }return out;
}
inline S wordLabel(const Map& word,PowerKind kind){
    if(word.empty())return "1";S text;
    for(size_t j=0;j<word.size();j++){
        if(j)text+=kind==Exterior?"\\wedge ":kind==Tensor?"\\otimes ":"";
        text+=(kind==Tensor?"e_{"+std::to_string(j+1)+","+std::to_string(word[j]+1)+"}":"e_{"+std::to_string(word[j]+1)+"}");
    }return text;
}
inline S powerName(const S& module,int degree,PowerKind kind){
    if(kind==Symmetric)return "\\operatorname{Sym}^{"+std::to_string(degree)+"}("+module+")";
    if(kind==Exterior)return "\\bigwedge^{"+std::to_string(degree)+"}("+module+")";
    return "("+module+")^{\\otimes "+std::to_string(degree)+"}";
}
inline S objectName(const Group& g){return g.tex.empty()?g.type():g.tex;}
inline Group resultModule(const Basis& b,const Group& exemplar,const S& label){
    Group g{Kind::Abstract,1,1};g.structure=Structure::Module;g.form=Form::Module;g.base=exemplar.base;g.scalars=exemplar.scalars;g.action=exemplar.action;
    if(b.supported){try{g=freeModule(b.modulus,b.rank());}catch(const std::length_error&){}
        if(!g.abstract())for(int x=1;x<g.size();x++){
            auto coeff=decode(x,b.modulus,b.rank());int unit=-1;
            for(int j=0;j<b.rank();j++)if(coeff[j]){if(coeff[j]!=1||unit>=0){unit=-2;break;}unit=j;}
            if(unit>=0)g.labels[x]=wordLabel(b.words[unit],b.kind);
        }
        if(g.abstract()&&!(b.modulus==0&&b.rank()<=maxVisualRank)){g.rank=0;g.alias="Symbolic free rank "+std::to_string(b.rank())+" (carrier budget exceeded)";}
    }else g.alias="Symbolic tensor construction (unsupported carrier)";
    g.tex=label;return g;
}
inline bool canonicalFinite(const Workspace& w,const Result& r){
    if(!r.exact||!r.basis.supported||r.basis.modulus<2||!w.objects.contains(r.source)||!w.objects.contains(r.object)||!w.arrows.contains(r.arrow))return false;
    auto& p=w.objects.at(r.source);auto& q=w.objects.at(r.object);auto& f=w.arrows.at(r.arrow);
    if(p.abstract()||q.abstract()||f.from!=r.source||f.to!=r.object||!validMap(p,q,f.image,Morph::Function))return false;
    if(p.constructionKind!=FiniteDiagram::Limit||p.constructionFactors!=r.factors||!FiniteDiagram::validDiagramConstruction(w,r.source))return false;
    auto spec=freeSpec(q);if(!spec||spec->modulus!=r.basis.modulus||spec->rank!=r.basis.rank()||r.factors.size()!=r.basis.ranks.size())return false;
    for(size_t j=0;j<r.factors.size();j++){
        auto factorSpec=freeSpec(w.objects.at(r.factors[j]));if(!factorSpec||factorSpec->modulus!=r.basis.modulus||factorSpec->rank!=r.basis.ranks[j])return false;
    }
    auto n=Categorical::sizes(w,r.factors);
    for(int i=0;i<p.size();i++){
        auto tuple=Categorical::decodeTuple(i,n);std::vector<Map> values;for(size_t j=0;j<tuple.size();j++)values.push_back(decode(tuple[j],r.basis.modulus,r.basis.ranks[j]));
        auto expected=pure(r.basis,values);if(!expected||encode(*expected,r.basis.modulus)!=f.image[i])return false;
    }return true;
}
inline int pureArrow(Workspace& w,int source,int target,const Map& factors,const Basis& b){
    const auto& src=w.objects.at(source);const auto& dst=w.objects.at(target);
    if(b.supported&&b.modulus>=2&&!src.abstract()&&!dst.abstract()){
        auto sizes=Categorical::sizes(w,factors);Map image;
        for(int x=0;x<src.size();x++){
            auto indices=Categorical::decodeTuple(x,sizes);std::vector<Map> vectors;
            for(size_t j=0;j<indices.size();j++)vectors.push_back(decode(indices[j],b.modulus,b.ranks[j]));
            auto y=pure(b,vectors);if(!y)throw std::logic_error("Tensor coordinate evaluation failed");image.push_back(encode(*y,b.modulus));
        }
        return w.link(source,target,std::move(image),false,Morph::Function);
    }
    // The full infinite/general multilinear function is represented by a
    // rule (not a linear homomorphism on the direct product). Concrete
    // coefficient evaluations are available via pure(), not invented cells.
    S term=b.kind==Symmetric?"v_1\\cdots v_d":b.kind==Exterior?"v_1\\wedge\\cdots\\wedge v_d":"v_1\\otimes\\cdots\\otimes v_d";
    int arrow=w.byRule(source,target,Morph::Function,{}, {factors.empty()?"*\\mapsto 1":"(v_1,\\ldots,v_d)\\mapsto "+term});
    if(b.supported&&b.modulus==0){
        auto addSample=[&](const std::vector<Map>& values){if(auto y=pure(b,values)){
            S input="(";for(size_t j=0;j<values.size();j++){if(j)input+=",";input+=tuple(values[j]);}input+=")";
            w.arrows.at(arrow).representatives.push_back({input,tuple(*y)});
        }};
        if(factors.empty())addSample({});else{
            std::vector<Map> v;for(int rank:b.ranks){Map x(rank,0);if(rank)x[0]=1;v.push_back(x);}addSample(v);
            for(size_t j=0;j<v.size();j++)if(!v[j].empty()){v[j][0]=-2;}addSample(v);
        }
    }
    return arrow;
}
inline int quotientArrow(Workspace& w,int tensor,int quotient,const Basis& raw,const Basis& target){
    const auto& a=w.objects.at(tensor);const auto& b=w.objects.at(quotient);int k=0;
    if(raw.supported&&target.supported){auto columns=projectionColumns(raw,target);
        if(!a.abstract()&&!b.abstract()&&raw.modulus>=2){Map image;for(int i=0;i<a.size();i++){
            auto x=decode(i,raw.modulus,raw.rank());auto y=applyColumns(columns,x,target.rank(),raw.modulus);if(!y)throw std::logic_error("Quotient projection evaluation failed");image.push_back(encode(*y,raw.modulus));
        }k=w.link(tensor,quotient,std::move(image),false,Morph::Module);}
        else if(raw.modulus==0&&a.abstract()&&b.abstract()&&a.rank==raw.rank()&&b.rank==target.rank()&&raw.rank()>0){
            // Workspace represents its symbolic zero module by a single 0 coordinate.
            if(!target.rank())for(auto& col:columns)col={0};
            k=w.byRule(tensor,quotient,Morph::Module,std::move(columns),{!target.rank()?"t\\mapsto 0":target.kind==Exterior?"e_{i_1}\\otimes\\cdots\\mapsto e_{i_1}\\wedge\\cdots":"e_{i_1}\\otimes\\cdots\\mapsto e_{i_1}\\cdots"});
        }
    }
    if(!k)k=w.byRule(tensor,quotient,Morph::Module,{}, {target.rank()==0&&target.supported?"t\\mapsto 0":target.kind==Exterior?"t\\mapsto [t]_{\\mathrm{alt}}":"t\\mapsto [t]_{\\mathrm{sym}}"});
    w.arrows.at(k).relation=Relation::Projection;return k;
}
inline Result build(Workspace& w,const Map& factors,const Group& exemplar,PowerKind kind,const S& label){
    if(factors.size()>maxDegree)throw std::length_error("Tensor arity exceeds construction budget");
    if(!exemplar.module())throw std::invalid_argument("Tensor factors must be modules");
    for(int id:factors)if(!w.objects.contains(id)||!Categorical::sameScalars(exemplar,w.objects.at(id)))throw std::invalid_argument("Tensor factors must have the same scalar ring");
    std::optional<FreeSpec> first=freeSpec(exemplar);
    if(factors.empty()&&!first&&!exemplar.action){
        if(exemplar.scalars>=2)first=FreeSpec{exemplar.scalars,0};
        else if(exemplar.base=="Z"&&exemplar.scalars==0)first=FreeSpec{0,0};
    }
    bool known=first.has_value();Map ranks;
    for(int id:factors){auto spec=freeSpec(w.objects.at(id));if(!spec||!first||spec->modulus!=first->modulus){known=false;break;}ranks.push_back(spec->rank);}
    Basis raw=known?basis(first->modulus,ranks,Tensor):Basis{};
    Basis desired=known?basis(first->modulus,ranks,kind):Basis{};desired.kind=kind;
    Workspace backup=w;
    try{
        auto product=FiniteDiagram::buildLimit(w,{factors,{}},Morph::Function);
        auto& source=w.objects.at(product.object);
        // The integer Cartesian carrier has real integer-coordinate rows;
        // canonical projections are actual linear coordinate functions.
        if(raw.supported&&raw.modulus==0&&!factors.empty()){
            int total=std::accumulate(ranks.begin(),ranks.end(),0);
            if(total>0&&total<=maxVisualRank){source.base="Z";source.rank=total;source.form=Form::Product;
                int offset=0;for(size_t j=0;j<factors.size();j++){
                    auto& f=w.arrows.at(product.arrows[j]);if(ranks[j]>0)for(int i=0;i<total;i++){Map col(ranks[j],0);if(i>=offset&&i<offset+ranks[j])col[i-offset]=1;f.columns.push_back(std::move(col));}offset+=ranks[j];
                }
            }
        }
        S productName=factors.empty()?"\\{*\\}":"";for(int id:factors){if(!productName.empty())productName+="\\times ";productName+="("+objectName(w.objects.at(id))+")";}source.tex=productName;
        S rawName=factors.empty()?(first?ringName(first->modulus):exemplar.base.empty()?"R":exemplar.base):"";for(int id:factors){if(!rawName.empty())rawName+="\\otimes ";rawName+="("+objectName(w.objects.at(id))+")";}
        Result r;r.source=product.object;r.sourceProjections=product.arrows;r.factors=factors;r.basis=desired;
        r.tensor=w.add(resultModule(raw,exemplar,kind==Tensor?label:rawName));r.tensorArrow=pureArrow(w,r.source,r.tensor,factors,raw);
        r.object=r.tensor;r.arrow=r.tensorArrow;
        if(kind!=Tensor){r.object=w.add(resultModule(desired,exemplar,label));r.projection=quotientArrow(w,r.tensor,r.object,raw,desired);
            // Compose actual finite maps when possible; if raw T is beyond
            // carrier budget, the smaller quotient may still admit a direct
            // independently evaluated finite multilinear map.
            if(!w.arrows.at(r.tensorArrow).image.empty()&&!w.arrows.at(r.projection).image.empty())r.arrow=w.combine(r.tensorArrow,r.projection);
            else r.arrow=pureArrow(w,r.source,r.object,factors,desired);
        }
        r.exact=desired.supported&&desired.modulus>=2&&!w.objects.at(r.source).abstract()&&!w.objects.at(r.object).abstract()&&!w.arrows.at(r.arrow).image.empty();
        if(r.exact&&!canonicalFinite(w,r))throw std::logic_error("Canonical tensor evaluation disagrees with basis");
        return r;
    }catch(...){w=std::move(backup);throw;}
}
inline Result product(Workspace& w,const Map& factors){
    if(factors.empty()||!w.objects.contains(factors.front()))throw std::invalid_argument("Give at least one tensor factor or use degree zero over a named module");
    Group exemplar=w.objects.at(factors.front());S label;
    for(int id:factors){if(!w.objects.contains(id))throw std::invalid_argument("Missing tensor factor");if(!label.empty())label+="\\otimes ";label+="("+objectName(w.objects.at(id))+")";}
    return build(w,factors,exemplar,Tensor,label);
}
inline Result power(Workspace& w,int moduleId,int degree,PowerKind kind=Tensor){
    if(!w.objects.contains(moduleId)||degree<0||degree>maxDegree||kind<Tensor||kind>Exterior)throw std::invalid_argument("Invalid tensor power");
    Group exemplar=w.objects.at(moduleId);return build(w,Map(degree,moduleId),exemplar,kind,powerName(objectName(exemplar),degree,kind));
}
inline bool residueModule(const Group& g,int modulus){
    if(g.abstract()||!g.module()||g.action!=0||g.scalars!=modulus||g.size()>maxCarrier||g.emptySet)return false;
    for(int x=0;x<g.size();x++){if(g.power(x,modulus)!=0)return false;for(int y=0;y<g.size();y++)if(g.mul(x,y)!=g.mul(y,x))return false;}return true;
}
inline Map linearTable(const Group& target,int modulus,int rank,const Map& images){
    if(!residueModule(target,modulus)||images.size()!=size_t(rank)||std::any_of(images.begin(),images.end(),[&](int i){return i<0||i>=target.size();}))throw std::invalid_argument("Invalid basis image or scalar module");
    int size=cardinality(modulus,rank);if(!size)throw std::length_error("Linear source budget exceeded");
    Map result;for(int i=0;i<size;i++){
        auto x=decode(i,modulus,rank);int y=0;for(int k=0;k<rank;k++)y=target.mul(y,target.scalar(x[k],images[k]));result.push_back(y);
    }return result;
}
inline int linearFromBasis(Workspace& w,int from,int to,const std::vector<Map>& images){
    auto& a=w.objects.at(from);auto& b=w.objects.at(to);auto spec=freeSpec(a);if(!spec||images.size()!=size_t(spec->rank))throw std::invalid_argument("Source is not a supported free module or wrong basis image count");
    if(spec->modulus){Map values;for(auto& image:images){if(image.size()!=1)throw std::invalid_argument("Finite basis image must be an element index");values.push_back(image[0]);}
        auto table=linearTable(b,spec->modulus,spec->rank,values);return w.link(from,to,std::move(table),false,Morph::Module);
    }
    auto targetSpec=freeSpec(b);if(!targetSpec||targetSpec->modulus||!spec->rank||!targetSpec->rank||std::any_of(images.begin(),images.end(),[&](auto& v){return v.size()!=size_t(targetSpec->rank);}))throw std::invalid_argument("Unsupported integer linear target or zero rank");
    return w.byRule(from,to,Morph::Module,images,{"e_i\\mapsto b_i"});
}
// Verify the entire finite function against its basis-determined linear
// extension, not just images of basis tuples. This simultaneously rejects
// nonmultilinear, nonsymmetric and nonalternating maps. Every basis vector
// is forced by its pure tuple, so the valid factor is unique.
inline std::optional<int> factor(Workspace& w,const Result& r,int multilinearArrow,int targetId){
    if(!canonicalFinite(w,r)||!w.arrows.contains(multilinearArrow)||!w.objects.contains(targetId))return {};
    auto& f=w.arrows.at(multilinearArrow);auto& target=w.objects.at(targetId);auto& src=w.objects.at(r.source);auto& module=w.objects.at(r.object);
    if(f.from!=r.source||f.to!=targetId||f.type!=Morph::Function||!validMap(src,target,f.image,Morph::Function)||!residueModule(target,r.basis.modulus))return {};
    auto sizes=Categorical::sizes(w,r.factors);Map images;
    for(auto& word:r.basis.words){Map indices;
        for(size_t j=0;j<word.size();j++){Map e(r.basis.ranks[j],0);e[word[j]]=1;indices.push_back(encode(e,r.basis.modulus));}
        images.push_back(f.image.at(Categorical::encodeTuple(indices,sizes)));
    }
    auto table=linearTable(target,r.basis.modulus,r.basis.rank(),images);
    if(!validMap(module,target,table,Morph::Module))return {};
    auto& canonical=w.arrows.at(r.arrow);for(int i=0;i<src.size();i++)if(table[canonical.image[i]]!=f.image[i])return {};
    return w.link(r.object,targetId,std::move(table),false,Morph::Module);
}
}
