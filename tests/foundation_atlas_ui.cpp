class Scene;
#include "../source/graphics/gui/MathSandbox.h"
#include "../source/graphics/imgui/imgui_internal.h"
#include <cassert>
#include <iostream>

struct SandboxTest {
    static void run(MathSandbox& s){
        auto& io=ImGui::GetIO();
        auto frame=[&](){ImGui::NewFrame();s.Draw(0);ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);};
        auto click=[&](float x,float y){io.AddMousePosEvent(x,y);frame();io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();};
        frame();frame();assert(s.atlas.available()&&!s.atlas.open);
        click(600,19);assert(s.atlas.open);
        auto& a=s.atlas;
        int old=0,newCards=0,tensor=0,lastI=-1,firstSupplement=-1;
        for(int i=0;i<int(a.cards.size());++i){
            auto& c=a.cards[i];
            if(!c.supplemental)++old;
            if(c.id.starts_with("I.")){assert(a.chapterOf(c)==0);lastI=i;}
            if(c.exercise)continue;
            if(c.id.starts_with("VIII.1.")){
                assert(c.supplemental&&a.chapterOf(c)==0&&a.number(c)==6&&a.hasExample(c));
                assert(c.code.empty()&&c.steps.size()==3&&c.details.size()==3&&c.frames.size()==3&&!c.definitions.empty());
                if(firstSupplement<0)firstSupplement=i;++newCards;
            }else if(c.id.starts_with("VIII.")){assert(a.chapterOf(c)==4);++tensor;}
            else if(c.id.starts_with("A."))assert(a.chapterOf(c)==5);
        }
        assert(old==122&&newCards==8&&firstSupplement==lastI+1);
        auto select=[&](const std::string& id,bool example){
            auto it=std::find_if(a.cards.begin(),a.cards.end(),[&](const auto& c){return c.id==id;});
            assert(it!=a.cards.end());a.current=int(it-a.cards.begin());a.chapter=a.chapterOf(*it);it->example=example;it->step=0;frame();
        };
        select("VIII.1.5a",true);assert(s.active=="VIII.1.5a#example");
        assert(s.categories.functors.size()==2&&s.bindings.size()==3);
        a.cards[a.current].step=2;frame();
        assert(s.bindings[2].status(s.w)==AtlasSemantics::Evidence::Exact);
        auto copy=s.w.arrows.at(3);copy.image={0,1};
        s.histories[s.active]={};s.captureHistory();
        s.updateMap(3,copy);frame();
        assert(s.bindings[2].status(s.w)==AtlasSemantics::Evidence::Mismatch);
        auto saved=s.sceneJson();auto loaded=s.decodeScene(saved);
        assert(loaded.lean.empty()&&loaded.doc.categories==s.categories&&loaded.doc.w.sameState(s.w));
        s.captureHistory();assert(s.historyStep(false));frame();assert(s.bindings[2].status(s.w)==AtlasSemantics::Evidence::Exact);
        assert(s.historyStep(true));frame();assert(s.bindings[2].status(s.w)==AtlasSemantics::Evidence::Mismatch);
        s.views[1].reading=StudyAtlas::Lean;frame();
        s.views[1].reading=StudyAtlas::Proof;
        select("VIII.1.4a",true);assert(s.categories.functors.size()==1);
        int limit=0;for(auto& [id,g]:s.w.objects)if(g.constructionKind==FiniteDiagram::Limit)limit=id;
        assert(limit&&s.w.objects.at(limit).size()==3);
        s.categoryPanel.open=true;frame();frame();
        auto title=std::string("Categories and functors###categoriesmath")+std::to_string(reinterpret_cast<uintptr_t>(&s));
        assert(ImGui::FindWindowByName(title.c_str())!=nullptr);
        s.categoryPanel.open=false;
        select("VIII.1.5a",false);assert(s.active=="VIII.1.5a"&&s.bindings[2].status(s.w)==AtlasSemantics::Evidence::Schematic);
        select("VIII.1.5a",true);assert(s.w.arrows.at(3).image==copy.image&&s.bindings[2].status(s.w)==AtlasSemantics::Evidence::Mismatch);
        std::cout<<"Foundations UI: clicked Study Atlas, "<<old<<" legacy + "<<newCards<<" category supplements + "<<tensor<<" tensor cards, stable grouping, finite/General distinction, checked real functors, naturality update + undo/redo, scene round-trip and Lean-unavailable view\n";
    }
};
int main(){
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};
    io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;
    UiTheme::apply(false);MathNotation::fonts();
    MathSandbox s;SandboxTest::run(s);ImGui::DestroyContext();
}
