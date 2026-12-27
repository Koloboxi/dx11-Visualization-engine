#pragma once
#include "MathDocumentModel.h"

// Undo/redo stores model records only. Observation is supplied by the
// controller; this layer does not interrogate mouse state or draw anything.
struct MathHistory {
    std::optional<MathDocumentModel> baseline;
    std::vector<MathDocumentModel> undo,redo;
    bool gesture=false;
    static constexpr size_t capacity=24;
    static bool edited(const MathDocumentModel& a,const MathDocumentModel& b){
        if(a.w.nextObject!=b.w.nextObject||a.w.nextArrow!=b.w.nextArrow||a.w.objects.size()!=b.w.objects.size()||
           a.w.arrows.size()!=b.w.arrows.size())return true;
        for(auto& [i,g]:a.w.objects){
            if(!b.w.objects.contains(i))return true;
            auto p=g,q=b.w.objects.at(i);p.a=q.a;p.b=q.b; // mathematical probe selection is not an edit
            if(!(p==q))return true;
        }
        for(auto& [i,f]:a.w.arrows)if(!b.w.arrows.contains(i)||!f.sameState(b.w.arrows.at(i)))return true;
        auto present=[](auto value){std::erase_if(value,[](auto& p){return p.second.empty();});return value;};
        auto props=[](auto value){std::erase_if(value,[](auto& p){return p.second==0;});return value;};
        return a.categories!=b.categories||a.analysisLab!=b.analysisLab||a.analysisInputs!=b.analysisInputs||a.tensorInputs!=b.tensorInputs||a.groupExampleChoice!=b.groupExampleChoice||a.exampleOrder!=b.exampleOrder||a.exampleDivisor!=b.exampleDivisor||
            present(a.names)!=present(b.names)||present(a.nodeTex)!=present(b.nodeTex)||present(a.edgeTex)!=present(b.edgeTex)||
            props(a.properties)!=props(b.properties)||a.shownBasis!=b.shownBasis||a.ownedBasis!=b.ownedBasis||
            a.chain!=b.chain||a.ends!=b.ends||a.historicalEnds!=b.historicalEnds||a.derived!=b.derived||a.auxiliary!=b.auxiliary||a.curried!=b.curried||
            a.polys!=b.polys||present(a.samples)!=present(b.samples);
    }
    void observe(const MathDocumentModel& current,bool held){
        if(!baseline||baseline->lastStep!=current.lastStep){baseline=current;gesture=false;return;}
        if(edited(*baseline,current)){
            if(!gesture){
                if(undo.size()>=capacity)undo.erase(undo.begin());
                undo.push_back(*baseline);redo.clear();
            }
            baseline=current;gesture=held;
        }
        if(!held)gesture=false;
    }
    void record(MathDocumentModel before,const MathDocumentModel& current){
        if(undo.size()>=capacity)undo.erase(undo.begin());
        undo.push_back(std::move(before));redo.clear();baseline=current;gesture=false;
    }
    std::optional<MathDocumentModel> take(const MathDocumentModel& current,bool forward){
        auto& src=forward?redo:undo;auto& dst=forward?undo:redo;
        if(src.empty())return {};
        if(dst.size()>=capacity)dst.erase(dst.begin());
        dst.push_back(current);auto result=std::move(src.back());src.pop_back();
        return result;
    }
    void sync(const MathDocumentModel& current){baseline=current;gesture=false;}
};
