#include "../source/graphics/GroupAtlas12.h"
#include "../source/graphics/MathSceneIO.h"
#include <cassert>
#include <iostream>

int main(){
    using namespace GroupAtlas12;int variants=0,checked=0;
    for(auto& id:ids){
        auto check=[&](bool example,int choice){
            try{
                auto scene=GroupAtlas12::build(id,example,{choice});assert(scene);
                auto& s=*scene;assert(s.steps.size()==3&&!s.w.objects.empty());
                for(const auto& [i,g]:s.w.objects)assert(s.nodes.contains(i));
                for(const auto& [i,f]:s.w.arrows){assert(s.edges.contains(i));if(example)assert(Algebra::validMap(s.w.objects.at(f.from),s.w.objects.at(f.to),f.image,f.type));}
                for(auto& t:s.steps){
                    assert(!t.arrows.empty());for(auto a:t.arrows)assert(s.w.arrows.contains(a));
                    auto e=t.status(s.w);assert(e!=Evidence::Mismatch&&e!=Evidence::Unchecked);
                    if(t.equality.first){assert(e==Evidence::Exact);checked++;}
                }
                auto doc=MathSceneIO::document(s.w);assert(MathSceneIO::decode(doc).sameState(s.w));
            }catch(std::exception& e){std::cerr<<id<<" choice "<<choice<<" example="<<example<<": "<<e.what()<<"\n";throw;}
        };
        check(false,0);auto labels=optionLabels(id);assert(labels.size()>=3);
        for(int i=0;i<int(labels.size());i++){check(true,i);++variants;}
        std::cout<<id<<" OK\n";
    }
    auto nOf=[](const AtlasSemantics::Scene& s,const std::string& label){
        for(auto& [id,tex]:s.nodes)if(tex==label)return s.w.objects.at(id).size();
        return -1;
    };
    {
        auto s=GroupAtlas12::build("IV.1.1",true).value();
        assert(nOf(s,"G/H")==3&&nOf(s,"Gx")==3);
        s=GroupAtlas12::build("IV.1.2",true).value();
        assert(nOf(s,"C_G(x)")==2&&nOf(s,"Z(G)")==1&&nOf(s,"\\operatorname{Cl}_G(x)")==3);
        s=GroupAtlas12::build("IV.1.3",true).value();
        assert(nOf(s,"\\operatorname{Cl}(G)")==3);
        s=GroupAtlas12::build("IV.1.4",true).value();
        assert(nOf(s,"G\\cdot H")==3&&nOf(s,"N_G(H)")==2);
        s=GroupAtlas12::build("IV.2.1",true).value();
        assert(nOf(s,"X")==36&&nOf(s,"X^{C_p}")==3&&nOf(s,"\\{x:x^p=e\\}")==3);
        s=GroupAtlas12::build("IV.2.2",true,{4}).value();
        assert(nOf(s,"P")==8&&nOf(s,"G/P")==3);
        s=GroupAtlas12::build("IV.2.3",true,{2}).value();
        assert(nOf(s,"P")==4&&nOf(s,"Q")==2);
        s=GroupAtlas12::build("IV.2.4",true,{3}).value();
        assert(nOf(s,"\\operatorname{Syl}_p(G)")==4&&nOf(s,"\\operatorname{Syl}_p(G)/P")==2);
        s=GroupAtlas12::build("IV.2.5",true,{2}).value();
        for(auto& [id,tex]:s.edges)if(tex=="\\mu")assert(s.w.arrows.at(id).type==Morph::Function);
        s=GroupAtlas12::build("IV.2.5",true,{0}).value();
        for(auto& [id,tex]:s.edges)if(tex=="\\mu")assert(s.w.arrows.at(id).type==Morph::Group);
    }
    // A group orbit map through the stabilizer cosets must cease to commute
    // if the direct table is edited to disagree with its factorization.
    auto s=GroupAtlas12::build("IV.1.1",true)->w;auto a=GroupAtlas12::build("IV.1.1",true)->steps[1];
    int original=a.equality.second;auto replacement=s.arrows.at(original);
    replacement.image[0]=(replacement.image[0]+1)%s.objects.at(replacement.to).size();
    s.replace(original,std::move(replacement));assert(a.status(s)==Evidence::Mismatch);
    assert(!GroupAtlas12::build("IV.2.5",true,{99})&&!GroupAtlas12::build("IV.1.100",false));
    std::cout<<"group_atlas12: "<<ids.size()<<" general cards and "<<variants<<" editable finite variants, "<<checked<<" live finite equalities and JSON roundtrip PASS\n";
}
