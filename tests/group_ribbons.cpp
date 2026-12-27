class Scene;
#include "../source/graphics/gui/MathSandbox.h"
#include <cassert>
#include <iostream>

using namespace Algebra;
using namespace RibbonVisual;

static Group cyclic(int n){Group g{Kind::Cyclic,n,1};g.form=Form::Cyclic;g.tex="C_{"+std::to_string(n)+"}";return g;}
static Strip structured(const Workspace& w,int i){
    Strip out;out.groupPresentation=GroupRibbon::preview(w,i);
    assert(out.groupPresentation);
    if(out.symbolicPresentation())for(const auto& sample:out.groupPresentation->samples)out.cells.push_back(sample.label);
    else out.cells=elements(w.objects.at(i));
    return out;
}
static void exampleChecks(){
    Workspace w;int a=w.add(cyclic(2)),b=w.add(cyclic(3)),trivial=w.add(cyclic(1));
    auto coproduct=Categorical::construct(w,{a,b,trivial},Categorical::Coproduct);
    auto row=structured(w,coproduct.object);auto& p=*row.groupPresentation;
    assert(p.kind==GroupRibbon::Kind::FreeProduct&&!p.quotient&&p.samples.front().label=="1");
    assert(p.factors==Map({a,b,trivial})&&p.samples.size()==7);
    for(const auto& sample:p.samples){
        int previous=-1;
        for(const auto& term:sample.syllables){
            assert(previous!=term.factor&&term.factor!=2);previous=term.factor;
            assert(term.value&&term.value->size()==1&&term.value->front()!=0);
        }
    }
    Strip source;source.cells=elements(w.objects.at(a));
    auto flow=connect(w,coproduct.arrows[0],source,row);
    assert(flow.paths.size()==2&&flow.paths[0].to==0&&flow.paths[1].to==1);
    source.cells=elements(w.objects.at(b));
    flow=connect(w,coproduct.arrows[1],source,row);
    assert(flow.paths.size()==2&&flow.paths[1].to==2); // not 2 -> a longer word by matching cell indices
    int arbitrary=w.byRule(b,coproduct.object,Morph::Group,{},{"g\\mapsto h"});
    assert(connect(w,arbitrary,source,row).paths.empty());
    Group basis{Kind::Abstract,1,1};basis.form=Form::Set;basis.structure=Structure::Set;basis.base="N";basis.rank=1;
    int ni=w.add(basis);auto nf=w.freeGroup(ni);int fn=w.arrows.at(nf).to;
    Group s{Kind::Abstract,1,1};s.form=Form::Set;s.structure=Structure::Set;
    int si=w.add(s);auto sf=w.freeGroup(si);int fs=w.arrows.at(sf).to;
    auto symbolicFree=Categorical::construct(w,{fs,fn},Categorical::Coproduct);
    auto symbolicRow=structured(w,symbolicFree.object);
    assert(symbolicRow.groupPresentation->samples[1].syllables[0].label=="[s_{1}]");
    assert(symbolicRow.groupPresentation->samples[2].syllables[0].label=="[0]");
    Strip graph;graph.cells={"1","[0]","[1]","[0]^{-1}"};graph.freeGraph=graph.symbolicGraph=true;
    graph.values={{},{1},{2},{-1}};
    flow=connect(w,symbolicFree.arrows[1],graph,symbolicRow);
    assert(flow.paths.size()==2&&flow.paths[1].from==1&&flow.paths[1].to==2);
    // A discrete diagram's group limit is owned by product ribbons, even
    // when the factors themselves require symbolic representations.
    auto discrete=FiniteDiagram::buildLimit(w,{{fs,fn},{}},Morph::Group);
    assert(!GroupRibbon::preview(w,discrete.object));
    auto repeated=FiniteDiagram::buildColimit(w,{{a,a},{}},Morph::Group);
    auto repeatedPreview=GroupRibbon::preview(w,repeated.object);
    assert(repeatedPreview&&repeatedPreview->kind==GroupRibbon::Kind::FreeProduct);
    assert(repeatedPreview->samples[1].syllables[0].factor==0&&repeatedPreview->samples[2].syllables[0].factor==1);
    auto trivialColimit=FiniteDiagram::buildColimit(w,{{trivial,trivial},{}},Morph::Group);
    assert(GroupRibbon::preview(w,trivialColimit.object)->samples.size()==1);
    auto oneFactor=Categorical::construct(w,{b,trivial},Categorical::Coproduct);
    auto onePreview=GroupRibbon::preview(w,oneFactor.object);
    assert(onePreview&&onePreview->samples.size()==3&&onePreview->samples.back().syllables[0].value==Map{2});
    int f=w.link(a,b,{0,0});auto push=FiniteDiagram::buildColimit(w,{{a,b},{{0,1,f}}},Morph::Group);
    auto pushPreview=GroupRibbon::preview(w,push.object);
    assert(pushPreview&&pushPreview->kind==GroupRibbon::Kind::GroupColimit&&pushPreview->quotient);
    assert(pushPreview->samples[1].label.starts_with("\\overline{"));
    // Symbolic limit of a diagram with an infinite group is not an
    // arbitrary sample carrier and is not assumed to be the whole product.
    Group G{Kind::Abstract,1,1};G.form=Form::Group;int g=w.add(G);
    int phi=w.byRule(g,a,Morph::Group,{},{"x"});auto limit=FiniteDiagram::buildLimit(w,{{g,a},{{0,1,phi}}},Morph::Group);
    assert(GroupRibbon::preview(w,limit.object)->kind==GroupRibbon::Kind::GroupLimit);
    auto family=GroupConstructions::family(w,g,g,Morph::Group,GroupConstructions::Out,"\\mathrm{Out}(G)");
    int outer=w.add(family.object);assert(GroupRibbon::preview(w,outer)->formula=="\\mathrm{Aut}(G)/\\mathrm{Inn}(G)");

    Group free{Kind::Abstract,1,1};free.freeWord=true;free.rank=2;free.form=Form::Group;
    int x=w.add(free);auto presented=GroupConstructions::presented(2,{{1,1}});assert(presented.abstract());
    int y=w.add(presented);auto repr=structured(w,y);
    assert(repr.groupPresentation->formula.find("a^{2}")!=std::string::npos);
    int q=w.byRule(x,y,Morph::Group,{},{"\\bar{a}","\\bar{b}"});w.arrows.at(q).relation=Relation::Projection;
    assert(GroupRibbon::canonicalProject(w,q));
    Strip words;words.cells={"1","a","b^{-1}","a^2","a^3"};words.values={{},{1},{-2},{1,1},{1,1,1}};words.freeGraph=true;
    flow=connect(w,q,words,repr);
    assert(flow.paths.size()==3&&flow.paths[0].to==0&&flow.paths[1].to==1&&flow.paths[2].from==3&&flow.paths[2].to==0);
    auto closure=GroupRibbon::normalClosure(w,q);assert(closure&&closure->samples[0].word==Map{});
    bool conjugate=false;
    for(auto& sample:closure->samples)conjugate|=sample.word==Map({2,1,1,-2});
    assert(conjugate);
    w.arrows.at(q).rules[1]="x";assert(!GroupRibbon::canonicalProject(w,q)&&!GroupRibbon::normalClosure(w,q));
    assert(connect(w,q,words,repr).paths.empty());
    auto hom=w.byRule(y,a,Morph::Group,{{1},{1}});source.cells=elements(w.objects.at(a));
    flow=connect(w,hom,repr,source);assert(flow.paths.size()+1==repr.cells.size());
    auto bad=w.byRule(y,b,Morph::Group,{{1},{1}});source.cells=elements(w.objects.at(b));
    assert(connect(w,bad,repr,source).paths.empty());
    // Finite presented groups keep the actual computed carrier and pins,
    // rather than being replaced with potentially coincident word classes.
    auto finite=GroupConstructions::presented(1,{{1,1,1}});assert(!finite.abstract()&&finite.size()==3);
    int exact=w.add(finite);auto exactRow=structured(w,exact);
    assert(exactRow.groupPresentation->finiteCarrier&&exactRow.cells==elements(finite));
    assert(ElementProbes::discrete(w,exact,{2}));
}
struct SandboxTest {
    static void run(){
        exampleChecks();
        MathSandbox s; s.w={};s.nodeTex.clear();s.edgeTex.clear();s.ownedBasis.clear();
        Group a{Kind::Abstract,1,1};a.form=Form::Group;a.freeWord=true;a.rank=2;a.tex="F_2";
        int x=s.w.add(a);s.addBasis(x);
        Group n{Kind::Abstract,1,1};n.structure=Structure::Set;n.base="N";n.rank=1;n.form=Form::Set;n.tex="\\mathbb{N}";
        int basis=s.w.add(n);s.generateFree(basis);int y=s.object;
        auto product=Categorical::construct(s.w,{x,y},Categorical::Coproduct);
        int z=product.object;s.selectNode(z);
        s.w.objects.at(x).x=.28f;s.w.objects.at(x).y=.25f;
        s.w.objects.at(y).x=.72f;s.w.objects.at(y).y=.25f;
        s.w.objects.at(z).x=.5f;s.w.objects.at(z).y=.7f;
        s.layout=0;s.views[0]={MathDocument::Ribbons};
        auto draw=[&](){ImGui::NewFrame();s.Draw(0);ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);};
        draw();draw();
        s.views[0].whole=true;draw();
        s.views[0].plotMode=MapPlot::Hybrid;draw();
        auto saved=s.sceneJson();auto loaded=s.decodeScene(saved);
        assert(GroupRibbon::preview(loaded.doc.w,z)->kind==GroupRibbon::Kind::FreeProduct);
        s.views[0].whole=false;s.views[0].plotMode=MapPlot::Bands;
        int p=s.presentGroup(0,2,{{1,1}},{.5f,.7f});
        s.selectNode(p);draw();
        for(auto& [id,f]:s.w.arrows)if(f.to==p&&GroupRibbon::canonicalProject(s.w,id)){s.selectArrow(id);draw();break;}
        std::cout<<"Group ribbons: live factor order and injections, reduced words, diagram quotients and limits, presentation relators, finite evaluated images, actual Whole/isolated/Hybrid and JSON passed\n";
    }
};
int main(){
    ImGui::CreateContext();UiTheme::apply(false);auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;
    MathNotation::fonts();unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    SandboxTest::run();ImGui::DestroyContext();
}
