#include "../source/graphics/AtlasMapEdits.h"
#include <cassert>
#include <iostream>

using namespace AtlasSemantics;
int main(){
    auto op=opposite();
    auto& p=op.w.arrows;
    assert(op.nodes[p[1].from]==op.nodes[p[4].to]&&op.nodes[p[1].to]==op.nodes[p[4].from]);
    assert(p[3].path==Map({1,2})&&p[6].path==Map({5,4}));
    auto mono=cancellation();
    for(int k:mono.steps[0].arrows)assert(mono.w.arrows.contains(k));
    auto& f=mono.w.arrows;
    assert(f[6].first==1&&f[6].second==3&&f[7].first==2&&f[7].second==3);
    assert(f[8].first==3&&f[8].second==4&&f[9].first==3&&f[9].second==5);
    auto assoc=associative(true);
    auto [l,r]=assoc.steps.back().equality;
    assert(assoc.w.arrows.at(l).image.size()==216&&assoc.steps.back().status(assoc.w)==Evidence::Exact);
    auto changed=assoc.w.arrows.at(assoc.w.arrows.at(l).second);
    changed.image[0]=1;assoc.w.replace(assoc.w.arrows.at(l).second,changed);
    assert(assoc.steps.back().status(assoc.w)==Evidence::Mismatch);
    auto quot=quotientProduct(true);
    auto [qm,mq]=quot.steps.back().equality;
    assert(quot.steps.back().status(quot.w)==Evidence::Exact);
    for(int x=0;x<6;++x)for(int y=0;y<6;++y)for(int nx:{0,3})for(int ny:{0,3}){
        auto apply=[&](int a,int b){return quot.w.arrows.at(qm).image.at(6*a+b);};
        assert(apply(x,y)==(x+y)%3&&apply(x,y)==apply((x+nx)%6,(y+ny)%6));
    }
    auto h=horner(true);auto [expanded,direct]=h.steps.back().equality;
    assert(h.w.arrows.at(expanded).image[0]==6&&h.steps.back().status(h.w)==Evidence::Exact);
    auto seq=sequenceArithmetic(true);
    auto sum=seq.w.arrows.at(seq.steps.back().arrows[0]),prod=seq.w.arrows.at(seq.steps.back().arrows[1]);
    const auto& labels=seq.w.objects.at(sum.to).labels;
    assert(seq.steps.back().status(seq.w)==Evidence::Numerical);
    assert(labels.at(prod.image[0])=="2"&&labels.at(prod.image[1])=="9/4"&&labels.at(prod.image.back())=="527/256");
    for(int y:sum.image)assert(labels.at(y)=="3");
    auto bound=bounds(true);
    auto& incl=bound.w.arrows.at(bound.steps[0].arrows[0]);
    assert(bound.w.objects.at(incl.from).lo==0&&bound.w.objects.at(incl.from).hi==1);
    for(double x:{0.,.5,1.}){
        assert(bound.w.evaluateReal(bound.steps[0].arrows[0],x)==x);
        assert(bound.w.evaluateReal(bound.steps[0].arrows[1],x)==1.);
        assert(bound.w.evaluateReal(bound.steps[1].arrows[1],x)==2.);
    }
    for(auto id:{"III.1.1","III.1.2","III.1.3","III.1.4","III.1.5","III.1.6","III.2.1","III.2.2","III.2.3","III.2.4",
                 "III.3.1","III.3.2","III.3.3","III.4.1","III.4.2","III.4.3","III.4.4","III.5.1","III.5.2","III.5.3",
                 "III.6.4","III.7.1","III.7.2","III.7.3","III.7.4","III.7.6"}){
        auto b=build(id,true);assert(b&&!b->steps.empty());
        for(auto& [key,g]:b->w.objects)assert(g.ring()||g.module()||g.set());
        for(auto& [key,a]:b->w.arrows){
            assert(validMap(b->w.objects.at(a.from),b->w.objects.at(a.to),a.image,a.type));
            if(a.type==Morph::Module)assert(b->w.objects.at(a.from).scalars==b->w.objects.at(a.to).scalars);
        }
    }
    auto original=quotientProduct(true);auto edited=original.w;
    auto altered=edited.arrows.at(2);altered.image[0]=1;edited.replace(2,altered);
    auto delta=AtlasMapEdits::diff(original.w,edited);assert(delta.size()==1);
    std::stringstream wire;AtlasMapEdits::write(wire,"II.7.4#example",delta);
    auto apply=AtlasMapEdits::read(wire,"II.7.4#example",original.w,original.w);
    assert(apply.size()==1&&apply.front().after==altered.image);
    auto reject=[&](auto encoded){
        std::istringstream input(encoded);
        try{AtlasMapEdits::read(input,"II.7.4#example",original.w,original.w);return false;}
        catch(const std::runtime_error&){return true;}
    };
    assert(reject("AtlasTables 1 wrong 0")&&reject("AtlasTables 1 II.7.4#example 99999")&&reject(wire.str()+"unexpected"));
    assert(reject(wire.str().substr(0,wire.str().size()/2)));
    auto data=std::filesystem::temp_directory_path()/("atlas-map-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))/"table.txt";
    AtlasMapEdits::save(data,"II.7.4#example",delta);
    assert(AtlasMapEdits::load(data,"II.7.4#example",original.w,original.w).size()==1);
    AtlasMapEdits::save(data,"II.7.4#example",{});
    assert(AtlasMapEdits::load(data,"II.7.4#example",original.w,original.w).empty());
    std::filesystem::remove(data);std::filesystem::remove(data.parent_path());
    std::cout<<"Atlas semantics: opposite/mono/epi routes; 216 triples; 144 representative substitutions; Horner; bounds; two sequences; 26 typed examples OK\n";
}
