#pragma once
#include "MathSceneIO.h"

// History across full workspace replacements, separate from graph commands.
// Peek/decode before committing a navigation step, so bad data never removes
// the previous scene. A forward stack preserves edits made before going back.
struct MathSceneNavigation {
    using Json=MathSceneIO::Json;
    std::vector<Json> back,forward;
    static constexpr size_t capacity=12;
    static void append(std::vector<Json>& list,Json data){
        if(list.size()>=capacity)list.erase(list.begin());
        list.push_back(std::move(data));
    }
    void opened(Json previous){append(back,std::move(previous));forward.clear();}
    const Json* peek(bool next=false)const{
        auto& source=next?forward:back;return source.empty()?nullptr:&source.back();
    }
    void navigated(Json previous,bool next=false){
        auto& source=next?forward:back;auto& destination=next?back:forward;
        if(source.empty())throw std::logic_error("Scene history is empty");
        append(destination,std::move(previous));source.pop_back();
    }
};
