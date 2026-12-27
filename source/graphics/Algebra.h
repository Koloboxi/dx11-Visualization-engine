#pragma once
#include <set>
#include "RealFormula.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <optional>
#include <limits>
#include <string>
#include <stdexcept>
#include <vector>

namespace Algebra {
using Map = std::vector<int>;
enum class Structure { Group, Set, Ring, Module, Ideal };
enum class Morph { Group, Function, Ring, Module, Formal };
enum class Form { Auto, Set, Group, Cyclic, Quotient, Cosets, Interval, Product, Ring, Module, Zero, Category };
enum class Relation { Map, Inclusion, Projection, Action, Sequence, Operation };
enum class Kind { Cyclic, Dihedral, Product, Abstract, Tabulated };
enum class NumberDomain { None, Natural, Integer, Rational, Real, Complex };

// Normal form r^i s^j, indexed by i + n*j. For a direct product s commutes
// with r. For D_n, s^2=1 and s r s = r^-1.
struct Group {
    Kind kind;
    int n, m;
    int a = 1, b = 1;
    float x = 0, y = 0;
    std::string alias;
    Structure structure=Structure::Group;
    int scalars=0, action=0, parent=0;
    Map embedding;
    Map products, generators;
    std::vector<std::string> labels;
    std::string tex;
    int rank=0; // -1 for a countable basis
    bool freeWord=false;
    int freeBasis=0;
    bool symbolicFree=false;
    int integerStep=1;
    std::string base;
    Form form=Form::Auto;
    double lo=-1,hi=1;
    std::string divisor;
    int subgroup=0,ambient=0;
    bool unionSet=false;
    // The usual residue rings use modular arithmetic; finite ring products
    // have an independent multiplicative table and unit, not an additive table.
    Map ringProducts;
    int ringUnit=-1;
    int constructionKind=0,constructionCategory=0; // 1 product, 2 coproduct; Morph category
    Map constructionFactors,constructionArrows;
    // Indexed diagram edges are flattened triples (source index,target index,arrow ID).
    Map constructionEdges;
    bool constructionExact=false;
    bool emptySet=false; // finite empty carrier, n=m=1 sentinel (no elements)
    int graphOf=0; // original arrow for a graph object
    int detachedConstruction=0; // historical result; no current universal certificate
    int basisBlocks=1; // countable families, interleaved by index
    bool fullDefinition=false;
    int presentationRank=0;
    std::vector<Map> relators;
    Map presentedGenerators;
    int homSource=0,homTarget=0,homCategory=0,homKind=0;
    int families()const{return rank<0?basisBlocks:rank;}
    int ringOne()const{return ringUnit<0?1%n:ringUnit;}
    int ringMul(int u,int v)const{return ringProducts.empty()?u*v%n:ringProducts.at(u*size()+v);}
    void clearConstruction(){constructionKind=constructionCategory=0;constructionFactors.clear();constructionArrows.clear();constructionEdges.clear();constructionExact=false;graphOf=0;}
    // Authoring migration only: old atlas records encode number carriers
    // in the original TeX. Interactive captions must never change a type.
    NumberDomain authoredNumberDomain(const std::string& label="")const{
        if(!abstract()||freeWord||module()||form==Form::Interval||form==Form::Product||form==Form::Category||
           form==Form::Quotient||form==Form::Zero||rank>1||rank<0||integerStep!=1)return NumberDomain::None;
        const std::string& t=label.empty()?tex:label;
        for(auto [b,d]:std::initializer_list<std::pair<const char*,NumberDomain>>{
            {"N",NumberDomain::Natural},{"Z",NumberDomain::Integer},{"Q",NumberDomain::Rational},
            {"R",NumberDomain::Real},{"C",NumberDomain::Complex}}){
            std::string symbol="\\mathbb{"+std::string(b)+"}";
            if((rank==1&&base==b)||t==symbol||t=="("+symbol+",+)")return d;
        }
        return NumberDomain::None;
    }
    NumberDomain numbers()const{return authoredNumberDomain();}
    bool operator==(const Group&)const=default;
    bool realLine()const{return abstract()&&rank==1&&base=="R";}
    bool lattice()const{return abstract() && rank!=0 && !freeWord && base=="Z";}
    bool strips()const{return abstract() && rank!=0 && !freeWord;}
    int scalar(int r,int x)const{
        if(scalars<=0)throw std::invalid_argument("Finite scalar action is undefined");
        int a=action==2?r/scalars:r%scalars;
        return power(x,a);
    }
    bool set()const{return structure==Structure::Set;}
    bool ring()const{return structure==Structure::Ring;}
    bool module()const{return structure==Structure::Module||structure==Structure::Ideal;}
    int size() const { return emptySet?0:n*m; }
    int mul(int u, int v) const {
        if(kind==Kind::Tabulated)return products.at(u*size()+v);
        int sign = kind == Kind::Dihedral && u/n ? -1 : 1;
        return (u%n + sign*(v%n) + n)%n + n*((u/n + v/n)%m);
    }
    int power(int u, int k) const {
        int v = 0;
        while (k-- > 0) v = mul(v,u);
        return v;
    }
    int order(int u) const {
        int v = u, k = 1;
        while (v) { v = mul(v,u); ++k; }
        return k;
    }
    std::string type() const {
        if (!alias.empty()) return alias;
        if (kind == Kind::Abstract) return "Object";
        if(emptySet)return "Empty set";
        if (size()==1) return "0";
        if (kind == Kind::Dihedral) return n == 3 ? "D3 ~ S3" : "D"+std::to_string(n);
        return "C"+std::to_string(n)+(m == 1 ? "" : " x C"+std::to_string(m));
    }
    std::string label(int i) const {
        if(!labels.empty())return labels.at(i);
        if(set()&&!embedding.empty())return "x_{"+std::to_string(embedding.at(i)+1)+"}";
        if(!embedding.empty())return std::to_string(embedding.at(i));
        if(set())return "x_{"+std::to_string(i+1)+"}";
        if (kind == Kind::Product) return std::to_string(i%n)+","+std::to_string(i/n);
        if (kind == Kind::Cyclic) return std::to_string(i);
        if (!i) return "e";
        return (i%n ? "r"+std::to_string(i%n) : "") + std::string(i/n ? "s" : "");
    }
    bool abstract() const { return kind == Kind::Abstract; }
};

inline Group permutations(int degree,bool even){
    if(degree<2||degree>4)throw std::invalid_argument("Permutation degree");
    Map p(degree);std::iota(p.begin(),p.end(),0);
    std::vector<Map> permutations;
    do{
        int parity=0;
        for(int i=0;i<degree;i++)for(int j=0;j<i;j++)parity^=p[j]>p[i];
        if(!even||!parity)permutations.push_back(p);
    }while(std::next_permutation(p.begin(),p.end()));
    int n=int(permutations.size());
    Group g{Kind::Tabulated,n,1};
    g.alias=std::string(even?"A":"S")+std::to_string(degree);
    g.tex=std::string(even?"A_":"S_")+std::to_string(degree);
    for(auto& a:permutations){
        Map seen(degree);
        std::string label;
        for(int i=0;i<degree;i++)if(!seen[i]&&a[i]!=i){
            label+="(";
            for(int j=i;!seen[j];j=a[j]){seen[j]=1;label+=std::to_string(j+1);}
            label+=")";
        }
        g.labels.push_back(label.empty()?"e":label);
        for(auto& b:permutations){
            for(int i=0;i<degree;i++)p[i]=a[b[i]];
            g.products.push_back(int(std::lower_bound(permutations.begin(),permutations.end(),p)-permutations.begin()));
        }
    }
    // A transposition and a full cycle, or two 3-cycles for A4.
    for(int i=1;i<n;i++)for(int j=0;j<n;j++){
        Map q{0};
        for(size_t h=0;h<q.size();++h)for(int a:{i,j}){
            int x=g.mul(q[h],a);
            if(std::find(q.begin(),q.end(),x)==q.end())q.push_back(x);
        }
        if(int(q.size())==n){g.generators=j?Map{i,j}:Map{i};return g;}
    }
    return g;
}
inline Group quaternion(){
    Group g{Kind::Tabulated,8,1};
    g.alias="Q8";g.tex="Q_8";g.generators={1,2};
    g.labels={"1","i","j","k","-1","-i","-j","-k"};
    for(int x=0;x<8;x++)for(int y=0;y<8;y++){
        int a=x%4,b=y%4;
        bool minus=a&&b&&(a==b||a==b%3+1);
        g.products.push_back((x^y)^(minus?4:0));
    }
    return g;
}
inline Map generators(const Group& g){
    if(g.kind==Kind::Tabulated)return g.generators;
    if(g.size()==1)return {};
    return g.m>1?Map{1,g.n}:Map{1};
}
// Propagate prescribed generator values along right multiplication edges.
// Inconsistent paths are exactly unsatisfied relations.
inline Map extend(const Group& g,const Group& h,const Map& gen,const Map& values){
    if(gen.size()!=values.size())return {};
    Map f(g.size(),-1),q{0};f[0]=0;
    for(size_t k=0;k<q.size();k++)for(size_t j=0;j<gen.size();j++){
        int x=g.mul(q[k],gen[j]),y=h.mul(f[q[k]],values[j]);
        if(f[x]<0){q.push_back(x);f[x]=y;}
        else if(f[x]!=y)return {};
    }
    return int(q.size())==g.size()?f:Map{};
}
inline bool preserves(const Group& g, const Group& h, const Map& f) {
    if (g.abstract() || h.abstract() || f.size() != g.size()) return false;
    for (int i : f) if (i < 0 || i >= h.size()) return false;
    for (int i=0; i<g.size(); ++i)
        for (int j=0; j<g.size(); ++j)
            if (f[g.mul(i,j)] != h.mul(f[i],f[j])) return false;
    return true;
}

// Enumerate by generator images. Every normal form fixes its image uniquely.
inline std::vector<Map> hom(const Group& g, const Group& h,size_t budget=std::numeric_limits<size_t>::max()) {
    std::vector<Map> result;
    if (g.abstract() || h.abstract()) return result;
    if(g.kind==Kind::Tabulated){
        auto gen=generators(g);
        Map values(gen.size());size_t attempts=0;
        auto enumerate=[&](auto&& self,size_t i)->void{
            if(attempts>=budget)return;
            if(i==gen.size()){
                ++attempts;auto f=extend(g,h,gen,values);
                if(!f.empty())result.push_back(std::move(f));
                return;
            }
            for(int j=0;j<h.size();j++)if(!h.power(j,g.order(gen[i]))){
                values[i]=j;self(self,i+1);
            }
        };
        enumerate(enumerate,0);
        return result;
    }
    for (int r=0; r<h.size(); ++r) {
        if (h.power(r,g.n)) continue;
        for (int s=0; s<(g.m==1 ? 1 : h.size()); ++s) {
            if (h.power(s,g.m)) continue;
            Map f;
            for (int j=0; j<g.m; ++j)
                for (int i=0; i<g.n; ++i)
                    f.push_back(h.mul(h.power(r,i), h.power(s,j)));
            if (preserves(g,h,f)) result.push_back(std::move(f));
        }
    }
    return result;
}

inline bool coordinateCarrier(const Group& g){
    return g.abstract()&&!g.freeWord&&!g.symbolicFree&&g.rank>=1&&g.rank<=26&&
        (g.base=="R"||g.base=="Q"||g.base=="N"||g.base=="Z");
}
inline bool realCoordinates(const Group& g){return coordinateCarrier(g)&&g.base=="R";}
inline int coordinateDimension(const Group& g){return g.abstract()?coordinateCarrier(g)?g.rank:0:1;}
inline bool puncturedRealLabel(const std::string& label){
    return label=="R^*"||label=="R*"||label=="\\mathbb{R}^*"||label=="\\mathbb{R}^{*}"||
        label=="\\mathbb{R}^\\times"||label=="\\mathbb{R}^{\\times}";
}
inline bool isScalarCarrier(const Group& g){
    return g.abstract()&&!g.freeWord&&!g.symbolicFree&&g.rank==1&&
        (g.base=="R"||g.base=="Q"||g.base=="Z"||g.base=="N"||g.form==Form::Interval);
}
inline bool allowsScalar(const Group& g,double x){
    if(!isScalarCarrier(g)||!std::isfinite(x)||(puncturedRealLabel(g.tex)&&x==0))return false;
    if(g.form==Form::Interval&&(x<g.lo||x>g.hi||
        (g.tex.starts_with("(")&&x==g.lo)||(g.tex.ends_with(")")&&x==g.hi)))return false;
    if(g.base=="N")return x>=0&&std::floor(x)==x;
    if(g.base=="Z")return std::floor(x)==x&&(g.integerStep?std::fmod(x,g.integerStep)==0:x==0);
    // Rational data here are floating samples, not exact rationality evidence.
    return true;
}
inline bool allowsCoordinates(const Group& g,const std::vector<double>& x){
    if(isScalarCarrier(g))return x.size()==1&&allowsScalar(g,x[0]);
    if(coordinateDimension(g)!=int(x.size())||g.emptySet||x.empty())return false;
    for(double v:x){
        if(!std::isfinite(v))return false;
        if(!g.abstract()&&(std::floor(v)!=v||v<0||v>=g.size()))return false;
        if(g.base=="N"&&(std::floor(v)!=v||v<0))return false;
        if(g.base=="Z"&&(std::floor(v)!=v||(g.integerStep?std::fmod(v,g.integerStep)!=0:v!=0)))return false;
    }
    return true;
}
inline bool coordinateFormulaEndpoints(const Group& g,const Group& h){
    return coordinateCarrier(g)&&coordinateCarrier(h)&&h.base=="R"&&(g.rank>1||h.rank>1);
}
// One summand of e_(source,i) -> coefficient * e_(target,stride*(i-1)+1+shift).
// Family and basis indices are one-based. only=0 applies to the whole family.
// Nonpositive output indices are discarded (left shift).
struct BasisTerm {
    int source=1,target=1,coefficient=1,stride=1,shift=0,only=0;
    bool operator==(const BasisTerm&)const=default;
};
using BasisRule=std::vector<BasisTerm>;
inline bool basisEndpoints(const Group& a,const Group& b){
    return a.strips()&&b.strips()&&(a.rank<0||b.rank<0)&&a.base==b.base&&
        a.integerStep==1&&b.integerStep==1&&!a.set()&&!b.set()&&
        (a.base=="Z"||a.base=="Q"||a.base=="R"||a.base=="C");
}
inline bool validBasisRule(const Group& a,const Group& b,const BasisRule& rule){
    return basisEndpoints(a,b)&&!rule.empty()&&rule.size()<=256&&
        std::all_of(rule.begin(),rule.end(),[&](const BasisTerm& t){
            return t.source>=1&&t.source<=a.families()&&t.target>=1&&t.target<=b.families()&&
                t.coefficient>=-1000000&&t.coefficient<=1000000&&t.stride>=0&&t.stride<=1000000&&
                t.shift>=-1000000&&t.shift<=1000000&&t.only>=0&&t.only<=1000000&&
                (a.rank<0||!t.only)&&(b.rank<0||(!t.shift&&t.stride==1));
        });
}
// Finite modules use dense coordinates. Countable ones use a finite list
// of (coefficient, zero-based row) pairs, as in the rolling ribbon strips.
inline std::optional<Map> applyBasis(const Group& a,const Group& b,const BasisRule& rule,const Map& x){
    if(!validBasisRule(a,b,rule)||(a.rank<0?x.size()%2!=0:x.size()!=size_t(a.rank)))return {};
    std::map<int,int> sum;
    for(size_t j=0;j<x.size();j+=a.rank<0?2:1){
        int row=a.rank<0?x[j+1]:int(j);
        if(row<0)return {};
        if(!x[j])continue;
        int family=row%a.families()+1,index=row/a.families();
        for(auto& t:rule){
            if(t.source!=family||!t.coefficient||(t.only&&t.only-1!=index))continue;
            long long i=b.rank<0?1LL*t.stride*index+t.shift:0;
            if(i<0)continue;
            if(i>(std::numeric_limits<int>::max()-t.target)/b.families())return {};
            auto& cell=sum[int(i)*b.families()+t.target-1];
            long long total=cell+1LL*x[j]*t.coefficient;
            if(total<std::numeric_limits<int>::min()||total>std::numeric_limits<int>::max())return {};
            cell=int(total);
        }
    }
    Map result(std::max(0,b.rank),0);
    for(auto [row,value]:sum)if(value){
        if(b.rank<0)result.insert(result.end(),{value,row});
        else result[row]=value;
    }
    if(result.empty())result={0,0};
    return result;
}
struct Arrow {
    int from, to;
    Map image;
    // In a free category paths are compared as words in generating arrows.
    std::vector<int> path;
    int first = 0, second = 0;
    Morph type=Morph::Group;
    std::vector<Map> columns;
    std::vector<std::string> rules;
    std::vector<float> polynomial; // real function, constant term first
    RealMath::Formula formula;
    std::vector<RealMath::Formula> coordinateFormulas; // one computable expression per real output coordinate
    Relation relation=Relation::Map;
    bool regular=false;
    // Representative pairs in the diagram, never a finite lookup table.
    std::vector<std::pair<std::string,std::string>> representatives;
    int projection=0;
    bool generatorInclusion=false;
    // Unique mediator of a recorded universal-property construction or
    // checked factorization. This is separate from the editable arrow name.
    bool emptyMap=false; // the unique finite function from the empty set
    int universalKind=0,universalObject=0;
    Map universalLegs;
    BasisRule basisRule;
    void clearUniversal(){universalKind=universalObject=0;universalLegs.clear();}
    bool sameCoordinateFormulas(const Arrow& o)const{
        return coordinateFormulas.size()==o.coordinateFormulas.size()&&
            std::equal(coordinateFormulas.begin(),coordinateFormulas.end(),o.coordinateFormulas.begin(),
                [](auto& a,auto& b){return a.source==b.source;});
    }
    bool sameState(const Arrow& o)const{
        return *this==o&&first==o.first&&second==o.second&&type==o.type&&basisRule==o.basisRule&&columns==o.columns&&rules==o.rules&&
            polynomial==o.polynomial&&formula.source==o.formula.source&&sameCoordinateFormulas(o)&&relation==o.relation&&regular==o.regular&&
            representatives==o.representatives&&projection==o.projection&&generatorInclusion==o.generatorInclusion&&
            emptyMap==o.emptyMap&&universalKind==o.universalKind&&universalObject==o.universalObject&&universalLegs==o.universalLegs;
    }
    bool operator==(const Arrow& other) const {
        return from == other.from && to == other.to && image == other.image && path == other.path;
    }
};

inline Arrow compose(const Arrow& f, const Arrow& g) {
    if (f.to != g.from)
        throw std::invalid_argument("Incompatible arrows");
    Arrow a{f.from,g.to,{},f.path};
    a.type=f.type==g.type?f.type:(f.type==Morph::Function||g.type==Morph::Function?Morph::Function:Morph::Group);
    if(!g.image.empty())for (int x : f.image) a.image.push_back(g.image.at(x));
    a.path.insert(a.path.end(),g.path.begin(),g.path.end());
    return a;
}

inline Map image(const Arrow& f) {
    Map result=f.image;
    std::sort(result.begin(),result.end());
    result.erase(std::unique(result.begin(),result.end()),result.end());
    return result;
}
inline Map kernel(const Arrow& f) {
    Map result;
    for(int i=0;i<int(f.image.size());++i) if(!f.image[i]) result.push_back(i);
    return result;
}
inline Map normalClosure(const Group& g,Map set) {
    auto add=[&](int a) {
        if(std::find(set.begin(),set.end(),a)==set.end()) set.push_back(a);
    };
    add(0);
    for(size_t i=0;i<set.size();++i) {
        for(int x=0;x<g.size();++x)
            add(g.mul(g.mul(x,set[i]),g.power(x,g.order(x)-1)));
        for(size_t j=0;j<set.size();++j) add(g.mul(set[i],set[j]));
    }
    std::sort(set.begin(),set.end());
    return set;
}

// Try cyclic, rank-two abelian and dihedral presentations before a full table.
// Keep the isomorphism as well as the type: arrows use the actual element IDs.
struct Realization { Group group; Map elements; };
inline Realization realize(const Group& g,const Map& elements,const Map& classes,int order) {
    for(int n=order;n>=1;--n) {
        if(order%n) continue;
        int m=order/n;
        for(auto kind:{m==1?Kind::Cyclic:Kind::Product,Kind::Dihedral}) {
            if(kind==Kind::Dihedral && (m!=2 || n<3)) continue;
            for(int r:elements) {
                if(classes[g.power(r,n)]) continue;
                for(int s:elements) {
                    if((m==1 && s) || classes[g.power(s,m)]) continue;
                    if(classes[g.mul(s,r)]!=classes[g.mul(kind==Kind::Dihedral?g.power(r,n-1):r,s)]) continue;
                    Map map,seen(g.size());
                    for(int j=0;j<m;++j) for(int i=0;i<n;++i) {
                        int x=g.mul(g.power(r,i),g.power(s,j));
                        if(!seen[classes[x]]++) map.push_back(x);
                    }
                    if(int(map.size())==order) return {{kind,n,m},map};
                }
            }
        }
    }
    if(g.kind==Kind::Tabulated){
        // Keep the actual multiplication table for a subquotient that does not
        // admit one of the compact presentations above. The identity class is
        // numbered zero and the returned elements are the exact representatives.
        Map reps{0},number(g.size(),-1);number[classes[0]]=0;
        for(int i:elements)if(number[classes[i]]<0){
            number[classes[i]]=int(reps.size());reps.push_back(i);
        }
        if(int(reps.size())!=order)throw std::logic_error("Invalid subquotient representatives");
        if(order==g.size()){Map same(order);std::iota(same.begin(),same.end(),0);return {g,same};}
        Group h{Kind::Tabulated,order,1};
        h.alias="Group "+std::to_string(order);
        h.tex="G_{"+std::to_string(order)+"}";
        for(int a:reps){
            h.labels.push_back(g.label(a));
            for(int b:reps){
                int value=number[classes[g.mul(a,b)]];
                if(value<0)throw std::logic_error("Subquotient is not closed");
                h.products.push_back(value);
            }
        }
        // A finite group may require more than two generators (e.g. C2^3).
        // Each added generator strictly increases the reached subgroup.
        Map reached(order);reached[0]=1;
        for(int a=1;a<order;a++)if(!reached[a]){
            h.generators.push_back(a);
            Map q{0};std::fill(reached.begin(),reached.end(),0);reached[0]=1;
            for(size_t i=0;i<q.size();i++)for(int x:h.generators){
                int y=h.mul(q[i],x);
                if(!reached[y]){reached[y]=1;q.push_back(y);}
            }
        }
        // Keep the familiar A4 name only after finding an actual isomorphism,
        // rather than classifying an arbitrary group solely by its order.
        if(order==12){
            auto a4=permutations(4,true);
            for(auto& f:hom(h,a4,4096)){
                if(std::set<int>(f.begin(),f.end()).size()==size_t(order)){
                    h.alias="A4";h.tex="A_4";break;
                }
            }
        }
        return {std::move(h),std::move(reps)};
    }
    throw std::logic_error("Unsupported subquotient");
}

struct Quotient { Group group; Map projection; };
inline Quotient quotient(const Group& g,const Map& normal) {
    Map all(g.size()),classes(g.size(),-1);
    std::iota(all.begin(),all.end(),0);
    int order=0;
    for(int x:all) if(classes[x]<0) {
        for(int n:normal) classes[g.mul(x,n)]=order;
        ++order;
    }
    auto rep=realize(g,all,classes,order);
    Map projection(g.size());
    for(int j=0;j<order;++j)
        for(int n:normal) projection[g.mul(rep.elements[j],n)]=j;
    return {rep.group,projection};
}

struct Junction {
    Map incoming,outgoingKernel;
    bool complex() const {
        return std::includes(outgoingKernel.begin(),outgoingKernel.end(),incoming.begin(),incoming.end());
    }
    bool exact() const {return incoming==outgoingKernel;}
};

inline bool validMap(const Group& g,const Group& h,const Map& f,Morph type){
    if(g.abstract()||h.abstract()||int(f.size())!=g.size())return false;
    if(g.emptySet||h.emptySet)return type==Morph::Function&&g.emptySet;
    for(int x:f)if(x<0||x>=h.size())return false;
    if(type==Morph::Function)return true;
    if(g.set()||h.set()||!preserves(g,h,f))return false;
    if(type==Morph::Ring){
        if(!g.ring()||!h.ring()||f[g.ringOne()]!=h.ringOne())return false;
        for(int i=0;i<g.size();i++)for(int j=0;j<g.size();j++)
            if(f[g.ringMul(i,j)]!=h.ringMul(f[i],f[j]))return false;
    }
    if(type==Morph::Module){
        if(!g.module()||!h.module()||g.scalars!=h.scalars||bool(g.action)!=bool(h.action))return false;
        for(int r:{1,g.scalars})for(int x=0;x<g.size();x++)
            if(f[g.scalar(r,x)]!=h.scalar(r,f[x]))return false;
    }
    return type!=Morph::Formal;
}
inline std::vector<Map> subgroups(const Group& g){
    std::vector<Map> result{{0}};
    for(size_t i=0;i<result.size();++i)for(int a=1;a<g.size();++a){
        auto h=result[i];
        if(std::binary_search(h.begin(),h.end(),a))continue;
        Map seen(g.size());
        for(int x:h)seen[x]=1;
        h.push_back(a);seen[a]=1;
        for(size_t j=0;j<h.size();++j)for(size_t k=0;k<h.size();++k){
            int x=g.mul(h[j],h[k]);
            if(!seen[x]){seen[x]=1;h.push_back(x);}
        }
        std::sort(h.begin(),h.end());
        if(std::find(result.begin(),result.end(),h)==result.end())result.push_back(h);
    }
    std::stable_sort(result.begin(),result.end(),[](auto& a,auto& b){return a.size()<b.size();});
    return result;
}
// Smith factors of a homomorphism of finite-rank integer lattices.
// Work on the transpose (one row per generator). If an intermediate
// entry cannot be represented, leave the diagram in formal notation.
inline std::optional<Map> smith(std::vector<Map> a){
    Map factors;
    if(a.empty())return factors;
    int n=int(a.size()),m=int(a.front().size());
    for(auto& row:a)if(int(row.size())!=m)return {};
    auto subtract=[](int& x,int y,int q){
        long long value=x-1LL*y*q;
        if(value>2147483647||value< -2147483647)return false;
        x=int(value);return true;
    };
    for(int k=0;k<std::min(n,m);k++){
        int r=-1,c=-1;
        for(int i=k;i<n;i++)for(int j=k;j<m;j++)if(a[i][j]&&(r<0||std::abs(a[i][j])<std::abs(a[r][c]))){
            r=i;c=j;
        }
        if(r<0)break;
        std::swap(a[k],a[r]);
        for(auto& row:a)std::swap(row[k],row[c]);
        for(;;){
            bool restart=false;
            for(int i=k+1;i<n;i++)if(a[i][k]){
                int q=a[i][k]/a[k][k];
                for(int j=k;j<m;j++)if(!subtract(a[i][j],a[k][j],q))return {};
                if(a[i][k]){std::swap(a[k],a[i]);restart=true;break;}
            }
            if(restart)continue;
            for(int j=k+1;j<m;j++)if(a[k][j]){
                int q=a[k][j]/a[k][k];
                for(int i=k;i<n;i++)if(!subtract(a[i][j],a[i][k],q))return {};
                if(a[k][j]){for(auto& row:a)std::swap(row[k],row[j]);restart=true;break;}
            }
            if(restart)continue;
            for(int i=k+1;i<n&&!restart;i++)for(int j=k+1;j<m;j++)if(a[i][j]%a[k][k]){
                for(int t=k;t<m;t++)if(!subtract(a[k][t],a[i][t],-1))return {};
                restart=true;break;
            }
            if(!restart)break;
        }
        factors.push_back(std::abs(a[k][k]));
    }
    return factors;
}

inline std::optional<Map> word(const std::string& text,int rank){
    Map result;
    for(char c:text){
        if(c==' '||c=='1')continue;
        int x=c>='a'&&c<='z'?c-'a'+1:c>='A'&&c<='Z'?-(c-'A'+1):0;
        if(!x||std::abs(x)>rank)return {};
        if(!result.empty()&&result.back()==-x)result.pop_back();else result.push_back(x);
    }
    return result;
}
// Fold the labelled loops for generator images into a deterministic
// inverse graph. A reduced word belongs to the subgroup iff it closes
// at the root, even when cancellation leaves the displayed five levels.
class WordSubgroup {
    std::vector<std::map<int,int>> edges{1};
    Map parent{0};
    int root(int i){
        while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}
        return i;
    }
public:
    int follow(int i,int letter){
        if(i<0)return -1;
        auto& next=edges[root(i)];
        auto it=next.find(letter);
        return it==next.end()?-1:root(it->second);
    }
    void add(const Map& word){
        int i=0;
        for(int x:word){
            int j=follow(i,x);
            if(j<0){
                j=int(edges.size());edges.emplace_back();parent.push_back(j);
                edges[i][x]=j;edges[j][-x]=i;
            }
            i=j;
        }
        std::vector<std::pair<int,int>> pending{{0,i}};
        while(!pending.empty()){
            auto [a,b]=pending.back();pending.pop_back();
            a=root(a);b=root(b);if(a==b)continue;
            if(!b||(a&&edges[a].size()<edges[b].size()))std::swap(a,b);
            parent[b]=a;
            for(auto [x,j]:edges[b]){
                auto [it,inserted]=edges[a].emplace(x,j);
                if(!inserted)pending.emplace_back(it->second,j);
            }
            edges[b].clear();
        }
    }
    bool contains(const Map& word){
        int i=0;
        for(int x:word)i=follow(i,x);
        return i==0;
    }
};
inline std::string element(const Group& g,const Map& v){
    if(g.freeWord){
        std::string s;
        for(int x:v){s+=char('a'+std::abs(x)-1);if(x<0)s+="^{-1}";}
        return s.empty()?"1":s;
    }
    if(v.empty())return "";
    if(!g.abstract())return g.label(v[0]);
    if(v.size()==1)return std::to_string(v[0]);
    std::string s="(";
    for(int x:v){if(s.size()>1)s+=",";s+=std::to_string(x);}
    return s+")";
}
// A diagnostic preserves a rejected finite value only for the inspector.
// A caller must test status, never use that value as an image. This is
// numerical evidence, not an assertion of exactness or totality.
enum class EvaluationStatus { Value, Unsupported, SourceDomain, TargetDomain, Undefined, Budget };
using ScalarStatus=EvaluationStatus;
struct ScalarResult {
    ScalarStatus status=ScalarStatus::Unsupported;
    double sample=0;
    int arrow=0;
    bool intermediate=false;
    std::optional<double> value()const{return status==ScalarStatus::Value?std::optional<double>{sample}:std::nullopt;}
};
struct CoordinateResult {
    EvaluationStatus status=EvaluationStatus::Unsupported;
    std::vector<double> sample;
    int arrow=0;
    bool intermediate=false;
    std::optional<std::vector<double>> value()&&{
        if(status!=EvaluationStatus::Value)return {};
        return std::move(sample);
    }
};
// Reverse dependency graph for recorded universal constructions. A stale
// certificate is not a request to destroy a carrier or user-authored maps.
// Propagate affected certificates first, then detach them atomically.
struct ConstructionImpact {
    std::set<int> objects,mediators;
};
inline ConstructionImpact constructionImpact(const std::map<int,Group>& objects,const std::map<int,Arrow>& arrows,
                                              const std::set<int>& changed={}){
    std::map<int,std::set<int>> byObject,byArrow,mediatorsByObject,mediatorsByArrow;
    std::vector<std::pair<bool,int>> queue; // true: object certificate; false: arrow certificate
    ConstructionImpact result;
    std::set<int> invalidArrows;
    auto staleObject=[&](int i){if(result.objects.insert(i).second)queue.emplace_back(true,i);};
    auto staleArrow=[&](int k){if(invalidArrows.insert(k).second)queue.emplace_back(false,k);};
    for(int k:changed)staleArrow(k);
    for(auto& [id,g]:objects)if(g.constructionKind){
        for(int i:g.constructionFactors){byObject[i].insert(id);if(!objects.contains(i))staleObject(id);}
        auto depends=[&](int k){byArrow[k].insert(id);if(!arrows.contains(k))staleObject(id);};
        for(int k:g.constructionArrows)depends(k);
        for(size_t j=2;j<g.constructionEdges.size();j+=3)depends(g.constructionEdges[j]);
        if(g.graphOf){
            depends(g.graphOf);
            if(g.constructionFactors.size()==3&&objects.contains(g.constructionFactors[2])&&
               objects.at(g.constructionFactors[2]).constructionKind!=3)staleObject(id);
        }
    }
    for(auto& [id,f]:arrows)if(f.universalKind){
        mediatorsByObject[f.universalObject].insert(id);mediatorsByArrow[id].insert(id);
        bool stale=!objects.contains(f.universalObject)||
            ((f.universalKind<=2||f.universalKind>=5)&&!objects.at(f.universalObject).constructionKind);
        for(int k:f.universalLegs)if(k){mediatorsByArrow[k].insert(id);stale|=!arrows.contains(k);}
        if(stale){result.mediators.insert(id);staleArrow(id);}
    }
    for(size_t n=0;n<queue.size();++n){
        auto [object,id]=queue[n];
        if(object){
            for(int q:byObject[id])staleObject(q);
            for(int k:mediatorsByObject[id])if(result.mediators.insert(k).second)staleArrow(k);
            if(objects.contains(id))for(int k:objects.at(id).constructionArrows)staleArrow(k);
        }else{
            for(int q:byArrow[id])staleObject(q);
            for(int k:mediatorsByArrow[id])if(result.mediators.insert(k).second)staleArrow(k);
        }
    }
    return result;
}
struct Workspace {
    std::map<int,Group> objects;
    std::map<int,Arrow> arrows;
    int nextObject = 1, nextArrow = 1;
    bool sameState(const Workspace& o)const{
        if(objects!=o.objects||arrows.size()!=o.arrows.size()||nextObject!=o.nextObject||nextArrow!=o.nextArrow)return false;
        for(auto& [k,f]:arrows)if(!o.arrows.contains(k)||!f.sameState(o.arrows.at(k)))return false;
        return true;
    }
    // Finite carriers are indexed by their actual elements. The free group
    // uses reduced signed words when their basis fits the word editor.
    // Infinite/large carriers retain a symbolic generator family.
    int freeGroup(int basis){
        auto& b=objects.at(basis);
        if(b.emptySet){Group g{Kind::Cyclic,1,1};g.form=Form::Group;g.freeBasis=basis;g.tex="1";g.alias="Free group on empty set";
            int target=add(g),k=link(basis,target,{},false,Morph::Function);arrows.at(k).relation=Relation::Inclusion;arrows.at(k).generatorInclusion=true;return k;}
        Group g{Kind::Abstract,1,1};g.form=Form::Group;g.freeBasis=basis;
        g.freeWord=!b.abstract()&&b.size()<=26;
        g.symbolicFree=!g.freeWord;g.rank=g.freeWord?b.size():0;
        g.alias="Free group";g.x=b.x;g.y=b.y;
        int target=add(g);
        std::vector<Map> columns;
        if(g.freeWord)for(int i=1;i<=g.rank;i++)columns.push_back({i});
        int k=byRule(basis,target,Morph::Function,std::move(columns),{"s\\mapsto [s]"});
        auto& f=arrows.at(k);f.relation=Relation::Inclusion;f.generatorInclusion=true;
        if(g.symbolicFree)f.representatives={{"s","[s]"},{"t","[t]"}};
        return k;
    }
    int add(Group group) {
        if(group.size()<=1) group.a=group.b=0;
        int id = nextObject++;
        int slot = (id-1)%9;
        group.x = .18f + .32f*(slot%3);
        group.y = .22f + .28f*(slot/3);
        if(group.parent&&objects.contains(group.parent)){
            const auto& base=objects.at(group.parent);
            int siblings=0;
            for(auto& [i,h]:objects)if(h.parent==group.parent)++siblings;
            group.x=base.x+(siblings%3)*.25f;
            group.y=base.y+(base.y<.5f?1:-1)*(.36f+.25f*(siblings/3));
        }
        objects.emplace(id,group);
        return id;
    }
    int link(int u, int v, Map image, bool identity = false,Morph type=Morph::Group) {
        auto& g = objects.at(u);
        auto& h = objects.at(v);
        if (g.abstract() != h.abstract()) throw std::invalid_argument("Different categories");
        if (identity) {
            if (u != v) throw std::invalid_argument("Identity needs an endomorphism");
            if (!g.abstract()) {
                image.resize(g.size());
                std::iota(image.begin(),image.end(),0);
            }
        }
        if(g.abstract()&&!g.rank&&type==Morph::Group)type=Morph::Formal;
        if(identity)type=g.set()?Morph::Function:g.ring()?Morph::Ring:g.module()?Morph::Module:type;
        if (!g.abstract() && !validMap(g,h,image,type)) throw std::invalid_argument("Invalid homomorphism");
        Arrow a{u,v,std::move(image)};a.type=type;a.emptyMap=g.emptySet&&type==Morph::Function;
        if (g.abstract() && !identity) a.path.push_back(nextArrow);
        arrows.emplace(nextArrow,std::move(a));
        return nextArrow++;
    }
    bool realMap(int id,int depth=0)const{
        if(depth>64||!arrows.contains(id))return false;
        auto& f=arrows.at(id);
        if(f.first)return realMap(f.first,depth+1)&&realMap(f.second,depth+1);
        auto& src=objects.at(f.from);
        if(src.graphOf&&src.graphOf<id&&src.constructionArrows.size()==3&&
            (id==src.constructionArrows[0]||id==src.constructionArrows[1])&&arrows.contains(src.graphOf))
            return realMap(src.graphOf,depth+1);
        return f.formula.valid()||!f.polynomial.empty()||
            (f.path.empty()&&objects.at(f.from).realLine());
    }
    // A standard scalar map is eligible for Cartesian plots and analysis;
    // graph projections additionally evaluate parameterized graph elements.
    bool scalarMap(int id,std::map<int,bool>& cache,int depth=0)const{
        if(depth>64||!arrows.contains(id))return false;
        if(cache.contains(id))return cache.at(id);
        auto& f=arrows.at(id);
        if(f.type==Morph::Formal||!isScalarCarrier(objects.at(f.from))||!isScalarCarrier(objects.at(f.to)))return cache[id]=false;
        if(f.first)return cache[id]=scalarMap(f.first,cache,depth+1)&&scalarMap(f.second,cache,depth+1);
        return cache[id]=f.formula.valid()||!f.polynomial.empty()||f.path.empty()||f.relation==Relation::Inclusion;
    }
    bool scalarMap(int id)const{std::map<int,bool> cache;return scalarMap(id,cache);}
    ScalarResult evaluateScalar(int id,double x,int& budget,int depth=0)const{
        using E=ScalarStatus;
        if(--budget<0||depth>64)return {E::Budget,0,id};
        if(!arrows.contains(id))return {E::Unsupported,0,id};
        auto& f=arrows.at(id);auto& src=objects.at(f.from);auto& dst=objects.at(f.to);
        if(f.type==Morph::Formal)return {E::Unsupported,0,id};
        if(f.first){
            auto y=evaluateScalar(f.first,x,budget,depth+1);
            if(y.status!=E::Value){y.intermediate=true;return y;}
            return evaluateScalar(f.second,y.sample,budget,depth+1);
        }
        // Parameterized graph projections share the original checked map.
        if(src.graphOf&&src.graphOf<id&&src.constructionArrows.size()==3&&
           (id==src.constructionArrows[0]||id==src.constructionArrows[1])&&arrows.contains(src.graphOf)&&realMap(src.graphOf)){
            auto y=evaluateScalar(src.graphOf,x,budget,depth+1);
            if(y.status!=E::Value){y.intermediate=true;return y;}
            double v=id==src.constructionArrows[0]?x:y.sample;
            return {allowsScalar(dst,v)?E::Value:E::TargetDomain,v,id};
        }
        if(!isScalarCarrier(src)||!isScalarCarrier(dst))return {E::Unsupported,0,id};
        if(!allowsScalar(src,x))return {E::SourceDomain,x,id};
        double y=0;
        if(f.formula.valid()){
            budget-=int(f.formula.terms.size());
            if(budget<0)return {E::Budget,0,id};
            y=f.formula(x);
        }else if(!f.polynomial.empty()){
            budget-=int(f.polynomial.size());
            if(budget<0)return {E::Budget,0,id};
            for(auto i=f.polynomial.rbegin();i!=f.polynomial.rend();++i)y=y*x+*i;
        }else if(f.path.empty()||f.relation==Relation::Inclusion)y=x;
        else return {E::Unsupported,0,id};
        if(!std::isfinite(y))return {E::Undefined,y,id};
        return {allowsScalar(dst,y)?E::Value:E::TargetDomain,y,id};
    }
    std::optional<double> evaluateReal(int id,double x)const{
        int budget=4096;return evaluateScalar(id,x,budget).value();
    }
    // Computable coordinate maps use real arithmetic for formula-defined functions and
    // explicit linear column rules; finite target indices and discrete coordinates
    // are still validated as such. Arbitrary LaTeX rules are never evaluated.
    bool coordinateMap(int id,int depth=0)const{
        if(depth>64||!arrows.contains(id))return false;
        auto& f=arrows.at(id);auto& g=objects.at(f.from);auto& h=objects.at(f.to);
        int n=coordinateDimension(g),m=coordinateDimension(h);
        if(n<1||m<1||f.type==Morph::Formal)return false;
        if(f.first)return coordinateMap(f.first,depth+1)&&coordinateMap(f.second,depth+1);
        if(!f.coordinateFormulas.empty())return coordinateFormulaEndpoints(g,h)&&f.type==Morph::Function&&
            int(f.coordinateFormulas.size())==m&&std::all_of(f.coordinateFormulas.begin(),f.coordinateFormulas.end(),
                [&](auto& p){return p.valid()&&p.variablesUsed()<=n;});
        if(f.formula.valid()||!f.polynomial.empty())return n==1&&m==1&&g.abstract()&&h.abstract();
        if(f.path.empty())return n==m;
        if(!g.abstract())return !f.image.empty()||!f.columns.empty()||g.emptySet;
        if(f.columns.empty())return false;
        if(realCoordinates(g)||g.base=="Q")return h.abstract()&&(h.base=="Q"||h.base=="R")&&
            (f.type==Morph::Function||f.type==Morph::Module&&g.module()&&h.module()&&g.base==h.base)&&
            int(f.columns.size())==n&&std::all_of(f.columns.begin(),f.columns.end(),[&](auto& col){return int(col.size())==m;});
        return true;
    }
    CoordinateResult evaluateCoordinateResult(int id,const std::vector<double>& x,int& budget,int depth=0)const{
        using E=EvaluationStatus;
        if(--budget<0||depth>64)return {E::Budget,{},id};
        if(!arrows.contains(id))return {E::Unsupported,{},id};
        auto& f=arrows.at(id);auto& g=objects.at(f.from);auto& h=objects.at(f.to);
        if(f.type==Morph::Formal||coordinateDimension(g)<1||coordinateDimension(h)<1)return {E::Unsupported,{},id};
        if(!allowsCoordinates(g,x))return {E::SourceDomain,x,id};
        if(f.first){
            auto u=evaluateCoordinateResult(f.first,x,budget,depth+1);
            if(u.status!=E::Value){u.intermediate=true;return u;}
            return evaluateCoordinateResult(f.second,u.sample,budget,depth+1);
        }
        if(!coordinateMap(id,depth))return {E::Unsupported,{},id};
        std::vector<double> y;
        if(!f.coordinateFormulas.empty()){
            for(auto& p:f.coordinateFormulas){
                budget-=int(p.terms.size());
                if(budget<0)return {E::Budget,{},id};
                y.push_back(p(x));
            }
        }else if(f.formula.valid()||!f.polynomial.empty()){
            auto v=evaluateScalar(id,x[0],budget,depth);
            return {v.status,{v.sample},v.arrow,v.intermediate};
        }else if(f.path.empty()&&f.image.empty())y=x;
        else if(g.abstract()&&h.abstract()&&!f.columns.empty()&&(realCoordinates(g)||g.base=="Q")){
            y.assign(size_t(coordinateDimension(h)),0);
            budget-=int(x.size()*y.size());
            if(budget<0)return {E::Budget,{},id};
            for(size_t i=0;i<x.size();i++)for(size_t j=0;j<y.size();j++)y[j]+=x[i]*f.columns[i][j];
        }else{
            Map v;for(double a:x){if(std::floor(a)!=a||std::abs(a)>1e8)return {E::SourceDomain,x,id};v.push_back(int(a));}
            auto u=evaluate(id,v);if(!u)return {E::Undefined,{},id};for(int a:*u)y.push_back(a);
        }
        if(std::any_of(y.begin(),y.end(),[](double v){return !std::isfinite(v);}))return {E::Undefined,std::move(y),id};
        return {allowsCoordinates(h,y)?E::Value:E::TargetDomain,std::move(y),id};
    }
    std::optional<std::vector<double>> evaluateCoordinates(int id,const std::vector<double>& x,int depth=0)const{
        int budget=4096;return evaluateCoordinateResult(id,x,budget,depth).value();
    }
    // Points are finite element indices, integer coordinates, or signed letters.
    std::optional<Map> evaluate(int id,const Map& x)const{
        auto& f=arrows.at(id);
        auto& src=objects.at(f.from);auto& dst=objects.at(f.to);
        if(src.emptySet)return {};
        if(!f.coordinateFormulas.empty()){
            std::vector<double> args(x.begin(),x.end());auto y=evaluateCoordinates(id,args);
            if(!y)return {};Map v;for(double a:*y){if(std::floor(a)!=a||std::abs(a)>2147483647.)return {};v.push_back(int(a));}return v;
        }
        // Inputs and outputs use ambient coordinates, including for dZ.
        if(src.integerStep!=1 && (x.size()!=1 ||
            (src.integerStep ? x[0]%src.integerStep!=0 : x[0]!=0)))return {};
        if(f.first){
            auto y=evaluate(f.first,x);
            return y?evaluate(f.second,*y):std::nullopt;
        }
        if(!f.image.empty()){
            if(x.size()!=1||x[0]<0||x[0]>=int(f.image.size()))return {};
            return Map{f.image[x[0]]};
        }
        if(src.graphOf&&src.graphOf<id&&src.constructionArrows.size()==3&&arrows.contains(src.graphOf)){
            auto& original=arrows.at(src.graphOf);auto& a=objects.at(original.from);auto& b=objects.at(original.to);
            int n=a.abstract()?a.rank:1,m=b.abstract()?b.rank:1;
            if(n>0&&m>0&&int(x.size())==n+m&&!realMap(src.graphOf)){
                Map first(x.begin(),x.begin()+n),second(x.begin()+n,x.end());
                if(auto y=evaluate(src.graphOf,first);y&&*y==second){
                    if(id==src.constructionArrows[0])return first;
                    if(id==src.constructionArrows[1])return second;
                    if(id==src.constructionArrows[2])return x;
                }
            }
            return {};
        }
        if(f.path.empty())return x;
        if(!f.basisRule.empty())return applyBasis(src,dst,f.basisRule,x);
        if(f.generatorInclusion&&src.base=="N"&&dst.module()&&dst.rank<0&&x.size()==1&&x[0]>=0)
            return Map{1,x[0]};
        if(f.columns.empty())return {};
        if(!src.abstract()){
            if(x.size()!=1||x[0]<0||x[0]>=int(f.columns.size()))return {};
            return f.columns[x[0]];
        }
        Map result(dst.freeWord?0:std::max(1,dst.rank),0);
        auto apply=[&](int i,int exponent){
            if(i<0||i>=int(f.columns.size()))return false;
            auto& col=f.columns[i];
            if(dst.freeWord){
                if(exponent>10000||exponent< -10000)return false;
                for(int j=0;j<std::abs(exponent);++j)for(size_t k=0;k<col.size();++k){
                    int a=exponent<0?-col[col.size()-1-k]:col[k];
                    if(!result.empty()&&result.back()==-a)result.pop_back();else result.push_back(a);
                    if(result.size()>10000)return false;
                }
            }else if(!dst.abstract()){
                int v=col.at(0),d=dst.order(v);
                result[0]=dst.mul(result[0],dst.power(v,(exponent%d+d)%d));
            }else{
                if(col.size()!=result.size())return false;
                for(size_t j=0;j<col.size();j++){
                    long long a=result[j]+1LL*exponent*col[j];
                    if(a<-2147483647LL||a>2147483647LL)return false;
                    result[j]=int(a);
                }
            }
            return true;
        };
        if(src.freeWord||src.presentationRank&&src.abstract()){
            for(int a:x)if(!apply(std::abs(a)-1,a<0?-1:1))return {};
        }else{
            if(x.size()!=f.columns.size())return {};
            for(size_t i=0;i<x.size();i++)if(!apply(int(i),src.integerStep?x[i]/src.integerStep:0))return {};
        }
        return result;
    }
    int byRule(int u,int v,Morph type,std::vector<Map> columns,std::vector<std::string> rules={}){
        if(!objects.contains(u)||!objects.contains(v))throw std::invalid_argument("Missing endpoint");
        Arrow a{u,v,{}, {nextArrow}};
        a.type=type;a.columns=std::move(columns);a.rules=std::move(rules);
        arrows.emplace(nextArrow,std::move(a));return nextArrow++;
    }
    int byBasis(int u,int v,Morph type,BasisRule rule){
        if((type!=Morph::Module&&type!=Morph::Group)||!validBasisRule(objects.at(u),objects.at(v),rule))
            throw std::invalid_argument("Invalid linear map on generators");
        int k=byRule(u,v,type,{});arrows.at(k).basisRule=std::move(rule);return k;
    }
    Arrow composite(int f,int g,int id) const {
        auto a = compose(arrows.at(f),arrows.at(g));
        a.emptyMap=objects.at(a.from).emptySet&&!objects.at(a.to).abstract()&&a.type==Morph::Function;
        a.first = f; a.second = g;
        if(a.image.empty()&&a.path.empty()&&(!arrows.at(f).image.empty()||!arrows.at(g).image.empty()))a.path={id};
        if(!objects.at(a.from).abstract()&&!objects.at(a.to).abstract()&&a.image.empty()){
            Map image;
            for(int i=0;i<objects.at(a.from).size();++i){
                auto y=evaluate(f,{i});if(!y)break;
                auto z=evaluate(g,*y);if(!z||z->size()!=1)break;
                image.push_back(z->front());
            }
            if(int(image.size())==objects.at(a.from).size())a.image=image;
        }
        return a;
    }
    int combine(int f,int g){
        arrows.emplace(nextArrow,composite(f,g,nextArrow));
        return nextArrow++;
    }
    // A replacement keeps its identity. Recompute materialized composites
    // in creation order, including nested composites and mixed domains.
    void invalidateConstructions(const std::set<int>& changed={}){
        auto impact=constructionImpact(objects,arrows,changed);
        for(int id:impact.objects){
            auto& g=objects.at(id);
            if(g.graphOf)g.tex="\\Gamma_{\\mathrm{old}}";
            g.detachedConstruction=g.constructionKind;
            static constexpr const char* captions[]={"","Detached product snapshot","Detached coproduct snapshot","Detached limit snapshot","Detached colimit snapshot","Detached graph snapshot"};
            if(g.detachedConstruction>=1&&g.detachedConstruction<=5)g.alias=captions[g.detachedConstruction];
            g.clearConstruction();
        }
        for(int id:impact.mediators)arrows.at(id).clearUniversal();
    }
    std::set<int> replace(int id,Arrow replacement){
        auto& current=arrows.at(id);
        if(current.first||replacement.first||current.from!=replacement.from||current.to!=replacement.to||
           current.type!=replacement.type)throw std::invalid_argument("Incompatible replacement");
        if(!replacement.path.empty())replacement.path={id};
        current=std::move(replacement);
        std::set<int> changed{id};
        for(auto& [key,f]:arrows)if(f.first&&(changed.contains(f.first)||changed.contains(f.second))){
            f=composite(f.first,f.second,key);
            changed.insert(key);
        }
        invalidateConstructions(changed);
        return changed;
    }
    Junction junction(int f,int g) const {
        auto& a=arrows.at(f);auto& b=arrows.at(g);
        if(a.to!=b.from || a.image.empty() || b.image.empty()) throw std::invalid_argument("Group chain required");
        return {image(a),kernel(b)};
    }
    Map section(int id) const {
        auto& p=arrows.at(id);
        for(auto& s:hom(objects.at(p.to),objects.at(p.from))) {
            bool split=true;
            for(int j=0;j<int(s.size());++j)
                if(p.image.at(s[j])!=j) {split=false;break;}
            if(split) return s;
        }
        return {};
    }
    // Realize cycles as a subgroup before taking the quotient by boundaries.
    int homology(int i,int j) {
        auto t=junction(i,j);
        if(!t.complex()) throw std::invalid_argument("Not a complex");
        auto& middle=objects.at(arrows.at(i).to);
        Map all(middle.size());std::iota(all.begin(),all.end(),0);
        auto cycles=realize(middle,t.outgoingKernel,all,int(t.outgoingKernel.size()));
        Map boundaries;
        for(int x=0;x<int(cycles.elements.size());++x)
            if(std::binary_search(t.incoming.begin(),t.incoming.end(),cycles.elements[x])) boundaries.push_back(x);
        if(normalClosure(cycles.group,boundaries)!=boundaries)
            throw std::invalid_argument("Boundaries not normal in cycles");
        auto q=quotient(cycles.group,boundaries);
        q.group.alias="H(f"+std::to_string(i)+",f"+std::to_string(j)+") = "+q.group.type();
        int ker=add(cycles.group);
        link(ker,arrows.at(i).to,cycles.elements);
        return link(ker,add(q.group),q.projection);
    }
    int subobject(int base,const Map& subset,bool ideal=false){
        auto& g=objects.at(base);
        if(ideal&&!g.ringProducts.empty())throw std::invalid_argument("Ideal module over a product ring is not implemented");
        Map all(g.size());std::iota(all.begin(),all.end(),0);
        auto sub=realize(g,subset,all,int(subset.size()));
        auto& h=sub.group;
        h.parent=base;
        if(g.module()||ideal){
            h.structure=ideal?Structure::Ideal:Structure::Module;
            h.scalars=ideal?g.n:g.scalars;h.action=g.action;
        }
        if(g.kind==Kind::Cyclic)h.embedding=sub.elements;
        h.alias=std::string(ideal?"Ideal ":g.module()?"Submodule ":"Subgroup ")+h.type();
        if(!g.embedding.empty())for(auto& i:h.embedding)i=g.embedding.at(i);
        int k=add(h);
        int arrow=link(k,base,sub.elements,false,g.module()?Morph::Module:Morph::Group);
        arrows.at(arrow).relation=Relation::Inclusion;
        return arrow;
    }
    int inclusion(int id,bool useKernel) {
        auto& f=arrows.at(id);
        if(f.type==Morph::Function)throw std::invalid_argument("Group map required");
        int target=useKernel?f.from:f.to;
        auto& g=objects.at(target);
        Map all(g.size());std::iota(all.begin(),all.end(),0);
        auto subset=useKernel?kernel(f):image(f);
        auto sub=realize(g,subset,all,int(subset.size()));
        sub.group.parent=target;
        if(f.type==Morph::Module){sub.group.structure=Structure::Module;sub.group.scalars=g.scalars;sub.group.action=g.action;}
        sub.group.alias=std::string(useKernel?"ker":"im")+" f"+std::to_string(id)+" = "+sub.group.type();
        int arrow=link(add(sub.group),target,sub.elements,false,f.type==Morph::Module?Morph::Module:Morph::Group);
        arrows.at(arrow).relation=Relation::Inclusion;
        return arrow;
    }
    int cokernel(int id) {
        auto& f=arrows.at(id);
        if(f.type==Morph::Function)throw std::invalid_argument("Group map required");
        auto& g=objects.at(f.to);
        auto q=quotient(g,normalClosure(g,image(f)));
        if(f.type==Morph::Module){q.group.structure=Structure::Module;q.group.scalars=g.scalars;q.group.action=g.action;}
        q.group.alias="coker f"+std::to_string(id)+" = "+q.group.type();
        int arrow=link(f.to,add(q.group),q.projection,false,f.type==Morph::Module?Morph::Module:Morph::Group);
        arrows.at(arrow).relation=Relation::Projection;
        return arrow;
    }
    // A canonical short exact sequence, including both zero objects.
    Map shortExact(int id) {
        auto& f=arrows.at(id);
        auto& g=objects.at(f.from);
        int inc=inclusion(id,true);
        auto q=quotient(g,kernel(f));
        int proj=link(f.from,add(q.group),q.projection);
        arrows.at(proj).relation=Relation::Projection;
        int zeroL=add({Kind::Cyclic,1,1}),zeroR=add({Kind::Cyclic,1,1});
        return {link(zeroL,arrows.at(inc).from,{0}),inc,proj,
            link(arrows.at(proj).to,zeroR,Map(q.group.size(),0))};
    }
    void remove(int object, int arrow) {
        if (object){
            for(auto& [i,g]:objects){
                if(g.homSource==object||g.homTarget==object)g.homSource=g.homTarget=g.homKind=0;
                if(g.parent==object)g.parent=0;if(g.freeBasis==object)g.freeBasis=0;
                if(g.ambient==object)g.ambient=0;if(g.subgroup==object)g.subgroup=0;
            }
            objects.erase(object);
        }
        // Parents always precede their composites.
        for (auto it=arrows.begin(); it!=arrows.end();) {
            auto& a = it->second;
            if (it->first==arrow || a.from==object || a.to==object ||
                (a.first && (!arrows.contains(a.first) || !arrows.contains(a.second))))
                it = arrows.erase(it);
            else ++it;
        }
        for(auto& [i,f]:arrows)if(f.projection&&!arrows.contains(f.projection))f.projection=0;
        invalidateConstructions();
    }
};
}
