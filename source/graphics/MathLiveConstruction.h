#pragma once
#include "MathSceneIO.h"

// Re-materialize recorded construction recipes without ever treating an old
// element index as a new element. The original workspace is the recipe
// source; the edited workspace is the fallback detached snapshot. All
// rebuilt objects/legs retain their existing IDs. Commit only a fully
// checked dependency closure.
namespace MathLiveConstruction {
using namespace Algebra;
struct Report {
    std::set<int> rebuilt,blocked,changedArrows,changedCarriers;
    std::set<int> rebuiltMediators,blockedMediators;
    std::map<int,std::string> reasons;
    std::string failure;
};

struct Closure {
    ConstructionImpact impact;
    std::set<int> arrows;
};
inline Closure dependencyClosure(const Workspace& before,const std::set<int>& changed){
    Closure c;c.arrows=changed;
    for(;;){
        auto count=c.arrows.size();
        c.impact=constructionImpact(before.objects,before.arrows,c.arrows);
        for(int i:c.impact.objects)
            if(before.objects.contains(i))for(int k:before.objects.at(i).constructionArrows)c.arrows.insert(k);
        c.arrows.insert(c.impact.mediators.begin(),c.impact.mediators.end());
        // A newly rebuilt leg/mediator can itself be the factor of a
        // composition used as a diagram edge.
        for(auto& [k,f]:before.arrows)
            if(f.first&&(c.arrows.contains(f.first)||c.arrows.contains(f.second)))c.arrows.insert(k);
        if(c.arrows.size()==count)return c;
    }
}

class Transaction {
    const Workspace& before;
    const std::set<int>& changed;
    const Closure& closure;
    Workspace candidate;
    Report result;
    std::map<int,int> owners;
    std::set<int> activeObjects,activeArrows,doneObjects,doneArrows;

