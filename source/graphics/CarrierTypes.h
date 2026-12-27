#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace Algebra {
using Map = std::vector<int>;
enum class Structure { Group, Set, Ring, Module, Ideal };
enum class Morph { Group, Function, Ring, Module, Formal };
enum class Form { Auto, Set, Group, Cyclic, Quotient, Cosets, Interval, Product, Ring, Module, Zero, Category };
enum class Relation { Map, Inclusion, Projection, Action, Sequence, Operation };
enum class Kind { Cyclic, Dihedral, Product, Abstract, Tabulated };
enum class NumberDomain { None, Natural, Integer, Rational, Real, Complex };

inline NumberDomain numberDomain(std::string_view base){
    if(base=="N")return NumberDomain::Natural;
    if(base=="Z")return NumberDomain::Integer;
    if(base=="Q")return NumberDomain::Rational;
    if(base=="R")return NumberDomain::Real;
    if(base=="C")return NumberDomain::Complex;
    return NumberDomain::None;
}

inline const char* numberSymbol(NumberDomain domain){
    switch(domain){
    case NumberDomain::Natural:return "N";
    case NumberDomain::Integer:return "Z";
    case NumberDomain::Rational:return "Q";
    case NumberDomain::Real:return "R";
    case NumberDomain::Complex:return "C";
    default:return "";
    }
}

// Carrier descriptors are small values derived from the one storage record.
// They are not a second, cached mathematical model. An abstract carrier
// has no finite cardinality merely because its legacy size() sentinel is 1.
struct FiniteCarrier {
    Kind encoding;
    int rows,columns;
    bool empty;
    int cardinality()const{return empty?0:rows*columns;}
    bool contains(double index)const{
        return std::isfinite(index)&&std::floor(index)==index&&index>=0&&index<cardinality();
    }
};
enum DomainRestriction { ClosedDomain=0, OpenLower=1, OpenUpper=2, ExcludeZero=4 };
struct NumericCarrier {
    NumberDomain domain;
    int dimension,integerStep,families;
    bool punctured=false;
    bool bounded=false;
    double lower=-1,upper=1;
    bool lowerOpen=false,upperOpen=false;
    bool scalar()const{return dimension==1&&domain!=NumberDomain::None&&domain!=NumberDomain::Complex;}
    bool coordinates()const{return dimension>=1&&dimension<=26&&domain!=NumberDomain::None&&domain!=NumberDomain::Complex;}
    bool contains(double value)const{
        if(!std::isfinite(value)||(punctured&&value==0.))return false;
        if(bounded&&(value<lower||value>upper||(lowerOpen&&value==lower)||(upperOpen&&value==upper)))return false;
        if(domain==NumberDomain::Natural)return value>=0&&std::floor(value)==value;
        if(domain==NumberDomain::Integer)return std::floor(value)==value&&(integerStep?std::fmod(value,integerStep)==0:value==0);
        // Q and R are represented numerically; floating samples of Q are
        // not an exact rationality certificate.
        return domain==NumberDomain::Rational||domain==NumberDomain::Real;
    }
};
struct FreeWordCarrier {int generators,basis;};
struct SymbolicFreeCarrier {int basis;};
struct PresentedWordCarrier {int generators;};
struct OpaqueCarrier {bool formalCategory;};
using Carrier=std::variant<FiniteCarrier,NumericCarrier,FreeWordCarrier,SymbolicFreeCarrier,PresentedWordCarrier,OpaqueCarrier>;

