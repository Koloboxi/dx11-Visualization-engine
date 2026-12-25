#pragma once
#include "../imgui/imgui.h"
#include "../imgui/imgui_internal.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <cstddef>
#include <cstring>

// A shared visual language for every workspace, without changing ImGui's
// interaction model, IDs, docking, keyboard navigation or scene semantics.
namespace UiTheme {
inline constexpr ImVec4 rgb(int r,int g,int b,float a=1.f) {
    return {r/255.f,g/255.f,b/255.f,a};
}
struct Palette {
    ImVec4 base, surface, raised, field, hover, pressed, border, divider;
    ImVec4 text, muted, accent, tint, tintHover, accentText, danger;
};
inline Palette palette(bool light) {
    if(light) return {rgb(242,243,240),rgb(250,250,247),rgb(255,255,253),rgb(229,233,229),
        rgb(221,227,223),rgb(207,217,211),rgb(202,211,205),rgb(222,227,223),
        rgb(31,43,39),rgb(96,110,103),rgb(27,119,99),rgb(206,231,221),rgb(187,221,207),
        rgb(20,66,54),rgb(173,57,51)};
    return {rgb(17,20,23),rgb(25,29,33),rgb(31,36,41),rgb(36,41,46),
        rgb(47,54,60),rgb(56,65,68),rgb(58,67,72),rgb(40,47,51),
        rgb(226,232,230),rgb(143,158,158),rgb(126,207,181),rgb(35,65,59),rgb(43,83,74),
        rgb(196,240,224),rgb(244,137,123)};
}
inline bool light() { return ImGui::GetStyleColorVec4(ImGuiCol_Text).x < .5f; }
inline Palette current() { return palette(light()); }
inline ImU32 u32(ImVec4 value) { return ImGui::GetColorU32(value); }
inline void apply(bool lightTheme) {
    // Reset geometry too, so repeated theme switching is idempotent and there
    // is no accumulation of style values. Scientific canvas colors are separate.
    auto& s=ImGui::GetStyle();
    ImGui::StyleColorsDark(&s);
    const auto p=palette(lightTheme);
    s.WindowPadding={10,10}; s.FramePadding={7,4}; s.ItemSpacing={7,5};
    s.ItemInnerSpacing={6,4}; s.CellPadding={8,5}; s.IndentSpacing=18;
    s.WindowRounding=10; s.ChildRounding=8; s.PopupRounding=9; s.FrameRounding=6;
    s.ScrollbarRounding=8; s.GrabRounding=5; s.TabRounding=7;
    s.WindowBorderSize=1; s.ChildBorderSize=1; s.PopupBorderSize=1; s.FrameBorderSize=0;
    s.TabBorderSize=0; s.TabBarBorderSize=1; s.TabBarOverlineSize=2;
    s.ScrollbarSize=11; s.GrabMinSize=9; s.SeparatorTextBorderSize=1; s.SeparatorTextPadding={4,5};
    s.WindowTitleAlign={0.0f,.5f}; s.ButtonTextAlign={.5f,.5f};
    s.DisplaySafeAreaPadding={6,6};
    auto& c=s.Colors;
    c[ImGuiCol_Text]=p.text;c[ImGuiCol_TextDisabled]=p.muted;
    c[ImGuiCol_WindowBg]=p.base;c[ImGuiCol_ChildBg]=p.surface;c[ImGuiCol_PopupBg]=p.raised;
    c[ImGuiCol_Border]=p.border;c[ImGuiCol_BorderShadow]=rgb(0,0,0,0);
    c[ImGuiCol_FrameBg]=p.field;c[ImGuiCol_FrameBgHovered]=p.hover;c[ImGuiCol_FrameBgActive]=p.pressed;
    c[ImGuiCol_TitleBg]=p.surface;c[ImGuiCol_TitleBgActive]=p.raised;c[ImGuiCol_TitleBgCollapsed]=p.surface;
    c[ImGuiCol_MenuBarBg]=p.surface;c[ImGuiCol_ScrollbarBg]=rgb(0,0,0,0);
    c[ImGuiCol_ScrollbarGrab]=p.border;c[ImGuiCol_ScrollbarGrabHovered]=p.muted;c[ImGuiCol_ScrollbarGrabActive]=p.accent;
    c[ImGuiCol_CheckMark]=p.accent;c[ImGuiCol_SliderGrab]=p.muted;c[ImGuiCol_SliderGrabActive]=p.accent;
    c[ImGuiCol_Button]=p.field;c[ImGuiCol_ButtonHovered]=p.hover;c[ImGuiCol_ButtonActive]=p.pressed;
    c[ImGuiCol_Header]=p.field;c[ImGuiCol_HeaderHovered]=p.hover;c[ImGuiCol_HeaderActive]=p.tintHover;
    c[ImGuiCol_Separator]=p.divider;c[ImGuiCol_SeparatorHovered]=p.accent;c[ImGuiCol_SeparatorActive]=p.accent;
    c[ImGuiCol_ResizeGrip]=rgb(0,0,0,0);c[ImGuiCol_ResizeGripHovered]=p.border;c[ImGuiCol_ResizeGripActive]=p.accent;
    c[ImGuiCol_Tab]=p.surface;c[ImGuiCol_TabHovered]=p.hover;c[ImGuiCol_TabSelected]=p.raised;
    c[ImGuiCol_TabSelectedOverline]=p.accent;c[ImGuiCol_TabDimmed]=p.surface;c[ImGuiCol_TabDimmedSelected]=p.raised;
    c[ImGuiCol_TabDimmedSelectedOverline]=p.accent;
    c[ImGuiCol_DockingEmptyBg]=p.base;c[ImGuiCol_DockingPreview]=ImVec4(p.accent.x,p.accent.y,p.accent.z,.40f);
    c[ImGuiCol_PlotLines]=p.accent;c[ImGuiCol_PlotLinesHovered]=p.text;
    c[ImGuiCol_PlotHistogram]=p.accent;c[ImGuiCol_PlotHistogramHovered]=p.accentText;
    c[ImGuiCol_TableHeaderBg]=p.raised;c[ImGuiCol_TableBorderStrong]=p.border;c[ImGuiCol_TableBorderLight]=p.divider;
    c[ImGuiCol_TableRowBg]=rgb(0,0,0,0);c[ImGuiCol_TableRowBgAlt]=ImVec4(p.field.x,p.field.y,p.field.z,.40f);
    c[ImGuiCol_TextLink]=p.accent;c[ImGuiCol_TextSelectedBg]=p.tintHover;
    c[ImGuiCol_DragDropTarget]=p.accent;c[ImGuiCol_NavHighlight]=p.accent;
    c[ImGuiCol_NavWindowingHighlight]=p.accent;c[ImGuiCol_NavWindowingDimBg]=rgb(0,0,0,.24f);
    c[ImGuiCol_ModalWindowDimBg]=rgb(0,0,0,.44f);
}
// Toolbars are quieter than form controls. A toggled tool is a tinted chip;
// actionable hover and keyboard focus are still native ImGui items.
inline bool toolButton(const char* label,bool selected=false,ImVec2 size={}) {
    const auto p=current();
    ImGui::PushStyleColor(ImGuiCol_Button,selected?p.tint:ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,selected?p.tintHover:p.hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,p.pressed);
    ImGui::PushStyleColor(ImGuiCol_Text,selected?p.accentText:p.text);
    bool hit=ImGui::Button(label,size);
    ImGui::PopStyleColor(4);return hit;
}
inline bool toggleButton(const char* label,bool* value){
    if(!toolButton(label,*value))return false;
    *value=!*value;return true;
}
inline bool primaryButton(const char* label,ImVec2 size={}) {
    const auto p=current();
    ImGui::PushStyleColor(ImGuiCol_Button,p.tint);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,p.tintHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,p.pressed);
    ImGui::PushStyleColor(ImGuiCol_Text,p.accentText);
    bool hit=ImGui::Button(label,size);ImGui::PopStyleColor(4);return hit;
}
inline void section(const char* title) {
    auto p=current();
    ImGui::PushStyleColor(ImGuiCol_Text,p.muted);
    ImGui::SeparatorText(title);
    ImGui::PopStyleColor();
}
// Consistent native combo interaction, with a single soft field and a slender
// chevron instead of ImGui's colored square arrow button. Native popup IDs,
// selection, scroll and keyboard navigation remain intact.
inline bool beginCombo(const char* label,const char* preview,ImGuiComboFlags flags=0) {
    if(flags&ImGuiComboFlags_NoPreview)return ImGui::BeginCombo(label,preview,flags);
    const auto at=ImGui::GetCursorScreenPos();const float width=ImGui::CalcItemWidth(),height=ImGui::GetFrameHeight();
    const auto p=current();auto* draw=ImGui::GetWindowDrawList();
    std::string text=preview?preview:"";
    const float room=std::max(0.f,width-ImGui::GetStyle().FramePadding.x*2-17.f);
    if(ImGui::CalcTextSize(text.c_str()).x>room){
        const std::string ellipsis="\xE2\x80\xA6";
        while(!text.empty()&&ImGui::CalcTextSize((text+ellipsis).c_str()).x>room){
            size_t end=text.size()-1;while(end>0&&(static_cast<unsigned char>(text[end])&0xc0)==0x80)--end;text.resize(end);
        }
        text+=ellipsis;
    }
    bool open=ImGui::BeginCombo(label,text.c_str(),flags|ImGuiComboFlags_NoArrowButton);
    float x=at.x+width-12.f,y=at.y+height*.5f;
    const auto tint=u32(open?p.accent:p.muted);
    if(width>24){
        if(open){draw->AddLine({x-4,y+2},{x,y-2},tint,1.35f);draw->AddLine({x,y-2},{x+4,y+2},tint,1.35f);}
        else{draw->AddLine({x-4,y-2},{x,y+2},tint,1.35f);draw->AddLine({x,y+2},{x+4,y-2},tint,1.35f);}
    }
    return open;
}
inline bool combo(const char* label,int* value,const char* const items[],int count) {
    bool changed=false;const char* preview=*value>=0&&*value<count?items[*value]:"";
    if(beginCombo(label,preview)){
        for(int i=0;i<count;++i){ImGui::PushID(i);bool selected=*value==i;
            if(ImGui::Selectable(items[i],selected)&&*value!=i){*value=i;changed=true;}
            if(selected)ImGui::SetItemDefaultFocus();ImGui::PopID();}
        ImGui::EndCombo();
    }
    if(changed)ImGui::MarkItemEdited(ImGui::GetItemID());
    return changed;
}
inline bool combo(const char* label,int* value,const char* items) {
    const char* preview="";int count=0;
    for(auto at=items;*at;at+=std::strlen(at)+1,++count)if(count==*value)preview=at;
    bool changed=false;
    if(beginCombo(label,preview)){
        int i=0;for(auto at=items;*at;at+=std::strlen(at)+1,++i){ImGui::PushID(i);bool selected=*value==i;
            if(ImGui::Selectable(at,selected)&&*value!=i){*value=i;changed=true;}
            if(selected)ImGui::SetItemDefaultFocus();ImGui::PopID();}
        ImGui::EndCombo();
    }
    if(changed)ImGui::MarkItemEdited(ImGui::GetItemID());
    return changed;
}
// Flat rounded navigation / outline item with a selected leading marker.
// Hidden labels let the caller draw its own rich label without replacing native
// hit testing or keyboard navigation. Rect is drawn behind caller content.
inline bool navRow(const char* id,bool selected,ImVec2 size={},bool leading=true) {
    ImGui::PushStyleColor(ImGuiCol_Header,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,ImVec4(0,0,0,0));
    bool hit=ImGui::Selectable(id,selected,0,size);
    ImGui::PopStyleColor(3);
    if(selected||ImGui::IsItemHovered()){
        auto pal=current();auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();auto dl=ImGui::GetWindowDrawList();
        a.x+=1;b.x-=1;a.y+=1;b.y-=1;
        dl->AddRectFilled(a,b,u32(selected?pal.tint:pal.hover),5.f);
        if(selected&&leading)dl->AddRectFilled({a.x+2,a.y+4},{a.x+4,b.y-4},u32(pal.accent),1.f);
        if(ImGui::IsItemFocused())dl->AddRect(a,b,u32(pal.accent),5.f,0,1.2f);
    }
    return hit;
}
inline bool textRow(const char* id,const char* text,bool selected) {
    auto origin=ImGui::GetCursorScreenPos();
    bool hit=navRow(id,selected,{0,ImGui::GetTextLineHeight()+8});
    auto p=current();ImGui::GetWindowDrawList()->AddText({origin.x+8,origin.y+4},u32(selected?p.accentText:p.text),text);
    return hit;
}
// Responsive home-card: native button is responsible for input and navigation;
// draw the content without forcing text into a square or relying on icon fonts.
inline bool workspaceCard(const char* id,const char* title,const char* description,
                          const char* badge,ImVec2 size) {
    const auto p=current();
    ImVec2 origin=ImGui::GetCursorScreenPos();
    ImGui::PushStyleColor(ImGuiCol_Button,p.surface);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,p.raised);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,p.tint);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,10.f);
    bool hit=ImGui::Button(id,size);
    ImGui::PopStyleVar();ImGui::PopStyleColor(3);
    auto dl=ImGui::GetWindowDrawList(); auto end=ImGui::GetItemRectMax();
    bool hov=ImGui::IsItemHovered();
    dl->AddRect(origin,end,u32(hov?p.accent:p.border),10,0,1.0f);
    float font=ImGui::GetFontSize();
    // Badge is a visual category marker, not a document ID.
    dl->AddRectFilled({origin.x+14,origin.y+14},{origin.x+48,origin.y+48},u32(p.tint),8);
    ImVec2 bs=ImGui::CalcTextSize(badge);
    dl->AddText({origin.x+31-bs.x/2,origin.y+31-bs.y/2},u32(p.accentText),badge);
    dl->AddText(ImGui::GetFont(),font*1.12f,{origin.x+60,origin.y+15},u32(p.text),title);
    dl->AddText(ImGui::GetFont(),font*.92f,{origin.x+16,origin.y+57},u32(p.muted),description,nullptr,std::max(40.f,size.x-30));
    // Restrained right chevron, no separate colored square.
    const float x=end.x-20,y=origin.y+30;
    dl->AddLine({x-3,y-4},{x+1,y},u32(p.muted),1.5f);dl->AddLine({x+1,y},{x-3,y+4},u32(p.muted),1.5f);
    return hit;
}
// The production launcher and headless GUI regression share this exact widget.
// Scenario is deliberately generic: the UI should not depend on Windows or DX11.
template<class Catalog> inline int workspaceGallery(const Catalog& catalog,bool& lightTheme) {
    const float width=std::max(100.f,std::min(1120.f,ImGui::GetContentRegionAvail().x-10.f));
    const float left=(ImGui::GetWindowWidth()-width)*.5f;
    const int cols=width>=900?3:width>=610?2:1;
    const float gap=14.f,cardW=(width-gap*(cols-1))/cols,cardH=112.f;
    const int rows=int((catalog.size()+cols-1)/cols);
    const float top=std::max(28.f,(ImGui::GetWindowHeight()-(rows*(cardH+gap)+145.f))*.35f);
    ImGui::SetCursorPos({left,top});
    ImGui::TextColored(palette(lightTheme).accent,"VIZ  /  WORKSPACES");
    if(width>315)ImGui::SameLine(std::max(left+width-165.f,left+110.f));
    bool dark=!lightTheme;if(ImGui::Checkbox("Dark theme",&dark))lightTheme=!dark;
    ImGui::SetCursorPosX(left);
    const auto origin=ImGui::GetCursorScreenPos();const float font=ImGui::GetFontSize();
    ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(),font*2.15f,origin,
        ImGui::GetColorU32(ImGuiCol_Text),"Create a workspace");
    ImGui::Dummy({width,font*2.4f});ImGui::SetCursorPosX(left);
    ImGui::PushTextWrapPos(left+width);ImGui::TextDisabled("Explore mathematics, scientific simulations and 3D data in a unified workspace.");ImGui::PopTextWrapPos();
    ImGui::Spacing();ImGui::Spacing();const float startY=ImGui::GetCursorPosY();
    const char* badges[]={"SS","M","SEM","3D","N","PH","GR","IG"};int picked=-1;
    for(size_t i=0;i<catalog.size();++i){
        const auto& mode=catalog[i];ImGui::SetCursorPos({left+float(i%cols)*(cardW+gap),startY+float(i/cols)*(cardH+gap)});
        if(workspaceCard((std::string("##")+mode.title).c_str(),mode.title,mode.description,
                         i<sizeof(badges)/sizeof(*badges)?badges[i]:"V",{cardW,cardH}))picked=int(i);
    }
    ImGui::SetCursorPos({left,startY+rows*(cardH+gap)});ImGui::TextDisabled("Select a workspace to open a new document.");
    return picked;
}

}
