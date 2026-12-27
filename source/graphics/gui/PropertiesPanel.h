#pragma once
#include "../MathProperties.h"
#include "MathNotation.h"
#include "UiTheme.h"
#include "../imgui/imgui.h"

namespace PropertiesPanel {
using namespace MathProperties;
struct State {
    int key=0,flags=0;
    bool isArrow=false,historicalEndpoint=false;
    S liveNotice;
    std::vector<S> liveDetails;
    std::optional<Workspace> cached;
    Report rows;
    int editRequest=0;
    ImVec2 editMin{},editMax{},applyMin{},applyMax{}; // actual input target for headless UI tests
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
// The inspector is a view within the left sidebar, not a floating window.
inline bool refresh(State& state,const Workspace& w,int node,int arrowId,int flags,bool historicalEndpoint=false){
    bool onArrow=w.arrows.contains(arrowId);
    int key=onArrow?arrowId:w.objects.contains(node)?node:0;
    bool changed=state.key!=key||state.isArrow!=onArrow;
    if(!key){state.cached.reset();state.rows.clear();state.key=0;state.isArrow=false;return changed;}
    if(!state.cached||changed||state.flags!=flags||state.historicalEndpoint!=historicalEndpoint||!state.cached->sameState(w)){
        state.cached=w;state.key=key;state.isArrow=onArrow;state.flags=flags;state.historicalEndpoint=historicalEndpoint;
        state.rows=onArrow?MathProperties::arrow(w,key,flags):MathProperties::object(w,key);
        if(!onArrow&&historicalEndpoint)MathProperties::add(state.rows,"Kernel/cokernel",Status::Detached,"Former construction retained with its original carrier and attached maps. The current result has a separate identity.");
    }
    return changed;
}
inline void heading(const State& state,const S& label){
    if(!state.key){ImGui::TextDisabled("Select an object or morphism.");return;}
    ImGui::TextDisabled("%s #%d",state.isArrow?"Morphism":"Object",state.key);
    MathNotation::expression(label,22);
}
inline void evidence(const State& state){
    if(!state.key)return;
    if(!state.liveNotice.empty()){
        ImGui::TextWrapped("%s",state.liveNotice.c_str());
        if(!state.liveDetails.empty()&&ImGui::TreeNode("Construction update details")){
            for(auto& detail:state.liveDetails)ImGui::TextWrapped("%s",detail.c_str());
            ImGui::TreePop();
        }
    }
    // A vertical property/evidence layout keeps witnesses readable even in
    // the narrow sidebar; long property names never squeeze the witness.
    for(const auto& row:state.rows){
        ImGui::Separator();
        ImGui::TextWrapped("%s",row.property.c_str());
        ImGui::TextColored(tint(row.status),"%s",statusName(row.status));
        if(!row.detail.empty())ImGui::TextWrapped("%s",row.detail.c_str());
    }
}
}
