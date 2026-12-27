#include "../source/graphics/MathConstruction.h"
#include "../source/graphics/MathAtlasDocument.h"
#include "../source/graphics/FiniteDiagram.h"
#include "../source/graphics/MathHistory.h"
#include "../source/graphics/MathSceneNavigation.h"
#include "../source/graphics/MathPresentation.h"
#include <cassert>
#include <cstdio>

#ifdef IMGUI_VERSION
#error Semantic document and command layer must not include ImGui.
#endif

using namespace Algebra;
int main(){
    MathDocumentModel d;
    d.w=Workspace{};
    int c3=d.w.add({Kind::Cyclic,3,1}),c2=d.w.add({Kind::Cyclic,2,1});
    auto p=MathConstruction::construct(d,{c3,c2},Categorical::Product,{"C_3","C_2"});
    assert(p.exact&&d.w.objects.at(p.object).size()==6);
    MathHistory history;
    history.sync(d);
    d.names[c3]="G";history.observe(d,true);
    d.names[c3]="H";history.observe(d,true);history.observe(d,false);
    assert(history.undo.size()==1);
    auto previous=history.take(d,false);assert(previous&&!previous->names.contains(c3));
    auto next=history.take(*previous,true);assert(next&&next->names.at(c3)=="H");
    d=*next;
    MathPresentation::Labels l(d);
    assert(l.notation(c3)=="H"&&l.edgeName(p.arrows[0])=="\\pi_{1}");
    int free=MathConstruction::generateFree(d,c3,"H");
    assert(free&&d.w.objects.at(free).freeBasis==c3);
    int quotient=MathConstruction::presentGroup(d,0,2,GroupConstructions::parseRelations("a^3,b^2,baba",2),.5f,.5f);
    assert(d.w.objects.at(quotient).size()==6);
    auto h=MathSceneIO::decode(MathSceneIO::document(d.w,MathSceneIO::Json::object()));
    assert(h.sameState(d.w));
    Group r{Kind::Abstract,1,1};r.base="R";r.rank=1;r.structure=Structure::Set;
    Group n=r;n.base="N";
    int a=d.w.add(r),b=d.w.add(n),z=d.w.add(r);
    int f=d.w.byRule(a,b,Morph::Function,{}),g=d.w.byRule(b,z,Morph::Function,{});
    d.w.arrows[f].formula=RealMath::Formula("x");
    d.w.arrows[g].formula=RealMath::Formula("2*x");
    int composed=d.w.combine(f,g);
    int budget=4096;auto bad=d.w.evaluateScalar(composed,.5,budget);
    assert(bad.status==EvaluationStatus::TargetDomain&&bad.intermediate&&bad.arrow==f);
    assert(!d.w.evaluateReal(composed,.5)&&!d.w.evaluateCoordinates(composed,{.5}));
    assert(d.w.evaluateReal(composed,2)==4&&d.w.evaluateCoordinates(composed,{2})==std::vector<double>{4});
    auto edit=d.w.arrows.at(g);edit.formula=RealMath::Formula("3*x");
    auto change=MathConstruction::replaceMap(d,g,edit);
    assert(change.changed.contains(composed)&&d.w.evaluateReal(composed,2)==6);
    Group abstract{Kind::Abstract,1,1};abstract.structure=Structure::Set;
    int x=d.w.add(abstract);d.names[x]="\\mathbb{R}";
    assert(d.w.objects.at(x).numbers()==NumberDomain::None);
    assert(MathPresentation::Labels(d).notation(x)=="\\mathbb{R}");
    // Domain restrictions are identical on scalar and coordinate paths.
    Group interval=r;interval.form=Form::Interval;interval.lo=0;interval.hi=1;interval.tex="(0,1]";
    int i=d.w.add(interval),j=d.w.byRule(i,z,Morph::Function,{});
    d.w.arrows[j].formula=RealMath::Formula("x");
    assert(!d.w.evaluateReal(j,0)&&!d.w.evaluateCoordinates(j,{0})&&d.w.evaluateReal(j,1)==1);
    // Empty function cannot be an isomorphism onto a nonempty target.
    Group empty{Kind::Cyclic,1,1};empty.structure=Structure::Set;empty.emptySet=true;
    Group one=empty;one.emptySet=false;
    int e=d.w.add(empty),o=d.w.add(one),emptyMap=d.w.link(e,o,{},false,Morph::Function);
    assert(MathPresentation::Labels(d).morphism(emptyMap)==MathDocumentModel::Mono);
    MathSceneNavigation nav;
    nav.opened({{"name","unsaved"}});nav.opened({{"name","demo A"}});
    assert(nav.peek()->at("name")=="demo A");
    nav.navigated({{"name","demo B"}});
    assert(nav.peek()->at("name")=="unsaved"&&nav.peek(true)->at("name")=="demo B");
    nav.navigated({{"name","demo A edited"}});
    assert(!nav.peek()&&nav.peek(true)->at("name")=="demo A edited");
    nav.navigated({{"name","unsaved edited"}},true);
    assert(nav.peek()->at("name")=="unsaved edited");
    // Dependent constructions become explicit snapshots transitively; an
    // unrelated product remains current and user-authored links are kept.
    Workspace k;
    Group set{Kind::Cyclic,2,1};set.structure=Structure::Set;
    int x1=k.add(set),x2=k.add(set),x3=k.add(set),other=k.add(set);
    int f1=k.link(x1,x3,{0,1},false,Morph::Function),f2=k.link(x2,x3,{0,1},false,Morph::Function);
    auto pull=FiniteDiagram::buildLimit(k,{{x1,x2,x3},{{0,2,f1},{1,2,f2}}});
    auto dependent=Categorical::construct(k,{pull.object,other},Categorical::Product);
    auto unaffected=Categorical::construct(k,{x1,other},Categorical::Product);
    auto impact=constructionImpact(k.objects,k.arrows,{f1});
    assert(impact.objects.contains(pull.object)&&impact.objects.contains(dependent.object)&&!impact.objects.contains(unaffected.object));
    auto replacement=k.arrows.at(f1);replacement.image={0,0};k.replace(f1,replacement);
    assert(k.objects.at(pull.object).detachedConstruction==FiniteDiagram::Limit&&
           k.objects.at(dependent.object).detachedConstruction==Categorical::Product&&k.objects.at(unaffected.object).constructionKind==Categorical::Product);
    assert(k.arrows.contains(dependent.arrows[0]));
    MathDocumentModel atlas;
    assert(MathAtlasDocument::build(atlas,{"I.3.2","I.3","opposite","",{},false,2}));
    assert(atlas.w.arrows.size()>=6&&!atlas.bindings.empty());
    MathDocumentModel legacy;
    assert(!MathAtlasDocument::build(legacy,{"I.1.2","I.1","intersection","",{},false,2}));
    assert(legacy.w.objects.size()==4&&legacy.w.arrows.size()==4);
    puts("Headless math model, construction commands, history, notation, shared checked numeric evaluation and scene graph roundtrip passed");
}
