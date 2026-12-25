#include "../source/graphics/FoundationAtlas.h"
#include <cassert>
#include <iostream>

using namespace FoundationAtlas;
int main(){
    const char* ids[]={"VIII.1.1","VIII.1.2a","VIII.1.2b","VIII.1.3","VIII.1.4a","VIII.1.4b","VIII.1.5a","VIII.1.5b"};
    int exact=0;
    for(auto id:ids)for(bool finite:{false,true}){
        auto built=FoundationAtlas::build(id,finite);assert(built);auto& b=*built;auto& s=b.scene;
        assert(s.steps.size()==3&&!s.w.objects.empty()&&!s.w.arrows.empty());
        for(auto& step:s.steps){
            for(int k:step.arrows)assert(s.w.arrows.contains(k));
            auto status=step.status(s.w);
            assert(status!=Evidence::Mismatch&&status!=Evidence::Unchecked);
            if(!finite)assert(status!=Evidence::Exact);
            else exact+=status==Evidence::Exact;
        }
        for(auto& f:b.categories.functors){
            auto& c=b.categories.categories.at(f.index);
            if(f.targetIndex>=0){
                CategoryDiagram::Status st;
                auto values=CategoryDiagram::categoryImages(c,b.categories.categories.at(f.targetIndex),f,st);
                assert(values&&st.evidence==CategoryDiagram::Checked);
            }else{
                auto st=CategoryDiagram::validate(s.w,c,f);
                assert(st.evidence==(finite?CategoryDiagram::Checked:CategoryDiagram::Symbolic));
            }
        }
        auto graph=MathSceneIO::graph(s.w);auto read=MathSceneIO::graph(graph);assert(read.sameState(s.w));
        auto cat=CategoryDiagram::encode(b.categories,s.w);
        assert(CategoryDiagram::decode(cat,s.w)==b.categories);
    }
    assert(exact>=8);
    auto e=natural(true,false);auto& s=e.scene;
    auto& test=s.steps.back();assert(test.status(s.w)==Evidence::Exact);
    auto h=s.w.arrows.at(3);h.image={0,1};s.w.replace(3,h);
    assert(test.status(s.w)==Evidence::Mismatch);
    auto pre=precompose({0,2},3,2);
    assert(pre.size()==8&&pre[5]==3);
    auto k=limits(true,false);auto& kw=k.scene.w;
    int L=0;for(auto& [id,g]:kw.objects)if(g.constructionKind==FiniteDiagram::Limit)L=id;
    assert(L&&kw.objects.at(L).size()==3&&FiniteDiagram::validDiagramConstruction(kw,L));
    int mediator=0;for(auto& [id,f]:kw.arrows)if(f.universalKind==FiniteDiagram::LimitMediator)mediator=id;
    assert(mediator&&FiniteDiagram::validMediator(kw,mediator));
    auto x=kw.arrows.at(2);x.image={1,1};kw.replace(2,x);
    assert(kw.objects.at(L).detachedConstruction==FiniteDiagram::Limit&&!kw.arrows.at(mediator).universalKind);
    auto co=limits(true,true);bool checked=false;
    for(auto& [id,g]:co.scene.w.objects)if(g.constructionKind==FiniteDiagram::Colimit){assert(g.size()==4);checked=FiniteDiagram::validDiagramConstruction(co.scene.w,id);}
    assert(checked);
    std::cout<<"Foundations: 8 cards × 2 cases, 48 steps, "<<exact<<" exact finite equalities, checked categorical records, live naturality mismatch, compatible tuples and colimit classes, JSON round-trips\n";
}