    [[noreturn]] static void reject(const std::string& reason){throw std::runtime_error(reason);}
    void readyObject(int i){
        if(!candidate.objects.contains(i))reject("Missing object #"+std::to_string(i));
        if(!closure.impact.objects.contains(i))return;
        if(doneObjects.contains(i))return;
        if(!activeObjects.insert(i).second)reject("Cyclic construction dependencies");
        const auto& old=before.objects.at(i);
        // Additional authored structure is not part of this recipe.
        // Never discard it merely because the reconstructed carrier
        // happened to have identical finite tables.
        if(old.parent||old.freeBasis||old.subgroup||old.ambient||old.homSource||old.homTarget||
           old.homKind||old.presentationRank||!old.relators.empty()||!old.presentedGenerators.empty())
            reject("Constructed carrier has additional authored structure");
        for(int factor:old.constructionFactors)readyObject(factor);
        for(size_t j=2;j<old.constructionEdges.size();j+=3)readyArrow(old.constructionEdges[j]);
        if(old.graphOf)readyArrow(old.graphOf);
        // An explicitly edited canonical leg is not a request to undo
        // that edit. Its former object is a snapshot, not a current
        // universal construction.
        for(int k:old.constructionArrows)if(changed.contains(k))
            reject("Canonical leg #"+std::to_string(k)+" was edited directly");

        Workspace scratch=candidate;
        int fresh=0;Map legs;
        if(old.constructionKind==Categorical::Product||old.constructionKind==Categorical::Coproduct){
            auto r=Categorical::construct(scratch,old.constructionFactors,old.constructionKind);
            if(!r.exact||!old.constructionExact)reject("Product or coproduct requires a supported finite carrier");
            if(int(r.category)!=old.constructionCategory)reject("Construction category changed");
            fresh=r.object;legs=r.arrows;
        }else if(old.constructionKind==FiniteDiagram::Limit||old.constructionKind==FiniteDiagram::Colimit){
            auto caption=old.tex=="\\varnothing"?std::string{}:old.tex;
            auto r=FiniteDiagram::build(scratch,FiniteDiagram::unpack(old),old.constructionKind==FiniteDiagram::Colimit,
                                        Morph(old.constructionCategory),{},caption);
            if(!r.exact||!old.constructionExact)reject("Limit or colimit exceeds materialization budget or is symbolic");
            fresh=r.object;legs=r.arrows;
        }else if(old.constructionKind==FiniteDiagram::Graph){
            if(old.constructionFactors.size()!=3||!FiniteDiagram::validDiagramConstruction(candidate,old.constructionFactors[2]))
                reject("Graph product could not be rebuilt");
            auto r=FiniteDiagram::graph(scratch,old.graphOf);
            if(r.exact!=old.constructionExact)reject("Graph representation changed between finite and symbolic");
            // Reuse the pre-existing product, not the scratch object's
            // automatically allocated product. Its tuple ordering is
            // checked by validGraph after transplanting the canonical legs.
            fresh=r.object;legs={r.first,r.second,r.inclusion};
        }else reject("Construction has no materialization recipe");
        if(legs.size()!=old.constructionArrows.size())reject("Canonical leg count changed");

        auto g=scratch.objects.at(fresh);
        if(old.constructionKind==FiniteDiagram::Graph)g.constructionFactors=old.constructionFactors;
        if(old.constructionKind==Categorical::Product||old.constructionKind==Categorical::Coproduct||
           old.constructionKind==FiniteDiagram::Graph){
            if(!g.emptySet&&!old.tex.empty()&&old.tex!="\\varnothing")g.tex=old.tex;
        }
        g.constructionArrows=old.constructionArrows;
        g.detachedConstruction=0;
        g.x=old.x;g.y=old.y;g.fullDefinition=old.fullDefinition;
        // A stable index is not established by equal cardinality or
        // display labels alone. For finite products/limits the canonical
        // projections identify every tuple; for coproducts/colimits the
        // injections identify every class. A changed factor/leg is
        // conservatively a changed enumeration.
        bool carrierChanged=static_cast<const CarrierStorage&>(old)!=static_cast<const CarrierStorage&>(g)||
            static_cast<const AlgebraicStructure&>(old)!=static_cast<const AlgebraicStructure&>(g)||old.labels!=g.labels;
        for(int factor:old.constructionFactors)carrierChanged|=result.changedCarriers.contains(factor);
        for(size_t j=0;j<legs.size();++j){
            const auto& previous=before.arrows.at(old.constructionArrows[j]);const auto& next=scratch.arrows.at(legs[j]);
            carrierChanged|=previous.image!=next.image||previous.emptyMap!=next.emptyMap||
                previous.columns!=next.columns||previous.rules!=next.rules;
        }
        // Parameterized graph membership belongs to the actual original
        // arrow. Any formula/parameter change can change the set of points.
        if(old.graphOf&&!before.arrows.at(old.graphOf).sameState(candidate.arrows.at(old.graphOf)))carrierChanged=true;

        if(carrierChanged){
            // Arbitrary authored arrows, dependent subobjects and
            // generator bases carry old coordinate meaning. We have no
            // transport rule for them, hence keep the previous closure.
            for(auto& [k,f]:before.arrows)if(f.from==i||f.to==i){
                if(owners.contains(k)||closure.impact.mediators.contains(k)||f.first)continue;
                reject("Object #"+std::to_string(i)+" has an attached authored map #"+std::to_string(k));
            }
            for(auto& [k,ref]:before.objects)if(k!=i&&
                (ref.parent==i||ref.freeBasis==i||ref.subgroup==i||ref.ambient==i||ref.homSource==i||ref.homTarget==i))
                reject("Object #"+std::to_string(i)+" is referenced by authored object #"+std::to_string(k));
            result.changedCarriers.insert(i);g.a=g.b=0;
        }else{g.a=old.a;g.b=old.b;}
        candidate.objects.at(i)=std::move(g);

        for(size_t j=0;j<legs.size();++j){
            int k=old.constructionArrows[j];
            Arrow f=scratch.arrows.at(legs[j]);
            // Scratch paths refer to their own freshly allocated IDs;
            // current contracts keep the original arrow and node IDs.
            if(f.from==fresh)f.from=i;
            if(f.to==fresh)f.to=i;
            if(old.constructionKind==FiniteDiagram::Graph&&j==2)f.to=old.constructionFactors[2];
            for(int& step:f.path)if(step==legs[j])step=k;
            const auto& previous=before.arrows.at(k);
            if(f.from!=previous.from||f.to!=previous.to||f.type!=previous.type)
                reject("Canonical leg endpoints or type changed");
            candidate.arrows.at(k)=std::move(f);
            result.changedArrows.insert(k);
            doneArrows.insert(k);
        }
        bool valid=old.constructionKind==FiniteDiagram::Graph?FiniteDiagram::validGraph(candidate,i):
            old.constructionKind>=FiniteDiagram::Limit?FiniteDiagram::validDiagramConstruction(candidate,i):
            Categorical::validConstruction(candidate,i);
        if(!valid)reject("Rebuilt construction #"+std::to_string(i)+" failed verification");
        doneObjects.insert(i);activeObjects.erase(i);result.rebuilt.insert(i);
    }

