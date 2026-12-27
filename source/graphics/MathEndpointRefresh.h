#pragma once
#include "MathDocumentModel.h"

// A finite kernel/cokernel is a construction with a canonical leg, not a
// UI widget. Rebuild the carrier and leg together; never reinterpret an
// attached user map, basis, or functor assignment against a changed carrier.
namespace MathEndpointRefresh {
using namespace Algebra;
struct Report {
    std::set<int> rebuilt,detached,created,changedArrows,changedCarriers;
};

inline int endpoint(const Arrow& leg,bool kernel){return kernel?leg.from:leg.to;}
inline bool sameCarrier(const Group& a,const Group& b){
    // Mathematical identity is the typed carrier/laws/definition and its
    // element ordering, not the presentation (position, names, probe operands).
    return static_cast<const CarrierStorage&>(a)==static_cast<const CarrierStorage&>(b)&&
           static_cast<const AlgebraicStructure&>(a)==static_cast<const AlgebraicStructure&>(b)&&
           static_cast<const ObjectDefinition&>(a)==static_cast<const ObjectDefinition&>(b)&&a.labels==b.labels;
}
inline bool sameLeg(Arrow a,Arrow b){
    return a.sameState(b);
}
inline bool dependsOn(const MathDocumentModel& d,int object,int leg){
    auto in=[](const auto& xs,int id){return std::find(xs.begin(),xs.end(),id)!=xs.end();};
    if(d.polys.contains(object)||d.samples.contains(object))return true;
    for(auto& [k,f]:d.w.arrows)if(k!=leg){
        if(f.from==object||f.to==object||f.first==leg||f.second==leg||f.projection==leg||
           f.universalObject==object||in(f.path,leg)||in(f.universalLegs,leg))return true;
    }
    for(auto& [id,g]:d.w.objects)if(id!=object){
        if(g.parent==object||g.freeBasis==object||g.ambient==object||g.subgroup==object||
           g.homSource==object||g.homTarget==object||g.graphOf==leg||
           in(g.constructionFactors,object)||in(g.constructionArrows,leg))return true;
        for(size_t j=2;j<g.constructionEdges.size();j+=3)if(g.constructionEdges[j]==leg)return true;
    }
    for(auto& f:d.categories.functors)if(in(f.objects,object)||in(f.arrows,leg))return true;
    return false;
}
inline int recordedLeg(const MathDocumentModel& d,int key,int object,bool kernel){
    if(auto it=d.ends.find(key);it!=d.ends.end()){
        int leg=kernel?it->second.kernel:it->second.cokernel;
        if(d.w.arrows.contains(leg)&&endpoint(d.w.arrows.at(leg),kernel)==object)return leg;
    }
    if(!d.w.arrows.contains(key))return 0;
    auto& f=d.w.arrows.at(key);int candidate=0;
    for(auto& [k,leg]:d.w.arrows){
        bool matches=kernel?leg.from==object&&leg.to==f.from&&leg.relation==Relation::Inclusion:
                            leg.to==object&&leg.from==f.to&&leg.relation==Relation::Projection;
        if(matches){if(candidate)return 0;candidate=k;}
    }
    return candidate;
}
inline bool finiteMap(const Workspace& w,int key){
    if(!w.arrows.contains(key))return false;
    auto& f=w.arrows.at(key);
    if(f.type==Morph::Function||f.type==Morph::Formal||f.image.empty()||f.relation==Relation::Action)return false;
    return validMap(w.objects.at(f.from),w.objects.at(f.to),f.image,f.type);
}
inline int build(Workspace& w,int key,bool kernel){
    return kernel?w.inclusion(key,true):w.cokernel(key);
}
inline void detach(MathDocumentModel& d,int object,Report& r){
    d.derived.erase(object);d.auxiliary.erase(object);
    d.historicalEnds.insert(object);r.detached.insert(object);
}
inline Report refresh(MathDocumentModel& d,const Workspace& before,const std::set<int>& changed){
    Report r;
    // Work on a stable list because newly created endpoints are recorded in
    // derived while we work. The core graph update already occurred.
    auto records=d.derived;
    for(auto [object,recipe]:records){
        auto [key,kernel]=recipe;
        if(!d.w.objects.contains(object)||!d.w.arrows.contains(key))continue;
        int leg=recordedLeg(d,key,object,kernel);
        const bool legEdited=leg&&changed.contains(leg)&&!changed.contains(key);
        if(!changed.contains(key)&&!legEdited)continue;
        auto& current=d.w.objects.at(object);
        auto end=d.ends.find(key);
        bool autoEnd=end!=d.ends.end()&&leg&&leg==(kernel?end->second.kernel:end->second.cokernel);
        // Keep symbolic endpoints symbolic. If a previously concrete map
        // ceased to be evaluable, mark its old result rather than inventing
        // a new concrete carrier.
        if(!finiteMap(d.w,key)){
            if(!current.abstract()){
                detach(d,object,r);
                if(autoEnd)(kernel?end->second.kernel:end->second.cokernel)=0;
            }
            continue;
        }
        try{
            Workspace candidate=d.w;
            int freshLeg=build(candidate,key,kernel);
            auto fresh=candidate.arrows.at(freshLeg);
            int freshObject=endpoint(fresh,kernel);
            Group next=candidate.objects.at(freshObject);
            // Verify that the former leg was genuinely the recorded
            // construction, not a manually overwritten homomorphism.
            bool canonical=false;
            if(leg&&before.arrows.contains(leg)&&finiteMap(before,key)){
                auto prior=before;int priorLeg=build(prior,key,kernel);
                auto expected=prior.arrows.at(priorLeg);
                if(kernel)expected.from=object;else expected.to=object;
                canonical=sameCarrier(before.objects.at(object),prior.objects.at(endpoint(prior.arrows.at(priorLeg),kernel)))&&
                    sameLeg(before.arrows.at(leg),expected);
            }else if(leg&&current.abstract())canonical=true;
            if(legEdited)canonical=false; // retain the user-edited map as historical
            if(kernel)fresh.from=object;else fresh.to=object;
            bool same=leg&&sameCarrier(current,next)&&sameLeg(d.w.arrows.at(leg),fresh);
            if(same&&canonical){r.rebuilt.insert(object);continue;}
            if(!canonical||!leg||dependsOn(d,object,leg)){
                // Preserve the actual old object and every edge. Build the
                // new current endpoint beside it, with a different identity.
                detach(d,object,r);
                auto& newObject=candidate.objects.at(freshObject);
                newObject.x=std::clamp(current.x+.14f,.02f,.98f);
                newObject.y=std::clamp(current.y+.09f,.02f,.98f);
                d.w=std::move(candidate);
                d.derived[freshObject]={key,kernel};
                d.edgeTex[freshLeg]=kernel?"\\iota":"\\pi";
                d.properties[freshLeg]=kernel?MathDocumentModel::Mono:MathDocumentModel::Epi;
                if(autoEnd){
                    (kernel?end->second.kernel:end->second.cokernel)=freshLeg;
                    d.auxiliary[freshObject]=key;
                }
                r.created.insert(freshObject);
                continue;
            }
            // No unsafe attachments. Remap the newly built object and leg
            // back to their original stable IDs without consuming any IDs.
            bool carrierChanged=!sameCarrier(current,next);
            next.x=current.x;next.y=current.y;next.fullDefinition=current.fullDefinition;
            if(!carrierChanged){next.a=current.a;next.b=current.b;}
            else if(next.size()>0){next.a=std::clamp(next.a,0,next.size()-1);next.b=std::clamp(next.b,0,next.size()-1);}
            d.w.objects.at(object)=std::move(next);d.w.arrows.at(leg)=std::move(fresh);
            d.properties[leg]=kernel?MathDocumentModel::Mono:MathDocumentModel::Epi;
            d.historicalEnds.erase(object);
            r.rebuilt.insert(object);r.changedArrows.insert(leg);
            if(carrierChanged){r.changedCarriers.insert(object);std::erase_if(d.elementPins,[&](auto& p){return p.object==object;});}
        }catch(const std::exception&){
            // Materialization is bounded and may fail. Keep the old result
            // intact and remove the current-certificate association.
            detach(d,object,r);
            if(autoEnd)(kernel?end->second.kernel:end->second.cokernel)=0;
        }
    }
    return r;
}
}
