#pragma once
#include "AtlasSemantics.h"
// Independent content sections share only this small dispatcher.
#include "GroupAtlas12.h"
#include "GroupAtlas34.h"
#include "GroupAtlas56.h"
namespace ChapterIVAtlas {
using S=std::string;
inline std::vector<S> ids(){
    std::vector<S> out;
    out.insert(out.end(),GroupAtlas12::ids.begin(),GroupAtlas12::ids.end());
    out.insert(out.end(),GroupAtlas34::ids.begin(),GroupAtlas34::ids.end());
    out.insert(out.end(),GroupAtlas56::ids.begin(),GroupAtlas56::ids.end());
    return out;
}
inline bool supported(const S& id){
    if(GroupAtlas12::supported(id))return true;
    if(GroupAtlas34::supported(id))return true;
    if(GroupAtlas56::supported(id))return true;
    return false;
}
inline std::vector<S> optionLabels(const S& id){
    if(GroupAtlas12::supported(id))return GroupAtlas12::optionLabels(id);
    if(GroupAtlas34::supported(id))return GroupAtlas34::optionLabels(id);
    if(GroupAtlas56::supported(id))return GroupAtlas56::optionLabels(id);
    return {};
}
inline bool validChoice(const S& id,int choice){
    return choice>=0&&choice<int(optionLabels(id).size());
}
inline std::optional<AtlasSemantics::Scene> build(const S& id,bool example,int choice=0){
    if(!validChoice(id,choice))return std::nullopt;
    if(GroupAtlas12::supported(id))return GroupAtlas12::build(id,example,{choice});
    if(GroupAtlas34::supported(id))return GroupAtlas34::build(id,example,{choice});
    if(GroupAtlas56::supported(id))return GroupAtlas56::build(id,example,{choice});
    return std::nullopt;
}
}
