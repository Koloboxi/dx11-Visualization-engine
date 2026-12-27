#include "../source/graphics/MathConstruction.h"
#include "../source/graphics/MathPresentation.h"
#include <cassert>
#include <iostream>
#include <type_traits>
#ifdef IMGUI_VERSION
#error The carrier model must not depend on ImGui.
#endif
using namespace Algebra;
int main(){
    static_assert(std::is_base_of_v<CarrierStorage,Group>);
    static_assert(std::is_base_of_v<AlgebraicStructure,Group>);
    static_assert(std::is_base_of_v<ObjectDefinition,Group>);
    static_assert(std::is_base_of_v<ObjectPresentation,Group>);
    Group c{Kind::Cyclic,5,1};
    assert(c.finiteCardinality()==5&&std::get<FiniteCarrier>(c.carrier()).contains(4));
    assert(!allowsCoordinates(c,{5})&&!allowsCoordinates(c,{.5}));
    c.structure=Structure::Ring;assert(c.mul(3,4)==2&&c.ringMul(3,4)==2);
    Group empty{Kind::Cyclic,1,1};empty.structure=Structure::Set;empty.emptySet=true;
    assert(empty.finiteCardinality()==0&&!allowsCoordinates(empty,{0}));
    Group formal{Kind::Abstract,1,1};formal.form=Form::Category;
    assert(!formal.finiteCardinality()&&std::get<OpaqueCarrier>(formal.carrier()).formalCategory);
    Group word{Kind::Abstract,1,1};word.freeWord=true;word.rank=2;
    assert(std::get<FreeWordCarrier>(word.carrier()).generators==2&&!coordinateCarrier(word));
    Group symbolic{Kind::Abstract,1,1};symbolic.symbolicFree=true;
    assert(std::holds_alternative<SymbolicFreeCarrier>(symbolic.carrier()));
    Group presented{Kind::Abstract,1,1};presented.presentationRank=3;
    assert(std::get<PresentedWordCarrier>(presented.carrier()).generators==3);
    auto lattice=Group::numeric(NumberDomain::Integer,2,2);
    assert(std::get<NumericCarrier>(lattice.carrier()).dimension==2&&allowsCoordinates(lattice,{2,-4})&&!allowsCoordinates(lattice,{1,2}));
    auto countable=Group::numeric(NumberDomain::Rational,-1);
    assert(std::get<NumericCarrier>(countable.carrier()).dimension==-1&&!coordinateCarrier(countable));
    auto real=Group::numeric(NumberDomain::Real);real.structure=Structure::Set;real.tex="R^*";
    auto interval=Group::realInterval(-1,2,true,false);interval.tex="domain";
    auto punctured=real;punctured.setExcludedZero(true);punctured.tex="domain Q";
    Workspace w;int r=w.add(real),i=w.add(interval),p=w.add(punctured);
    assert(allowsScalar(w.objects.at(r),0)); // misleading caption not a restriction
    assert(!allowsScalar(w.objects.at(i),-1)&&allowsScalar(w.objects.at(i),2));
    assert(!allowsCoordinates(w.objects.at(i),{-1})&&allowsCoordinates(w.objects.at(i),{2}));
    assert(!allowsScalar(w.objects.at(p),0)&&allowsScalar(w.objects.at(p),1));
    int f=w.byRule(r,p,Morph::Function,{},{});
    w.arrows.at(f).formula=RealMath::Formula("x");
    assert(!w.evaluateReal(f,0)&&w.evaluateReal(f,1)==1);
    w.objects.at(p).tex="\\mathbb{R}";w.objects.at(i).tex="[-1,2]";
    assert(!w.evaluateReal(f,0)&&!allowsScalar(w.objects.at(i),-1));
    auto saved=MathSceneIO::document(w);auto decoded=MathSceneIO::decode(saved);
    assert(decoded.sameState(w)&&!decoded.evaluateReal(f,0));
    // Legacy v1 without restriction field: convert original TeX once.
    auto legacy=saved;
    for(auto& obj:legacy["workspace"]["objects"]){
        int id=obj["id"];auto& data=obj["data"];data.erase("domainRestrictions");
        if(id==r)data["tex"]="\\mathbb{R}"; // whole R
        if(id==p)data["tex"]="\\mathbb{R}^{*}";
        if(id==i)data["tex"]="(-1,2]";
    }
    auto migrated=MathSceneIO::decode(legacy);
    assert(!allowsScalar(migrated.objects.at(p),0)&&!allowsScalar(migrated.objects.at(i),-1));
    assert(migrated.objects.at(p).domainRestrictions==ExcludeZero);
    migrated.objects.at(p).tex="renamed";assert(!allowsScalar(migrated.objects.at(p),0));
    auto invalid=saved;invalid["workspace"]["objects"][0]["data"]["domainRestrictions"]=88;
    bool rejected=false;try{(void)MathSceneIO::decode(invalid);}catch(const std::exception&){rejected=true;}assert(rejected);
    std::cout<<"Typed carrier/law/definition/view storage: finite indices, numeric dimensions, open and punctured domains, legacy v1 migration and evaluation passed\n";
}
