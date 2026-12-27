#include "../source/graphics/gui/UiTheme.h"
#include "../source/graphics/gui/MathCanvasStyle.h"
#include "../source/graphics/gui/TabStripWindow.h"
#include "../source/graphics/imgui/imgui_internal.h"
#include <cassert>
#include <iostream>
#include <vector>

struct Scenario {const char* title;const char* description;};
static float luminance(ImVec4 c){auto lin=[](float x){return x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);};return .2126f*lin(c.x)+.7152f*lin(c.y)+.0722f*lin(c.z);}
static float contrast(ImVec4 a,ImVec4 b){float x=luminance(a),y=luminance(b);return (std::max(x,y)+.05f)/(std::min(x,y)+.05f);}
int main(){
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1280,800};
    unsigned char* pixels;int w,h;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    for(bool light:{false,true,false}){
        UiTheme::apply(light);auto p=UiTheme::current();auto& s=ImGui::GetStyle();
        assert(UiTheme::light()==light&&s.FrameRounding>=5&&s.PopupRounding>=8&&s.TabRounding>=5);
        assert(contrast(p.text,p.base)>7&&contrast(p.text,p.field)>7&&contrast(p.muted,p.surface)>4.5f);
        assert(contrast(p.accentText,p.tint)>4.5f&&contrast(p.accent,p.base)>4.5f);
        assert(s.FramePadding.x==7&&s.FramePadding.y==4);
    }
    // The dot lattice is a real clipped draw-list primitive, independent of
    // element labels and of the stock ImGui theme. Both palettes stay neutral.
    for(float z:{.05f,.25f,1.f,2.f,5.f,16.f}){
        float spacing=MathCanvasStyle::gridStep(z);assert(spacing>=18.f&&spacing<=50.f);
    }
    auto dotLattice=[&](ImVec2 origin,bool light){
        ImGui::NewFrame();
        auto* dl=ImGui::GetBackgroundDrawList();
        MathCanvasStyle::dots(dl,{0,0},{224,168},origin,1.f,light);
        assert(dl->VtxBuffer.Size>0&&dl->VtxBuffer.Size<2000);
        bool hasDot=false;
        ImU32 color=light?IM_COL32(168,167,160,103):IM_COL32(108,110,105,95);
        for(const auto& v:dl->VtxBuffer){assert(v.pos.x>=0&&v.pos.x<=224&&v.pos.y>=0&&v.pos.y<=168);hasDot|=v.col==color;}
        assert(hasDot);
        auto first=dl->VtxBuffer[0].pos;
        ImGui::Render();return first;
    };
    auto first=dotLattice({14,14},false),shift=dotLattice({19,17},true);
    assert(std::abs(shift.x-first.x-5)<.01f&&std::abs(shift.y-first.y-3)<.01f);
    int selected=0;bool enabled=false;ImVec2 comboMin,comboMax,toggleMin,toggleMax;
    auto frame=[&](){
        ImGui::NewFrame();ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({1280,800});
        ImGui::Begin("Controls",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings);
        ImGui::SetNextItemWidth(180);UiTheme::combo("##choice",&selected,"First\0Second\0Third\0");
        comboMin=ImGui::GetItemRectMin();comboMax=ImGui::GetItemRectMax();
        UiTheme::toggleButton("Whole diagram",&enabled);toggleMin=ImGui::GetItemRectMin();toggleMax=ImGui::GetItemRectMax();
        ImGui::End();ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);
    };
    auto click=[&](ImVec2 a,ImVec2 b,auto&& draw){io.AddMousePosEvent((a.x+b.x)*.5f,(a.y+b.y)*.5f);draw();io.AddMouseButtonEvent(0,true);draw();io.AddMouseButtonEvent(0,false);draw();draw();};
    frame();frame();click(comboMin,comboMax,frame);assert(GImGui->OpenPopupStack.Size==1);
    auto* popup=GImGui->OpenPopupStack[0].Window;assert(popup);float y=popup->DC.CursorStartPos.y+ImGui::GetTextLineHeight()*.5f+ImGui::GetTextLineHeightWithSpacing();
    click({popup->DC.CursorStartPos.x+9,y-2},{popup->DC.CursorStartPos.x+40,y+2},frame);assert(selected==1&&GImGui->OpenPopupStack.Size==0);
    click(toggleMin,toggleMax,frame);assert(enabled);click(toggleMin,toggleMax,frame);assert(!enabled);
    std::vector<Scenario> catalog={{"Solar system","Orbits"},{"Math sandbox","Math"},{"SEM","Microscopy"},{"3D scene","Geometry"}};
    bool light=false;int result=-1;
    auto gallery=[&](){ImGui::NewFrame();ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize(io.DisplaySize);ImGui::Begin("##gallery",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings);int hit=UiTheme::workspaceGallery(catalog,light);if(hit>=0)result=hit;ImGui::End();ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);};
    gallery();gallery();
    // Use real launcher layout (two rows of three at 1280); derive its second
    // card from the same public layout rules, then click its body.
    float available=1120,left=(1280-available)*.5f,card=(available-28)/3,top=std::max(28.f,(800-(2*126+145.f))*.35f);
    float x=left+card+14+card*.5f,y0=top+ImGui::GetFontSize()*2.4f+3*ImGui::GetTextLineHeightWithSpacing()+40;
    // Body below title and subtitle; middle of the card is a stable target.
    click({x-10,y0-5},{x+10,y0+5},gallery);assert(result==1);
    io.DisplaySize={640,440};gallery();UiTheme::apply(true);gallery();assert(contrast(UiTheme::current().text,UiTheme::current().base)>7);
    ImGui::DestroyContext();std::cout<<"Modern UI: dark/light contrast, theme reset, actual chevron dropdown, toggles, responsive workspace cards passed\n";
}