    void readyMediator(int k,const Arrow& old){
        if(changed.contains(k))reject("Universal map #"+std::to_string(k)+" was edited directly");
        readyObject(old.universalObject);readyObject(old.from);readyObject(old.to);
        for(int j:old.universalLegs)if(j)readyArrow(j);
        Map image;
        bool exact=false;
        if(old.universalKind>=FiniteDiagram::LimitMediator){
            auto m=FiniteDiagram::universalIndexed(candidate,old.universalObject,old.universalLegs,
                old.universalKind==FiniteDiagram::LimitMediator?old.from:old.to);
            if(!m||m->from!=old.from||m->to!=old.to||m->category!=old.type||m->kind!=old.universalKind)
                reject("Universal cone/cocone #"+std::to_string(k)+" no longer factors");
            image=m->image;exact=m->exact;
        }else{
            std::optional<Categorical::Mediation> m;
            if(old.universalKind<=2)m=Categorical::universal(candidate,old.universalObject,old.universalLegs);
            else if(old.universalLegs.size()==2)m=Categorical::factorization(candidate,old.universalLegs[0],old.universalLegs[1],old.universalKind);
            if(!m||m->from!=old.from||m->to!=old.to||m->category!=old.type||m->kind!=old.universalKind||m->legs!=old.universalLegs)
                reject("Universal factorization #"+std::to_string(k)+" no longer exists");
            image=m->image;exact=m->exact();
        }
        if(!exact||(!old.emptyMap&&old.image.empty()))reject("Cannot transport symbolic universal map #"+std::to_string(k));
        if(!validMap(candidate.objects.at(old.from),candidate.objects.at(old.to),image,old.type))
            reject("Invalid rebuilt universal map");
        auto f=old;f.image=std::move(image);f.emptyMap=candidate.objects.at(f.from).emptySet;
        candidate.arrows.at(k)=std::move(f);
        const bool valid=old.universalKind>=FiniteDiagram::LimitMediator?
            FiniteDiagram::validMediator(candidate,k):Categorical::validMediator(candidate,k);
        if(!valid)reject("Rebuilt universal map failed verification");
        result.changedArrows.insert(k);result.rebuiltMediators.insert(k);
    }

    void readyArrow(int k){
        if(!candidate.arrows.contains(k))reject("Missing arrow #"+std::to_string(k));
        if(!closure.arrows.contains(k)||doneArrows.contains(k))return;
        if(!activeArrows.insert(k).second)reject("Cyclic arrow dependencies");
        const auto& old=before.arrows.at(k);
        if(auto it=owners.find(k);it!=owners.end())readyObject(it->second);
        else if(closure.impact.mediators.contains(k))readyMediator(k,old);
        else if(old.first){
            readyArrow(old.first);readyArrow(old.second);
            readyObject(old.from);readyObject(old.to);
            auto f=candidate.composite(old.first,old.second,k);
            if(f.from!=old.from||f.to!=old.to||f.type!=old.type)reject("Composite changed type");
            candidate.arrows.at(k)=std::move(f);result.changedArrows.insert(k);
        }else{
            // The input edit was already installed by Workspace::replace.
            // If another recipe changes either carrier we cannot silently
            // reinterpret this table. The owner checks that incident map.
            readyObject(old.from);readyObject(old.to);
        }
        activeArrows.erase(k);doneArrows.insert(k);
    }
public:
    Transaction(const Workspace& old,const Workspace& edited,const std::set<int>& changed,const Closure& c)
        :before(old),changed(changed),closure(c),candidate(edited){
        for(int i:c.impact.objects)for(int k:old.objects.at(i).constructionArrows)
            if(!owners.emplace(k,i).second)reject("Canonical leg is shared by distinct recipes");
    }
    Report commit(Workspace& target){
        for(int k:closure.arrows)readyArrow(k);
        for(int i:closure.impact.objects)readyObject(i);
        // Derived arrows outside canonical recipes may carry an explicit
        // quotient/path claim about a rebuilt leg. Do not retain it if it
        // would silently change meaning.
        for(auto& [k,f]:before.arrows)if(!closure.arrows.contains(k)){
            if(f.projection&&result.changedArrows.contains(f.projection))
                reject("Authored quotient/path depends on rebuilt projection #"+std::to_string(f.projection));
            for(int step:f.path)if(step!=k&&result.changedArrows.contains(step))
                reject("Authored path depends on rebuilt arrow #"+std::to_string(step));
        }
        // Validate the same graph invariants as scene loading (including
        // finite operations, composition tables and universal claims).
        // No decoder normalization is applied to the user's data.
        (void)MathSceneIO::graph(MathSceneIO::graph(candidate));
        target=std::move(candidate);return std::move(result);
    }
};

inline Report rebuild(const Workspace& before,Workspace& after,const std::set<int>& changed){
    auto c=dependencyClosure(before,changed);
    if(c.impact.objects.empty()&&c.impact.mediators.empty())return {};
    // The full closure includes composites of rebuilt canonical legs.
    // On failure preserve the edited input and previous carrier tables,
    // with invalid universal certificates downgraded to snapshots.
    after.invalidateConstructions(c.arrows);
    try{
        if(c.impact.objects.size()>64||c.arrows.size()>512)
            throw std::length_error("Live construction dependency budget exceeded");
        return Transaction(before,after,changed,c).commit(after);
    }catch(const std::exception& e){
        Report blocked;blocked.blocked=c.impact.objects;blocked.blockedMediators=c.impact.mediators;blocked.failure=e.what();
        for(int i:blocked.blocked)blocked.reasons.emplace(i,blocked.failure);
        return blocked;
    }
}
}
