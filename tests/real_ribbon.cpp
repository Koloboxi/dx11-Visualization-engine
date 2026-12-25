#include "../source/graphics/gui/StudyVisual.h"
#include <cassert>
#include <cmath>

int main(){
    using namespace RibbonVisual;
    assert(realRibbonOpacity(0,0,500)==0&&realRibbonOpacity(500,0,500)==0);
    assert(realRibbonOpacity(250,0,500)==1);
    float fadeWidth=realRibbonFadeWidth(500);
    assert(std::abs(realRibbonOpacity(fadeWidth*.5f,0,500)-.5f)<1e-6f);
    assert(realRibbonOpacity(15,0,500)>realRibbonOpacity(5,0,500));
    assert(std::abs(realRibbonOpacity(15,0,500)-realRibbonOpacity(485,0,500))<1e-6f);
    assert(realPanCenter(0,8,-2)==4&&realPanCenter(0,8,2)==-4);
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={900,600};
    unsigned char* pixels;int w,h;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({900,600});
    ImGui::Begin("ribbon");
    auto* dl=ImGui::GetWindowDrawList();
    int start=dl->VtxBuffer.Size;
    drawRealRibbon(dl,{30,100},{730,100},blue,6);
    assert(dl->VtxBuffer.Size-start==25*4); // 25 filled gradient quads, no strokes/caps.
    bool center=false,left=false,right=false;
    for(int i=start;i<dl->VtxBuffer.Size;++i){
        auto v=dl->VtxBuffer[i];int alpha=(v.col>>IM_COL32_A_SHIFT)&255;
        assert(v.pos.y==97||v.pos.y==103);
        if(v.pos.x==30){left=true;assert(alpha==0);}
        if(v.pos.x==730){right=true;assert(alpha==0);}
        if(v.pos.x>=102&&v.pos.x<=658&&alpha==255)center=true;
    }
    assert(center&&left&&right);
    ImGui::End();ImGui::Render();
    // Real wheel events exercise both special band renderers, not only the
    // pure pan helper. Target pan freezes the automatic real-map radius;
    // after a sequence target has moved offscreen, source overlays still run.
    float source=0,target=0,radius=0,sequencePan=0;
    ImVec2 top,bottom,seq;int overlayCount=0,visibleCount=0;
    auto frame=[&](bool sequenceMode=false){
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({900,600});
        ImGui::Begin("ribbon",nullptr,ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
        auto p=ImGui::GetCursorScreenPos();auto width=ImGui::GetContentRegionAvail().x;
        top={p.x+width*.54f,p.y+400*.18f};bottom={p.x+width*.54f,p.y+400*.71f};
        seq={p.x+width*.54f,p.y+std::clamp(ImGui::GetContentRegionAvail().y-40.f,185.f,360.f)*.69f};
        overlayCount=visibleCount=0;
        if(sequenceMode)sequence([](double n){return 1/(n+1);},"N","R",.2f,0,true,true,
            [&](auto&,double,double,ImVec2,ImVec2,bool,bool,bool targetVisible){++overlayCount;visibleCount+=targetVisible;},&sequencePan);
        else realBands([](double x){return x*x;},"R","R","f",400,source,4,radius,target,NoProbeOverlay{},&source,&target,&radius);
        ImGui::End();ImGui::Render();
    };
    frame();frame();io.AddMousePosEvent(top.x,top.y);frame();
    io.AddMouseWheelEvent(0,-2);frame();assert(source==2&&target==0&&radius==0);
    io.AddMousePosEvent(bottom.x,bottom.y);frame();
    io.AddMouseWheelEvent(0,-2);frame();assert(source==2&&target>0&&radius>0);
    float panned=target;io.AddMousePosEvent(5,5);frame();assert(target==panned);
    frame(true);io.AddMousePosEvent(seq.x,seq.y);frame(true);
    io.AddMouseWheelEvent(0,-2);frame(true);assert(sequencePan==.5f&&overlayCount==36&&visibleCount==36);
    io.AddMouseWheelEvent(0,-20);frame(true);assert(sequencePan>5&&overlayCount==36&&visibleCount==0);
    ImGui::DestroyContext();
}
