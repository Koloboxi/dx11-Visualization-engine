#include "../source/graphics/MathProperties.h"
#include "../source/graphics/MathSceneIO.h"
#include <cassert>
#include <iostream>

using namespace Algebra;
using namespace MathProperties;
static const Row& find(const Report& r,const S& name){
    auto it=std::find_if(r.begin(),r.end(),[&](const auto& p){return p.property==name;});
    if(it==r.end())throw std::runtime_error("Missing property "+name);
    return *it;
}
static void check(const Report& r,const S& name,Status expected){assert(find(r,name).status==expected);}
int main(){
    Workspace w;
    int a=w.add({Kind::Cyclic,6,1}),b=w.add({Kind::Cyclic,3,1});
    int f=w.link(a,b,{0,1,2,0,1,2});
    check(object(w,a),"Cyclic",Status::Exact);
    auto info=arrow(w,f,7);
    check(info,"Injective",Status::Refuted);check(info,"Surjective",Status::Exact);
    check(info,"Preserves declared structure",Status::Exact);
    check(info,"Monomorphism",Status::Refuted);assert(find(info,"Monomorphism").detail.find("Conflicts")!=S::npos);
    check(info,"Epimorphism",Status::Exact);check(info,"Isomorphism",Status::Refuted);
    int d=w.add({Kind::Dihedral,3,2});
    check(object(w,d),"Commutative",Status::Refuted);check(object(w,d),"Cyclic",Status::Refuted);
    int q=w.add(quaternion());
    check(object(w,q),"Group laws",Status::Exact);check(object(w,q),"Commutative",Status::Refuted);

    Group ring{Kind::Cyclic,6,1};ring.structure=Structure::Ring;int r=w.add(ring);
    ring.n=5;int field=w.add(ring);
    check(object(w,r),"Field",Status::Refuted);check(object(w,field),"Field",Status::Exact);
    auto product=Categorical::construct(w,{r,field},Categorical::Product);
    check(object(w,product.object),"Product",Status::Exact);
    check(object(w,product.object),"Field",Status::Refuted);
    int unit=w.add(FiniteDiagram::carrier(1,Morph::Ring));check(object(w,unit),"Field",Status::Refuted);

    Group ab{Kind::Cyclic,3,1};ab.structure=Structure::Module;ab.scalars=6;
    int module=w.add(ab);check(object(w,module),"Module laws",Status::Exact);
    ab.scalars=2;int bad=w.add(ab);check(object(w,bad),"Module laws",Status::Refuted);

    int empty=w.add(FiniteDiagram::carrier(0,Morph::Function)),empty2=w.add(FiniteDiagram::carrier(0,Morph::Function));
    int unique=w.link(empty,empty2,{},false,Morph::Function);
    check(arrow(w,unique),"Bijective",Status::Exact);
    int nonempty=w.add(FiniteDiagram::carrier(1,Morph::Function));
    unique=w.link(empty,nonempty,{},false,Morph::Function);
    check(arrow(w,unique),"Surjective",Status::Refuted);

    Group real{Kind::Abstract,1,1};real.structure=Structure::Set;real.form=Form::Set;real.base="R";real.rank=1;
    int x=w.add(real),y=w.add(real);
    int scalar=w.byRule(x,y,Morph::Function,{});w.arrows.at(scalar).formula=RealMath::Formula("1/x");
    auto sampled=arrow(w,scalar);
    check(sampled,"Defined on sampled domain",Status::NumericalViolation);check(sampled,"Continuity",Status::Unknown);
    assert(find(sampled,"Defined on sampled domain").detail.find("x = 0")!=S::npos);
    w.arrows.at(scalar).formula=RealMath::Formula("x*x");
    sampled=arrow(w,scalar);
    check(sampled,"Defined on sampled domain",Status::Numerical);
    check(sampled,"Sampled target membership",Status::Numerical);
    check(sampled,"Distinct sampled outputs",Status::NumericalViolation);
    check(sampled,"Monomorphism",Status::Unknown);
    check(arrow(w,scalar,1),"Monomorphism",Status::Assumed);
    int ident=w.link(x,x,{},true,Morph::Function);check(arrow(w,ident),"Isomorphism",Status::Derived);
    int formal=w.byRule(x,y,Morph::Function,{},{"f(x)"});check(arrow(w,formal),"Epimorphism",Status::Unknown);

    // Actual multivariate coordinate Formula maps; numeric evidence
    // remains local even when each point is defined and distinct.
    Group plane=real;plane.rank=2;int R2=w.add(plane);
    Group interval=real;interval.form=Form::Interval;interval.lo=0;interval.hi=1;interval.tex="[0,1]";
    int I=w.add(interval);
    auto vectorRule=[&](int from,int to,std::initializer_list<S> expressions){
        int k=w.byRule(from,to,Morph::Function,{});
        for(auto& text:expressions)w.arrows.at(k).coordinateFormulas.emplace_back(text,w.objects.at(from).rank);
        return k;
    };
    int projected=vectorRule(R2,y,{"x1"});
    check(arrow(w,projected),"Defined on sampled domain",Status::Numerical);
    check(arrow(w,projected),"Sampled target membership",Status::Numerical);
    check(arrow(w,projected),"Distinct sampled outputs",Status::NumericalViolation);
    check(arrow(w,projected),"Monomorphism",Status::Unknown);
    check(arrow(w,projected),"Continuity",Status::Unknown);
    int shear=vectorRule(R2,R2,{"x1+x2","x2"});
    check(arrow(w,shear),"Distinct sampled outputs",Status::Numerical);
    check(arrow(w,shear),"Isomorphism",Status::Unknown);
    int undefined=vectorRule(R2,y,{"1/(x1*x2)"});
    check(arrow(w,undefined),"Defined on sampled domain",Status::NumericalViolation);
    check(arrow(w,undefined),"Sampled target membership",Status::Unknown);
    int outOfDomain=vectorRule(R2,I,{"x1"});
    check(arrow(w,outOfDomain),"Defined on sampled domain",Status::Numerical);
    check(arrow(w,outOfDomain),"Sampled target membership",Status::NumericalViolation);
    int onward=vectorRule(I,R2,{"x","x*x"});
    int badComposite=w.combine(outOfDomain,onward);
    check(arrow(w,badComposite),"Defined on sampled domain",Status::NumericalViolation);
    assert(find(arrow(w,badComposite),"Defined on sampled domain").detail.find("intermediate")!=S::npos);
    check(arrow(w,onward),"Distinct sampled outputs",Status::Numerical);
    Group natural=plane;natural.base="N";int N2=w.add(natural);
    int log=vectorRule(N2,y,{"log(x1+x2+1)"});
    check(arrow(w,log),"Defined on sampled domain",Status::Numerical);
    assert(find(arrow(w,log),"Defined on sampled domain").detail.find("9 valid input")!=S::npos);
    Group lattice=plane;lattice.base="Z";lattice.integerStep=2;int Z2=w.add(lattice);
    int latticeMap=vectorRule(Z2,R2,{"x1/2","x2/2"});
    check(arrow(w,latticeMap),"Distinct sampled outputs",Status::Numerical);
    Group high=plane;high.rank=26;int highId=w.add(high);
    int highMap=vectorRule(highId,y,{"x26"});
    auto highReport=arrow(w,highMap);
    check(highReport,"Defined on sampled domain",Status::Numerical);
    assert(find(highReport,"Defined on sampled domain").detail.find("center/axis/pair samples")!=S::npos);
    int unsupported=w.byRule(R2,y,Morph::Function,{},{"unknown"});
    check(arrow(w,unsupported),"Map definition",Status::Unknown);
    assert(w.evaluateCoordinates(projected,{0,1})==std::optional<Vector>{Vector{0}});
    assert(!w.evaluateCoordinates(outOfDomain,{-1,0}));
    // Formula-generated scalar/coordinate compositions must never certify
    // global injectivity, surjectivity or continuity.
    int vectorize=vectorRule(y,R2,{"x","x*x"});
    int comp=w.combine(projected,vectorize);
    check(arrow(w,comp),"Defined on sampled domain",Status::Numerical);
    check(arrow(w,comp),"Distinct sampled outputs",Status::NumericalViolation);
    check(arrow(w,comp),"Epimorphism",Status::Unknown);
    Workspace c;int A=c.add(FiniteDiagram::carrier(3,Morph::Function)),B=c.add(FiniteDiagram::carrier(2,Morph::Function)),C=c.add(FiniteDiagram::carrier(2,Morph::Function));
    int h=c.link(A,C,{0,1,1},false,Morph::Function),g=c.link(B,C,{1,0},false,Morph::Function);
    FiniteDiagram::Diagram diagram{{A,B,C},{{0,2,h},{1,2,g}}};
    auto limit=FiniteDiagram::buildLimit(c,diagram);auto colimit=FiniteDiagram::buildColimit(c,diagram);
    assert(c.objects.at(limit.object).size()==3);
    check(object(c,limit.object),"Limit",Status::Exact);
    int V=c.add(FiniteDiagram::carrier(1,Morph::Function));
    int va=c.link(V,A,{1},false,Morph::Function),vb=c.link(V,B,{0},false,Morph::Function);
    auto mediation=FiniteDiagram::universal(c,limit.object,{va,vb});assert(mediation&&mediation->exact);
    int mediator=FiniteDiagram::addMediator(c,*mediation);check(arrow(c,mediator),"Unique mediator",Status::Exact);
    Arrow updated=c.arrows.at(g);updated.image={1,1};c.replace(g,updated);
    auto& old=c.objects.at(limit.object);assert(old.size()==3&&!old.constructionKind&&old.detachedConstruction==FiniteDiagram::Limit);
    check(object(c,limit.object),"Limit",Status::Detached);
    for(int k:limit.arrows)assert(c.arrows.contains(k));
    assert(c.arrows.contains(mediator)&&!c.arrows.at(mediator).universalKind);
    assert(c.objects.at(colimit.object).detachedConstruction==FiniteDiagram::Colimit);
    auto fresh=FiniteDiagram::buildLimit(c,diagram);
    assert(c.objects.at(fresh.object).size()==4);check(object(c,fresh.object),"Limit",Status::Exact);
    auto saved=MathSceneIO::graph(c);assert(MathSceneIO::graph(saved).sameState(c));
    std::cout<<"Property evidence: finite group/ring/module laws and witnesses, empty maps, scalar/vector sampling and collisions/codomain violations, assumptions, symbolic identity, detached limit/colimit, mediator invalidation, JSON round-trip\n";
}
