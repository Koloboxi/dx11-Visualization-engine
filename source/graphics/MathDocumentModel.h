#pragma once
#include "CategoryDiagram.h"
#include "AnalysisAtlas.h"
#include "TensorAtlas.h"
#include "AnalysisLabState.h"
#include "ElementProbeTypes.h"
#include <memory>

// Semantic document and shared selection. It can be constructed, edited and
// snapshotted without a window, renderer or ImGui context. Per-pane cameras,
// drag state, GPU resources and form inputs never belong to this model.
struct MathDocumentModel {
    using Group=Algebra::Group;
    using Kind=Algebra::Kind;
    using Map=Algebra::Map;
    using Str=std::string;
    using Morph=Algebra::Morph;
    using Structure=Algebra::Structure;
    using Form=Algebra::Form;
    using Relation=Algebra::Relation;
    // Snapshots keep document identity through undo and scene switches.
    std::shared_ptr<const int> identity=std::make_shared<const int>(0);
    Algebra::Workspace w;
    CategoryDiagram::Records categories;
    std::vector<ElementProbes::Pin> elementPins;
    int object=1,arrow=1,target=2;
    std::set<int> nodes,edges;
    std::map<int,Str> names;
    std::map<int,std::pair<int,bool>> derived;
    std::set<int> historicalEnds; // former finite kernels/cokernels kept as actual carriers
    struct Polynomial {
        int a[4]{1,0,1,0},b[4]{1,1,0,0},x=2,op=0;
        bool operator==(const Polynomial&)const=default;
        Str result()const{
            int c[7]{};
            for(int i=0;i<4;i++){
                if(op==0)c[i]=a[i]+b[i];
                if(op==1)for(int j=0;j<4;j++)c[i+j]+=a[i]*b[j];
                if(op==2)c[0]=c[0]*x+a[3-i];
            }
            Str value;
            for(int i=6;i>=0;i--)if(c[i]){
                if(c[i]>0&&!value.empty())value+="+";
                value+=std::to_string(c[i]);
                if(i)value+="x";
                if(i>1)value+="^"+std::to_string(i);
            }
            return value.empty()?"0":value;
        }
    };
    std::map<int,Polynomial> polys;
    std::map<int,Str> samples;
    static const char* typeName(Morph t){
        static const char* names[]={"Grp","Set","Ring","Mod","Formal"};
        return names[int(t)];
    }
    Map chain,section;
    struct Ends {int kernel=0,cokernel=0;bool showKernel=false,showCokernel=showKernel;bool operator==(const Ends&)const=default;};
    std::map<int,Ends> ends;
    std::map<int,int> auxiliary;
    enum { Plain=0, Mono=1, Epi=2, Both=3, Iso=7 };
    std::map<int,int> properties;
    int snakeLink=0;
    std::map<int,int> curried;
    std::map<int,int> ownedBasis;
    std::set<int> shownBasis;
    bool hidden(int id)const{
        if(ownedBasis.contains(id)&&w.objects.contains(ownedBasis.at(id))&&!shownBasis.contains(id))return true;
        auto it=auxiliary.find(id);
        if(it==auxiliary.end())return false;
        auto found=ends.find(it->second);
        if(found==ends.end()||!w.arrows.contains(it->second))return true;
        auto& e=found->second;
        if(w.arrows.contains(e.kernel)&&w.arrows.at(e.kernel).from==id)return !e.showKernel;
        return !e.showCokernel;
    }
    std::map<int,Str> nodeTex,edgeTex;
    Map highlights;
    std::vector<AtlasSemantics::Step> bindings;
    std::vector<AtlasMapEdits::Batch> undoTables,redoTables;
    AnalysisAtlas::Inputs analysisInputs;
    TensorAtlas::Inputs tensorInputs;
    int groupExampleChoice=0;
    AnalysisLab::State analysisLab;
    int exampleOrder=0,exampleDivisor=0;
    int lastStep=-1;
    std::map<int,int> examples;

    void chooseObject(int i){
        object=i;
        if(!w.arrows.contains(arrow)||w.arrows.at(arrow).from!=i){
            arrow=0;for(auto& [k,f]:w.arrows)if(f.from==i){arrow=k;break;}
        }
        if(!w.objects.contains(target))target=i;
    }
    void chooseArrow(int i){
        arrow=i;chooseObject(w.arrows.at(i).from);target=w.arrows.at(i).to;
    }
    void reconcileSelection(){
        std::erase_if(nodes,[&](int i){return !w.objects.contains(i)||hidden(i);});
        std::erase_if(edges,[&](int i){return !w.arrows.contains(i);});
        if(!w.objects.contains(object))object=w.objects.empty()?0:w.objects.begin()->first;
        if(!w.arrows.contains(arrow))arrow=0;
        if(!w.objects.contains(target))target=object;
    }
    void reconcileReferences(){
        categories.prune(w);
        std::erase_if(historicalEnds,[&](int i){return !w.objects.contains(i);});
        if(analysisLab.arrow&&!w.arrows.contains(analysisLab.arrow))analysisLab.arrow=0;
        reconcileSelection();
    }
};