// These independent base records own the legacy fields. Existing constructors
// can still use g.kind, g.n, g.rank, etc., but no carrier data is duplicated
// in the law, construction or display records. V1 JSON stays field-based.
struct CarrierStorage {
    Kind kind=Kind::Abstract;
    int n=1,m=1;
    bool emptySet=false;
    Map embedding;
    int rank=0; // -1 for a countable basis
    bool freeWord=false;
    int freeBasis=0;
    bool symbolicFree=false;
    int integerStep=1;
    std::string base;
    double lo=-1,hi=1;
    int basisBlocks=1;
    int presentationRank=0;
    // -1 is only the input adapter's marker for a legacy authoring record.
    // Workspace::add and v1 import normalize it; evaluation never reads TeX.
    int domainRestrictions=-1;
    CarrierStorage()=default;
    CarrierStorage(Kind k,int rows,int columns):kind(k),n(rows),m(columns){}
    bool operator==(const CarrierStorage&)const=default;
    bool abstract()const{return kind==Kind::Abstract;}
    int size()const{return emptySet?0:n*m;}
    int families()const{return rank<0?basisBlocks:rank;}
    std::optional<int> finiteCardinality()const{return abstract()?std::nullopt:std::optional<int>(size());}
    bool numericDomainKnown()const{return numberDomain(base)!=NumberDomain::None;}
    bool lowerOpen()const{return domainRestrictions>=0&&(domainRestrictions&OpenLower);}
    bool upperOpen()const{return domainRestrictions>=0&&(domainRestrictions&OpenUpper);}
    bool excludesZero()const{return domainRestrictions>=0&&(domainRestrictions&ExcludeZero);}
    void setIntervalRestrictions(bool leftOpen,bool rightOpen){
        domainRestrictions=(leftOpen?OpenLower:0)|(rightOpen?OpenUpper:0);
    }
    void setExcludedZero(bool excluded){
        if(domainRestrictions<0)domainRestrictions=ClosedDomain;
        if(excluded)domainRestrictions|=ExcludeZero;
        else domainRestrictions&=~ExcludeZero;
    }
    std::optional<NumericCarrier> numericCarrier(Form form)const{
        if(!abstract()||freeWord||symbolicFree||presentationRank||form==Form::Category||!rank)return {};
        bool bounded=form==Form::Interval;
        auto domain=bounded?NumberDomain::Real:numberDomain(base);
        if(domain==NumberDomain::None)return {};
        return NumericCarrier{domain,rank,integerStep,families(),excludesZero(),bounded,lo,hi,
                              bounded&&lowerOpen(),bounded&&upperOpen()};
    }
    Carrier carrier(Form form)const{
        if(!abstract())return FiniteCarrier{kind,n,m,emptySet};
        if(form==Form::Category)return OpaqueCarrier{true};
        if(freeWord)return FreeWordCarrier{rank,freeBasis};
        if(symbolicFree)return SymbolicFreeCarrier{freeBasis};
        if(presentationRank)return PresentedWordCarrier{presentationRank};
        if(auto numeric=numericCarrier(form))return *numeric;
        return OpaqueCarrier{false};
    }
};
struct AlgebraicStructure {
    Structure structure=Structure::Group;
    int scalars=0,action=0;
    Map products,generators;
    // Finite ring multiplication is independent of its additive table.
    Map ringProducts;
    int ringUnit=-1;
    std::vector<Map> relators;
    Map presentedGenerators;
    bool operator==(const AlgebraicStructure&)const=default;
    bool set()const{return structure==Structure::Set;}
    bool ring()const{return structure==Structure::Ring;}
    bool module()const{return structure==Structure::Module||structure==Structure::Ideal;}
    int multiply(const FiniteCarrier& carrier,int u,int v)const{
        if(carrier.encoding==Kind::Tabulated)return products.at(u*carrier.cardinality()+v);
        int n=carrier.rows,m=carrier.columns;
        int sign=carrier.encoding==Kind::Dihedral&&u/n?-1:1;
        return (u%n+sign*(v%n)+n)%n+n*((u/n+v/n)%m);
    }
    int multiplicativeUnit(const FiniteCarrier& carrier)const{return ringUnit<0?1%carrier.rows:ringUnit;}
    int multiplyRing(const FiniteCarrier& carrier,int u,int v)const{
        return ringProducts.empty()?u*v%carrier.rows:ringProducts.at(u*carrier.cardinality()+v);
    }
};
struct ObjectDefinition {
    Form form=Form::Auto;
    int parent=0,subgroup=0,ambient=0;
    std::string divisor;
    bool unionSet=false;
    int constructionKind=0,constructionCategory=0;
    Map constructionFactors,constructionArrows,constructionEdges;
    bool constructionExact=false;
    int graphOf=0,detachedConstruction=0;
    int homSource=0,homTarget=0,homCategory=0,homKind=0;
    bool operator==(const ObjectDefinition&)const=default;
    void clearConstruction(){constructionKind=constructionCategory=0;constructionFactors.clear();constructionArrows.clear();constructionEdges.clear();constructionExact=false;graphOf=0;}
};
struct ObjectPresentation {
    int a=1,b=1;
    float x=0,y=0;
    std::string alias,tex;
    std::vector<std::string> labels;
    bool fullDefinition=false;
    bool operator==(const ObjectPresentation&)const=default;
};

// Used only at legacy authoring and v1 import. It is not a predicate
// of displayed names: a renamed real line remains a real line.
inline bool puncturedRealLabel(std::string_view label){
    return label=="R^*"||label=="R*"||label=="\\mathbb{R}^*"||label=="\\mathbb{R}^{*}"||
        label=="\\mathbb{R}^\\times"||label=="\\mathbb{R}^{\\times}";
}
}
