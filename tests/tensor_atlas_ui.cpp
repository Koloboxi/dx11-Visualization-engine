class Scene;
#include "../source/graphics/gui/MathSandbox.h"
#include "../source/graphics/imgui/imgui_internal.h"
#include <cassert>
#include <iostream>
struct SandboxTest {
    static void run(MathSandbox& s){
        auto& atlas=s.atlas;atlas.open=true;
        auto frame=[&](){ImGui::NewFrame();s.Draw(0);ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);};
        auto choose=[&](const std::string& id){auto it=std::find_if(atlas.cards.begin(),atlas.cards.end(),[&](const auto& c){return c.id==id;});assert(it!=atlas.cards.end());atlas.current=int(it-atlas.cards.begin());};
        int seen=0;
        for(const auto& id:TensorAtlas::ids){choose(id);auto& card=atlas.cards[atlas.current];card.example=false;card.step=0;frame();frame();assert(s.active==id&&card.steps.size()==3&&!card.definitions.empty()&&s.bindings.size()==3&&card.supplemental);
            for(int i=1;i<3;i++){card.step=i;frame();assert(s.lastStep==i&&s.bindings.size()==3);}card.example=true;card.step=0;frame();frame();assert(s.active==id+"#example"&&s.bindings.size()==3);
            s.views[0].whole=true;frame();s.views[0].whole=false;auto data=s.decodeScene(s.sceneJson());assert(data.doc.w.sameState(s.w));seen++;
        }
        choose("VIII.4.2a");auto& card=atlas.cards[atlas.current];card.example=true;card.step=0;frame();
        auto old=s.w;auto before=s.tensorInputs;auto edit=before;edit.prime=3;edit.rank=1;edit.degree=3;auto& io=ImGui::GetIO();
        auto click=[&](ImVec2 a,ImVec2 b){assert(b.x>a.x&&b.y>a.y);io.AddMousePosEvent((a.x+b.x)*.5f,(a.y+b.y)*.5f);frame();io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();frame();};
        click(s.tensorInputMin,s.tensorInputMax);assert(GImGui->OpenPopupStack.Size>0);s.pendingTensor=edit;frame();click(s.tensorRebuildMin,s.tensorRebuildMax);assert(s.tensorInputs==edit&&!s.w.sameState(old));
        assert(s.historyStep(false)&&s.tensorInputs==before&&s.w.sameState(old));assert(s.historyStep(true)&&s.tensorInputs==edit);
        std::cout<<seen<<" tensor Atlas cards via actual UI, all examples, roundtrips and input rebuild undo/redo passed\n";
    }
};
int main(){ImGui::CreateContext();UiTheme::apply(false);auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;MathNotation::fonts();unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);MathSandbox s;SandboxTest::run(s);ImGui::DestroyContext();}
