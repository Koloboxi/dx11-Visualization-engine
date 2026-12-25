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
        click(s.propertiesPanel.buttonMin,s.propertiesPanel.buttonMax);
        assert(s.propertiesPanel.open);frame();assert(row(s,"Cardinality").status==Status::Exact);
        auto suffix=std::to_string(reinterpret_cast<uintptr_t>(&s));
        auto* panel=ImGui::FindWindowByName(("Mathematical properties###propertiesmath"+suffix).c_str());
        auto* main=ImGui::FindWindowByName(("###math"+suffix).c_str());
        assert(panel&&main&&panel!=main&&panel->Active&&panel->Size.x>=500);
        auto f=s.categories.functors[0];auto c=s.categories.categories[0];
        auto message=s.categoryLimit(c,f,false);assert(message.find("checked finite")!=std::string::npos);
        int old=s.object;assert(s.w.objects.at(old).size()==3);
        auto canonical=s.w.objects.at(old).constructionArrows;
        int v=s.w.add(FiniteDiagram::carrier(1,Morph::Function));
        int a=s.w.link(v,f.objects[0],{1},false,Morph::Function),b=s.w.link(v,f.objects[1],{0},false,Morph::Function);
        auto m=FiniteDiagram::universal(s.w,old,{a,b});assert(m&&m->exact);
        int u=FiniteDiagram::addMediator(s.w,*m);
        s.selectNode(old);frame();assert(row(s,"Limit").status==Status::Exact);
        const auto initialCaption=s.notation(old);
        s.histories[s.active]={};s.captureHistory();
        int g=f.arrows[1];auto replacement=s.w.arrows.at(g);replacement.image={1,1};
        s.updateMap(g,replacement);
        s.selectNode(old);frame();assert(row(s,"Limit").status==Status::Detached);
        assert(s.notation(old).find("snapshot")!=std::string::npos&&s.notation(old)!=initialCaption);
        assert(!s.w.arrows.at(u).universalKind&&s.edge(u).find("\\exists!")==std::string::npos);
        for(int k:canonical)assert(s.w.arrows.contains(k));
        auto loaded=s.decodeScene(s.sceneJson());assert(loaded.doc.w.sameState(s.w));
        assert(loaded.doc.w.objects.at(old).detachedConstruction==FiniteDiagram::Limit);
        s.captureHistory();assert(s.historyStep(false));s.selectNode(old);frame();
        assert(row(s,"Limit").status==Status::Exact&&s.notation(old)==initialCaption);
        assert(s.w.arrows.at(u).universalKind&&s.edge(u).find("\\exists!")!=std::string::npos);
        assert(s.historyStep(true));s.selectNode(old);frame();assert(row(s,"Limit").status==Status::Detached);
        s.categoryLimit(c,f,false);frame();assert(s.w.objects.at(s.object).size()==4);
        assert(row(s,"Limit").status==Status::Exact);
        s.selectArrow(g);frame();assert(row(s,"Injective").status==Status::Refuted);
        // Inspector recomputes when the same selected map changes again.
        replacement.image={1,0};s.updateMap(g,replacement);frame();
        assert(row(s,"Injective").status==Status::Exact);
        assert(s.propertiesPanel.key==g&&s.propertiesPanel.isArrow);
        // Check the user-named old result still carries a visible old label.
        s.names[old]="L";assert(s.notation(old).find("old")!=std::string::npos);
        std::cout<<"Property window: top-panel click, selection, 3→4 tuples, stale notation, existing links and mediator, JSON, undo/redo, live map evidence\n";
    }
};
int main(){
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};
    io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;
    ImGui::StyleColorsDark();MathNotation::fonts();
    assert(MathNotation::formulae.size()>=600);
    MathSandbox s;SandboxTest::run(s);ImGui::DestroyContext();
}
