#pragma once
#include "../MathProperties.h"
#include "MathNotation.h"
#include "UiTheme.h"
#include "../imgui/imgui.h"

namespace PropertiesPanel {
using namespace MathProperties;
struct State {
    bool open=false;
    int key=0,flags=0;
    bool isArrow=false,historicalEndpoint=false;
    S liveNotice;
    std::vector<S> liveDetails;
    std::optional<Workspace> cached;
    Report rows;
    ImVec2 buttonMin{},buttonMax{}; // actual input target for headless UI tests
};
inline ImVec4 tint(Status status){
    if(UiTheme::light())switch(status){
    case Status::Exact:return UiTheme::rgb(21,113,80);
    case Status::Derived:return UiTheme::rgb(26,104,144);
    case Status::Numerical:return UiTheme::rgb(43,88,157);
    case Status::Assumed:return UiTheme::rgb(140,90,12);
    case Status::Refuted:return UiTheme::rgb(164,46,43);
    case Status::NumericalViolation:return UiTheme::rgb(158,71,22);
    case Status::Detached:return UiTheme::rgb(151,90,20);
    default:return UiTheme::rgb(87,100,105);
    }
    switch(status){
    case Status::Exact:return {.37f,.87f,.70f,1};
    case Status::Derived:return {.47f,.80f,.94f,1};
    case Status::Numerical:return {.50f,.73f,1.f,1};
    case Status::Assumed:return {1.f,.78f,.37f,1};
    case Status::Refuted:return {1.f,.44f,.42f,1};
    case Status::NumericalViolation:return {1.f,.58f,.39f,1};
    case Status::Detached:return {1.f,.70f,.42f,1};
    default:return {.62f,.68f,.75f,1};
    }
}
inline void draw(State& state,const Workspace& w,int node,int arrowId,int flags,const S& nodeLabel,const S& arrowLabel,const S& suffix,bool historicalEndpoint=false){
    if(!state.open){state.cached.reset();return;}
    ImGui::SetNextWindowSize({540,620},ImGuiCond_FirstUseEver);
    S title="Mathematical properties###properties"+(suffix.starts_with("###")?suffix.substr(3):suffix);
    if(ImGui::Begin(title.c_str(),&state.open,ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoDocking)){
        bool onArrow=w.arrows.contains(arrowId);
        int key=onArrow?arrowId:w.objects.contains(node)?node:0;
        if(!key){ImGui::TextDisabled("Select an object or morphism.");}
        else {
            if(!state.cached||state.key!=key||state.isArrow!=onArrow||state.flags!=flags||state.historicalEndpoint!=historicalEndpoint||!state.cached->sameState(w)){
                state.cached=w;state.key=key;state.isArrow=onArrow;state.flags=flags;state.historicalEndpoint=historicalEndpoint;
                state.rows=onArrow?MathProperties::arrow(w,key,flags):MathProperties::object(w,key);
                if(!onArrow&&historicalEndpoint)MathProperties::add(state.rows,"Kernel/cokernel",Status::Detached,"Former construction retained with its original carrier and attached maps. The current result has a separate identity.");
            }
            ImGui::TextDisabled("%s #%d",onArrow?"Morphism":"Object",key);
            MathNotation::expression(onArrow?arrowLabel:nodeLabel,22);
            ImGui::Spacing();
            if(!state.liveNotice.empty()){
                ImGui::TextWrapped("%s",state.liveNotice.c_str());
                if(!state.liveDetails.empty()&&ImGui::TreeNode("Construction update details")){for(auto& detail:state.liveDetails)ImGui::TextWrapped("%s",detail.c_str());ImGui::TreePop();}
            }
            ImGui::TextWrapped("Evidence for this model only. Numerical checks use samples; assumptions and unchecked rows are not proofs.");
            ImGui::Separator();
            if(ImGui::BeginTable("evidence",2,ImGuiTableFlags_BordersInnerH|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchProp)){
                ImGui::TableSetupColumn("Property",ImGuiTableColumnFlags_WidthStretch,1.f);
                ImGui::TableSetupColumn("Evidence and witness",ImGuiTableColumnFlags_WidthStretch,1.9f);
                ImGui::TableHeadersRow();
                for(auto& row:state.rows){
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);ImGui::TextWrapped("%s",row.property.c_str());
                    ImGui::TableSetColumnIndex(1);ImGui::TextColored(tint(row.status),"%s",statusName(row.status));
                    ImGui::TextWrapped("%s",row.detail.c_str());
                }
                ImGui::EndTable();
            }
        }
    }
    ImGui::End();
}
}
