#include "../source/graphics/MathEndpointRefresh.h"
#include "../source/graphics/MathPresentation.h"
#include <cassert>
#include <cstdio>
using namespace Algebra;
using namespace MathEndpointRefresh;
int main(){
    MathDocumentModel d;
    int a=d.w.add({Kind::Cyclic,6,1}),b=d.w.add({Kind::Cyclic,6,1});
    int f=d.w.link(a,b,{0,2,4,0,2,4});
    int k=d.w.inclusion(f,true),q=d.w.cokernel(f);
    int K=d.w.arrows.at(k).from,Q=d.w.arrows.at(q).to;
    d.derived[K]={f,true};d.derived[Q]={f,false};d.ends[f]={k,q,true,true};
    d.auxiliary[K]=d.auxiliary[Q]=f;
    d.names[K]="K";d.w.objects.at(K).x=.23f;
    d.elementPins.push_back({K,0,{{1},{}}});
    auto old=d.w;auto edit=old.arrows.at(f);edit.image={0,3,0,3,0,3};auto changed=d.w.replace(f,edit);
    auto r=refresh(d,old,changed);
    assert(r.rebuilt.contains(K)&&r.rebuilt.contains(Q)&&r.changedCarriers.contains(K));
    assert(d.w.objects.at(K).size()==3&&d.w.objects.at(Q).size()==3);
    assert(d.w.arrows.at(k).image==Map({0,2,4})&&d.w.arrows.at(q).image==Map({0,1,2,0,1,2}));
    assert(d.ends.at(f).kernel==k&&d.ends.at(f).cokernel==q);
    assert(d.names.at(K)=="K"&&d.w.objects.at(K).x==.23f&&d.elementPins.empty());
    // User's arrow from K to a separate group still acts on the old carrier.
    int z=d.w.add({Kind::Cyclic,3,1});
    int user=d.w.link(K,z,{0,1,2});auto prior=d.w;
    edit.image={0,0,0,0,0,0};changed=d.w.replace(f,edit);
    auto dropped=refresh(d,prior,changed);
    assert(dropped.detached.contains(K)&&d.historicalEnds.contains(K)&&d.w.arrows.at(user).sameState(prior.arrows.at(user)));
    assert(d.w.objects.at(K).size()==3&&d.w.arrows.at(k).image==prior.arrows.at(k).image);
    int knew=d.ends.at(f).kernel,Knew=d.w.arrows.at(knew).from;
    assert(knew!=k&&Knew!=K&&d.w.objects.at(Knew).size()==6&&d.derived.contains(Knew)&&!d.derived.contains(K));
    assert(MathPresentation::Labels(d).notation(K).find("old")!=std::string::npos);
    assert(d.w.objects.at(Q).size()==6&&d.ends.at(f).cokernel==q);
    auto graph=MathSceneIO::decode(MathSceneIO::document(d.w,MathSceneIO::Json::object()));
    assert(graph.sameState(d.w));
    puts("Finite kernel/cokernel: stable IDs, actual images, safe retained attached snapshot, new current kernel, validated graph");
}
