#include "../source/graphics/MathConstruction.h"
#include <cassert>
#include <cstdio>

using namespace Algebra;

struct Cospan {
    MathDocumentModel d;
    int a,b,c,f,g,p,u,composite;
    Map legs;
    Cospan(){
        auto& w=d.w;
        a=w.add(FiniteDiagram::carrier(3,Morph::Function));
        b=w.add(FiniteDiagram::carrier(2,Morph::Function));
        c=w.add(FiniteDiagram::carrier(2,Morph::Function));
        f=w.link(a,c,{0,1,1},false,Morph::Function);
        g=w.link(b,c,{1,0},false,Morph::Function);
        auto r=FiniteDiagram::buildLimit(w,{{a,b,c},{{0,2,f},{1,2,g}}});
        p=r.object;legs=r.arrows;
        int v=w.add(FiniteDiagram::carrier(1,Morph::Function));
        int x=w.link(v,a,{1},false,Morph::Function),y=w.link(v,b,{0},false,Morph::Function);
        auto m=FiniteDiagram::universal(w,p,{x,y});assert(m&&m->exact);
        u=FiniteDiagram::addMediator(w,*m);
        composite=w.combine(u,legs[0]);
    }
    MathConstruction::MapChange edit(Map image){
        auto replacement=d.w.arrows.at(g);replacement.image=std::move(image);
        return MathConstruction::replaceMap(d,g,std::move(replacement));
    }
};

