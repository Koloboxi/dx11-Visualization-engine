#pragma once
#include "../imgui/imgui.h"
#include "UiTheme.h"
#include "../../window/WindowChrome.h"
#include <memory>
#include <array>
#include <vector>
#include <string>

namespace TabStripWindow {
inline float Height() { return std::max(36.f,ImGui::GetFrameHeight()+12); }

inline void logo(ImDrawList* dl, ImVec2 p){
    constexpr ImU32 colors[]={IM_COL32(255,182,91,255),IM_COL32(64,206,181,255),IM_COL32(142,141,255,255)};
    for(int k=0;k<6;k++){
        float a=k*1.04719755f;
        ImVec2 end{p.x+8*std::sin(a),p.y-8*std::cos(a)};
        dl->AddLine(p,end,colors[k%3],2);
        dl->AddCircleFilled(end,2.25f,colors[k%3]);
    }
    dl->AddCircleFilled(p,2.6f,ImGui::GetColorU32(ImGuiCol_Text));
}

inline WindowChrome::Command captionControls(ImVec2 pos,float width){
    using namespace WindowChrome;
    auto dl=ImGui::GetWindowDrawList();
    logo(dl,{pos.x+18,pos.y+height*.5f});
    auto command=None;
    float button=(width-dragRight)/3;
    for(int i=0;i<3;i++){
        ImVec2 start{pos.x+dragRight+button*i,pos.y};
        ImGui::SetCursorScreenPos(start);
        ImGui::PushID(i);
        if(ImGui::InvisibleButton("##caption",{button,height}))command=Command(i+1);
        bool hovered=ImGui::IsItemHovered();
        ImU32 ink=ImGui::GetColorU32(ImGuiCol_Text);
        if(hovered){
            dl->AddRectFilled(start,{start.x+button,start.y+height},
                i==2?IM_COL32(205,45,58,255):ImGui::GetColorU32(ImGuiCol_ButtonHovered));
            if(i==2)ink=IM_COL32_WHITE;
        }
        float x=std::floor(start.x+button*.5f),y=std::floor(start.y+height*.5f);
        if(!i)dl->AddLine({x-5,y},{x+5,y},ink,1.2f);
        else if(i==1){
            if(maximized){
                dl->AddPolyline(std::array<ImVec2,4>{{{x-3,y-3},{x-3,y-6},{x+6,y-6},{x+6,y+3}}}.data(),4,ink,0,1.1f);
                dl->AddLine({x+6,y+3},{x+3,y+3},ink);
                dl->AddRect({x-6,y-3},{x+3,y+6},ink);
            }else dl->AddRect({x-5,y-5},{x+5,y+5},ink);
        }else for(float d:{-5.f,5.f})dl->AddLine({x-5,y+d},{x+5,y-d},ink,1.35f);
        ImGui::PopID();
    }
    return command;
}

template<class Document>
struct Action {
    Document* select;
    Document* close = nullptr;
    WindowChrome::Command caption=WindowChrome::None;
};

template<class Document>
inline Action<Document> Draw(const std::vector<std::unique_ptr<Document>>& tabs, Document* active, bool focus) {
    Action<Document> action{active};
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize({ vp->WorkSize.x, Height() });
    ImGui::SetNextWindowViewport(vp->ID);

    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar        | ImGuiWindowFlags_NoResize   |
        ImGuiWindowFlags_NoMove            | ImGuiWindowFlags_NoScrollbar|
        ImGuiWindowFlags_NoSavedSettings   | ImGuiWindowFlags_NoDocking  |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    ImVec4 barBg = ImGui::GetStyleColorVec4(ImGuiCol_MenuBarBg);
    barBg.w = 1.f;  // opaque, so the 3D viewport does not bleed through the tabs
    ImGui::PushStyleColor(ImGuiCol_WindowBg, barBg);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,   0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    // Avoid ImGui clamping the strip into the toolbar below it.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 5.f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(0.f, 0.f));
    ImGui::Begin("##tabstrip", nullptr, flags);
    ImGui::PopStyleVar(4);
    ImGui::PopStyleColor();

    float width=vp->WorkSize.x;
    WindowChrome::height=Height();
    WindowChrome::dragRight=std::max(140.f,width-3*std::min(46.f,width*.09f));
    float reserve=std::clamp(width*.14f,42.f,190.f);
    float used=172;
    for(auto& t:tabs)used+=ImGui::CalcTextSize(t->title.c_str()).x+88;
    WindowChrome::dragLeft=std::min(36+used,WindowChrome::dragRight-reserve);
    ImGui::SetCursorPos({36,(Height()-ImGui::GetFrameHeight())*.5f});
    ImGui::BeginChild("##documents",{std::max(1.f,WindowChrome::dragLeft-36),ImGui::GetFrameHeight()+4},0,
        ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    if (ImGui::BeginTabBar("Documents", ImGuiTabBarFlags_Reorderable |
        ImGuiTabBarFlags_TabListPopupButton | ImGuiTabBarFlags_FittingPolicyScroll |
        ImGuiTabBarFlags_DrawSelectedOverline)) {
        auto item = [&](Document* doc, std::string label) {
            bool open = true;
            bool busy = doc && doc->Busy();
            int flags = doc ? 0 : ImGuiTabItemFlags_Leading;
            if (focus && doc == active) flags |= ImGuiTabItemFlags_SetSelected;
            if (ImGui::BeginTabItem(label.c_str(), doc && !busy ? &open : nullptr, flags)) {
                if (!focus) action.select = doc;
                ImGui::EndTabItem();
            }
            if (!open) action.close = doc;
        };
        item(nullptr, "Workspaces");
        for (auto& t : tabs) {
            int same=0;for(auto& u:tabs)if(u->title==t->title)++same;
            item(t.get(),t->title+(same>1?"  "+std::to_string(t->id):std::string{})+
                (t->Busy()?"  [...]":"")+"###doc"+std::to_string(t->id));
        }
        if (ImGui::TabItemButton("+", ImGuiTabItemFlags_Trailing)) action.select = nullptr;
        ImGui::EndTabBar();
    }
    ImGui::EndChild();
    action.caption=captionControls(vp->WorkPos,width);
    if (ImGui::GetIO().KeyCtrl && !ImGui::GetIO().WantTextInput &&
        !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup)) {
        if (ImGui::IsKeyPressed(ImGuiKey_N, false)) action.select = nullptr;
        if (active && ImGui::IsKeyPressed(ImGuiKey_W, false) &&
            !active->Busy()) action.close = active;
    }
    static Document* pending = nullptr;
    if (action.close) {
        pending = action.close;
        action.close = nullptr;
        ImGui::OpenPopup("Close tab?");
    }
    if (ImGui::BeginPopupModal("Close tab?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Close %s %d? Unsaved edits will be lost.", pending->title.c_str(), pending->id);
        if (UiTheme::primaryButton("Close", {110,0})) {
            action.close = pending;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (UiTheme::toolButton("Cancel",false,{110,0})) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::End();
    return action;
}
}
