class Scene;
#include "../source/graphics/gui/MathSandbox.h"
#include "../source/graphics/imgui/imgui_internal.h"
#include <cassert>
#include <iostream>

struct SandboxTest {
    static void run(MathSandbox& s){
        auto& atlas=s.atlas;atlas.open=true;
        auto& io=ImGui::GetIO();
        auto frame=[&](){ImGui::NewFrame();s.Draw(0);ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);};
        auto choose=[&](const std::string& id,bool example){
            auto it=std::find_if(atlas.cards.begin(),atlas.cards.end(),[&](const auto& c){return c.id==id;});
            assert(it!=atlas.cards.end()&&it->supplemental&&it->code.empty());
            atlas.current=int(it-atlas.cards.begin());atlas.chapter=atlas.chapterOf(*it);it->example=example;it->step=0;frame();frame();
            assert(s.active==id+(example?"#example":"")&&atlas.chapter==3&&s.bindings.size()==it->steps.size());
        };
        auto click=[&](ImVec2 a,ImVec2 b){
            assert(b.x>a.x&&b.y>a.y);
            io.AddMousePosEvent((a.x+b.x)*.5f,(a.y+b.y)*.5f);frame();
            io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();frame();
        };
        int seen=0,totalSteps=0,rebuilds=0;
        auto ids=ChapterIVAtlas::ids();
        for(const auto& id:ids){
            for(bool example:{false,true}){
                choose(id,example);auto& card=atlas.cards[atlas.current];
                assert(!s.w.objects.empty()&&!card.definitions.empty());
                for(int i=0;i<int(card.steps.size());i++){
                    card.step=i;frame();assert(s.lastStep==i);
                    for(int arrow:s.bindings[i].arrows)assert(s.w.arrows.contains(arrow)&&s.edges.contains(arrow));
                    ++totalSteps;
                }
                auto loaded=s.decodeScene(s.sceneJson());
                assert(loaded.lean.empty()&&loaded.doc.w.sameState(s.w)&&loaded.doc.groupExampleChoice==s.groupExampleChoice);
                s.views[0].whole=true;frame();s.views[0].whole=false;
            }
            auto labels=ChapterIVAtlas::optionLabels(id);assert(labels.size()>=2);
            // Exercise the real popup/rebuild gesture on the first card of each
            // section, and validate all other options through the model suite.
            if(id.find_last_of('.')!=std::string::npos&&id.substr(id.find_last_of('.')+1)=="1"){
                atlas.cards[atlas.current].step=0;frame();
                auto previous=s.w;int before=s.groupExampleChoice;
                click(s.tensorInputMin,s.tensorInputMax);assert(GImGui->OpenPopupStack.Size>0);
                click(s.groupChoiceMin,s.groupChoiceMax);assert(GImGui->OpenPopupStack.Size>=2);
                click(s.groupOptionMin,s.groupOptionMax);assert(s.pendingGroupChoice==1);
                click(s.tensorRebuildMin,s.tensorRebuildMax);
                assert(s.groupExampleChoice==1&&!s.w.sameState(previous));
                auto rebuilt=s.w;
                auto loaded=s.decodeScene(s.sceneJson());assert(loaded.doc.groupExampleChoice==1&&loaded.doc.w.sameState(rebuilt));
                auto oldFormat=s.sceneJson();oldFormat["document"].erase("groupExampleChoice");
                assert(s.decodeScene(oldFormat).doc.groupExampleChoice==0);
                bool threw=false;try{auto malformed=s.sceneJson();malformed["document"]["groupExampleChoice"]=256;s.decodeScene(malformed);}catch(...){threw=true;}assert(threw);
                assert(s.historyStep(false)&&s.groupExampleChoice==before&&s.w.sameState(previous));
                assert(s.historyStep(true)&&s.groupExampleChoice==1&&s.w.sameState(rebuilt));
                choose(id,false);choose(id,true);assert(s.groupExampleChoice==1&&s.w.sameState(rebuilt));
                ++rebuilds;
            }
            ++seen;
        }
        // The new chapter's concrete categorical product must use the same
        // real layered product view as workspace-created products.
        choose("IV.5.1",true);int product=0;
        for(auto& [id,g]:s.w.objects)if(auto p=RibbonVisual::productSpec(s.w,id);p&&p->finite&&p->count()==2)product=id;
        assert(product);
        s.views[0].stackedProducts=true;s.views[0].whole=true;frame();frame();
        auto stacked=s.decodeScene(s.sceneJson());assert(stacked.doc.views[0].stackedProducts&&stacked.doc.w.sameState(s.w));
        choose("IV.1.1",true);assert(s.views[0].stackedProducts);
        choose("IV.5.1",true);assert(s.views[0].stackedProducts);
        assert(seen>=22&&rebuilds>=4);
        std::cout<<seen<<" Chapter IV UI cards, "<<totalSteps<<" general/example steps, "<<rebuilds<<" actual popup rebuild/undo/redo/scene roundtrips passed\n";
    }
};
int main(){
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};
    io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;
    ImGui::StyleColorsDark();MathNotation::fonts();
    unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    MathSandbox s;SandboxTest::run(s);ImGui::DestroyContext();
}