int main(){
    Cospan t;
    auto& w=t.d.w;
    auto colimit=FiniteDiagram::buildColimit(w,{{t.a,t.b,t.c},{{0,2,t.f},{1,2,t.g}}});
    int other=w.add(FiniteDiagram::carrier(2,Morph::Function));
    auto product=Categorical::construct(w,{t.p,other},Categorical::Product);
    auto coproduct=Categorical::construct(w,{t.p,other},Categorical::Coproduct);
    auto graph=FiniteDiagram::graph(w,t.g);
    auto graphOfProjection=FiniteDiagram::graph(w,t.legs[0]);
    t.d.elementPins.push_back({t.p,1,{{0},{},{}}});
    t.d.elementPins.push_back({t.a,2,{{1},{},{}}});
    w.objects.at(t.p).x=.23f;w.objects.at(t.p).y=.65f;
    t.d.names[t.p]="P";
    const auto objects=w.objects.size(),arrows=w.arrows.size();const int no=w.nextObject,na=w.nextArrow;
    auto ch=t.edit({1,1});
    if(!ch.live.blocked.empty())std::fprintf(stderr,"Unexpected blocked: %s\n",ch.live.failure.c_str());
    assert(ch.live.rebuilt.contains(t.p)&&ch.live.rebuilt.contains(colimit.object));
    assert(ch.live.rebuilt.contains(product.object)&&ch.live.rebuilt.contains(coproduct.object));
    assert(ch.live.rebuilt.contains(graph.object)&&ch.live.rebuilt.contains(graphOfProjection.object));
    assert(ch.live.rebuiltMediators.contains(t.u));
    assert(w.objects.at(t.p).size()==4&&w.objects.at(t.p).constructionArrows==t.legs);
    assert(w.objects.at(t.p).x==.23f&&w.objects.at(t.p).y==.65f&&t.d.names.at(t.p)=="P");
    assert(w.objects.size()==objects&&w.arrows.size()==arrows&&w.nextObject==no&&w.nextArrow==na);
    assert(w.objects.at(product.object).size()==8&&w.objects.at(coproduct.object).size()==6);
    assert(w.arrows.at(t.composite).image==Map{1}&&ch.live.changedArrows.contains(t.composite));
    assert(FiniteDiagram::validMediator(w,t.u));
    assert(FiniteDiagram::validGraph(w,graph.object)&&FiniteDiagram::validGraph(w,graphOfProjection.object));
    assert(t.d.elementPins.size()==1&&t.d.elementPins[0].object==t.a);
    assert(MathSceneIO::graph(MathSceneIO::graph(w)).sameState(w));

    // A changed but equally sized carrier can identify distinct elements.
    Cospan blocked;
    int v=blocked.d.w.add(FiniteDiagram::carrier(1,Morph::Function));
    int authored=blocked.d.w.link(v,blocked.p,{0},false,Morph::Function);
    blocked.d.elementPins.push_back({blocked.p,1,{{0},{},{}}});
    auto stale=blocked.edit({1,1});
    assert(stale.live.blocked.contains(blocked.p)&&stale.live.rebuilt.empty());
    assert(blocked.d.w.objects.at(blocked.p).size()==3&&!blocked.d.w.objects.at(blocked.p).constructionKind);
    assert(blocked.d.w.objects.at(blocked.p).detachedConstruction==FiniteDiagram::Limit);
    assert(blocked.d.w.arrows.at(authored).image==Map{0}&&blocked.d.elementPins.size()==1);
    assert(MathSceneIO::graph(MathSceneIO::graph(blocked.d.w)).sameState(blocked.d.w));

    // No factorization on the new cone, even if a limit object alone
    // could be rebuilt. Keep the entire old closure as a snapshot.
    Cospan incompatible;
    auto failed=incompatible.edit({0,0});
    assert(failed.live.blocked.contains(incompatible.p)&&failed.live.blockedMediators.contains(incompatible.u));
    assert(incompatible.d.w.objects.at(incompatible.p).size()==3&&!incompatible.d.w.arrows.at(incompatible.u).universalKind);
    assert(MathSceneIO::graph(MathSceneIO::graph(incompatible.d.w)).sameState(incompatible.d.w));

    // Explicit canonical-leg edit is not silently overridden.
    Cospan direct;
    auto arrow=direct.d.w.arrows.at(direct.legs[0]);arrow.image={0,0,0};
    auto changed=MathConstruction::replaceMap(direct.d,direct.legs[0],arrow);
    assert(changed.live.blocked.contains(direct.p));
    assert(direct.d.w.arrows.at(direct.legs[0]).image==Map({0,0,0}));

    // Symbolic graph of a numerical formula is still the actual graph
    // of the current function; there is no finite enumeration to claim.
    MathDocumentModel real;Group r{Kind::Abstract,1,1};r.base="R";r.rank=1;r.structure=Structure::Set;r.form=Form::Set;
    int x=real.w.add(r),y=real.w.add(r);
    int f=real.w.byRule(x,y,Morph::Function,{});real.w.arrows.at(f).formula=RealMath::Formula("x");
    auto gamma=FiniteDiagram::graph(real.w,f);
    auto rule=real.w.arrows.at(f);rule.formula=RealMath::Formula("2*x");
    auto update=MathConstruction::replaceMap(real,f,rule);
    if(!update.live.blocked.empty())std::fprintf(stderr,"Graph blocked: %s\n",update.live.failure.c_str());
    assert(update.live.rebuilt.contains(gamma.object)&&FiniteDiagram::validGraph(real.w,gamma.object));
    assert(real.w.evaluateReal(gamma.second,3)==6);
    assert(MathSceneIO::graph(MathSceneIO::graph(real.w)).sameState(real.w));
    MathDocumentModel same;
    auto& sw=same.w;
    int sa=sw.add(FiniteDiagram::carrier(3,Morph::Function)),sb=sw.add(FiniteDiagram::carrier(2,Morph::Function)),
        sc=sw.add(FiniteDiagram::carrier(2,Morph::Function));
    int sf=sw.link(sa,sc,{0,1,1},false,Morph::Function),sg=sw.link(sb,sc,{1,0},false,Morph::Function);
    auto sl=FiniteDiagram::buildLimit(sw,{{sa,sb,sc},{{0,2,sf},{1,2,sg}}});
    int sv=sw.add(FiniteDiagram::carrier(1,Morph::Function));
    int authoredSame=sw.link(sv,sl.object,{0},false,Morph::Function);
    auto sr=sw.arrows.at(sg);sr.image={0,1};
    auto sameSize=MathConstruction::replaceMap(same,sg,sr);
    assert(sameSize.live.blocked.contains(sl.object)&&sameSize.live.failure.find("authored map")!=std::string::npos);
    assert(sw.objects.at(sl.object).size()==3&&sw.arrows.at(authoredSame).image==Map{0});
    assert(MathSceneIO::graph(MathSceneIO::graph(sw)).sameState(sw));

    // Empty equalizer becomes a finite carrier, retaining object and map IDs.
    MathDocumentModel zero;
    int a0=zero.w.add(FiniteDiagram::carrier(2,Morph::Function)),b0=zero.w.add(FiniteDiagram::carrier(2,Morph::Function));
    int f0=zero.w.link(a0,b0,{0,0},false,Morph::Function),g0=zero.w.link(a0,b0,{1,1},false,Morph::Function);
    auto eq=FiniteDiagram::buildLimit(zero.w,{{a0,b0},{{0,1,f0},{0,1,g0}}});
    assert(zero.w.objects.at(eq.object).emptySet);
    auto rr=zero.w.arrows.at(g0);rr.image={0,1};
    auto z= MathConstruction::replaceMap(zero,g0,rr);
    assert(z.live.rebuilt.contains(eq.object)&&zero.w.objects.at(eq.object).size()==1&&!zero.w.objects.at(eq.object).emptySet);
    assert(FiniteDiagram::validDiagramConstruction(zero.w,eq.object));
    assert(MathSceneIO::graph(MathSceneIO::graph(zero.w)).sameState(zero.w));

    // Failed direct mutation (incompatible endpoints) leaves the model
    // unchanged, including its materialized dependencies.
    auto snapshot=zero.w;
    auto invalid=zero.w.arrows.at(g0);invalid.to=a0;
    bool caught=false;try{(void)MathConstruction::replaceMap(zero,g0,invalid);}catch(const std::invalid_argument&){caught=true;}
    assert(caught&&zero.w.sameState(snapshot));
    invalid=zero.w.arrows.at(g0);invalid.image={0,42};
    caught=false;try{(void)MathConstruction::replaceMap(zero,g0,invalid);}catch(const std::invalid_argument&){caught=true;}
    assert(caught&&zero.w.sameState(snapshot));
    std::puts("Live construction: stable limit/coproduct/graph/mediator identities, transitive projections and composites, snapshot on unsafe edits, pins and scene roundtrip");
}
