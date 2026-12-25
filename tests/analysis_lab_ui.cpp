class Scene;
#include "../source/graphics/gui/MathSandbox.h"
#include "../source/graphics/imgui/imgui_internal.h"
#include <cassert>
#include <iostream>

struct SandboxTest {
    static void run(MathSandbox& s){
        auto& io=ImGui::GetIO();
        auto frame=[&](){ImGui::NewFrame();s.Draw(0);ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);};
        auto click=[&](ImVec2 a,ImVec2 b){
            assert(b.x>a.x&&b.y>a.y);
            io.AddMousePosEvent((a.x+b.x)*.5f,(a.y+b.y)*.5f);frame();
            io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();frame();
        };
        s.layout=1;s.views[0]={MathDocument::Diagram};s.views[1]={MathDocument::Ribbons};
        frame();frame();click(s.analysisButtonMin,s.analysisButtonMax);
        assert(s.analysisOpen);
        auto title=std::string("Dynamic analysis###analysismath")+std::to_string(reinterpret_cast<uintptr_t>(&s));
        assert(ImGui::FindWindowByName(title.c_str()));
        ImGui::SetWindowPos(title.c_str(),{1030,40});ImGui::SetWindowSize(title.c_str(),{610,780});frame();frame();
        click(s.analysisExampleMin,s.analysisExampleMax);
        assert(s.analysisLab.arrow&&s.w.arrows.contains(s.analysisLab.arrow));
        assert(s.w.arrows.at(s.analysisLab.arrow).formula.source=="x^2");
        click(s.analysisFocusMin,s.analysisFocusMax);
        assert(s.views[1].plotMode==MapPlot::Plot);
        assert(s.views[1].plottedArrows&&s.views[1].plotRects.contains(s.analysisLab.arrow));
        auto before=s.analysisLab;
        auto a=s.analysisParameterMin,b=s.analysisParameterMax;
        // The drag widget's item rect includes the label; drag inside the
        // actual value region rather than the label.
        float x=a.x+65,y=(a.y+b.y)*.5f;
        io.AddMousePosEvent(x,y);frame();io.AddMouseButtonEvent(0,true);frame();
        io.AddMousePosEvent(x+90,y);frame();io.AddMouseButtonEvent(0,false);frame();
        assert(s.analysisLab.delta>before.delta);
        assert(AnalysisLab::derive(s.w,s.analysisLab).evidence==AnalysisLab::Counterexample);
        const auto after=s.analysisLab;
        assert(s.decodeScene(s.sceneJson()).doc.analysisLab==after);
        assert(s.historyStep(false)&&s.analysisLab==before);
        assert(s.historyStep(true)&&s.analysisLab==after);
        // Actual Whole/Hybrid and Bands paths use the same state and map.
        s.analysisOpen=false;s.views[1].whole=true;s.views[1].plotMode=MapPlot::Hybrid;frame();
        assert(s.views[1].plottedArrows);
        s.views[1].plotMode=MapPlot::Bands;frame();
        assert(s.views[1].realAxesDrawn>=2);
        // Rebinding each supported investigation in the same GUI is safe.
        for(int mode=AnalysisLab::Tail;mode<=AnalysisLab::Cover;mode++){
            s.analysisLab.mode=mode;s.addAnalysisExample();s.focusAnalysisPlot();s.analysisOpen=true;
            frame();frame();assert(AnalysisLab::supports(s.w,s.analysisLab.arrow,mode));
            assert(s.decodeScene(s.sceneJson()).doc.analysisLab==s.analysisLab);
        }
    }
};
int main(){
    ImGui::CreateContext();UiTheme::apply(false);auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};
    unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    MathSandbox s;SandboxTest::run(s);ImGui::DestroyContext();
    std::cout<<"Analysis UI: top button, real map creation, linked plot, live drag, history, Whole/Bands/plots, roundtrip OK\n";
}
