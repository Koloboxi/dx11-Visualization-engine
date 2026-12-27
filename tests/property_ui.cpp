// Exercise the actual sandbox window and property-inspector selection.
class Scene;
#include "../source/graphics/gui/MathSandbox.h"
#include "../source/graphics/imgui/imgui_internal.h"
#include <cassert>
#include <iostream>

struct SandboxTest {
    static const MathProperties::Row& row(MathSandbox& s,const std::string& property){
        auto it=std::find_if(s.propertiesPanel.rows.begin(),s.propertiesPanel.rows.end(),[&](const auto& p){return p.property==property;});
        if(it==s.propertiesPanel.rows.end())throw std::runtime_error("Missing property "+property);
        return *it;
    }
    static void propertyMenu(){
        using namespace Algebra;
        MathSandbox s;
        s.w={};s.nodes.clear();s.edges.clear();s.names.clear();s.nodeTex.clear();s.edgeTex.clear();
        s.properties.clear();s.ends.clear();s.auxiliary.clear();s.ownedBasis.clear();s.shownBasis.clear();
        // Recreate the presentation/normal-closure construction from the
        // actual menu path, including the legacy symbolic Ends link metadata.
        int quotient=s.presentGroup(0,2,GroupConstructions::parseRelations("a^3,b^2,baba",2),{.5f,.5f});
        int q=0;
        for(const auto& [id,f]:s.w.arrows)if(f.to==quotient&&f.relation==Relation::Projection)q=id;
        assert(q);s.toggleEnds(q,true,false);int kernel=s.ends.at(q).kernel;
        assert(kernel&&s.w.arrows.at(kernel).relation==Relation::Map);
        assert(s.morphism(kernel)==MathDocument::Mono);
        auto source=s.w.arrows.at(q).from;
        int identity=s.w.link(source,source,{},true,Morph::Group);
        Group z{Kind::Abstract,1,1};z.base="Z";z.rank=1;z.form=Form::Group;
        int a=s.w.add(z),b=s.w.add(z);
        int computed=s.w.byRule(a,b,Morph::Group,{{2}});
        assert(s.latticeEnds(computed)&&s.morphism(computed)==MathDocument::Mono);
        int c=s.w.add({Kind::Cyclic,6,1}),d=s.w.add({Kind::Cyclic,3,1});
        int finite=s.w.link(c,d,{0,1,2,0,1,2});
        auto product=Categorical::construct(s.w,{source,a},Categorical::Product);
        auto coproduct=Categorical::construct(s.w,{source,a},Categorical::Coproduct);
        int arbitrary=s.w.byRule(source,source,Morph::Group,{}, {"f(a)"});
        Group generic{Kind::Abstract,1,1};generic.form=Form::Category;
        int x=s.w.add(generic),y=s.w.add(generic);
        auto formalProduct=Categorical::construct(s.w,{x,y},Categorical::Product);
        auto formalCoproduct=Categorical::construct(s.w,{x,y},Categorical::Coproduct);
        // Non-surjective finite unital ring map: the inspector deliberately
        // leaves categorical epi unknown (carrier surjectivity is not the
        // general criterion in Ring). Never substitute our tag for evidence.
        Group r{Kind::Cyclic,2,1};r.structure=Structure::Ring;
        int r1=s.w.add(r),r2=s.w.add(r);
        auto ringProduct=Categorical::construct(s.w,{r1,r2},Categorical::Product);
        int diagonal=s.w.link(r1,ringProduct.object,{0,3},false,Morph::Ring);
        auto report=MathProperties::arrow(s.w,diagonal);
        auto evidence=std::find_if(report.begin(),report.end(),[](auto& row){return row.property=="Epimorphism";});
        assert(evidence!=report.end()&&evidence->status==MathProperties::Status::Unknown);
        // A manually supplied hypothesis remains editable; only mathematical
        // structure can remove the control, not the current selection value.
        s.properties[arbitrary]=MathDocument::Mono;
        MathDocument::View view{MathDocument::Diagram};
        auto frame=[&](bool open){
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({40,40});ImGui::SetNextWindowSize({800,700});
            ImGui::Begin("Property menu fixture",nullptr,ImGuiWindowFlags_NoSavedSettings);
            if(open)ImGui::OpenPopup("inspectDiagram");
            s.diagramMenu(view);
            ImGui::End();ImGui::Render();
        };
        auto checkMenu=[&](int id,bool editable){
            assert(s.canDeclareMorphismProperty(id)==editable);
            s.selectArrow(id);s.edgeMenu=id;s.nodeMenu=0;s.nodes.clear();s.edges={id};
            ImGui::GetIO().AddMousePosEvent(140,90);frame(true);frame(false);
            assert(GImGui->OpenPopupStack.Size==1);
            auto* popup=GImGui->OpenPopupStack[0].Window;assert(popup&&popup->Active);
            // Dear ImGui's locate hook clears this ID only if the actual
            // widget submits it in the popup. This tests UI presence rather
            // than merely rechecking the guard or comparing menu heights.
            auto property=popup->GetID("Property");
            ImGui::DebugLocateItem(property);frame(false);
            assert((GImGui->DebugLocateId==0)==editable);
            GImGui->DebugLocateId=0;GImGui->DebugLocateFrames=0;
            ImGui::ClosePopupToLevel(0,true);
        };
        checkMenu(kernel,false);checkMenu(q,false);checkMenu(identity,false);
        checkMenu(computed,false);checkMenu(finite,false);checkMenu(diagonal,false);
        for(int p:product.arrows)checkMenu(p,false);
        for(int i:coproduct.arrows)checkMenu(i,false);
        checkMenu(arbitrary,true);
        for(int p:formalProduct.arrows)checkMenu(p,true);
        for(int i:formalCoproduct.arrows)checkMenu(i,true);
        std::cout<<"Property popup: hidden for normal-closure kernel, quotient, identity, exact maps, product projections and free-product inclusions; editable for symbolic hypothesis\n";
    }
    static void run(MathSandbox& s){
        using namespace Algebra;using MathProperties::Status;
        auto& io=ImGui::GetIO();
        auto frame=[&](){ImGui::NewFrame();s.Draw(0);ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);};
        auto click=[&](ImVec2 a,ImVec2 b){
            assert(a.x<b.x&&a.y<b.y);io.AddMousePosEvent((a.x+b.x)*.5f,(a.y+b.y)*.5f);frame();
            io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();
        };
        s.layout=0;s.views[0]={MathDocument::Diagram};
        s.w={};s.nodes.clear();s.edges.clear();s.names.clear();s.nodeTex.clear();s.edgeTex.clear();
        s.categoryExample();frame();frame();
        assert(row(s,"Cardinality").status==Status::Exact);
        auto suffix=std::to_string(reinterpret_cast<uintptr_t>(&s));
        auto* main=ImGui::FindWindowByName(("###math"+suffix).c_str());
        assert(main&&main->Active);
        auto sidebar=[&](){
            for(auto* window:GImGui->Windows)
                if(window->Active&&std::string_view(window->Name).find("/mathematical-properties")!=std::string_view::npos)return window;
            return static_cast<ImGuiWindow*>(nullptr);
        };
        auto* panel=sidebar();
        assert(panel&&panel->Flags&ImGuiWindowFlags_ChildWindow);
        assert(panel->RootWindow==main&&panel->Size.x<340.f);
        assert(!ImGui::FindWindowByName(("Mathematical properties###propertiesmath"+suffix).c_str()));
        assert(s.propertiesPanel.key==s.object&&!s.propertiesPanel.isArrow);
        // Select a real morphism, expand its inline editor, and apply a
        // changed finite value through the same actual button as the user.
        const int edit=s.categories.functors[0].arrows[0];
        s.finishMap(edit,false);frame();frame();
        assert(s.propertiesPanel.isArrow&&s.propertiesPanel.key==edit);
        assert(s.propertiesPanel.editMin.x>=panel->Pos.x&&s.propertiesPanel.editMax.x<=panel->Pos.x+panel->Size.x);
        click(s.propertiesPanel.editMin,s.propertiesPanel.editMax);frame();
        assert(s.lastEditor==int(Morph::Function)&&s.columns.size()==3);
        s.columns[0][0]=1;
        // Locate the actual Apply changes control in the sidebar ID scope.
        // Click via its rendered rectangle recorded by the editor.
        assert(s.propertiesPanel.applyMin.x<s.propertiesPanel.applyMax.x);
        click(s.propertiesPanel.applyMin,s.propertiesPanel.applyMax);
        assert(s.w.arrows.at(edit).image==Map({1,1,1}));
        frame();s.columns[0][0]=0;frame();
        click(s.propertiesPanel.applyMin,s.propertiesPanel.applyMax);
        assert(s.w.arrows.at(edit).image==Map({0,1,1}));
        s.selectNode(s.w.arrows.at(edit).from);frame();
        assert(!s.propertiesPanel.isArrow&&row(s,"Cardinality").status==Status::Exact);
        assert(s.propertiesPanel.editMin.x==s.propertiesPanel.editMax.x);
        s.nodes.clear();s.edges.clear();s.arrow=0;frame();
        assert(s.propertiesPanel.key==0&&s.propertiesPanel.rows.empty());
        auto f=s.categories.functors[0];auto c=s.categories.categories[0];
        auto message=s.categoryLimit(c,f,false);assert(message.find("checked finite")!=std::string::npos);
        int old=s.object;assert(s.w.objects.at(old).size()==3);
        auto canonical=s.w.objects.at(old).constructionArrows;
        int v=s.w.add(FiniteDiagram::carrier(1,Morph::Function));
        int a=s.w.link(v,f.objects[0],{1},false,Morph::Function),b=s.w.link(v,f.objects[1],{0},false,Morph::Function);
        auto m=FiniteDiagram::universal(s.w,old,{a,b});assert(m&&m->exact);
        int u=FiniteDiagram::addMediator(s.w,*m);
        s.selectNode(old);frame();assert(row(s,"Limit").status==Status::Exact);
        s.names[old]="L";auto& oldCarrier=s.w.objects.at(old);oldCarrier.x=.41f;oldCarrier.y=.7f;
        s.views[0].mode=MathDocument::Ribbons;s.views[0].whole=true;
        assert(ElementProbes::toggle(s.elementPins,s.w,old,{{2},{}}));
        frame();s.histories[s.active]={};s.captureHistory();
        int g=f.arrows[1];auto replacement=s.w.arrows.at(g);replacement.image={1,1};
        s.updateMap(g,replacement);
        s.selectNode(old);frame();
        assert(row(s,"Limit").status==Status::Exact&&s.w.objects.at(old).size()==4);
        assert(s.w.objects.at(old).constructionArrows==canonical&&s.w.objects.at(old).x==.41f);
        assert(s.notation(old)=="L"&&s.w.arrows.at(u).universalKind&&FiniteDiagram::validMediator(s.w,u));
        assert(s.edge(u).find("\\exists!")!=std::string::npos);
        assert(s.elementPins.empty()); // index 2 would represent another tuple
        auto loaded=s.decodeScene(s.sceneJson());assert(loaded.doc.w.sameState(s.w));
        s.captureHistory();assert(s.historyStep(false));s.selectNode(old);frame();
        assert(row(s,"Limit").status==Status::Exact&&s.w.objects.at(old).size()==3&&s.w.objects.at(old).constructionArrows==canonical);
        assert(s.historyStep(true));s.selectNode(old);frame();
        assert(row(s,"Limit").status==Status::Exact&&s.w.objects.at(old).size()==4);
        // An ordinary authored map from L to X is not a construction
        // recipe. A 4→3 change would silently retarget its element indices.
        int x=s.w.add(FiniteDiagram::carrier(2,Morph::Function));
        int authored=s.w.link(old,x,{0,1,1,0},false,Morph::Function);
        auto previous=s.w.arrows.at(authored);frame();
        replacement.image={1,0};s.updateMap(g,replacement);
        s.selectNode(old);frame();
        assert(row(s,"Limit").status==Status::Detached&&s.w.objects.at(old).size()==4);
        assert(s.w.arrows.at(authored).sameState(previous)&&s.notation(old).find("old")!=std::string::npos);
        assert(!s.w.arrows.at(u).universalKind&&s.edge(u).find("\\exists!")==std::string::npos);
        for(int k:canonical)assert(s.w.arrows.contains(k));
        auto detached=s.decodeScene(s.sceneJson());assert(detached.doc.w.sameState(s.w));
        assert(detached.doc.w.objects.at(old).detachedConstruction==FiniteDiagram::Limit);
        s.categoryLimit(c,f,false);frame();int current=s.object;
        assert(current!=old&&s.w.objects.at(current).size()==3&&row(s,"Limit").status==Status::Exact);
        s.selectArrow(g);frame();assert(row(s,"Injective").status==Status::Exact);
        replacement.image={1,1};s.updateMap(g,replacement);frame();
        assert(row(s,"Injective").status==Status::Refuted&&s.w.objects.at(current).size()==4);
        assert(s.propertiesPanel.key==g&&s.propertiesPanel.isArrow);
        std::cout<<"Property sidebar: live 3→4 tuple limit and mediator with stable IDs, JSON, undo/redo; unsafe attached map retained as snapshot\n";
    }
    static void endpointUI(){
        using namespace Algebra;using MathProperties::Status;
        MathSandbox s;
        auto frame=[&](){ImGui::NewFrame();s.Draw(0);ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);};
        s.toggleEnds(1,true,true);frame();
        auto e=s.ends.at(1);int K=s.w.arrows.at(e.kernel).from,Q=s.w.arrows.at(e.cokernel).to;
        s.names[K]="K";auto replacement=s.w.arrows.at(1);replacement.image=Map(6,0);
        s.updateMap(1,replacement);frame();
        assert(s.ends.at(1).kernel==e.kernel&&s.ends.at(1).cokernel==e.cokernel);
        assert(s.w.objects.at(K).size()==6&&s.w.objects.at(Q).size()==3);
        int target=s.w.add({Kind::Cyclic,6,1});
        int attached=s.w.link(K,target,{0,1,2,3,4,5});
        auto original=s.w.arrows.at(attached);frame();
        replacement.image={0,1,2,0,1,2};s.updateMap(1,replacement);frame();
        s.selectNode(K);frame();
        assert(s.historicalEnds.contains(K)&&s.w.arrows.at(attached).sameState(original));
        assert(row(s,"Kernel/cokernel").status==Status::Detached);
        int current=s.w.arrows.at(s.ends.at(1).kernel).from;
        assert(current!=K&&s.w.objects.at(current).size()==2&&s.w.objects.at(K).size()==6);
        auto decoded=s.decodeScene(s.sceneJson());assert(decoded.doc.historicalEnds==s.historicalEnds);
        assert(decoded.doc.w.sameState(s.w));
        std::cout<<"Endpoint UI: computed kernel/cokernel IDs, snapshot status and new kernel beside preserved user map, scene JSON\n";
    }
};
int main(){
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};
    io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;
    UiTheme::apply(false);MathNotation::fonts();
    assert(MathNotation::formulae.size()>=600);
    MathSandbox s;SandboxTest::run(s);SandboxTest::endpointUI();SandboxTest::propertyMenu();ImGui::DestroyContext();
}
