#pragma once
#include "../imgui/imgui.h"
#include "UiTheme.h"
#include <memory>
#include <vector>
#include <string>

namespace TabStripWindow {
inline float Height() { return ImGui::GetFrameHeight() + 12; }

template<class Document>
struct Action {
    Document* select;
    Document* close = nullptr;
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
