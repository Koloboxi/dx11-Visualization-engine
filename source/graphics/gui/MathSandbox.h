#pragma once
#include <memory>
#include "../MathSceneIO.h"
#include "UiTheme.h"
#include "../AnalysisAtlas.h"
#include "../FoundationAtlas.h"
#include "../TensorAtlas.h"
#include "../ChapterIVAtlas.h"
#include "../PresentationAtlas.h"
#include "CategoryPanel.h"
#include "PropertiesPanel.h"
#include "../FiniteDiagram.h"
#include "Panel.h"
#include "StudyAtlas.h"
#include "FreeCayley.h"
#include "MapPlot.h"
#include "AnalysisLabVisual.h"
#include "RibbonDiagram.h"
#include "../imgui/imgui_stdlib.h"
#include "../imgui/imgui.h"
#include <cmath>
#include <array>
#include <set>
#include <sstream>

#include "MathDocument.h"
#include "ProofMotion.h"
#include "MathSceneCodec.h"
#include "MathSceneDemos.h"
#include "../MathHistory.h"
#include "../MathSceneNavigation.h"
#include "../MathConstruction.h"
#include "../MathEndpointRefresh.h"
#include "../MathAtlasDocument.h"
#include "../MathPresentation.h"

class MathSandbox final : public Panel, private MathDocument {
    friend struct SandboxTest;
    StudyAtlas atlas;
    std::map<Str,MathDocument> documents;
    Str active;
    std::map<Str,MathHistory> histories;
    int shortcutFrame=-1;
    CategoryPanel::State categoryPanel;
    PropertiesPanel::State propertiesPanel;
    float constructionContentHeight=220.f;
    bool probesOpen=false;
    int probeObject=0,probeIndex=0;
    double probeNumber=0;
    Str probeWord,probeNotice;
    std::vector<ElementProbes::Trace> elementTraces;
    std::optional<Algebra::Workspace> tracedWorkspace;
    std::vector<ElementProbes::Pin> tracedPins;
    void refreshProbes(){
        if(elementPins.empty()){elementTraces.clear();tracedWorkspace.reset();tracedPins.clear();return;}
        if(tracedWorkspace&&tracedPins==elementPins&&tracedWorkspace->sameState(w))return;
        elementTraces=ElementProbes::traces(w,elementPins);tracedWorkspace=w;tracedPins=elementPins;
    }
    int probeClickFrame=-1;
    void clearProbes(){elementPins.clear();probeNotice.clear();refreshProbes();}
    void clearProbesOnBackground(bool background){
        if(background&&ElementProbes::pinGesture()&&probeClickFrame!=ImGui::GetFrameCount())clearProbes();
    }
    void toggleProbe(int id,ElementProbes::Value v){
        probeClickFrame=ImGui::GetFrameCount();
        if(!ElementProbes::toggle(elementPins,w,id,std::move(v)))probeNotice="Unsupported element or six probes already pinned";
        else{probeNotice.clear();refreshProbes();}
    }
    void probeWindow(const Str& suffix){
        if(!probesOpen)return;
        auto title="Element probes"+suffix+"_probes";
        ImGui::SetNextWindowSize({410,445},ImGuiCond_FirstUseEver);
        if(ImGui::Begin(title.c_str(),&probesOpen)){
            if(!w.objects.contains(probeObject))probeObject=object;
            if(w.objects.contains(probeObject)){
                auto display=[&](int i){return notation(i)+" ["+std::to_string(i)+"]";};
                if(UiTheme::beginCombo("Carrier",display(probeObject).c_str())){
                    for(auto& [i,g]:w.objects)if(!hidden(i)&&ImGui::Selectable(display(i).c_str(),i==probeObject)){probeObject=i;probeIndex=0;probeWord.clear();}
                    ImGui::EndCombo();
                }
                const auto& g=w.objects.at(probeObject);std::optional<ElementProbes::Value> input;
                if(!g.abstract()&&g.size()>0){
                    probeIndex=std::clamp(probeIndex,0,g.size()-1);
                    if(UiTheme::beginCombo("Element",g.label(probeIndex).c_str())){
                        for(int i=0;i<g.size();i++)if(ImGui::Selectable(g.label(i).c_str(),i==probeIndex))probeIndex=i;
                        ImGui::EndCombo();
                    }input=ElementProbes::discrete(w,probeObject,{probeIndex});
                }else if(g.freeWord){
                    ImGui::InputText("Reduced word",&probeWord);
                    if(auto word=Algebra::word(probeWord,g.rank))input=ElementProbes::discrete(w,probeObject,*word);
                }else if(g.graphOf&&w.arrows.contains(g.graphOf)&&!w.realMap(g.graphOf)||g.abstract()&&g.rank>1&&!g.symbolicFree){
                    ImGui::InputText(g.graphOf?"Parameter coordinates (comma separated)":"Coordinates (comma separated)",&probeWord);
                    std::vector<double> coords;std::istringstream parser(probeWord);double x;char comma;
                    bool valid=true;while(parser>>x){coords.push_back(x);if(!(parser>>comma))break;if(comma!=','){valid=false;break;}}
                    if(valid&&parser.eof()){
                        if(g.graphOf){auto& original=w.arrows.at(g.graphOf);if(auto v=ElementProbes::realTuple(w,original.from,std::move(coords)))input=ElementProbes::graphPoint(w,probeObject,*v);}
                        else input=ElementProbes::realTuple(w,probeObject,std::move(coords));
                    }
                }else if(MapPlot::scalar(ElementProbes::scalarCarrier(w,probeObject))){
                    ImGui::InputDouble("Value",&probeNumber,0.,0.,"%.9g");input=ElementProbes::scalar(w,probeObject,probeNumber);
                }
                ImGui::BeginDisabled(!input.has_value());if(ImGui::Button("Toggle pin")&&input)toggleProbe(probeObject,*input);ImGui::EndDisabled();
            }
            ImGui::SameLine();if(ImGui::Button("Clear all"))clearProbes();
            if(!probeNotice.empty())ImGui::TextWrapped("%s",probeNotice.c_str());
            ImGui::SeparatorText("Pinned elements");
            int remove=-1;
            for(auto& t:elementTraces){
                if(!w.objects.contains(t.pin.object))continue;
                ImGui::PushID(t.pin.slot);ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ElementProbes::color(t.pin.slot)),"P%d  %s: %s",t.pin.slot+1,notation(t.pin.object).c_str(),ElementProbes::label(w,t.pin.object,t.pin.value).c_str());
                ImGui::SameLine();if(ImGui::SmallButton("Remove"))remove=t.pin.slot;
                if(ImGui::TreeNode("Trace")){
                    for(auto& [id,hits]:t.nodes){
                        ImGui::Text("%s",notation(id).c_str());
                        Str values;int n=0;for(auto& h:hits){if(n++>=12){values+=" ...";break;}if(!values.empty())values+=", ";if(h.numerical)values+="~";values+=ElementProbes::label(w,id,h.value);}
                        ImGui::TextWrapped("%s",values.c_str());
                    }ImGui::TreePop();
                }
                bool numeric=false;for(auto& [id,hits]:t.nodes)for(auto& h:hits)numeric|=h.numerical;
                ImGui::TextDisabled("%s%s%s",numeric?"Numerical values":"Exact computed values",t.sampled?"; bounded inverse search":"",t.truncated?"; capped trace":t.unknown?"; unevaluated paths":"");
                ImGui::PopID();
            }
            if(remove>=0){std::erase_if(elementPins,[&](auto& p){return p.slot==remove;});refreshProbes();}
            if(std::any_of(elementTraces.begin(),elementTraces.end(),[](auto& t){return t.sampled;}))ImGui::TextWrapped("Inverse search is not exhaustive on infinite carriers: integer |k| <= 64, rational denominator <= 8, real [-16,16] / interval, reduced words of length <= 3, or integer coordinate box [-2,2].");
            if(std::any_of(elementTraces.begin(),elementTraces.end(),[](auto& t){return t.unknown;}))ImGui::TextWrapped("Symbolic maps or multidimensional real inverses may be unevaluated. Plot highlights can show sampled inverse witnesses only, not a complete fibre.");
        }ImGui::End();
    }
    bool analysisOpen=false;
    Point analysisButtonMin{},analysisButtonMax{},analysisExampleMin{},analysisExampleMax{},
        analysisFocusMin{},analysisFocusMax{},analysisParameterMin{},analysisParameterMax{};
    void captureHistory(){
        auto& h=histories[active];auto& self=static_cast<MathDocumentModel&>(*this);
        categories.prune(w);
        std::erase_if(historicalEnds,[&](int i){return !w.objects.contains(i);});
        ElementProbes::prune(elementPins,w);
        if(analysisLab.arrow&&!w.arrows.contains(analysisLab.arrow))analysisLab.arrow=0;
        h.observe(self,ImGui::IsMouseDown(0));
    }
    void restoreDocument(MathDocumentModel snapshot){
        auto& self=static_cast<MathDocumentModel&>(*this);
        auto step=lastStep;
        auto pins=std::move(elementPins);
        std::erase_if(pins,[&](const auto& pin){
            int id=pin.object;if(!self.w.objects.contains(id)||!snapshot.w.objects.contains(id))return true;
            const auto& a=self.w.objects.at(id);const auto& b=snapshot.w.objects.at(id);
            if(!MathEndpointRefresh::sameCarrier(a,b)||(a.abstract()&&a.tex!=b.tex))return true;
            if(a.graphOf&&b.graphOf){
                if(!self.w.arrows.contains(a.graphOf)||!snapshot.w.arrows.contains(b.graphOf)||
                   !self.w.arrows.at(a.graphOf).sameState(snapshot.w.arrows.at(b.graphOf)))return true;
            }
            return false;
        });
        propertiesPanel.liveNotice.clear();propertiesPanel.liveDetails.clear();
        self=std::move(snapshot);elementPins=std::move(pins);ElementProbes::prune(elementPins,w);lastStep=step;
        auto reset=[](View& v){v.ribbonDrag=0;v.dragging=v.pressedNode=v.source=v.binding=v.editing=0;v.boxing=v.editPending=false;v.pending.reset();v.previousNodes.clear();v.previousEdges.clear();};
        for(auto& v:views)reset(v);for(auto& [i,v]:windows)reset(v);
        reconcileSelection();
        cachedPair={};lastEditor=-1;
    }
    bool historyStep(bool forward){
        auto& h=histories[active];
        auto snapshot=h.take(static_cast<const MathDocumentModel&>(*this),forward);
        if(!snapshot)return false;
        restoreDocument(std::move(*snapshot));h.sync(static_cast<const MathDocumentModel&>(*this));return true;
    }
    // Keep an immutable snapshot so deleting or editing the originals after Copy is safe.
    inline static std::shared_ptr<const MathDocument> clipboard;
    void copyDiagram(){
        if(nodes.empty()&&edges.empty()&&!arrow)return;
        auto clip=std::make_shared<MathDocument>(static_cast<const MathDocument&>(*this));
        auto& d=*clip;
        if(d.nodes.empty()&&d.edges.empty())d.edges.insert(arrow);
        for(auto [b,owner]:ownedBasis)if(nodes.contains(owner))d.nodes.insert(b);
        for(auto& [k,f]:w.arrows)if(d.nodes.contains(f.from)&&d.nodes.contains(f.to))d.edges.insert(k);
        clipboard=std::move(clip);
    }
    void pasteDiagram(std::optional<Point> at={}){
        if(!clipboard)return;
        auto& d=*clipboard;
        auto ns=d.nodes,es=d.edges;
        // A copied arrow can reuse unselected endpoints. Bring along missing
        // endpoints and the defining arrows of composites and constructions.
        auto needNode=[&](int i){if(i&&d.w.objects.contains(i)&&(d.identity!=identity||!w.objects.contains(i)))ns.insert(i);};
        auto needEdge=[&](int k){
            if(!d.w.arrows.contains(k))return;
            auto& f=d.w.arrows.at(k);
            if(d.identity!=identity||ns.contains(f.from)||ns.contains(f.to)||!w.arrows.contains(k)||!w.arrows.at(k).sameState(f))es.insert(k);
        };
        size_t count;
        do{
            count=ns.size()+es.size();
            for(int i:ns){
                auto& g=d.w.objects.at(i);
                for(int j:{g.parent,g.freeBasis,g.ambient,g.subgroup,g.homSource,g.homTarget})needNode(j);
                for(int j:g.constructionFactors)needNode(j);
                for(int k:g.constructionArrows)needEdge(k);
                for(size_t j=2;j<g.constructionEdges.size();j+=3)needEdge(g.constructionEdges[j]);
                needEdge(g.graphOf);
            }
            for(int k:es){
                auto& f=d.w.arrows.at(k);needNode(f.from);needNode(f.to);
                needEdge(f.first);needEdge(f.second);needEdge(f.projection);
                for(int j:f.path)needEdge(j);
            }
            for(auto& [k,f]:d.w.arrows)if(f.generatorInclusion&&ns.contains(f.to))es.insert(k);
        }while(count!=ns.size()+es.size());
        std::map<int,int> nids,aids;
        float x=0,y=0;
        for(int i:ns){
            nids[i]=w.nextObject++;
            x+=d.w.objects.at(i).x;y+=d.w.objects.at(i).y;
        }
        for(int k:es)aids[k]=w.nextArrow++;
        auto node=[&](int i){return nids.contains(i)?nids.at(i):i;};
        auto edgeId=[&](int k){return aids.contains(k)?aids.at(k):k;};
        float dx=.065f,dy=.085f;
        if(at&&!ns.empty()){
            dx=at->x-x/ns.size();dy=at->y-y/ns.size();
            // Repeated pastes at the same cursor should not hide each other.
            auto& first=d.w.objects.at(*ns.begin());
            while(std::any_of(w.objects.begin(),w.objects.end(),[&](auto& p){
                return std::abs(p.second.x-first.x-dx)<.002f&&std::abs(p.second.y-first.y-dy)<.002f;
            })){dx+=.04f;dy+=.05f;}
        }
        nodes.clear();edges.clear();arrow=firstPick=0;cachedPair={};
        for(auto [i,j]:nids){
            auto g=d.w.objects.at(i);g.x+=dx;g.y+=dy;
            g.parent=node(g.parent);g.freeBasis=node(g.freeBasis);
            g.homSource=node(g.homSource);g.homTarget=node(g.homTarget);
            g.ambient=node(g.ambient);g.subgroup=node(g.subgroup);g.graphOf=edgeId(g.graphOf);
            for(int& a:g.constructionFactors)a=node(a);
            for(int& a:g.constructionArrows)a=edgeId(a);
            for(size_t t=2;t<g.constructionEdges.size();t+=3)g.constructionEdges[t]=edgeId(g.constructionEdges[t]);
            w.objects.emplace(j,std::move(g));
            if(d.names.contains(i)&&!d.names.at(i).empty())names[j]=d.names.at(i)+"'";
            if(d.nodeTex.contains(i))nodeTex[j]=d.nodeTex.at(i);
            if(d.samples.contains(i))samples[j]=d.samples.at(i);
            if(d.historicalEnds.contains(i))historicalEnds.insert(j);
            if(d.polys.contains(i))polys[j]=d.polys.at(i);
            if(d.ownedBasis.contains(i)&&ns.contains(d.ownedBasis.at(i))){
                ownedBasis[j]=node(d.ownedBasis.at(i));if(d.shownBasis.contains(i))shownBasis.insert(j);
            }
            if(d.derived.contains(i)&&es.contains(d.derived.at(i).first))
                derived[j]={edgeId(d.derived.at(i).first),d.derived.at(i).second};
            if(!hidden(j))nodes.insert(j);
        }
        for(auto [i,j]:aids){
            auto f=d.w.arrows.at(i);
            f.from=node(f.from);f.to=node(f.to);f.first=edgeId(f.first);f.second=edgeId(f.second);
            f.projection=edgeId(f.projection);
            for(int& a:f.path)a=edgeId(a);
            if(f.universalKind){
                if(!ns.contains(f.universalObject)||!std::all_of(f.universalLegs.begin(),f.universalLegs.end(),[&](int k){return es.contains(k);}))f.clearUniversal();
                else{f.universalObject=node(f.universalObject);for(int& a:f.universalLegs)a=edgeId(a);}
            }
            if(!hidden(f.from)&&!hidden(f.to))edges.insert(j);
            w.arrows.emplace(j,std::move(f));
            if(d.edgeTex.contains(i))edgeTex[j]=d.edgeTex.at(i);
            if(d.properties.contains(i))properties[j]=d.properties.at(i);
            if(d.curried.contains(i)&&es.contains(d.curried.at(i)))curried[j]=edgeId(d.curried.at(i));
        }
        for(auto [i,info]:d.ends)if(es.contains(i)&&(!info.kernel||es.contains(info.kernel))&&(!info.cokernel||es.contains(info.cokernel)))
            ends[edgeId(i)]={edgeId(info.kernel),edgeId(info.cokernel),info.showKernel,info.showCokernel};
        for(auto [i,k]:d.auxiliary)if(ns.contains(i)&&es.contains(k)&&ends.contains(edgeId(k))){
            auxiliary[node(i)]=edgeId(k);if(hidden(node(i)))nodes.erase(node(i));
        }
        std::erase_if(edges,[&](int k){auto& f=w.arrows.at(k);return hidden(f.from)||hidden(f.to);});
        if(!nodes.empty())object=target=*nodes.begin();
        else if(!edges.empty())selectArrow(*edges.begin());
    }
    void duplicateDiagram(){
        auto saved=clipboard;clipboard.reset();copyDiagram();pasteDiagram();clipboard=std::move(saved);
    }
    static Point diagramCursor(const View& v){
        Point m=ImGui::GetIO().MousePos;
        auto axis=[&](float a,float b,float p,float t){return .5f+(t-(a+b)*.5f-p)/(std::max(1.f,b-a)*v.zoom);};
        return {axis(v.canvasMin.x,v.canvasMax.x,v.pan.x,m.x),axis(v.canvasMin.y,v.canvasMax.y,v.pan.y,m.y)};
    }
    bool diagramShortcuts(View& v,bool hover){
        auto& io=ImGui::GetIO();
        if(shortcutFrame==ImGui::GetFrameCount()||(!hover&&!ImGui::IsWindowFocused())||io.WantTextInput||ImGui::IsPopupOpen("",ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel))return false;
        if(io.KeyCtrl&&!io.KeyAlt){
            if(ImGui::IsKeyPressed(ImGuiKey_C,false)){shortcutFrame=ImGui::GetFrameCount();copyDiagram();return true;}
            if(ImGui::IsKeyPressed(ImGuiKey_D,false)){shortcutFrame=ImGui::GetFrameCount();duplicateDiagram();return true;}
            if(ImGui::IsKeyPressed(ImGuiKey_V,false)){shortcutFrame=ImGui::GetFrameCount();if(hover)pasteDiagram(diagramCursor(v));else pasteDiagram();return true;}
            if(ImGui::IsKeyPressed(ImGuiKey_Z,false)){shortcutFrame=ImGui::GetFrameCount();historyStep(io.KeyShift);return true;}
            if(ImGui::IsKeyPressed(ImGuiKey_Y,false)){shortcutFrame=ImGui::GetFrameCount();historyStep(true);return true;}
            if(ImGui::IsKeyPressed(ImGuiKey_A,false)){
                shortcutFrame=ImGui::GetFrameCount();nodes.clear();edges.clear();arrow=0;
                for(auto& [i,g]:w.objects)if(!hidden(i))nodes.insert(i);
                for(auto& [i,f]:w.arrows)if(!hidden(f.from)&&!hidden(f.to))edges.insert(i);
                return true;
            }
        }
        if(ImGui::IsKeyPressed(ImGuiKey_Delete,false)){shortcutFrame=ImGui::GetFrameCount();eraseSelection();v.dragging=0;v.boxing=false;return true;}
        if(ImGui::IsKeyPressed(ImGuiKey_Escape,false)){shortcutFrame=ImGui::GetFrameCount();nodes.clear();edges.clear();arrow=0;v.source=v.dragging=0;v.boxing=false;return true;}
        return false;
    }
    AnalysisAtlas::Inputs pendingAnalysis;
    TensorAtlas::Inputs pendingTensor;
    int pendingGroupChoice=0;
    Point groupChoiceMin{},groupChoiceMax{},groupOptionMin{},groupOptionMax{};
    Point tensorInputMin{},tensorInputMax{},tensorRebuildMin{},tensorRebuildMax{};
    Point layoutMin{},layoutMax{},newViewMin{},newViewMax{},atlasButtonMin{},atlasButtonMax{};
    int pendingOrder=6,pendingDivisor=3;
    bool adjustableFiniteExample()const{
        if(!atlas.open||!atlas.card().example||!bindings.empty()||atlas.card().model=="action")return false;
        const auto& c=atlas.card();
        if(c.id=="II.5.1"||c.id=="II.5.2"||c.id=="II.5.4")return false;
        return c.preset=="cyclic"||c.preset=="dihedral"||c.preset=="map"||c.preset=="iso"||
            c.preset=="exact"||c.preset=="split"||c.preset=="subgroup"||c.preset=="zero";
    }
    void rebuildExample(AnalysisAtlas::Inputs inputs,int order=0,int divisor=0,TensorAtlas::Inputs tensor={},int groupChoice=0){
        if(!inputs.valid()||!tensor.valid()||!atlas.open||!atlas.card().example)return;
        if(ChapterIVAtlas::supported(atlas.card().id)&&!ChapterIVAtlas::validChoice(atlas.card().id,groupChoice))return;
        auto& self=static_cast<MathDocument&>(*this);
        auto previous=self;
        self=MathDocument{};
        self.analysisInputs=inputs;self.tensorInputs=tensor;self.groupExampleChoice=groupChoice;self.exampleOrder=order;self.exampleDivisor=divisor;
        construct();
        self.layout=previous.layout;self.ratio=previous.ratio;
        for(int i=0;i<4;i++){
            self.views[i]=previous.views[i];
            auto& v=self.views[i];
            v.dragging=v.pressedNode=v.source=v.binding=v.editing=0;v.boxing=v.editPending=false;
            v.pending.reset();v.plotDrag=v.plotRotate=0;v.plotCaptured=false;v.plotRects.clear();v.scroll.clear();v.prefixes.clear();v.railFrames.clear();v.plotOptions.clear();v.previousNodes.clear();v.previousEdges.clear();
            v.epsilon=float(inputs.epsilon);
        }
        for(auto& [id,v]:windows){
            v.dragging=v.pressedNode=v.source=v.binding=v.editing=0;v.boxing=v.editPending=false;
            v.pending.reset();v.plotDrag=v.plotRotate=0;v.plotCaptured=false;v.plotRects.clear();v.scroll.clear();v.prefixes.clear();v.railFrames.clear();v.plotOptions.clear();v.previousNodes.clear();v.previousEdges.clear();
            v.epsilon=float(inputs.epsilon);
        }
        // Re-select the current proof step on the rebuilt graph.
        self.lastStep=-1;synchronize();
        histories[active].record(static_cast<MathDocumentModel&>(previous),self);
    }
    void applyAnalysisInputs(const AnalysisAtlas::Inputs& inputs){
        if(atlas.open&&AnalysisAtlas::supported(atlas.card().id))rebuildExample(inputs);
    }
    static void toolbarSameLine(float width){
        const float right=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x;
        if(ImGui::GetItemRectMax().x+ImGui::GetStyle().ItemSpacing.x+width<=right)
            ImGui::SameLine();
    }
    void exampleInputs(){
        if(!atlas.open||!atlas.card().example)return;
        toolbarSameLine(135);
        bool showInputs=UiTheme::toolButton("Example inputs");
        tensorInputMin=ImGui::GetItemRectMin();tensorInputMax=ImGui::GetItemRectMax();
        if(showInputs){
            pendingAnalysis=analysisInputs;pendingTensor=tensorInputs;pendingGroupChoice=groupExampleChoice;
            pendingOrder=exampleOrder?exampleOrder:atlas.card().preset=="dihedral"&&atlas.card().id=="II.2.1"?3:6;
            pendingDivisor=exampleDivisor?exampleDivisor:3;
            ImGui::OpenPopup("atlas-inputs");
        }
        if(ChapterIVAtlas::supported(atlas.card().id)){
            // Reserve the popup width before the first frame; an auto-sized
            // combo must not feed its own label width back into the window
            // every frame and move the Rebuild button under the pointer.
            ImGui::SetNextWindowSize({std::min(520.f,ImGui::GetIO().DisplaySize.x*.9f),0.f},ImGuiCond_Always);
        }
        if(ImGui::BeginPopup("atlas-inputs")){
            if(AnalysisAtlas::supported(atlas.card().id)){
                auto& p=pendingAnalysis;
                ImGui::TextUnformatted("Numerical illustration (not a proof)");
                auto adjust=[&](const char* name,double& x,float lo,float hi){
                    float v=float(x);if(ImGui::SliderFloat(name,&v,lo,hi,"%.3g",ImGuiSliderFlags_AlwaysClamp))x=v;
                };
                adjust("Center / limit",p.center,-10,10);adjust("Radius / amplitude",p.radius,.1f,5);
                adjust("Epsilon",p.epsilon,.01f,2);
                adjust("Second value / shift",p.other,-10,10);
                const auto& id=atlas.card().id;
                if(id.starts_with("A.3.")||id=="A.4.6")
                    UiTheme::combo("Function family",&p.family,"Quadratic\0Sine\0Cubic\0");
                else if(id.starts_with("A.2.")||id=="A.4.3")
                    UiTheme::combo("Sequence family",&p.family,"1/(n+1)\01/(n+1)^2\0(1/2)^n\0");
                if(id=="A.2.5"||id=="A.2.6"||id=="A.2.7"){
                    if(id!="A.2.7")ImGui::SliderInt("Index stride",&p.stride,1,8);
                    ImGui::SliderInt("Index offset",&p.offset,0,8);
                }
                ImGui::TextWrapped("Rebuild replaces this example's edited graph, including added or removed objects. Undo restores its previous construction.");
                ImGui::BeginDisabled(!p.valid());
                if(ImGui::Button("Rebuild example")){
                    applyAnalysisInputs(p);ImGui::CloseCurrentPopup();
                }
                ImGui::EndDisabled();
                ImGui::SameLine();if(ImGui::Button("Defaults"))p=AnalysisAtlas::Inputs{};
            }else if(TensorAtlas::supported(atlas.card().id)){
                const auto& id=atlas.card().id;auto& p=pendingTensor;
                ImGui::TextWrapped("Concrete editable modules and maps. A carrier outside the finite budget remains symbolic; no finite certificate is inferred.");
                if(TensorAtlas::cyclic(id)){
                    ImGui::SliderInt("Order m",&p.m,2,12);ImGui::SliderInt("Order n",&p.n,2,12);
                }else if(id=="VIII.3.1"){
                    ImGui::TextUnformatted("Row and column modules over the matrix ring M2(F2). Edit the actual tables in the construction.");
                }else{
                    if(TensorAtlas::integerBasis(id))ImGui::Checkbox("Free integer modules (Z)",&p.integral);else p.integral=false;
                    ImGui::BeginDisabled(p.integral);int prime=p.prime==2?0:1;
                    if(UiTheme::combo("Prime field",&prime,"F2\0F3\0"))p.prime=prime+2;
                    ImGui::EndDisabled();
                    if(TensorAtlas::tensorInput(id))ImGui::SliderInt("First module rank",&p.rank,1,2);
                    if(TensorAtlas::secondRank(id))ImGui::SliderInt("Second module rank",&p.otherRank,1,2);
                    if(TensorAtlas::degreeInput(id))ImGui::SliderInt("Power degree",&p.degree,1,3);
                }
                ImGui::TextWrapped("Rebuild replaces this example's graph. Undo restores its previous edited construction.");
                ImGui::BeginDisabled(!p.valid());bool rebuildTensor=ImGui::Button("Rebuild example");
                tensorRebuildMin=ImGui::GetItemRectMin();tensorRebuildMax=ImGui::GetItemRectMax();
                if(rebuildTensor){rebuildExample(analysisInputs,0,0,p);ImGui::CloseCurrentPopup();}
                ImGui::EndDisabled();ImGui::SameLine();if(ImGui::Button("Defaults"))p=TensorAtlas::Inputs{};
            }else if(ChapterIVAtlas::supported(atlas.card().id)){
                const auto& id=atlas.card().id;
                auto options=ChapterIVAtlas::optionLabels(id);
                ImGui::TextWrapped("Concrete finite groups and maps. Rebuild chooses a different mathematically computed example; the authored general proof is independent.");
                if(!options.empty()){
                    pendingGroupChoice=std::clamp(pendingGroupChoice,0,int(options.size())-1);
                    ImGui::SetNextItemWidth(std::max(80.f,ImGui::GetContentRegionAvail().x-55.f));
                    if(UiTheme::beginCombo("Case",options[pendingGroupChoice].c_str())){
                        for(int i=0;i<int(options.size());i++){
                            if(ImGui::Selectable(options[i].c_str(),i==pendingGroupChoice))pendingGroupChoice=i;
                            if(i==1){groupOptionMin=ImGui::GetItemRectMin();groupOptionMax=ImGui::GetItemRectMax();}
                        }
                        ImGui::EndCombo();
                    }else{groupChoiceMin=ImGui::GetItemRectMin();groupChoiceMax=ImGui::GetItemRectMax();}
                }
                ImGui::TextWrapped("Rebuild replaces this example's edited graph. Undo restores its previous construction.");
                ImGui::BeginDisabled(!ChapterIVAtlas::validChoice(id,pendingGroupChoice));
                bool rebuildGroup=ImGui::Button("Rebuild example");
                tensorRebuildMin=ImGui::GetItemRectMin();tensorRebuildMax=ImGui::GetItemRectMax();
                if(rebuildGroup){rebuildExample(analysisInputs,0,0,tensorInputs,pendingGroupChoice);ImGui::CloseCurrentPopup();}
                ImGui::EndDisabled();ImGui::SameLine();if(ImGui::Button("Defaults"))pendingGroupChoice=0;
            }else if(adjustableFiniteExample()){
                const auto& preset=atlas.card().preset;
                ImGui::SliderInt(preset=="dihedral"?"Polygon order":"Group order",&pendingOrder,2,preset=="dihedral"?6:12);
                bool needsDivisor=preset=="map"||preset=="exact"||preset=="split"||preset=="subgroup";
                if(needsDivisor){
                    auto allowed=[&](int m){return pendingOrder%m==0&&(preset!="split"||std::gcd(m,pendingOrder/m)==1);};
                    if(!allowed(pendingDivisor)||pendingDivisor>pendingOrder)pendingDivisor=1;
                    if(UiTheme::beginCombo(preset=="subgroup"?"Subgroup order":"Target order",std::to_string(pendingDivisor).c_str())){
                        for(int m=1;m<=pendingOrder;m++)if(allowed(m)&&ImGui::Selectable(std::to_string(m).c_str(),m==pendingDivisor))pendingDivisor=m;
                        ImGui::EndCombo();
                    }
                }
                ImGui::TextWrapped("Rebuild replaces this example's edited graph. Undo restores its previous construction.");
                if(ImGui::Button("Rebuild example")){
                    rebuildExample(analysisInputs,pendingOrder,needsDivisor?pendingDivisor:pendingOrder);ImGui::CloseCurrentPopup();
                }
            }else{
                ImGui::TextWrapped("Editable source objects and maps in this example. The authored proof is independent of changes.");
                for(auto& [i,g]:w.objects)if(!hidden(i)){
                    ImGui::PushID(i);
                    if(ImGui::Selectable(name(i).c_str())){selectNode(i);atlas.showConstruction();ImGui::CloseCurrentPopup();}
                    ImGui::PopID();
                }
                if(ImGui::Button("Open construction")){atlas.showConstruction();ImGui::CloseCurrentPopup();}
            }
            ImGui::EndPopup();
        }
    }
    using ProofStep=MathSceneCodec::ProofStep;
    Str statement,leanDraft;
    std::vector<ProofStep> draft{ProofStep{}};
    int currentStep=0;
    int serial=0;
    std::map<int,View> windows;
    bool helpOpen=false;
    Str sceneName="My scene",sceneMessage;
    bool overwriteScene=false;
    MathSceneNavigation sceneNavigation;
    static constexpr Color bg = MathCanvasStyle::dark;
    static constexpr Color ink = IM_COL32(234,239,250,255);
    static constexpr Color muted = IM_COL32(151,168,195,255);
    static constexpr Color blue = IM_COL32(88,183,255,255);
    static constexpr Color gold = IM_COL32(255,185,91,255);
    static constexpr Color mint = IM_COL32(95,222,178,255);
    static constexpr Color line = IM_COL32(67,82,111,255);
    static Color tint(int i, int alpha = 255) {
        float r,g,b;
        ImGui::ColorConvertHSVtoRGB(std::fmod(.56f+i*.618034f,1.f),.55f,.96f,r,g,b);
        return IM_COL32(int(255*r),int(255*g),int(255*b),alpha);
    }
    MathPresentation::Labels labels()const{return {*this,computed};}
    static Str id(int i){return MathPresentation::Labels::id(i);}
    static Str fid(int i){return MathPresentation::Labels::fid(i);}
    Str name(int i)const{return labels().name(i);}
    Str title(int i)const{return labels().title(i);}
    void select(int i){chooseObject(i);start=ImGui::GetTime();}
    void selectNode(int i){
        select(i);arrow=0;target=i;cachedPair={};edges.clear();nodes={i};
    }
    void addBasis(int k){MathConstruction::addBasis(*this,k);}
    void generateFree(int basis){
        if(!w.objects.contains(basis))return;
        if(int k=MathConstruction::generateFree(*this,basis,notation(basis)))selectNode(k);
    }
    void selectArrow(int i){chooseArrow(i);cachedPair={};start=ImGui::GetTime();}
    int includeObjects(int child,int parent){return MathConstruction::includeObjects(*this,child,parent);}
    int interval(double a,double b,float x,float y,Str tex="",int parent=0){
        return MathConstruction::interval(*this,a,b,x,y,std::move(tex),parent);
    }
    void addObject(View& v) {
        static const char* labels[]={"Cyclic","Dihedral","Direct product","Abstract object","Finite set",
            "Residue ring","Cyclic module","Number set","Additive group","Number ring","Polynomial ring",
            "Free module","Free group","Symmetric group","Alternating group","Quaternion group","Klein four-group",
            "Free abelian group","Prime field","Closed interval","Abstract cyclic group","Group presentation"};
        bool chosen=false;
        if(ImGui::BeginPopup("objects")){
            auto section=[&](const char* title,std::initializer_list<int> ids){
                if(!ImGui::BeginMenu(title))return;
                for(int i:ids)if(ImGui::MenuItem(labels[i],nullptr,family==i)){family=i;chosen=true;}
                ImGui::EndMenu();
            };
            section("Sets",{4,7,19});
            section("Groups",{0,1,2,8,12,17,13,14,15,16,20,21});
            section("Rings and fields",{5,9,10,18});
            section("Modules",{6,11});
            section("Category",{3});
            ImGui::EndPopup();
        }
        if(v.configurePresentation){v.configurePresentation=false;ImGui::OpenPopup("configureObject");}
        if(chosen){presentationSource=0;ImGui::OpenPopup("configureObject");}
        ImGui::SetNextWindowSize({280,0},ImGuiCond_Appearing);
        if(!ImGui::BeginPopup("configureObject"))return;
        ImGui::SeparatorText(labels[family]);
        if(family==21){presentationEditor(v);ImGui::EndPopup();return;}
        if(family==19){
            ImGui::SetNextItemWidth(-1);
            ImGui::InputFloat2("##bounds",intervalBounds,"%.5g");
            ImGui::SliderInt("Levels",&intervalCount,1,10);
            double a=intervalBounds[0],b=intervalBounds[1];
            ImGui::BeginDisabled(!(a<=b&&std::isfinite(a)&&std::isfinite(b)));
            if(ImGui::Button("+ Add interval",{-1,0})){
                int k=0;
                for(int j=0;j<intervalCount;j++){
                    k=interval(a,b,v.insertion.x,v.insertion.y+(v.insertion.y>.5f?-1:1)*j*.71f/std::max(3,intervalCount),{},k);
                    double d=(b-a)/4;a+=d;b-=d;
                }
                select(k);target=k;nodes={k};edges.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndDisabled();ImGui::EndPopup();return;
        }
        if(family==3)UiTheme::combo("Structure",&abstractForm,"Object\0Set\0Group\0Ring\0Module\0");
        if(family==13||family==14){
            int lo=family==13?2:3;
            degree=std::clamp(degree,lo,4);
            ImGui::SliderInt("Degree",&degree,lo,4,"%d",ImGuiSliderFlags_AlwaysClamp);
        }
        if(family==11||family==12||family==17){
            ImGui::Checkbox("Countable basis",&countable);
            if(!countable)ImGui::SliderInt("Rank",&rank,1,12,"%d",ImGuiSliderFlags_AlwaysClamp);
        }
        static const int primes[]={2,3,5,7,11,13,17,19,23};
        if(family==18)UiTheme::combo("p",&prime,"2\0""3\0""5\0""7\0""11\0""13\0""17\0""19\0""23\0");
        if(family!=3&&family<7){
            int lo=family==1?3:family==2||family==5?2:1;
            int hi=family==1?12:family==2?6:24;
            n=std::clamp(n,lo,hi);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("##n",&n,lo,hi,family==6?"|M| = %d":"n = %d",ImGuiSliderFlags_AlwaysClamp);
        }
        if(family==2)ImGui::SliderInt("Rank / m",&m,2,6,"m = %d",ImGuiSliderFlags_AlwaysClamp);
        if(family==6){
            UiTheme::combo("Action",&action,"Z/r: a x\0Z/r x Z/r: first\0Z/r x Z/r: second\0");
            modulus=std::clamp(modulus,1,24/std::max(n,1));
            ImGui::SliderInt("Factor",&modulus,1,24/n);
            ImGui::Text("r = %d    (multiple of |M|)",n*modulus);
            if(!action&&UiTheme::beginCombo("Ring",("Z/"+std::to_string(n*modulus)).c_str())){
                for(auto& [key,base]:w.objects)if(Categorical::residue(base)&&base.n%n==0)
                    if(ImGui::Selectable(name(key).c_str()))modulus=base.n/n;
                ImGui::EndCombo();
            }
        }
        static const char* bases[]={"Z","Q","R","C","N"};
        if(family>=7&&family<=11){
            if(family!=7&&baseKind==4)baseKind=0;
            UiTheme::combo("Base",&baseKind,bases,family==7?5:4);
            if(family==7&&baseKind!=3)ImGui::SliderInt("Coordinates",&numericalRank,1,26);
        }
        if(ImGui::Button("+ Add object",{-1,0})){
            Group g{family<=2?Kind(family):family==3||family>=7?Kind::Abstract:Kind::Cyclic,
                family==3||family>=7?1:n,family==1?2:family==2?m:1};
            Str tex,sample;
            auto size=std::to_string(n);
            if(family==20){g.form=Form::Cyclic;g.alias="Cyclic group";tex="C_n";}
            if(family==3&&abstractForm){
                static constexpr Structure structures[]={Structure::Group,Structure::Set,Structure::Group,Structure::Ring,Structure::Module};
                static constexpr Form forms[]={Form::Category,Form::Set,Form::Group,Form::Ring,Form::Module};
                g.form=forms[abstractForm];g.structure=structures[abstractForm];
            }
            if(family==4){g.structure=Structure::Set;g.alias="Set "+size;tex="S_{"+size+"}";}
            if(family==5){g.structure=Structure::Ring;g.alias="Ring Z/"+size;tex="\\mathbb{Z}/"+size;}
            if(family==6){
                g.structure=Structure::Module;g.scalars=n*modulus;g.action=action;
                g.alias="C"+size+" over Z/"+std::to_string(g.scalars)+(action?"^2 p"+std::to_string(action):"");
                tex="M_{"+size+"}";
            }
            if(family>=7&&family<=11){
                Str b=bases[baseKind];
                if(family!=10){g.base=b;g.rank=1;}
                tex="\\mathbb{"+b+"}";
                g.alias=Str(family==7?"Set ":family==8?"Group ":family==9?"Ring ":family==10?"Polynomial ":"Free module ")+b;
                g.structure=family==7?Structure::Set:family==8?Structure::Group:family==11?Structure::Module:Structure::Ring;
                sample=baseKind==4?"1,2,3,...":baseKind==0?"...,-2,-1,0,1,2,...":baseKind==1?"-1/2,0,1/3,1,...":baseKind==2?"-1,0,1,\\pi,...":"0,1,i,1+i,...";
                if(family==7&&baseKind!=3&&numericalRank>1){
                    g.rank=numericalRank;tex+="^{"+std::to_string(g.rank)+"}";g.alias+="^"+std::to_string(g.rank);
                    sample="(x_1,\\ldots,x_{"+std::to_string(g.rank)+"})";
                }
                if(family==8)sample+="    a+b";
                if(family==9)sample+="    a+b,ab";
                if(family==10){tex+="[x]";g.alias+="[x]";sample="a_0+a_1x+...+a_nx^n";}
            }
            if(family==11||family==17){
                if(family==17){g.base="Z";tex="\\mathbb{Z}";g.alias="Free abelian Z";}
                g.rank=countable?-1:rank;
                tex+=countable?"^{\\oplus\\mathbb{N}}":"^{\\oplus "+std::to_string(rank)+"}";
                g.alias+=countable?"^(N)":"^"+std::to_string(rank);
                sample=countable?"a_1e_1+a_2e_2+\\ldots":"a_1e_1+\\ldots+a_{"+std::to_string(rank)+"}e_{"+std::to_string(rank)+"}";
            }
            if(family==12){
                g.freeWord=!countable;g.symbolicFree=countable;g.rank=countable?0:rank;
                g.alias=countable?"Free group F(N)":"Free group F"+std::to_string(rank);
                tex=countable?"F(\\mathbb{N})":"F_{"+std::to_string(rank)+"}";
                sample=countable?"[0],[1],[2],\\ldots":rank==1?"a, a^{-1}":"a,b,ab^{-1},ba";
            }
            if(family==13||family==14)g=Algebra::permutations(degree,family==14);
            if(family==15)g=Algebra::quaternion();
            if(family==16){g={Kind::Product,2,2};g.alias="Klein V4";tex="V_4";}
            if(family==18){
                g={Kind::Cyclic,primes[prime],1};g.structure=Structure::Ring;
                g.alias="Field F"+std::to_string(g.n);tex="\\mathbb{F}_{"+std::to_string(g.n)+"}";
            }
            if(!tex.empty())g.tex=tex;
            int k=w.add(g);
            w.objects.at(k).x=v.insertion.x;
            w.objects.at(k).y=v.insertion.y;
            if(family==10)polys[k]={};

            if(!sample.empty())samples[k]=sample;
            if(g.freeWord||g.symbolicFree||family==11||family==17)addBasis(k);
            selectNode(k);target=k;nodes={k};edges.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    void subobjects(Group& g){
        if(g.emptySet){ImGui::TextDisabled("Empty set: no elements");return;}
        if(g.ring()&&!g.ringProducts.empty()){ImGui::TextDisabled("Ideal modules over product rings are not implemented.");return;}
        if(g.form==Form::Interval){
            if(subBase!=object){subBase=object;intervalBounds[0]=float(g.lo);intervalBounds[1]=float(g.hi);}
            ImGui::SetNextItemWidth(-1);
            ImGui::InputFloat2("##subinterval",intervalBounds,"%.6g");
            double a=intervalBounds[0],b=intervalBounds[1];
            ImGui::BeginDisabled(!(g.lo<=a&&a<=b&&b<=g.hi));
            if(ImGui::Button("+ Subinterval")){
                int k=interval(a,b,g.x,g.y+(g.y<.52f?.19f:-.19f),{},object);
                nodes={k};edges.clear();select(k);target=k;
            }
            ImGui::EndDisabled();return;
        }
        if(g.abstract()&&(g.form==Form::Group||g.form==Form::Cyclic||g.form==Form::Set)){
            if(ImGui::Button(g.set()?"+ Subset":"+ Subgroup")){
                Group sub{Kind::Abstract,1,1};sub.form=g.set()?Form::Set:Form::Group;
                sub.structure=g.structure;sub.parent=object;
                int k=w.add(sub),id=includeObjects(k,object);
                if(!g.set())w.arrows.at(id).type=Morph::Group;
                selectArrow(id);nodes.clear();edges={id};
            }
        }
        if(g.parent&&w.objects.contains(g.parent)&&!g.set()&&!g.ring()&&!g.module()&&
           !w.objects.at(g.parent).set()&&!w.objects.at(g.parent).ring()){
            int parent=g.parent;
            for(auto& [id,inc]:w.arrows)if(inc.from==object&&inc.to==parent&&inc.relation==Relation::Inclusion){
                if(ImGui::Button("+ Left cosets")){
                    auto& base=w.objects.at(parent);
                    int k=0,projection=0;
                    if(!base.abstract()&&!inc.image.empty()){
                        Map classes(base.size(),-1);std::vector<Str> labels;
                        for(int x=0;x<base.size();x++)if(classes[x]<0){
                            int n=int(labels.size());labels.push_back(x?base.label(x)+symbol(object):symbol(object));
                            for(int h:inc.image)classes[base.mul(x,h)]=n;
                        }
                        Group cosets{Kind::Cyclic,int(labels.size()),1};
                        cosets.structure=Structure::Set;cosets.labels=labels;
                        k=w.add(cosets);projection=w.link(parent,k,classes,false,Morph::Function);
                    }else{
                        Group cosets{Kind::Abstract,1,1};cosets.structure=Structure::Set;
                        k=w.add(cosets);projection=w.byRule(parent,k,Morph::Function,{});
                    }
                    auto& dst=w.objects.at(k);dst.form=Form::Cosets;dst.divisor=symbol(object);dst.subgroup=object;dst.ambient=parent;dst.alias="Left cosets";
                    dst.tex=symbol(parent)+"/"+symbol(object);
                    w.arrows.at(projection).relation=Relation::Projection;edgeTex[projection]="q";
                    properties[projection]=Epi;selectArrow(projection);edges={projection};nodes.clear();
                }
                break;
            }
        }
        if(polys.contains(object)){
            auto& p=polys.at(object);
            ImGui::SeparatorText("Polynomial calculator");
            ImGui::TextDisabled("Integer coefficients, low first");
            ImGui::SetNextItemWidth(-1);
            UiTheme::combo("##operation",&p.op,"P + Q\0P * Q\0P(x)\0");
            ImGui::SliderInt4("P",p.a,-9,9,"%d",ImGuiSliderFlags_AlwaysClamp);
            if(p.op==2)ImGui::SliderInt("x",&p.x,-10,10,"%d",ImGuiSliderFlags_AlwaysClamp);
            else ImGui::SliderInt4("Q",p.b,-9,9,"%d",ImGuiSliderFlags_AlwaysClamp);
            samples[object]=p.result();
            MathNotation::expression(samples[object]);
        }
        if(g.freeWord){
            ImGui::InputTextWithHint("##word","Word (a, A = inverse)",&inputWord);
            auto value=Algebra::word(inputWord,g.rank);
            if(value)MathNotation::expression(Algebra::element(g,*value));
            else ImGui::TextDisabled("Letter outside the basis");
        }
        if(g.alias=="Ring Z"||g.alias=="Group Z"){
            ImGui::SliderInt("Generator",&principal,0,100,"%d",ImGuiSliderFlags_AlwaysClamp);
            if(ImGui::Button(g.ring()?"+ Principal ideal":"+ Subgroup")){
                Group h{Kind::Abstract,1,1};
                h.parent=object;h.base="Z";h.rank=1;h.integerStep=principal;
                h.alias=Str(g.ring()?"Ideal ":"Subgroup ")+std::to_string(principal)+"Z";
                int k=w.add(h);
                nodeTex[k]=principal?std::to_string(principal)+"\\mathbb{Z}":"0";
                samples[k]="..., -"+std::to_string(principal)+", 0, "+std::to_string(principal)+", ...";
                int i=w.byRule(k,object,Morph::Group,{{principal}});
                w.arrows.at(i).relation=Relation::Inclusion;
                edgeTex[i]="\\iota";properties[i]=Mono;
                selectArrow(i);
            }
        }
        if(g.abstract())return;
        if(g.set()){
            if(!ImGui::TreeNode("Subset"))return;
            if(subBase!=object){subBase=object;subsetChoice.clear();}
            for(int i=0;i<g.size();++i){
                if(i%4)ImGui::SameLine();
                bool yes=subsetChoice.contains(i);
                if(ImGui::Checkbox(std::to_string(i+1).c_str(),&yes)){
                    if(yes)subsetChoice.insert(i);else subsetChoice.erase(i);
                }
            }
            if(!subsetChoice.empty()&&ImGui::Button("+ Subset")){
                Group h{Kind::Cyclic,int(subsetChoice.size()),1};
                h.structure=Structure::Set;h.alias="Subset";h.parent=object;
                Map inc(subsetChoice.begin(),subsetChoice.end());
                for(int x:inc)h.embedding.push_back(g.embedding.empty()?x:g.embedding.at(x));
                int k=w.add(h);nodeTex[k]="S_{"+std::to_string(k)+"}'";
                int f=w.link(k,object,inc,false,Morph::Function);
                w.arrows.at(f).relation=Relation::Inclusion;
                edgeTex[f]="\\iota";selectArrow(f);
            }
            ImGui::TreePop();return;
        }
        if(!ImGui::TreeNode(g.ring()?"Ideals":g.module()?"Submodules":"Subgroups"))return;
        if(subBase!=object){
            if(!g.ring()&&!g.module()&&(g.kind==Kind::Tabulated||g.size()>24)){
                auto list=GroupTheory::subgroups(g);
                options=list?std::move(*list):std::vector<Map>{};
            }else options=Algebra::subgroups(g);
            subBase=object;subIndex=0;
        }
        if(options.empty()){
            ImGui::TextWrapped("Complete subgroup enumeration exceeds the supported finite budget; no partial list is presented as complete.");
            ImGui::TreePop();return;
        }
        ImGui::Text("%d choices",int(options.size()));
        ImGui::SetNextItemWidth(-1);
        auto label=[&](int i){
            Str text="{";
            for(int x:options[i])text+=(text.size()>1?", ":"")+g.label(x);
            return text+"}";
        };
        if(UiTheme::beginCombo("##sub",label(subIndex).c_str())){
            for(int j=0;j<int(options.size());++j)
                if(ImGui::Selectable(label(j).c_str(),subIndex==j))subIndex=j;
            ImGui::EndCombo();
        }
        if(ImGui::Button("+ Include in diagram")){
            int a=w.subobject(object,options[subIndex],g.ring());
            edgeTex[a]="\\iota";selectArrow(a);
        }
        ImGui::TreePop();
    }
    Str subset(const Group& g,const Map& elements) const {
        Str s="\\{ ";
        for(int x:elements) {if(s.size()>3) s+=", ";s+=g.label(x);}
        return s+" \\}";
    }
    void objectMenu(const char* label,int& value) {
        ImGui::TextUnformatted("Target");
        ImGui::SetNextItemWidth(-1);
        if(UiTheme::beginCombo(label,name(value).c_str())) {
            for(auto& [i,h]:w.objects) if(!hidden(i)&&ImGui::Selectable((name(i)+"##"+id(i)).c_str(),i==value)) value=i;
            ImGui::EndCombo();
        }
    }
    void finishMap(int k,bool popup){
        selectArrow(k);
        nodes.clear();edges={k};
        if(popup)ImGui::CloseCurrentPopup();
    }
    void rememberTables(AtlasMapEdits::Batch batch){
        if(batch.empty())return;
        if(undoTables.size()>=32)undoTables.erase(undoTables.begin());
        undoTables.push_back(std::move(batch));redoTables.clear();
    }
    void resetConstructionViews(const std::set<int>& carriers,const std::set<int>& arrows){
        if(carriers.empty()&&arrows.empty())return;
        auto reset=[&](View& v){
            std::erase_if(v.scroll,[&](const auto& p){return carriers.contains(p.first.first)||arrows.contains(p.first.first);});
            std::erase_if(v.railFrames,[&](const auto& p){return carriers.contains(p.first.first);});
            for(int i:carriers)v.prefixes.erase(i);
            for(int i:arrows)v.plotRects.erase(i);
            if(arrows.contains(v.binding)){v.pending.reset();v.binding=0;}
        };
        for(auto& v:views)reset(v);for(auto& [key,v]:windows)reset(v);
        cachedPair={};lastEditor=-1;subBase=0;options.clear();
    }
    void updateMap(int id,Algebra::Arrow replacement,bool record=true){
        // The refreshed endpoint service compares old and new exact data,
        // never interpreting a user-attached arrow on a different carrier.
        auto before=w;
        auto change=MathConstruction::replaceMap(*this,id,std::move(replacement),record);
        auto& changed=change.changed;
        auto endpointChanges=MathEndpointRefresh::refresh(*this,before,changed);
        auto reindexed=change.live.changedCarriers;
        reindexed.insert(endpointChanges.changedCarriers.begin(),endpointChanges.changedCarriers.end());
        auto newLegs=change.live.changedArrows;
        newLegs.insert(endpointChanges.changedArrows.begin(),endpointChanges.changedArrows.end());
        // Pane-local indices are attached to a carrier enumeration. Layout
        // positions remain stable, while stale row/word indices are discarded.
        resetConstructionViews(reindexed,newLegs);
        propertiesPanel.liveNotice.clear();propertiesPanel.liveDetails.clear();
        size_t rebuilt=change.live.rebuilt.size()+change.live.rebuiltMediators.size()+endpointChanges.rebuilt.size();
        size_t blocked=change.live.blocked.size()+change.live.blockedMediators.size()+endpointChanges.detached.size();
        if(rebuilt||blocked){
            propertiesPanel.liveNotice=std::to_string(rebuilt)+" construction(s) updated in place";
            if(blocked)propertiesPanel.liveNotice+="; "+std::to_string(blocked)+" historical snapshot(s) preserved";
            if(!endpointChanges.created.empty())propertiesPanel.liveNotice+="; "+std::to_string(endpointChanges.created.size())+" current endpoint(s) added";
            for(const auto& [key,reason]:change.live.reasons)
                propertiesPanel.liveDetails.push_back("Object #"+std::to_string(key)+": "+reason);
            if(change.live.reasons.empty()&&!change.live.failure.empty())propertiesPanel.liveDetails.push_back(change.live.failure);
            for(int key:endpointChanges.detached)
                propertiesPanel.liveDetails.push_back("Endpoint #"+std::to_string(key)+": the prior carrier or canonical map could not be safely replaced.");
            if(!reindexed.empty())propertiesPanel.liveDetails.push_back("Pins on a changed carrier enumeration were cleared rather than reassigned to another element.");
        }
        for(int key:changed)if(w.arrows.contains(key)&&ends.contains(key)&&w.arrows.at(key).image.empty())nameEnds(key);
        std::erase_if(edges,[&](int k){return !w.arrows.contains(k);});
        if(std::any_of(chain.begin(),chain.end(),[&](int k){return !w.arrows.contains(k);}))chain.clear();
        finishMap(id,false);
        rememberTables(std::move(change.tables));
    }
    bool replayTables(const AtlasMapEdits::Batch& batch,bool forward){
        for(auto& e:batch){
            if(!e.matches(w,forward?e.before:e.after)||
               !Algebra::validMap(w.objects.at(e.from),w.objects.at(e.to),forward?e.after:e.before,e.type))return false;
        }
        // Capture document state so interdependent edits (e.g. curried
        // actions that update a sibling) cannot partially apply a batch.
        auto before=static_cast<const MathDocument&>(*this);
        try{
            for(auto& e:batch){
                if(!e.matches(w,forward?e.before:e.after))throw std::runtime_error("Conflicting map edit");
                auto copy=w.arrows.at(e.key);copy.image=forward?e.after:e.before;
                updateMap(e.key,std::move(copy),false);
            }
        }catch(...){static_cast<MathDocument&>(*this)=std::move(before);return false;}
        return true;
    }
    bool stepTables(bool forward){
        auto& source=forward?redoTables:undoTables;
        if(source.empty())return false;
        auto batch=source.back();
        if(!replayTables(batch,forward))return false;
        source.pop_back();(forward?undoTables:redoTables).push_back(std::move(batch));return true;
    }
    void tableTools(){
        if(UiTheme::toolButton("Table edits"))ImGui::OpenPopup("table-history");
        if(!ImGui::BeginPopup("table-history"))return;
        ImGui::TextDisabled("Finite map tables only (not the whole document).");
        for(bool redo:{false,true}){
            ImGui::BeginDisabled((redo?redoTables:undoTables).empty());
            if(ImGui::Button(redo?"Redo table edit":"Undo table edit"))
                tableMessage=stepTables(redo)?"OK":"Map changed; operation not applied.";
            ImGui::EndDisabled();if(!redo)ImGui::SameLine();
        }
        if(atlas.open&&atlas.card().supplemental)ImGui::TextWrapped("Save the complete edited supplement with Scenes.");
        if(atlas.open&&!atlas.card().supplemental&&atlas.card().example&&!bindings.empty()&&std::any_of(w.arrows.begin(),w.arrows.end(),[](auto& item){return !item.second.first&&!item.second.image.empty();})){
            ImGui::Separator();ImGui::TextDisabled("This example: original finite arrows only.");
            bool save=ImGui::Button("Save changed tables");ImGui::SameLine();bool load=ImGui::Button("Apply saved tables");
            if(save||load)try{
                auto base=AtlasSemantics::build(atlas.card().id,true);
                if(!base)throw std::runtime_error("Missing scene template");
                auto file=AtlasMapEdits::file(active);
                if(save){
                    auto edits=AtlasMapEdits::diff(base->w,w);
                    AtlasMapEdits::save(file,active,edits);tableMessage="Saved tables: "+std::to_string(edits.size());
                }else{
                    auto edits=AtlasMapEdits::load(file,active,base->w,w);
                    if(!replayTables(edits,true))throw std::runtime_error("Conflicting table edit");
                    tableMessage="Applied tables: "+std::to_string(edits.size());rememberTables(std::move(edits));
                }
            }catch(const std::exception& e){tableMessage=e.what();}
        }
        if(!tableMessage.empty())ImGui::TextWrapped("%s",tableMessage.c_str());
        ImGui::EndPopup();
    }
    Algebra::BasisRule basisTerms;
    int previewIndex=1,previewFamily=1;
    bool advancedIndices=false;
    static Str basisLabel(const Group& g,int row){
        Str label=std::to_string(row/g.families()+1);
        if(g.rank>0)label=std::to_string(row+1);
        else if(g.basisBlocks>1)label=std::to_string(row%g.basisBlocks+1)+","+label;
        return "e_{"+label+"}";
    }
    static Str basisValue(const Group& g,const Map& value){
        Str out;
        for(size_t i=0;i<value.size();i+=g.rank<0?2:1){
            int a=value[i];if(!a)continue;
            if(!out.empty()&&a>0)out+="+";
            if(a==-1)out+="-";else if(a!=1)out+=std::to_string(a);
            out+=basisLabel(g,g.rank<0?value.at(i+1):int(i));
        }
        return out.empty()?"0":out;
    }
    void basisPreview(const Group& g,const Group& h,auto evaluate){
        ImGui::PushID("generator-preview");
        if(g.families()>1){
            ImGui::SetNextItemWidth(106);
            ImGui::InputInt("Source",&previewFamily);
            previewFamily=std::clamp(previewFamily,1,g.families());
        }else previewFamily=1;
        if(g.rank<0){
            ImGui::SetNextItemWidth(106);
            ImGui::InputInt("Index",&previewIndex);
            previewIndex=std::clamp(previewIndex,1,1000000);
        }
        int row=previewFamily-1+(g.rank<0?(previewIndex-1)*g.families():0);
        Map x;
        if(g.rank<0)x={1,row};else{x.resize(g.rank);x[row]=1;}
        if(auto y=evaluate(x))MathNotation::expression(basisLabel(g,row)+"\\mapsto "+basisValue(h,*y),20);
        else ImGui::TextDisabled("Outside the supported integer range");
        ImGui::PopID();
    }
    void basisEditor(const Group& g,const Group& h,Morph type,int editing,auto commit){
        int n=g.families(),m=h.families();
        auto preset=[&](int kind){
            basisTerms.clear();
            if(kind==0)basisTerms.push_back({1,1,0});
            else if(kind==1){
                for(int j=1;j<=std::min(n,m);j++)basisTerms.push_back({j,j});
            }else if(kind==2||kind==3){
                for(int j=1;j<=n;j++)basisTerms.push_back({j,1,kind==3&&j>1?-1:1});
            }else if(kind==4){
                for(int j=1;j<=n;j++)basisTerms.push_back({j,1,1,n,j-1});
            }else if(kind==5){
                for(int j=1;j<=m;j++)basisTerms.push_back({1,j});
            }else basisTerms.push_back({kind-5,1});
            advancedIndices=kind==4;
        };
        if(lastEditor!=mapKind){
            lastEditor=mapKind;previewIndex=previewFamily=1;
            preset(n>1&&m==1?2:1);
            if(arrow&&w.arrows.at(arrow).to==target&&!w.arrows.at(arrow).basisRule.empty()){
                basisTerms=w.arrows.at(arrow).basisRule;
                advancedIndices=std::any_of(basisTerms.begin(),basisTerms.end(),[](auto& t){return t.stride!=1||t.shift||t.only;});
            }
        }
        ImGui::SeparatorText("Generator images");
        ImGui::SetNextItemWidth(-1);
        if(UiTheme::beginCombo("##preset","Choose a linear map")){
            if(ImGui::Selectable("Zero"))preset(0);
            if(ImGui::Selectable(n==m?"Identity matrix":"Match corresponding families"))preset(1);
            if(m>1&&ImGui::Selectable("Diagonal"))preset(5);
            if(n>1){
                if(ImGui::Selectable("Sum"))preset(2);
                if(ImGui::Selectable("Difference"))preset(3);
                if(h.rank<0&&ImGui::Selectable("Interleave basis vectors"))preset(4);
                for(int j=1;j<=n;j++)if(ImGui::Selectable(("Projection "+std::to_string(j)).c_str()))preset(5+j);
            }
            ImGui::EndCombo();
        }
        bool indexed=std::any_of(basisTerms.begin(),basisTerms.end(),[](auto& t){return t.stride!=1||t.shift||t.only;});
        ImGui::BeginDisabled(indexed);
        ImGui::Checkbox("Index rules",&advancedIndices);
        ImGui::EndDisabled();
        bool showIndices=advancedIndices;
        if(showIndices){
            if(g.rank<0&&h.rank<0)MathNotation::expression("e_{s,i}\\mapsto a e_{t,1+d(i-1)+b}",19);
            else if(g.rank<0)MathNotation::expression("e_{s,i}\\mapsto a e_{t}",19);
            else MathNotation::expression("e_{s}\\mapsto a e_{t,1+b}",19);
            if(g.rank<0)ImGui::TextDisabled("i = 0 applies to every index.");
            if(h.rank<0)ImGui::TextDisabled("Output indices below 1 give zero.");
        }else if(g.rank<0&&h.rank<0)MathNotation::expression("e_{s,i}\\mapsto a e_{t,i}",19);
        ImGui::TextWrapped("Rows add. Unlisted generators map to zero.");
        int remove=-1;
        bool scroll=basisTerms.size()>5;
        bool stride=showIndices&&g.rank<0&&h.rank<0,shift=showIndices&&h.rank<0,only=showIndices&&g.rank<0;
        if(ImGui::BeginTable("basis-rule",4+stride+shift+only,
            ImGuiTableFlags_SizingStretchSame|(scroll?ImGuiTableFlags_ScrollY:0),{0,scroll?180.f:0.f})){
            ImGui::TableSetupColumn(showIndices?"s":"From (s)");
            ImGui::TableSetupColumn(showIndices?"t":"To (t)");
            ImGui::TableSetupColumn(showIndices?"a":"Scale (a)");
            if(stride)ImGui::TableSetupColumn("d");
            if(shift)ImGui::TableSetupColumn("b");
            if(only)ImGui::TableSetupColumn("i");
            ImGui::TableSetupColumn("##remove",ImGuiTableColumnFlags_WidthFixed,23);
            ImGui::TableSetupScrollFreeze(0,1);ImGui::TableHeadersRow();
            for(int j=0;j<int(basisTerms.size());j++){
                auto& t=basisTerms[j];
                ImGui::PushID(j);ImGui::TableNextRow();
                auto field=[&](const char* id,int& x){
                    ImGui::TableNextColumn();ImGui::SetNextItemWidth(-1);
                    ImGui::InputInt(id,&x,0,0);
                };
                field("##s",t.source);field("##t",t.target);field("##a",t.coefficient);
                if(stride)field("##d",t.stride);
                if(shift)field("##b",t.shift);
                if(only)field("##i",t.only);
                ImGui::TableNextColumn();
                if(ImGui::SmallButton("x"))remove=j;
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        if(remove>=0){basisTerms.erase(basisTerms.begin()+remove);if(basisTerms.empty())preset(0);}
        if(basisTerms.size()<256&&ImGui::SmallButton("+ Term"))basisTerms.push_back({});
        ImGui::SameLine();ImGui::TextDisabled("s = 1..%d     t = 1..%d",n,m);
        bool valid=Algebra::validBasisRule(g,h,basisTerms);
        if(valid){
            ImGui::SeparatorText("Preview");
            basisPreview(g,h,[&](const Map& x){return Algebra::applyBasis(g,h,basisTerms,x);});
        }else ImGui::TextWrapped("Check family numbers and integer ranges. d and i must be nonnegative.");
        ImGui::BeginDisabled(!valid);
        if(mapApplyButton(editing))commit(w.byBasis(object,target,type,basisTerms));
        ImGui::EndDisabled();
    }
    bool mapApplyButton(int editing){
        bool pressed=ImGui::Button(editing?"Apply changes":"+ Create map");
        if(editing){
            propertiesPanel.applyMin=ImGui::GetItemRectMin();
            propertiesPanel.applyMax=ImGui::GetItemRectMax();
        }
        return pressed;
    }
    void links(Group& g,bool popup=false,int editing=0){
        auto commit=[&](int k){
            if(editing){
                auto fresh=std::move(w.arrows.at(k));w.arrows.erase(k);
                updateMap(editing,std::move(fresh));
                k=editing;
            }
            finishMap(k,popup);
        };
        if(editing&&popup)ImGui::SeparatorText("Edit morphism");
        if(!popup&&!editing)objectMenu("##target",target);
        MathNotation::expression(notation(object)+"\\to "+notation(target),20);
        auto& dst=w.objects.at(target);
        if(g.emptySet||dst.emptySet){
            if(g.emptySet&&!dst.abstract()){if(ImGui::Button("Empty function"))commit(w.link(object,target,{},false,Morph::Function));}
            else if(g.emptySet){if(ImGui::Button("Empty function (symbolic target)"))commit(w.byRule(object,target,Morph::Function,{}, {"\\varnothing"}));}
            else ImGui::TextDisabled("No function from a nonempty finite carrier to the empty set.");
            return;
        }
        auto pair=std::pair{object,target};
        if(pair!=cachedPair){
            cachedPair=pair;lastEditor=-1;coordinateInput.clear();
            mapKind=g.set()||dst.set()?1:g.ring()&&dst.ring()?2:g.module()&&dst.module()?3:
                (g.abstract()&&!g.rank&&!g.ring()&&!g.presentationRank)||(dst.abstract()&&!dst.rank&&!dst.ring()&&!dst.presentationRank)?4:0;
            if(arrow&&w.arrows.at(arrow).to==target){
                auto& map=w.arrows.at(arrow);mapKind=int(map.type);
                for(auto& p:map.coordinateFormulas)coordinateInput.push_back(p.source);
                if(map.formula.valid())realInput=map.formula.source;
                else if(g.realLine()&&map.path.empty())realInput="x";
                else if(map.polynomial.size()==4)realInput=realFormulaText(map.polynomial.data());
            }
        }
        ImGui::BeginDisabled(editing!=0);
        ImGui::SetNextItemWidth(-1);
        UiTheme::combo("##mapKind",&mapKind,"Group homomorphism\0Function\0Ring homomorphism (1)\0Module homomorphism\0Formal arrow\0");
        ImGui::EndDisabled();
        Morph type=Morph(mapKind);
        bool fn=type==Morph::Function,formal=type==Morph::Formal;
        bool finite=!g.abstract()&&!dst.abstract();
        bool linear=type==Morph::Module,ring=type==Morph::Ring;
        if(!fn&&!formal&&(g.set()||dst.set()||(ring&&(!g.ring()||!dst.ring()))||
           (linear&&!(g.module()&&dst.module()&&g.scalars==dst.scalars&&bool(g.action)==bool(dst.action)&&g.base==dst.base)
             &&!(g.lattice()&&dst.lattice())))){
            ImGui::TextWrapped("Incompatible structures or scalar rings.");return;
        }
        if(formal&&finite){ImGui::TextWrapped("Choose a function or homomorphism.");return;}
        if(!editing&&fn&&object!=target&&g.set()&&dst.set()&&g.abstract()&&dst.abstract()&&
           g.form==Form::Set&&dst.form==Form::Set&&!(Algebra::coordinateCarrier(g)&&Algebra::coordinateCarrier(dst)&&g.rank!=dst.rank)){
            if(ImGui::Button("+ Inclusion")){finishMap(includeObjects(object,target),popup);return;}
        }
        if(!editing&&fn&&object!=target&&g.form==Form::Interval&&dst.form==Form::Interval&&dst.lo<=g.lo&&g.hi<=dst.hi){
            if(ImGui::Button("+ Inclusion")){finishMap(includeObjects(object,target),popup);return;}
        }
        if(fn&&Algebra::coordinateFormulaEndpoints(g,dst)){
            ImGui::TextUnformatted("Coordinate functions (x1, x2, ...)");
            if(int(coordinateInput.size())!=dst.rank){
                coordinateInput.resize(dst.rank);
                for(int j=0;j<dst.rank;j++)if(coordinateInput[j].empty()){
                    coordinateInput[j]=g.rank==1?(j?"cos(x1)":"sin(x1)"):"x"+std::to_string(j%g.rank+1);
                }
            }
            std::vector<RealMath::Formula> parsed;bool valid=true;
            if(dst.rank>5)ImGui::BeginChild("coordinate-formulas",{0,188},true);
            for(int j=0;j<dst.rank;j++){
                ImGui::PushID(j);ImGui::SetNextItemWidth(-1);
                ImGui::Text("y%d =",j+1);
                ImGui::InputTextWithHint("##coordinate-formula","x1^2 + x2^2",&coordinateInput[j]);
                RealMath::Formula formula(coordinateInput[j],g.rank);
                if(!formula.valid()){valid=false;ImGui::TextWrapped("%s",formula.error.c_str());}
                parsed.push_back(std::move(formula));ImGui::PopID();
            }
            if(dst.rank>5)ImGui::EndChild();
            ImGui::BeginDisabled(!valid);
            if(mapApplyButton(editing)){
                int k=w.byRule(object,target,Morph::Function,{});
                w.arrows.at(k).coordinateFormulas=parsed;commit(k);
            }
            if(!popup&&arrow&&w.arrows.at(arrow).to==target&&!w.arrows.at(arrow).first&&
                w.arrows.at(arrow).type==Morph::Function){
                ImGui::SameLine();
                if(ImGui::Button("Update")){
                    auto fresh=w.arrows.at(arrow);fresh.coordinateFormulas=parsed;fresh.columns.clear();fresh.rules.clear();
                    fresh.formula={};fresh.polynomial.clear();if(fresh.path.empty())fresh.path={arrow};
                    updateMap(arrow,std::move(fresh));
                }
            }
            ImGui::EndDisabled();
            if(!editing&&object==target){ImGui::SameLine();if(ImGui::Button("+ Identity"))finishMap(w.link(object,object,{},true,type),popup);}
            return;
        }
        if(fn&&(g.realLine()||g.base=="N"&&g.rank==1)&&dst.realLine()){
            ImGui::TextUnformatted("f(x)");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputTextWithHint("##formula","sin(x) + x^2",&realInput);
            RealMath::Formula formula(realInput);
            if(!formula.valid())ImGui::TextWrapped("%s",formula.error.c_str());
            else MathNotation::expression("x\\mapsto "+realInput,18);
            ImGui::BeginDisabled(!formula.valid());
            if(mapApplyButton(editing)){
                int k=w.byRule(object,target,type,{});
                w.arrows.at(k).formula=formula;
                commit(k);
            }
            if(!popup&&!editing&&arrow){
                auto& map=w.arrows.at(arrow);
                if(map.to==target&&!map.first&&(map.formula.valid()||!map.polynomial.empty())){
                    ImGui::SameLine();
                    if(ImGui::Button("Update")){
                        auto updated=map;updated.formula=formula;updated.polynomial.clear();updateMap(arrow,std::move(updated));
                    }
                }
            }
            ImGui::EndDisabled();
            if(!editing&&object==target){
                ImGui::SameLine();
                if(ImGui::Button("+ Identity"))finishMap(w.link(object,object,{},true,type),popup);
            }
            return;
        }
        if(g.presentationRank&&type==Morph::Group&&!dst.abstract()){
            if(lastEditor!=mapKind||values.size()!=size_t(g.presentationRank)){
                lastEditor=mapKind;values.assign(g.presentationRank,0);
                if(arrow&&w.arrows.at(arrow).to==target){
                    auto& f=w.arrows.at(arrow);
                    for(int i=0;i<g.presentationRank;i++){
                        if(!f.image.empty()&&!g.abstract())values[i]=f.image.at(g.presentedGenerators[i]);
                        else if(i<int(f.columns.size())&&!f.columns[i].empty())values[i]=f.columns[i][0];
                    }
                }
            }
            ImGui::SeparatorText("Generator images");
            for(int i=0;i<g.presentationRank;i++){
                ImGui::PushID(i);int& x=values[i];x=std::clamp(x,0,dst.size()-1);
                ImGui::SetNextItemWidth(-40);
                if(UiTheme::beginCombo(Str(1,char('a'+i)).c_str(),dst.label(x).c_str())){
                    for(int j=0;j<dst.size();++j)if(ImGui::Selectable(dst.label(j).c_str(),x==j))x=j;
                    ImGui::EndCombo();
                }
                ImGui::PopID();
            }
            bool valid=true;
            for(auto& relation:g.relators){
                int y=GroupConstructions::substitute(dst,values,relation);valid&=!y;
                auto p=ImGui::GetCursorScreenPos();
                auto tex=GroupConstructions::wordLabel(relation)+"\\mapsto "+dst.label(y);
                float width=MathNotation::label(nullptr,{},18,ink,tex);
                MathNotation::label(ImGui::GetWindowDrawList(),{p.x+width*.5f,p.y+10},18,y?IM_COL32(251,119,107,255):mint,tex);
                ImGui::Dummy({width,22});
            }
            if(!valid)ImGui::TextWrapped("A relation has a nonidentity image.");
            ImGui::BeginDisabled(!valid);
            if(mapApplyButton(editing)){
                if(g.abstract()){
                    std::vector<Map> data;for(int x:values)data.push_back({x});
                    commit(w.byRule(object,target,type,std::move(data)));
                }else commit(w.link(object,target,Algebra::extend(g,dst,g.presentedGenerators,values),false,type));
            }
            ImGui::EndDisabled();return;
        }
        if((linear||type==Morph::Group)&&Algebra::basisEndpoints(g,dst)){
            basisEditor(g,dst,type,editing,commit);return;
        }
        bool finiteSource=!g.abstract();
        bool matrix=linear&&g.strips()&&dst.strips()&&g.rank>0&&dst.rank>0&&
            g.base==dst.base&&(g.base=="Q"||g.base=="R"||g.base=="C");
        Map gen=finiteSource?Algebra::generators(g):Map{};
        bool definedByRule=formal||(!finite&&!matrix&&(
            (fn&&g.abstract())||g.rank<0||dst.rank<0||
            (g.abstract()&&!g.lattice()&&!g.freeWord)||
            (dst.abstract()&&!dst.lattice()&&!dst.freeWord)||
            (ring&&(g.rank!=1||dst.rank>1))));
        bool basisRule=definedByRule&&!formal&&!fn&&!ring&&g.rank>0&&(g.lattice()||g.freeWord||linear);
        int rows=definedByRule?(fn&&finiteSource?g.size():basisRule?g.rank:1):finiteSource?(fn?g.size():int(gen.size())):g.rank;
        int dim=std::max(1,dst.rank);
        if(lastEditor!=mapKind){
            lastEditor=mapKind;
            values.assign(g.size(),0);
            columns.assign(rows,Map(dim,0));rules.assign(rows,"");
            if(finite&&!fn){
                maps=Algebra::hom(g,dst,g.size()>36?512:4096);
                std::erase_if(maps,[&](auto& f){return !Algebra::validMap(g,dst,f,type);});
                if(!maps.empty())values=maps.front();
            }
            if(arrow&&w.arrows.at(arrow).to==target&&w.arrows.at(arrow).type==type){
                auto& f=w.arrows.at(arrow);
                if(f.path.empty()&&g.abstract()&&!definedByRule&&object==target){
                    for(int j=0;j<rows;j++){
                        if(g.freeWord)rules[j]=Str(1,char('a'+j));
                        else if(j<dim)columns[j][j]=g.integerStep;
                    }
                }
                if(!f.image.empty())values=f.image;
                if(!dst.freeWord&&int(f.columns.size())==rows&&std::all_of(f.columns.begin(),f.columns.end(),[&](auto& col){return int(col.size())==dim;}))columns=f.columns;
                if(int(f.rules.size())==rows)rules=f.rules;
            }
            if(finite)for(int j=0;j<rows;j++)columns[j][0]=values[fn?j:gen[j]];
            if(ring&&rows&&!definedByRule&&(g.abstract()||(!gen.empty()&&gen[0]==g.ringOne())))columns[0][0]=dst.abstract()?1:dst.ringOne();
        }
        bool valid=true;
        if(definedByRule)ImGui::TextDisabled("LaTeX rule (unchecked)");
        else if(fn)ImGui::TextUnformatted("Values");
        else ImGui::TextUnformatted("Generator images");
        if(rows>4)ImGui::BeginChild("inputs",{0,178},true);
        for(int i=0;i<rows;i++){
            ImGui::PushID(i);
            Str source=definedByRule&&!basisRule&&!(fn&&finiteSource)?(linear&&g.rank<0?"e_i":"x"):finiteSource?g.label(fn?i:gen[i]):
                g.freeWord?Str(1,char('a'+i)):g.rank==1?std::to_string(g.integerStep):"e_{"+std::to_string(i+1)+"}";
            auto p=ImGui::GetCursorScreenPos();
            MathNotation::label(ImGui::GetWindowDrawList(),{p.x+33,p.y+10},16,ink,source+"\\mapsto");
            ImGui::Dummy({68,20});ImGui::SameLine();
            ImGui::SetNextItemWidth(-1);
            if(definedByRule||dst.freeWord){
                ImGui::InputTextWithHint("##rule",definedByRule?"LaTeX":"a, b, A, B ...",&rules[i]);
                if(definedByRule)valid&=!rules[i].empty();
                else{
                    auto word=Algebra::word(rules[i],dst.rank);
                    if(word)columns[i]=*word;else valid=false;
                }
            }else if(!dst.abstract()){
                auto& value=columns[i][0];
                if(UiTheme::beginCombo("##value",dst.label(value).c_str())){
                    for(int j=0;j<dst.size();++j)
                        if(ImGui::Selectable(dst.label(j).c_str(),value==j))value=j;
                    ImGui::EndCombo();
                }
            }else{
                int per=std::clamp(int(ImGui::GetContentRegionAvail().x/51),1,6);
                float width=ImGui::GetContentRegionAvail().x;
                for(int j=0;j<dim;j++){
                    if(j%per)ImGui::SameLine();
                    else if(j)ImGui::SetCursorPosX(p.x-ImGui::GetWindowPos().x+76);
                    ImGui::PushID(j);
                    ImGui::SetNextItemWidth(std::max(32.f,width/std::min(dim,per)-8));
                    ImGui::InputInt("##coord",&columns[i][j],0,0);
                    columns[i][j]=std::clamp(columns[i][j],-10000,10000);
                    ImGui::PopID();
                }
            }
            ImGui::PopID();
        }
        if(rows>4)ImGui::EndChild();
        if(finite){
            Map entries;
            for(auto& col:columns)entries.push_back(col.front());
            values=fn?entries:Algebra::extend(g,dst,gen,entries);
            valid=Algebra::validMap(g,dst,values,type);
            if(!fn){
                ImGui::SetNextItemWidth(-1);
                if(UiTheme::beginCombo("##solutions",("Valid choices ("+std::to_string(maps.size())+")").c_str())){
                    for(auto& f:maps){
                        Str label;
                        for(int j:gen)label+=g.label(j)+" -> "+dst.label(f[j])+"   ";
                        if(ImGui::Selectable(gen.empty()?"0 -> 0":label.c_str(),values==f)){
                            for(int j=0;j<rows;j++)columns[j][0]=f[gen[j]];
                            values=f;valid=true;
                        }
                    }
                    ImGui::EndCombo();
                }
                if(valid&&ImGui::TreeNode("All values")){
                    for(int i=0;i<g.size();i++)MathNotation::expression(g.label(i)+"\\mapsto "+dst.label(values[i]),16);
                    ImGui::TreePop();
                }
            }
        }else if(!definedByRule){
            if(dst.freeWord&&!g.freeWord&&!finiteSource){
                for(auto& a:columns)for(auto& b:columns){
                    auto join=[](Map u,const Map& v){for(int x:v)if(!u.empty()&&u.back()==-x)u.pop_back();else u.push_back(x);return u;};
                    valid&=join(a,b)==join(b,a);
                }
            }
            if(finiteSource&&!fn){
                for(auto& col:columns)for(int x:col)if(x)valid=false;
                if(ring)valid=false;
            }
            if(!g.freeWord&&!dst.abstract())for(auto& a:columns)for(auto& b:columns)
                if(dst.mul(a[0],b[0])!=dst.mul(b[0],a[0]))valid=false;
            if(ring&&!finiteSource&&columns[0][0]!=(dst.abstract()?1:dst.ringOne()))valid=false;
            if(g.integerStep==0)for(auto& col:columns)for(int x:col)if(x)valid=false;
            if(dst.integerStep!=1)for(auto& col:columns)for(int x:col)
                if(dst.integerStep?x%dst.integerStep:x)valid=false;
        }
        if(!valid&&!definedByRule)ImGui::TextWrapped("Generator images violate a relation or the target domain.");
        ImGui::BeginDisabled(!valid);
        if(mapApplyButton(editing)){
            int k;
            if(finite)k=w.link(object,target,values,false,type);
            else{
                auto data=columns;
                if(definedByRule)data.clear();
                else if(finiteSource&&!fn)data.assign(g.size(),dst.freeWord?Map{}:Map(dim,0));
                k=w.byRule(object,target,type,data,rules);
            }
            commit(k);
        }
        ImGui::EndDisabled();
        if(!editing&&object==target){
            ImGui::SameLine();
            if(ImGui::Button("+ Identity"))finishMap(w.link(object,object,{},true),popup);
        }
    }
    static Str realFormulaText(const float* terms){
        Str p;
        for(int i=3;i>=0;i--)if(terms[i]){
            if(terms[i]>0&&!p.empty())p+="+";
            if(!i||std::abs(terms[i])!=1)p+=RibbonVisual::decimal(terms[i]);
            else if(terms[i]<0)p+="-";
            if(i)p+="x";
            if(i>1)p+="^"+std::to_string(i);
        }
        return p.empty()?"0":p;
    }
    void rulePreview(){
        if(!arrow)return;
        auto& f=w.arrows.at(arrow);
        if(!f.image.empty())return;
        auto& g=w.objects.at(f.from);auto& h=w.objects.at(f.to);
        if(f.formula.valid())MathNotation::expression(edge(arrow)+"(x)="+f.formula.source,18);
        if(!f.coordinateFormulas.empty()){
            for(size_t j=0;j<f.coordinateFormulas.size();j++)MathNotation::expression(
                "y_{"+std::to_string(j+1)+"}="+f.coordinateFormulas[j].source,17);
            return;
        }
        if(f.polynomial.size()==4)MathNotation::expression(edge(arrow)+"(x)="+realFormulaText(f.polynomial.data()),18);
        if(auto pair=latticeEnds(arrow)){
            MathNotation::expression("\\ker "+edge(arrow)+"="+pair->first,16);
            MathNotation::expression("\\coker "+edge(arrow)+"="+pair->second,16);
        }
        if(Algebra::basisEndpoints(g,h)&&(!f.basisRule.empty()||f.first||f.path.empty())){
            if(target==f.to&&mapKind==int(f.type)&&!f.basisRule.empty())return;
            ImGui::PushID("selected-map");
            basisPreview(g,h,[&](const Map& x){return w.evaluate(arrow,x);});
            ImGui::PopID();
            return;
        }
        if(f.columns.empty()&&!f.first&&!f.path.empty()){
            for(size_t i=0;i<f.rules.size();i++)if(!f.rules[i].empty())
                MathNotation::expression((f.rules.size()==1?Str("x"):g.abstract()?"e_{"+std::to_string(i+1)+"}":g.label(int(i)))+"\\mapsto "+f.rules[i],17);
            return;
        }
        Map x;
        if(g.presentationRank&&g.abstract()&&!f.columns.empty()){
            ImGui::InputTextWithHint("##presented-word","Word",&inputWord);
            try{
                auto word=GroupConstructions::parseWord(inputWord,g.presentationRank);
                if(auto value=w.evaluate(arrow,word))MathNotation::expression(GroupConstructions::wordLabel(word)+"\\mapsto "+Algebra::element(h,*value));
            }catch(const std::exception& e){ImGui::TextWrapped("%s",e.what());}
            return;
        }
        if(g.freeWord){
            auto a=Algebra::word(inputWord,g.rank);if(!a)return;x=*a;
        }else if(g.lattice()&&g.rank>0){
            argument.resize(g.rank);
            for(int i=0;i<g.rank;i++){
                ImGui::PushID(i);ImGui::InputInt(("x"+std::to_string(i+1)).c_str(),&argument[i]);
                x.push_back(std::clamp(argument[i],-100000,100000)*g.integerStep);ImGui::PopID();
            }
        }else if(!g.abstract()&&!g.emptySet){
            ImGui::SliderInt("Index",&g.a,0,g.size()-1,"%d",ImGuiSliderFlags_AlwaysClamp);x={g.a};
        }else return;
        auto result=w.evaluate(arrow,x);
        if(result)MathNotation::expression(Algebra::element(g,x)+"\\mapsto "+Algebra::element(h,*result));
    }
    void setFormula(const Str& op,int id,const Group& group,const Map& values){
        MathNotation::expression(op+" "+edge(id)+"="+subset(group,values),16);
    }
    void inspect() {
        if(!arrow || w.arrows.at(arrow).image.empty() || w.arrows.at(arrow).type==Morph::Function) return;
        auto& f=w.arrows.at(arrow);
        auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
        auto ker=Algebra::kernel(f),im=Algebra::image(f),normal=Algebra::normalClosure(b,im);
        ImGui::SeparatorText("Inspect selected map");
        if(f.type==Morph::Ring)ImGui::TextWrapped("Exactness and quotients use the additive groups.");
        ImGui::TextUnformatted(title(arrow).c_str());
        ImGui::Text("%s   %s",ker.size()==1?"injective":"not injective",int(im.size())==b.size()?"surjective":"not onto");
        setFormula("\\ker",arrow,a,ker);
        setFormula("\\im",arrow,b,im);
        MathNotation::expression("\\coker "+edge(arrow)+"="+groupFormula(Algebra::quotient(b,normal).group),16);
        if(im!=normal) ImGui::TextWrapped("The image is not normal. The quotient uses its normal closure.");
        int add=0;
        if(ImGui::Button("+ ker")) {add=w.inclusion(arrow,true);derived[w.arrows.at(add).from]={arrow,true};}
        ImGui::SameLine();if(ImGui::Button("+ im")) add=w.inclusion(arrow,false);
        ImGui::SameLine();if(ImGui::Button("+ coker")) {add=w.cokernel(arrow);derived[w.arrows.at(add).to]={arrow,false};}
        if(add)selectArrow(add);
        if(ImGui::Button("Build short exact sequence",{-1,0})) {
            chain=w.shortExact(arrow);
            arrangeChain();
        }

        if(ImGui::Button("Start chain here")) {chain={arrow};arrangeChain();}
    }
    Str categoricalMessage;
    int presentationRank=2,presentationSource=0;
    Str relations="a^3, b^2, baba";
    int presentGroup(int source,int rank,const std::vector<Map>& relators,Point position){
        int k=MathConstruction::presentGroup(*this,source,rank,relators,position.x,position.y);
        selectNode(k);return k;
    }
    void presentationEditor(View& v){
        int source=presentationSource;
        if(source&&!w.objects.contains(source))return;
        if(!source){
            ImGui::SliderInt("Generators",&presentationRank,1,26);
            if(ImGui::SmallButton("Cyclic")){presentationRank=1;relations="a^6";}
            ImGui::SameLine();if(ImGui::SmallButton("Dihedral")){presentationRank=2;relations="a^3, b^2, baba";}
            ImGui::SameLine();if(ImGui::SmallButton("Abelian")){presentationRank=2;relations="ab=ba";}
        }
        int n=source?w.objects.at(source).rank:presentationRank;
        ImGui::TextUnformatted("Relations");ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##relators","a^3, b^2, bab=a^-1",&relations);
        try{
            auto relators=GroupConstructions::parseRelations(relations,n);
            MathNotation::expression(GroupConstructions::presentationLabel(n,relators),17);
            if(ImGui::Button("+ Create quotient",{-1,0})){
                Point p=v.insertion;
                if(source){auto& a=w.objects.at(source);p={a.x,a.y+(a.y<.5f?.32f:-.32f)};}
                presentGroup(source,n,relators,p);ImGui::CloseCurrentPopup();
            }
        }catch(const std::exception& e){ImGui::TextWrapped("%s",e.what());}
    }
    int constructSelected(int kind){
        Map factors(nodes.begin(),nodes.end());std::vector<Str> labels;
        for(int i:factors)labels.push_back(notation(i));
        auto r=MathConstruction::construct(*this,factors,kind,std::move(labels));
        selectNode(r.object);return r.object;
    }
    static Str familyName(int kind,Morph type,const Str& source,const Str& dest){
        static const char* names[]={"","Hom","End","Aut","Inn","Out"};
        Str op="\\mathrm{"+Str(names[kind])+"}";
        if(kind<=GroupConstructions::Aut)op+="_{\\mathrm{"+Str(typeName(type))+"}}";
        return op+"("+source+(kind==GroupConstructions::Hom?","+dest:"")+")";
    }
    int createFamily(int a,int b,Morph cat,int kind){
        int k=MathConstruction::createFamily(*this,a,b,cat,kind,familyName(kind,cat,notation(a),notation(b)));
        selectNode(k);return k;
    }
    void familyMenu(){
        using namespace GroupConstructions;
        if(nodes.empty()||nodes.size()>2||!edges.empty()||!ImGui::BeginMenu("Create Hom object"))return;
        ImGui::Dummy({238,1});
        int a=*nodes.begin(),b=*nodes.rbegin();
        for(int pass=0;pass<(a==b?1:2);++pass,std::swap(a,b)){
            auto& g=w.objects.at(a);auto& h=w.objects.at(b);
            bool category=g.form==Form::Category||h.form==Form::Category;
            std::vector<Morph> types;
            if(category)types.push_back(Morph::Formal);
            else{
                if(g.module()&&Categorical::sameScalars(g,h))types.push_back(Morph::Module);
                if(g.ring()&&h.ring())types.push_back(Morph::Ring);
                if(!g.set()&&!h.set())types.push_back(Morph::Group);
                types.push_back(Morph::Function);
            }
            ImGui::PushID(pass);
            for(auto type:types){
                ImGui::PushID(int(type));
                for(int kind=Hom;kind<=(a!=b?Hom:type==Morph::Group?Out:Aut);++kind){
                    ImGui::PushID(kind);
                    Str label=familyName(kind,type,notation(a),notation(b));
                    bool hit=mathRow("##family",label,"",false);
                    ImGui::PopID();
                    if(hit){
                        try{createFamily(a,b,type,kind);categoricalMessage.clear();}
                        catch(const std::exception& e){categoricalMessage=e.what();}
                        ImGui::CloseCurrentPopup();break;
                    }
                }
                ImGui::PopID();
            }
            ImGui::PopID();
        }
        ImGui::EndMenu();
    }
    void familyElements(const Group& g){
        if(!g.homKind||g.homKind==GroupConstructions::Out||!w.objects.contains(g.homSource)||!w.objects.contains(g.homTarget))return;
        if(g.abstract()){ImGui::TextDisabled("Symbolic family");return;}
        if(!ImGui::BeginMenu("Create arrow from member",!g.emptySet))return;
        ImGui::Dummy({280,1});
        auto members=GroupConstructions::family(w,g.homSource,g.homTarget,Morph(g.homCategory),g.homKind,g.tex);
        auto& src=w.objects.at(g.homSource);auto& dst=w.objects.at(g.homTarget);
        auto gen=Algebra::generators(src);
        if(src.freeWord){gen.resize(src.rank);std::iota(gen.begin(),gen.end(),0);}
        if(g.homCategory==int(Morph::Function)){gen.resize(src.size());std::iota(gen.begin(),gen.end(),0);}
        for(int j=0;j<int(members.maps.size());j++){
            auto& f=members.maps[j];Str pairs;
            for(int i:gen){if(!pairs.empty())pairs+=", ";pairs+=(src.freeWord?Str(1,char(97+i)):src.label(i))+"\\mapsto "+dst.label(f.at(i));}
            if(mathRow("##member"+std::to_string(j),members.object.label(j),pairs,false)){
                int k;
                if(src.freeWord){
                    std::vector<Map> images;for(int x:f)images.push_back({x});
                    k=w.byRule(g.homSource,g.homTarget,Morph::Group,std::move(images));
                }else k=w.link(g.homSource,g.homTarget,f,false,Morph(g.homCategory));
                edgeTex[k]=members.object.label(j);finishMap(k,false);ImGui::CloseCurrentPopup();break;
            }
        }
        ImGui::EndMenu();
    }
    int extendOnBasis(int free,int map){
        auto result=GroupConstructions::extension(w,free,map);if(!result)return 0;
        int k=w.byRule(free,result->to,result->type,std::move(result->columns));
        edgeTex[k]="\\overline{"+edgeName(map)+"}";
        finishMap(k,false);return k;
    }
    void composeMenu(){
        // Accept a free object and a function, or its generator inclusion
        // and that function. Extra objects in a box selection are harmless.
        std::set<int> freeObjects=nodes;
        for(int k:edges)if(w.arrows.at(k).generatorInclusion)freeObjects.insert(w.arrows.at(k).to);
        for(int i:freeObjects)for(int k:edges)if(GroupConstructions::extension(w,i,k)){
            if(ImGui::MenuItem(("Extend "+fid(k)+" from generators##"+std::to_string(i)).c_str())){
                extendOnBasis(i,k);return;
            }
        }
        if(nodes.size()>=2){
            Map ids(nodes.begin(),nodes.end());
            if(auto category=Categorical::common(w,ids)){
                for(int kind:{Categorical::Product,Categorical::Coproduct}){
                    Str label=(kind==Categorical::Product?Str("Create product ("):Str("Create coproduct ("))+
                        Categorical::categoryName(*category)+")";
                    if(ImGui::MenuItem(label.c_str())){
                        try{constructSelected(kind);categoricalMessage.clear();}catch(const std::exception& e){categoricalMessage=e.what();}
                        return;
                    }
                }
            }
        }
        if(edges.size()==2){
            Map ids(edges.begin(),edges.end());
            for(auto& pattern:FiniteDiagram::patterns(w,ids)){
                if(ImGui::MenuItem(pattern.label.c_str())){
                    try{
                        auto a=w.arrows.at(ids[0]),b=w.arrows.at(ids[1]);Str title=pattern.tex;
                        if(pattern.label=="Create equalizer"||pattern.label=="Create coequalizer")title=(pattern.colimit?Str("\\mathrm{Coeq}("):Str("\\mathrm{Eq}("))+edgeName(ids[0])+","+edgeName(ids[1])+")";
                        else if(pattern.colimit)title=notation(a.to)+"\\sqcup_{"+notation(a.from)+"}"+notation(b.to);
                        else title=notation(a.from)+"\\times_{"+notation(a.to)+"}"+notation(b.from);
                        auto r=FiniteDiagram::build(w,pattern.diagram,pattern.colimit,{}, {},title);
                        for(size_t j=0;j<r.arrows.size();j++)edgeTex[r.arrows[j]]=(pattern.colimit?Str("i_{"):Str("p_{"))+std::to_string(j+1)+"}";
                        if(pattern.label=="Create equalizer"){w.arrows.at(r.arrows.front()).relation=Relation::Inclusion;properties[r.arrows.front()]=Mono;}
                        if(pattern.label=="Create coequalizer"){w.arrows.at(r.arrows.back()).relation=Relation::Projection;properties[r.arrows.back()]=Epi;}
                        selectNode(r.object);categoricalMessage.clear();
                    }catch(const std::exception& e){categoricalMessage=e.what();}
                    return;
                }
            }
        }
        if(!edges.empty()){
            Map ids(edges.begin(),edges.end());int index=0;
            for(auto& m:FiniteDiagram::mediations(w,ids)){
                Str label=Str("Create unique morphism (")+(m.kind==FiniteDiagram::LimitMediator?"limit":"colimit")+", "+(m.exact?"checked":"symbolic")+") ["+std::to_string(m.object)+"]##lim"+std::to_string(index++);
                if(ImGui::MenuItem(label.c_str())){int key=FiniteDiagram::addMediator(w,m);edgeTex[key]="u";finishMap(key,false);return;}
            }
        }
        if(nodes.size()==2&&edges.empty()){
            for(int p:nodes)if(w.objects.at(p).constructionFactors.empty()&&
                (w.objects.at(p).constructionKind==FiniteDiagram::Limit||w.objects.at(p).constructionKind==FiniteDiagram::Colimit)){
                int x=*nodes.begin()==p?*nodes.rbegin():*nodes.begin();
                if(auto m=FiniteDiagram::universal(w,p,{},x)){
                    Str label="Create unique morphism ("+Str(m->kind==FiniteDiagram::LimitMediator?"terminal":"initial")+")";
                    if(ImGui::MenuItem(label.c_str())){int key=FiniteDiagram::addMediator(w,*m);edgeTex[key]="u";finishMap(key,false);return;}
                }
            }
        }
        if(edges.size()>=2){
            Map ids(edges.begin(),edges.end());int index=0;
            for(auto& m:Categorical::mediations(w,ids)){
                Str label=Str("Create unique morphism (")+(m.kind==Categorical::Product?"product":m.kind==Categorical::Coproduct?"coproduct":m.kind==Categorical::QuotientFactor?"quotient factor":"inclusion factor")+
                    ", "+(m.exact()?"checked":"symbolic")+") ["+std::to_string(m.object)+"]##u"+std::to_string(index++);
                if(ImGui::MenuItem(label.c_str())){
                    int key=Categorical::addMediator(w,m);
                    if(!edgeTex.contains(key)||edgeTex[key].empty())edgeTex[key]="u";
                    finishMap(key,false);return;
                }
            }
        }
        familyMenu();
        if(!categoricalMessage.empty())ImGui::TextWrapped("%s",categoricalMessage.c_str());
        if(edges.size()!=2)return;
        int i=*edges.begin(),j=*edges.rbegin();
        if(firstPick==j)std::swap(i,j);
        if(!w.arrows.contains(i)||!w.arrows.contains(j))return;
        for(int pass=0;pass<2;pass++,std::swap(i,j)){
            if(w.arrows.at(i).to!=w.arrows.at(j).from)continue;
            if(ImGui::MenuItem(("Compose "+fid(j)+" o "+fid(i)).c_str())){
                int k=w.combine(i,j);
                edgeTex[k]=edgeName(j)+"\\circ "+edgeName(i);
                finishMap(k,false);return;
            }
        }
    }
    void pickEdge(int i,bool context=false){
        auto& io=ImGui::GetIO();
        if(context&&edges.contains(i)){selectArrow(i);return;}
        bool add=!io.KeyAlt&&(io.KeyCtrl||io.KeyShift);
        if(!add){nodes.clear();edges.clear();}
        if(add&&io.KeyCtrl&&edges.contains(i)&&!context){
            edges.erase(i);
            if(!edges.empty())selectArrow(*edges.begin());
            else arrow=0;
        }
        else{
            if(edges.empty())firstPick=i;
            edges.insert(i);
            selectArrow(i);
        }
    }
    Str rawSymbol(int i)const{return labels().rawSymbol(i);}
    Str closureDisplay(int i,const Str& label)const{return labels().closureDisplay(i,label);}
    Str symbol(int i)const{return labels().symbol(i);}
    bool mathRow(const Str& key,const Str& left,const Str& right,bool selected){
        auto p=ImGui::GetCursorScreenPos();
        float width=ImGui::GetContentRegionAvail().x;
        auto dl=ImGui::GetWindowDrawList();
        constexpr float nominal=18.f,pad=9.f,pitch=22.f;
        float available=std::max(1.f,width-2*pad);
        float a=MathNotation::label(nullptr,{},nominal,ink,left),b=MathNotation::label(nullptr,{},nominal,muted,right);
        bool split=a+b+12>available;
        auto lhs=split?MathNotation::wrapLabel(left,nominal,available):std::vector<Str>{left};
        auto rhs=split?MathNotation::wrapLabel(right,nominal,available):std::vector<Str>{right};
        bool pressed=UiTheme::navRow(key.c_str(),selected,{0,4.f+pitch*float(split?lhs.size()+rhs.size():1)});
        auto write=[&](const Str& tex,float y,bool alignRight,Color color){
            float w=MathNotation::label(nullptr,{},nominal,color,tex);
            float scale=std::min(1.f,available/std::max(w,1.f));
            float x=alignRight?p.x+width-pad-w*scale/2:p.x+pad+w*scale/2;
            MathNotation::label(dl,{x,y},nominal*scale,color,tex);
        };
        // Both columns use standard math size. For an unusually long Hom-set
        // use additional right-aligned lines rather than tiny annotation text.
        float y=p.y+13.f;
        for(const auto& line:lhs){write(line,y,false,ImGui::GetColorU32(ImGuiCol_Text));y+=pitch;}
        if(!split)y=p.y+13.f;
        auto secondary=UiTheme::current().muted;
        if(selected||ImGui::IsItemHovered())secondary=UiTheme::light()?UiTheme::rgb(79,92,86):UiTheme::rgb(160,172,171);
        auto annotation=UiTheme::u32(secondary);
        for(const auto& line:rhs){write(line,y,true,annotation);y+=pitch;}
        return pressed;
    }
    void eraseSelection(){
        if(nodes.empty()&&edges.empty())return;
        for(auto [basis,owner]:ownedBasis)if(nodes.contains(owner))nodes.insert(basis);
        for(int i:edges)w.remove(0,i);
        for(int i:nodes)w.remove(i,0);
        edges.clear();nodes.clear();cachedPair={};
        std::erase_if(ownedBasis,[&](auto& p){return !w.objects.contains(p.first)||!w.objects.contains(p.second);});
        std::erase_if(auxiliary,[&](auto& p){return !w.arrows.contains(p.second);});
        if(std::any_of(chain.begin(),chain.end(),[&](int i){return !w.arrows.contains(i);}))chain.clear();
        if(w.objects.empty()){object=arrow=target=0;return;}
        select(w.objects.contains(object)?object:w.objects.begin()->first);
    }
    void tree() {
        UiTheme::section("CONSTRUCTION");

        int removeObject=0, removeArrow=0;
        std::map<int,Map> occurrences;
        std::map<std::tuple<int,int,Str,Str,int,int>,int> first;
        for(auto& [i,g]:w.objects)if(!hidden(i)){
            int key=i;
            bool named=names.contains(i)&&!names.at(i).empty();
            if(!named&&!derived.contains(i)&&!historicalEnds.contains(i)&&!g.constructionKind&&!g.homKind&&!g.freeBasis&&
                (!g.abstract()||g.rank||g.alias.starts_with("Polynomial"))){
                auto signature=std::make_tuple(g.parent,int(g.structure),definition(i),g.base,g.scalars,g.action);
                key=first.emplace(signature,i).first->second;
            }
            occurrences[key].push_back(i);
        }
        // Negative parent IDs refer to arrows. Keep mathematical subgroup
        // membership separate from the construction tree's ownership.
        std::set<int> visited;
        auto branch=[&](auto&& self,int parent)->void{
        for(auto& [i,g]:w.objects){
            if(!occurrences.contains(i))continue;
            int owner=g.parent;
            if(derived.contains(i)&&w.arrows.contains(derived.at(i).first))owner=-derived.at(i).first;
            else if(auxiliary.contains(i)&&w.arrows.contains(auxiliary.at(i)))owner=-auxiliary.at(i);
            if(owner!=parent||!visited.insert(i).second)continue;
            auto& copies=occurrences.at(i);
            ImGui::PushID(i);
            Str term=notation(i);
            auto assignment=definition(i);
            if(names.contains(i)&&!names.at(i).empty()&&!assignment.empty()&&assignment!=term)term+="="+assignment;
            Str type=g.form==Form::Category?"Obj":g.set()?"Set":g.ring()?"Ring":g.module()?"Mod":g.abstract()&&!g.rank&&(g.form==Form::Auto||g.form==Form::Category)&&!derived.contains(i)?"Obj":"Grp";
            if(mathRow("##object",term,"\\in\\,\\mathrm{"+type+"}",std::any_of(copies.begin(),copies.end(),[&](int k){return nodes.contains(k); }))){
                selectNode(i);
                nodes.insert(copies.begin(),copies.end());
            }
            if(ImGui::BeginPopupContextItem()){
                ImGui::InputTextWithHint("##rename","Name (LaTeX)",&names[i]);
                ImGui::Checkbox("Show full definition",&g.fullDefinition);
                if(ImGui::MenuItem("Remove"))removeObject=i;
                ImGui::EndPopup();
            }
            ImGui::Indent(14);
            for(auto& [j,f]:w.arrows)if(std::find(copies.begin(),copies.end(),f.from)!=copies.end()&&!hidden(f.to)){
                Str label=edge(j);
                auto ref=[&](int k){return derived.contains(k)?notation(k):symbol(k);};
                Str kind="\\in\\,\\mathrm{Hom}_{"+Str(typeName(f.type))+"}("+ref(i)+","+ref(f.to)+")";
                if(mathRow("##arrow"+fid(j),label,kind,arrow==j||edges.contains(j)))pickEdge(j);
                if(ImGui::BeginPopupContextItem()){
                    ImGui::InputTextWithHint("##rename","Map name (LaTeX)",&edgeTex[j]);
                    if(ImGui::MenuItem("Remove"))removeArrow=j;
                    ImGui::EndPopup();
                }
                if(ends.contains(j)||std::any_of(derived.begin(),derived.end(),[&](auto& child){return child.second.first==j;})){
                    ImGui::Indent(14);self(self,-j);ImGui::Unindent(14);
                }
            }
            for(int item:copies)self(self,item);
            ImGui::Unindent(14);
            ImGui::PopID();
        }
        };branch(branch,0);
        if(removeObject||removeArrow){
            nodes.clear();edges.clear();
            if(removeObject)nodes.insert(removeObject);
            if(removeArrow)edges.insert(removeArrow);
            eraseSelection();
        }
        if(w.objects.empty())return;
        subobjects(w.objects.at(object));
        auto& g = w.objects.at(object);
        if(g.module()&&!g.abstract()){
            int r=g.scalars;
            int& a=scalarChoice;a=std::clamp(a,0,(g.action?r*r:r)-1);
            ImGui::SliderInt("Scalar",&a,0,(g.action?r*r:r)-1);
            if(g.action)ImGui::Text("(%d, %d) via p%d",a%r,a/r,g.action);
            ImGui::Text("Scalar x a = %s",g.label(g.scalar(a,g.a)).c_str());
        }
        if (!g.abstract()&&!g.set()&&ImGui::TreeNode("Calculate")) {
            ImGui::SeparatorText("Operation");
            auto operand = [&](const char* label,int& x) {
                ImGui::SetNextItemWidth(82);
                if (UiTheme::beginCombo(label,g.label(x).c_str())) {
                    for (int i=0;i<g.size();++i)
                        if (ImGui::Selectable(g.label(i).c_str(),i==x)) { x=i; start=ImGui::GetTime(); }
                    ImGui::EndCombo();
                }
            };
            operand("a",g.a); ImGui::SameLine(); operand("b",g.b);
            MathNotation::expression(Str(g.kind==Kind::Dihedral||g.kind==Kind::Tabulated?"ab=":"a+b=")+g.label(g.mul(g.a,g.b))+"    \\mathrm{ord}(a)="+std::to_string(g.order(g.a)),16);
            if(g.ring())ImGui::Text("a * b = %s",g.label(g.ringMul(g.a,g.b)).c_str());
            if (ImGui::Button("Swap")) { std::swap(g.a,g.b); start=ImGui::GetTime(); }
            ImGui::TreePop();
        }
    }

    void requestMorphismEdit(int id){
        if(!w.arrows.contains(id))return;
        finishMap(id,false);
        propertiesPanel.editRequest=id;
    }
    void mathematicalProperties(){
        UiTheme::section("MATHEMATICAL PROPERTIES");
        const int map=w.arrows.contains(arrow)&&
            (edges.contains(arrow)||!nodes.contains(object))?arrow:0;
        const int node=!map&&nodes.contains(object)&&w.objects.contains(object)?object:0;
        int flags=map&&properties.contains(map)?properties.at(map):0;
        Str caption;
        if(map){const auto& f=w.arrows.at(map);caption=edge(map)+": "+notation(f.from)+"\\to "+notation(f.to);}
        else if(node)caption=notation(node);
        if(PropertiesPanel::refresh(propertiesPanel,w,node,map,flags,node&&historicalEnds.contains(node)))
            ImGui::SetScrollY(0);
        PropertiesPanel::heading(propertiesPanel,caption);
        propertiesPanel.editMin=propertiesPanel.editMax=propertiesPanel.applyMin=propertiesPanel.applyMax={};
        if(map){
            const auto& f=w.arrows.at(map);
            ImGui::PushID(map);
            if(!f.first&&f.relation!=Relation::Action){
                if(propertiesPanel.editRequest==map){
                    ImGui::SetNextItemOpen(true,ImGuiCond_Always);
                    ImGui::SetScrollY(0);
                    propertiesPanel.editRequest=0;
                }
                bool edit=ImGui::CollapsingHeader("Edit morphism");
                propertiesPanel.editMin=ImGui::GetItemRectMin();
                propertiesPanel.editMax=ImGui::GetItemRectMax();
                if(edit&&object==f.from&&target==f.to){
                    ImGui::PushID("sidebar-map-editor");
                    links(w.objects.at(object),false,map);
                    ImGui::PopID();
                }
            }else if(f.first&&ImGui::TreeNode("Edit factors")){
                int choice=0;
                for(auto& [key,base]:w.arrows){
                    if(base.first||base.relation==Relation::Action)continue;
                    auto uses=[&](auto&& self,int k)->bool{
                        const auto& part=w.arrows.at(k);
                        return k==key||(part.first&&(self(self,part.first)||self(self,part.second)));
                    };
                    if(uses(uses,map)&&ImGui::Selectable(title(key).c_str()))choice=key;
                }
                ImGui::TreePop();
                if(choice)requestMorphismEdit(choice);
            }
            if(ImGui::TreeNode("Map actions and evaluation")){
                inspect();
                rulePreview();
                ImGui::TreePop();
            }
            ImGui::PopID();
        }
        PropertiesPanel::evidence(propertiesPanel);
    }

    // All drawings use the same local coordinates and hit testing.
    struct Canvas {
        ImDrawList* dl;
        Point center, mouse;
        float width,height,z;
        bool hover;
        Point at(float x,float y) const { return {center.x+x*z,center.y+y*z}; }
        bool hit(float x,float y,float a,float b) const {
            return hover && std::abs(mouse.x-x)<a && std::abs(mouse.y-y)<b;
        }
        void dashedBezier(Point a,Point p,Point q,Point b,Color color,float width=2)const{
            auto prev=at(a.x,a.y); float left=9.f*z;bool dash=true;
            for(int i=1;i<=80;i++){
                float t=i/80.f,u=1-t;
                auto next=at(u*u*u*a.x+3*u*u*t*p.x+3*u*t*t*q.x+t*t*t*b.x,
                    u*u*u*a.y+3*u*u*t*p.y+3*u*t*t*q.y+t*t*t*b.y);
                float dx=next.x-prev.x,dy=next.y-prev.y,length=std::sqrt(dx*dx+dy*dy);
                if(length>0)for(float done=0;done<length;){
                    float amount=std::min(left,length-done);
                    if(dash)dl->AddLine({prev.x+dx*done/length,prev.y+dy*done/length},
                        {prev.x+dx*(done+amount)/length,prev.y+dy*(done+amount)/length},color,width*z);
                    done+=amount;left-=amount;
                    if(left<.001f){dash=!dash;left=(dash?9.f:6.f)*z;}
                    if(amount<=0)break;
                }
                prev=next;
            }
        }
        void text(float x,float y,const Str& s,Color c=ink,float size=14) const {
            auto font=ImGui::GetFont();
            auto dim=font->CalcTextSizeA(size,FLT_MAX,0,s.c_str());
            dl->AddText(font,size*z,at(x-dim.x*.5f,y-dim.y*.5f),c,s.c_str());
        }
        void formula(float x,float y,const Str& tex,Color col=ink,float size=19)const{
            MathNotation::label(dl,at(x,y),size*z,col,tex);
        }
        void box(float x,float y,float a,float b,Color fill,Color edge) const {
            dl->AddRectFilled(at(x-a,y-b),at(x+a,y+b),fill,4*z);
            dl->AddRect(at(x-a,y-b),at(x+a,y+b),edge,4*z,0,1.4f*z);
        }
        void beam(float x,float y,float u,float v,float half,float end,Color color,bool mark=false) const {
            auto flags=dl->Flags;
            dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
            float px=x, py=y;
            for (int i=1;i<=24;++i) {
                float t=i/24.f*end;
                float q=x+(u-x)*t*t*(3-2*t), r=y+(v-y)*t;
                dl->AddQuadFilled(at(px-half,py),at(px+half,py),at(q+half,r),at(q-half,r),color);
                px=q; py=r;
            }
            dl->Flags=flags;
            if(mark)FreeCayley::transfer(at(x,y),at(u,v),half*z,color).draw(dl);
        }
        void tip(float x,float y,float dx,float dy,Color c) const {
            float len=std::max(.01f,std::hypot(dx,dy));
            dx/=len; dy/=len;
            dl->AddTriangleFilled(at(x,y),at(x-9*dx+4*dy,y-9*dy-4*dx),
                at(x-9*dx-4*dy,y-9*dy+4*dx),c);
        }
    };
    static int ribbonRows(const Group& a){return a.freeWord?1:a.rank<0?7:std::max(1,a.rank);}
    static int generatorIndex(const Group& g,const Algebra::Arrow& f,const Map& value){
        if(value.empty()||f.first||f.relation!=Relation::Map)return -1;
        if(!g.abstract()){
            if(f.type==Morph::Function)return value[0];
            auto gen=Algebra::generators(g);
            auto it=std::find(gen.begin(),gen.end(),value[0]);
            return it==gen.end()?-1:int(it-gen.begin());
        }
        if((f.columns.empty()&&!f.path.empty())||g.rank<1||f.type==Morph::Function)return -1;
        if(g.freeWord)return value.size()==1&&value[0]>0?value[0]-1:-1;
        if(!g.integerStep||int(value.size())!=g.rank)return -1;
        for(int i=0;i<g.rank;i++)if(value[i]==g.integerStep&&std::count(value.begin(),value.end(),0)==g.rank-1)return i;
        return -1;
    }
    std::optional<Algebra::Arrow> rebind(int id,int index,const Map& value){
        auto f=w.arrows.at(id);
        auto& g=w.objects.at(f.from);auto& h=w.objects.at(f.to);
        if(f.first||index<0||f.relation!=Relation::Map)return {};
        if(!h.abstract()&&(value.size()!=1||value[0]<0||value[0]>=h.size()))return {};
        if(!g.abstract()&&!h.abstract()){
            if(f.type==Morph::Function){
                if(index>=int(f.image.size()))return {};
                f.image[index]=value[0];
            }else{
                auto gen=Algebra::generators(g);Map entries;
                if(index>=int(gen.size()))return {};
                for(int i:gen)entries.push_back(f.image.at(i));
                entries[index]=value[0];
                f.image=Algebra::extend(g,h,gen,entries);
            }
            if(!Algebra::validMap(g,h,f.image,f.type))return {};
        }else{
            if(f.path.empty()&&g.abstract()&&g.rank>0){
                f.path={id};
                for(int i=0;i<g.rank;i++){
                    if(g.freeWord){f.columns.push_back({i+1});f.rules.push_back(Str(1,char('a'+i)));}
                    else{Map col(g.rank);col[i]=g.integerStep;f.columns.push_back(std::move(col));}
                }
            }
            if(index>=int(f.columns.size())||(!g.abstract()&&f.type!=Morph::Function))return {};
            if(h.abstract()&&!h.freeWord&&int(value.size())!=h.rank)return {};
            if(f.type==Morph::Ring&&value!=Map{h.abstract()?1:1%h.size()})return {};
            f.columns[index]=value;
            if(h.freeWord){
                if(!g.freeWord&&g.abstract())return {};
                f.rules.resize(f.columns.size());f.rules[index].clear();
                for(int x:value)f.rules[index]+=char((x<0?'A':'a')+std::abs(x)-1);
            }
            if(!g.freeWord&&g.abstract()&&!h.abstract())
                for(auto& b:f.columns)if(h.mul(b[0],value[0])!=h.mul(value[0],b[0]))return {};
        }
        return f;
    }
    bool ribbonHit(View& v,int id,const Map& value,float x,float y,int role,int coord=-1){
        v.ribbonClaimed=true;
        if(ElementProbes::pinGesture())return true;
        if(v.binding&&w.arrows.contains(v.binding)){
            auto& f=w.arrows.at(v.binding);
            if(role!=1&&id==f.to&&(ImGui::IsMouseClicked(0)||
               (ImGui::IsMouseReleased(0)&&ImGui::GetIO().MouseDragMaxDistanceSqr[0]>16))){
                auto next=value;
                if(coord>=0&&int(value.size())>1&&coord<int(value.size())&&
                   v.generator<int(f.columns.size())&&f.columns[v.generator].size()==value.size()){
                    next=f.columns[v.generator];next[coord]=value[coord];
                }
                v.pending=rebind(v.binding,v.generator,next);
                if(!v.pending){v.error="Invalid generator image";v.errorUntil=ImGui::GetTime()+2;v.binding=0;}
            }
            return true;
        }
        if(role==2||ImGui::GetIO().KeyCtrl||ImGui::GetIO().KeyShift||!ImGui::IsMouseDoubleClicked(0))return false;
        int choice=0;
        for(auto& [k,f]:w.arrows)if(f.from==id&&!hidden(f.to)){
            int index=generatorIndex(w.objects.at(id),f,value);
            if(index<0)continue;
            choice=k;v.generator=index;
            if(k==arrow)break;
        }
        if(!choice)return false;
        v.error.clear();v.binding=choice;v.wire={x,y};
        if(arrow!=choice)finishMap(choice,false);
        return true;
    }
    void ribbonMouse(Canvas& c,View& v,const RibbonVisual::Hits& hits,int chosen){
        auto& io=ImGui::GetIO();
        bool left=c.hover&&ImGui::IsMouseClicked(0),right=c.hover&&ImGui::IsMouseClicked(1);
        bool add=!io.KeyAlt&&(io.KeyCtrl||io.KeyShift);
        int node=hits.header?hits.header:hits.node;
        int map=hits.label?hits.label:hits.band;
        bool blank=!node&&!map&&!v.ribbonClaimed&&!v.plotCaptured;
        if(!w.objects.contains(v.source)||right||ImGui::IsKeyPressed(ImGuiKey_Escape))v.source=0;
        if(v.boxing){
            Point lo{std::min(v.anchor.x,c.mouse.x),std::min(v.anchor.y,c.mouse.y)};
            Point hi{std::max(v.anchor.x,c.mouse.x),std::max(v.anchor.y,c.mouse.y)};
            bool cross=c.mouse.x<v.anchor.x;
            Color col=cross?mint:blue;
            c.dl->AddRectFilled(c.at(lo.x,lo.y),c.at(hi.x,hi.y),(col&0xffffff)|0x26000000);
            c.dl->AddRect(c.at(lo.x,lo.y),c.at(hi.x,hi.y),col);
            nodes=v.previousNodes;edges=v.previousEdges;
            if(std::hypot(hi.x-lo.x,hi.y-lo.y)>=2)for(auto b:hits.boxes){
                float rx=cross?b.rx:-b.rx,ry=cross?b.ry:-b.ry;
                if(b.x+rx>=lo.x&&b.x-rx<=hi.x&&b.y+ry>=lo.y&&b.y-ry<=hi.y)
                    (b.edge?edges:nodes).insert(b.id);
            }
            if(!ImGui::IsMouseDown(0)){
                v.boxing=false;
                if(!nodes.empty()){object=target=*nodes.begin();arrow=0;cachedPair={};}
                else if(!edges.empty())selectArrow(*edges.begin());
            }
            return;
        }
        if(!left&&!right)return;
        if(ElementProbes::pinGesture()){clearProbesOnBackground(blank);return;}
        if(v.binding||v.pending||(right&&v.plotCaptured))return;
        if(right){
            if(node){
                if(!nodes.contains(node))selectNode(node);
                else{object=target=node;arrow=0;cachedPair={};}
                nodeMenu=node;edgeMenu=0;
            }else if(map){pickEdge(map,true);edgeMenu=map;nodeMenu=0;}
            else if(blank){v.insertion=diagramCursor(v);ImGui::OpenPopup("blankDiagram");return;}
            else return;
            ImGui::OpenPopup("inspectDiagram");return;
        }
        if(v.source){
            if(node){
                selectNode(v.source);target=node;v.editing=v.ribbonDrag=0;
                ImGui::OpenPopup("newMap");
            }
            v.source=0;return;
        }
        if(hits.header||chosen){
            int id=hits.header?hits.header:chosen;
            if(add&&io.KeyCtrl&&nodes.contains(id)){
                v.ribbonDrag=0;nodes.erase(id);
                if(!nodes.empty()){object=target=*nodes.begin();arrow=0;cachedPair={};}
                else if(!edges.empty())selectArrow(*edges.begin());
                else arrow=0;
                return;
            }
            if(!add&&hits.header&&v.whole&&ImGui::IsMouseDoubleClicked(0)){
                selectNode(id);v.source=id;v.pressedNode=v.ribbonDrag=0;return;
            }
            if(!add&&!hits.header&&!v.whole&&arrow&&w.arrows.at(arrow).from==id)return;
            if(!add&&(!hits.header||!nodes.contains(id)))selectNode(id);
            else{nodes.insert(id);object=target=id;arrow=0;cachedPair={};}
            if(!add&&hits.header){v.pressedNode=id;v.pressPosition=io.MousePos;}
        }else if(map&&!node)pickEdge(map);
        else if(blank&&!io.KeyAlt&&!v.rowHover){
            if(!add){nodes.clear();edges.clear();arrow=firstPick=0;cachedPair={};}
            if(v.whole){
                v.boxing=true;v.anchor=c.mouse;v.previousNodes=nodes;v.previousEdges=edges;
            }
        }
    }
    void infiniteRibbons(Canvas& c,View& v){
        auto& io=ImGui::GetIO();
        auto& g=w.objects.at(object);
        auto f=arrow?&w.arrows.at(arrow):nullptr;
        int targetId=f?f->to:0;
        auto& h=f?w.objects.at(targetId):g;
        auto rows=ribbonRows;
        float room=c.height-38-(f?88:0)-34*(rows(g)+(f?rows(h):0));
        float graphSize=std::clamp(room/(g.freeWord&&f&&h.freeWord?2.f:1.f),200.f,455.f);
        float above=g.freeWord?graphSize:0,below=f&&h.freeWord?graphSize:0;
        float gap=88, pitch=std::min(52.f,(c.height-38-above-below-(f?gap:0))/(rows(g)+(f?rows(h):0)));
        pitch=std::max(24.f,pitch);
        float startY=.5f*(above-below-(rows(g)+(f?rows(h):0)-1)*pitch-(f?gap:0));
        float bottomY=startY+pitch*(rows(g)-1), topY=bottomY+gap+pitch;
        float center=55,half=c.width*.5f-80;
        auto upper=v.detailShift(c,object,43-c.width*.5f,(startY+bottomY)*.5f,72);
        auto lowerShift=f?v.detailShift(c,-targetId,43-c.width*.5f,topY+(rows(h)-1)*pitch*.5f,72):Point{};
        startY+=upper.y;bottomY+=upper.y;topY+=lowerShift.y;
        auto fit=[&](float x,float y,const Str& label,Color col,float area,float size=18){
            float width=MathNotation::label(nullptr,{},size,col,label);
            c.formula(x,y,label,col,size*std::min(1.f,area/std::max(width,1.f)));
        };
        bool declared=g.freeWord&&f&&f->type==Morph::Group&&f->columns.empty()&&int(f->rules.size())==g.rank;
        auto& scroll=v.scroll;
        auto fade=[](Color color,float a){
            return (color&0xffffff)|(Color(std::clamp(a,0.f,1.f)*float(color>>24))<<24);
        };
        struct Row {int i;float y,dx,step,opacity,center;};
        auto layout=[&](Group& a,int id,float y,bool lower){
            std::vector<Row> list;
            float center=55+(lower?lowerShift.x:upper.x);
            bool stack=a.rank<0;
            auto& vertical=scroll[{lower?-id:id,-1}];
            float mid=y+pitch*(rows(a)-1)*.5f;
            bool over=c.hit(center,mid,half,pitch*rows(a)*.5f);
            if(stack){
                v.rowHover|=over&&io.KeyCtrl;
                RibbonVisual::scroll(vertical,io.KeyCtrl&&over,over&&io.KeyCtrl);
                vertical.goal=std::max(0.f,vertical.goal);
                vertical.offset=std::max(0.f,vertical.offset);
            }
            float offset=stack?vertical.offset:0;
            int first=int(offset);
            for(int i=first;i<first+rows(a)+(stack?1:0);i++){
                float b=y+(i-offset)*pitch;
                float alpha=stack?std::clamp((4.f-std::abs((b-mid)/pitch))*.62f,0.f,1.f):1;
                if(alpha<=0)continue;
                auto& row=scroll[{lower?-id:id,i}];
                if(a.strips()&&a.integerStep&&!(lower&&declared)){
                    bool hot=c.hit(center,b,half,std::min(17.f,pitch*.43f));
                    v.rowHover|=hot;
                    RibbonVisual::scroll(row,hot,hot&&!(stack&&io.KeyCtrl));
                }
                float step=a.abstract()?std::clamp(half/5.f,34.f,54.f):std::min(52.f,half*2/a.size());
                list.push_back({i,b,row.offset,step,alpha,center});
            }
            return list;
        };
        auto src=layout(g,object,startY,false);
        auto dst=f?layout(h,targetId,topY,true):std::vector<Row>{};
        auto xpos=[&](const Group& a,const Row& r,int k){
            float offset=a.abstract()?r.dx:(a.size()-1)*.5f;
            return r.center+(k-offset)*r.step;
        };
        auto visible=[&](const Group& a,const Row& r,float x){
            return r.opacity*(a.abstract()?std::clamp((half-std::abs(x-r.center))/(1.65f*r.step),0.f,1.f):1.f);
        };
        auto range=[&](const Group& a,const Row& r){
            if(!a.integerStep)return std::pair{0,0};
            int d=int(half/r.step)+1;
            return a.abstract()?std::pair{int(r.dx)-d,int(r.dx)+d}:std::pair{0,a.size()-1};
        };
        std::set<std::pair<int,int>> litFrom,litTo;
        auto under=[&](const Group& a,const Row& row,int k){
            return c.hit(xpos(a,row,k),row.y,row.step*.46f,std::min(16.f,pitch*.42f));
        };
        // A free source contributes one point per generator. The full
        // subgroup is distinguished from the images of individual letters.
        std::vector<std::optional<Map>> letters;
        if(g.freeWord&&f)for(int j=1;j<=g.rank;j++)letters.push_back(w.evaluate(arrow,{j}));
        std::set<int> direct,generated;
        if(g.freeWord&&f&&!h.abstract()&&f->type!=Morph::Function){
            for(auto& col:letters)if(col)direct.insert(col->front());
            if(!direct.empty()){
                Map queue{0};generated.insert(0);
                for(size_t i=0;i<queue.size();i++)for(int x:direct){
                    int y=h.mul(queue[i],x);
                    if(generated.insert(y).second)queue.push_back(y);
                }
            }
        }
        bool wordMap=g.freeWord&&f&&h.freeWord&&f->type==Morph::Group&&
            std::all_of(letters.begin(),letters.end(),[](auto& x){return x.has_value();});
        auto basis=[&](const Group& a,int key,float y,bool lower){
            float dx=lower?lowerShift.x:upper.x;
            float step=std::min(58.f,2*half/a.rank);
            auto x=[&](int i){return center+dx+(i-(a.rank-1)*.5f)*step;};
            std::vector<Point> strip;
            for(int i=0;i<a.rank;++i)strip.push_back({x(i),y+(lower?17:-17)});
            FreeCayley::Preview preview;
            FreeCayley::draw(c,v,a,lower?-key:key,lower?y+26:y-graphSize,lower?y+graphSize:y-26,strip,step*.39f,lower&&wordMap?&letters:nullptr,&preview,{},dx);
            if(preview.hover&&ElementProbes::pinGesture())if(auto value=ElementProbes::discrete(w,key,preview.hover->word))toggleProbe(key,*value);
            for(auto& t:elementTraces)if(auto it=t.nodes.find(key);it!=t.nodes.end())for(auto& h:it->second)if(auto point=preview.locate(h.value.coordinates))ElementProbes::marker(c,point->x,point->y,5+t.pin.slot*.8f,t.pin.slot,h.numerical);
            for(int i=0;i<a.rank;++i){
                auto col=FreeCayley::colors[i%3];
                if(c.hit(x(i),y,step*.46f,16))ribbonHit(v,key,{i+1},x(i),y,lower?2:1);
                if(!lower&&declared){
                    float to=x(i)-dx+lowerShift.x;
                    c.beam(x(i),y+17,to,topY-17,step*.3f,1,fade(mint,.28f),true);
                    c.box(to,topY,step*.46f,16,fade(mint,.15f),mint);
                    fit(to,topY,f->rules[i],ink,step*.88f);
                }
                if(!lower&&f&&i<int(letters.size())&&letters[i]){
                    auto& image=*letters[i];
                    bool zero=h.freeWord?image.empty():std::all_of(image.begin(),image.end(),[](int n){return n==0;});
                    if(zero&&f->type!=Morph::Function)col=gold;
                    if(h.freeWord){
                        float mid=(y+topY)*.5f;
                        c.beam(x(i),y+17,x(i),mid-15,step*.31f,1,fade(col,.34f),true);
                        fit(x(i),mid,Algebra::element(h,image),mint,step*.94f);
                        if(image.size()==1&&image[0]>0){
                            float t=std::min(58.f,2*half/h.rank);
                            c.beam(x(i),mid+15,center+lowerShift.x+(image[0]-(h.rank+1)*.5f)*t,topY-17,std::min(step,t)*.3f,1,fade(mint,.3f),true);
                        }
                    }else for(auto& row:dst)if(row.i<int(image.size())){
                        int k=h.integerStep?image[row.i]/h.integerStep:0;
                        float u=xpos(h,row,k);
                        float opacity=visible(h,row,u);
                        bool hot=c.hit(x(i),y,step*.46f,16)||under(h,row,k);
                        if(hot){litTo.insert({row.i,k});col=gold;}
                        if(opacity>.01f)c.beam(x(i),y+17,u,row.y-16,std::min(step,row.step)*.31f,1,fade(hot||zero?gold:mint,(hot?.8f:.35f)*opacity),true);
                        else if(row.i==0)fit(x(i),y+44,Algebra::element(h,image),mint,step*.94f,15);
                    }
                }
                c.box(x(i),y,step*.46f,16,fade(col,.2f),col);
                c.formula(x(i),y,Str(1,char('a'+i)),ink,18);
                if(c.hit(x(i),y,step*.46f,16)&&ElementProbes::pinGesture())toggleProbe(key,{{i+1},{}});
                ElementProbes::highlight(c,elementTraces,key,{{i+1},{}},x(i),y,15);
            }
        };
        if(g.freeWord)basis(g,object,startY,false);
        if(f&&h.freeWord)basis(h,targetId,topY,true);
        if(f){
            float y=(bottomY+topY)*.5f;
            fit(54-c.width*.5f,y-9,edge(arrow),ink,90);
            c.text(54-c.width*.5f,y+14,typeName(f->type),muted);
            if((g.strips()&&g.rank==1)||!g.abstract()){
                auto& r=src.front();
                auto [lo,hi]=range(g,r);
                for(int k=lo;k<=hi;k++){
                    if(g.base=="N"&&k<0)continue;
                    float x=xpos(g,r,k);
                    auto result=w.evaluate(arrow,{k*g.integerStep});
                    if(!result||h.freeWord||(h.abstract()&&!h.strips()))continue;
                    for(auto& d:dst)if(d.i<int(result->size())){
                        int value=(*result)[d.i];
                        if(h.integerStep>1)value/=h.integerStep;
                        float u=xpos(h,d,value);
                        float opacity=visible(g,r,x)*visible(h,d,u);
                        if(opacity<.02f)continue;
                        auto col=f->type!=Morph::Function&&std::all_of(result->begin(),result->end(),[](int q){return q==0;})?gold:mint;
                        bool hot=under(g,r,k)||under(h,d,value);
                        if(hot){litFrom.insert({r.i,k});litTo.insert({d.i,value});}
                        c.beam(x,r.y+15,u,d.y-15,std::min(r.step,d.step)*.22f,1,fade(hot?gold:col,(hot?.86f:.26f)*opacity),true);
                    }
                }
            }
            if(!declared&&f->columns.empty()&&!f->rules.empty()){
                Str text;
                for(size_t i=0;i<f->rules.size();++i){
                    if(i)text+=" ,  ";
                    text+=(f->rules.size()==1?Str("x"):g.abstract()?"e_{"+std::to_string(i+1)+"}":g.label(int(i)))+"\\mapsto "+f->rules[i];
                }
                fit(center,y,text,ink,half*1.7f);
            }
            else if(!g.freeWord&&(g.rank>1||h.freeWord)&&!f->columns.empty()){
                Str text;
                for(int j=0;j<int(f->columns.size());j++){
                    if(j)text+=" ,  ";
                    text+=(g.freeWord?Str(1,char(97+j)):"e_{"+std::to_string(j+1)+"}")+"\\mapsto "+Algebra::element(h,f->columns[j]);
                }
                fit(center,y,text,ink,half*1.7f);
            }
        }
        auto draw=[&](const Group& a,int id,const std::vector<Row>& list,bool lower){
            float mid=(list.front().y+list.back().y)*.5f;
            float dx=lower?lowerShift.x:upper.x;
            fit(43-c.width*.5f+dx,mid,notation(id),ink,72,21);
            if(a.freeWord||(lower&&declared))return;
            for(auto& r:list){
                if(a.rank!=1&&a.strips())fit(91-c.width*.5f+dx,r.y,basisLabel(a,r.i),fade(muted,r.opacity),38,15);
                if(a.abstract()&&!a.strips()){
                    fit(r.center,r.y,samples.contains(id)?samples[id]:notation(id),mint,half*1.8f);continue;
                }
                auto [lo,hi]=range(a,r);
                for(int k=lo;k<=hi;k++){
                    if(a.base=="N"&&k<0)continue;
                    float x=xpos(a,r,k),opacity=visible(a,r,x);
                    if(opacity<.02f)continue;
                    if(under(a,r,k)&&a.rank>=0){
                        Map input(std::max(a.rank,1),0);input[r.i]=k*a.integerStep;
                        ribbonHit(v,id,input,x,r.y,lower?2:1,r.i);
                    }
                    Color col=tint(id,255);
                    if(g.freeWord&&lower){
                        bool full=direct.contains(k),partial=generated.contains(k);
                        if(a.lattice()&&f->type!=Morph::Function){
                            int d=0;
                            for(auto& col:letters)if(col&&r.i<int(col->size())){
                                int value=(*col)[r.i];
                                full|=value==k*a.integerStep;d=std::gcd(d,value);
                            }
                            partial=d?k*a.integerStep%d==0:k==0;
                        }
                        if(full)col=mint;
                        else if(partial)col=ImGui::ColorConvertFloat4ToU32(ImVec4(
                            ((col&255)+(mint&255))/510.f,(((col>>8)&255)+((mint>>8)&255))/510.f,
                            (((col>>16)&255)+((mint>>16)&255))/510.f,1.f));
                    }else if(a.strips()&&k==0)col=mint;
                    bool hot=(lower?litTo:litFrom).contains({r.i,k})||under(a,r,k);
                    if(hot)col=gold;
                    c.box(x,r.y,r.step*.46f,std::min(16.f,pitch*.42f),fade(col,(hot?.48f:.17f)*opacity),fade(col,.88f*opacity));
                    if(lower&&g.freeWord&&generated.contains(k))
                        c.dl->AddLine(c.at(x-r.step*.3f,r.y+12),c.at(x+r.step*.3f,r.y+12),fade(mint,opacity),2*c.z);
                    auto value=a.abstract()?std::to_string(k*a.integerStep):a.label(k);
                    fit(x,r.y,value,fade(ink,opacity),r.step*.82f,15);
                    if(a.rank>=0){Map element(std::max(a.rank,1),0);element[r.i]=k*a.integerStep;
                        if(under(a,r,k)&&ElementProbes::pinGesture())toggleProbe(id,{element,{}});
                        int layer=0;for(auto& t:elementTraces)if(auto it=t.nodes.find(id);it!=t.nodes.end())for(auto& h:it->second)
                            if(r.i<int(h.value.coordinates.size())&&h.value.coordinates[r.i]==element[r.i]){ElementProbes::marker(c,x,r.y,13,t.pin.slot,h.numerical,layer++);break;}
                    }
                }
            }
        };
        draw(g,object,src,false);if(f)draw(h,targetId,dst,true);
    }
    void graph(Canvas& c,Group& g){
        int n=g.size(),rows=(n+1)/2;
        float rad=std::max(62.f,std::min(c.width-165,c.height)*.5f-45);
        float dot=std::clamp(rad*2.15f/n,8.f,19.f);
        auto at=[&](int i){
            float a=6.2831853f*i/n-1.5707963f;
            return Point{(n==1?0:rad)*cosf(a)-66,(n==1?0:rad)*sinf(a)};
        };
        auto color=[&](int k){return tint(k,255);};
        float left=c.width*.5f-134;
        int hot=-1;
        c.text(left+59,-rows*11.f-19,"Right action",muted);
        for(int k=0;k<n;k++){
            float x=left+68*(k/rows),y=(k%rows-(rows-1)*.5f)*22;
            if(c.hit(x+25,y,32,11))hot=k;
            c.dl->AddLine(c.at(x,y),c.at(x+15,y),color(k),3*c.z);
            c.formula(x+39,y,g.label(k),color(k),14);
        }
        for(int pass=0;pass<2;pass++)for(int k=0;k<n;k++)if((hot==k)==bool(pass)){
            auto col=tint(k,pass?255:hot>=0?45:n>12?144:216);
            for(int i=0;i<n;++i){
                auto a=at(i),b=at(g.mul(i,k));
                float dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy);
                Point p,q;
                if(!k){
                    float t=6.2831853f*i/n-1.5707963f,u=cosf(t),v=sinf(t);
                    p={a.x+38*u-22*v,a.y+38*v+22*u};
                    q={a.x+38*u+22*v,a.y+38*v-22*u};
                }else{
                    float bend=std::min(15.f,len*.19f);
                    p={a.x+dx*.33f+dy*bend/len,a.y+dy*.33f-dx*bend/len};
                    q={b.x-dx*.33f+dy*bend/len,b.y-dy*.33f-dx*bend/len};
                }
                dx=b.x-q.x;dy=b.y-q.y;len=std::hypot(dx,dy);
                c.dl->AddBezierCubic(c.at(a.x,a.y),c.at(p.x,p.y),c.at(q.x,q.y),c.at(b.x,b.y),col,(pass?3.f:1.45f)*c.z,12);
                c.tip(b.x-dx*dot/len,b.y-dy*dot/len,dx,dy,col);
            }
        }
        for(int i=0;i<n;++i){
            auto p=at(i);
            c.dl->AddCircleFilled(c.at(p.x,p.y),dot*c.z,bg);
            c.dl->AddCircle(c.at(p.x,p.y),dot*c.z,muted,0,1.4f*c.z);
            c.formula(p.x,p.y,g.label(i),ink,std::min(14.f,dot*.85f));
            if(c.hit(p.x,p.y,dot,dot)&&ElementProbes::pinGesture())toggleProbe(object,{{i},{}});
            ElementProbes::highlight(c,elementTraces,object,{{i},{}},p.x,p.y,dot+2);
        }
    }
    void table(Canvas& c, Group& g,bool product) {
        float step=std::clamp((std::min(c.width,c.height)-24)/(g.size()+1),23.f,50.f);
        for (int i=-1;i<g.size();++i) for (int j=-1;j<g.size();++j) {
            float x=(j+1-g.size()*.5f)*step, y=(i+1-g.size()*.5f)*step;
            if (i<0 && j<0) { c.text(x,y,"*"); continue; }
            bool head=i<0 || j<0;
            int k=head?std::max(i,j):product?g.ringMul(i,j):g.mul(i,j);
            bool hot=c.hit(x,y,step/2,step/2);
            if (hot && !head) {
                ImGui::SetTooltip("%s * %s = %s",g.label(i).c_str(),g.label(j).c_str(),g.label(k).c_str());
                if (ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture()) { g.a=i; g.b=j; start=ImGui::GetTime(); }
            }
            c.box(x,y,step*.48f,step*.48f,head?bg:tint(k,85),
                hot || (i==g.a && j==g.b)?ink:i==g.a?blue:j==g.b?gold:bg);
            c.formula(x,y,g.label(k),head?mint:ink,step<32?10.f:14.f);
            if(hot&&ElementProbes::pinGesture())toggleProbe(object,{{k},{}});
            int bands=0;for(auto& t:elementTraces)if(auto h=t.find(object,{{k},{}})){
                float a=step*.44f-2*bands++;if(a>2)c.dl->AddRect(c.at(x-a,y-a),c.at(x+a,y+a),ElementProbes::faded(ElementProbes::color(t.pin.slot),h->numerical),2*c.z,0,1.8f*c.z);
            }
        }
    }

    static bool numberGroup(const Group& g){return MathPresentation::Labels::numberGroup(g);}
    Str notation(int i)const{return labels().notation(i);}
    Str definition(int i)const{return labels().definition(i);}
    static Str groupFormula(const Group& g){return MathPresentation::Labels::groupFormula(g);}
    Str edgeName(int i)const{return labels().edgeName(i);}
    Str edge(int i)const{return labels().edge(i);}
    void arrangeChain(){MathConstruction::arrangeChain(*this);}
    std::optional<std::pair<Str,Str>> latticeEnds(int id)const{return labels().latticeEnds(id);}
    int morphism(int id)const{return labels().morphism(id);}
    bool canDeclareMorphismProperty(int id)const{return labels().canDeclareMorphismProperty(id);}
    void nameEnds(int id){
        auto& e=ends.at(id);
        for(int link:{e.kernel,e.cokernel}){
            if(!w.arrows.contains(link))continue;
            bool ker=link==e.kernel;
            auto& a=w.arrows.at(link);
            int k=ker?a.from:a.to;
            derived[k]={id,ker};
            auto& g=w.objects.at(k);
            if(!g.abstract()||!auxiliary.contains(k)||g.form==Form::Category)continue;
            // Keep the symbolic endpoint in sync with the computed object,
            // even when the diagram label is switched to ker(f) or coker(f).
            g.form=g.module()?Form::Module:Form::Group;
            g.rank=0;g.base.clear();g.integerStep=1;
            if(morphism(id)&(ker?Mono:Epi)){g.form=Form::Zero;continue;}
            if(auto pair=latticeEnds(id)){
                auto& type=ker?pair->first:pair->second;
                if(type=="\\mathbb{Z}"){
                    g.base="Z";g.rank=1;
                }else if(type.starts_with("C_{")&&type.find("\\oplus")==Str::npos)g.form=Form::Cyclic;
            }
        }
    }
    void toggleEnds(int id,bool kernel=true,bool cokernel=true){
        if(w.arrows.at(id).type==Morph::Function)return;
        auto& f=w.arrows.at(id);
        auto& e=ends[id];
        bool show=!(kernel&&e.showKernel||cokernel&&e.showCokernel);
        if(kernel)e.showKernel=show;
        if(cokernel)e.showCokernel=show;
        if(!show){selectArrow(id);return;}
        bool symbolic=f.image.empty();
        auto attach=[&](int& link,bool ker){
            if(w.arrows.contains(link))return;
            int base=ker?f.from:f.to;
            if(symbolic){
                int k=w.add({Kind::Abstract,1,1});
                link=ker?w.byRule(k,base,f.type,{}):w.byRule(base,k,f.type,{});
                w.objects.at(k).structure=f.type==Morph::Module?Structure::Module:Structure::Group;
                if(w.objects.at(base).form==Form::Category)w.objects.at(k).form=Form::Category;
            }else link=ker?w.inclusion(id,true):w.cokernel(id);
            int k=ker?w.arrows.at(link).from:w.arrows.at(link).to;
            auto& p=w.objects.at(base);
            auto& g=w.objects.at(k);
            g.x=p.x;g.y=p.y+(p.y<.34f?.32f:p.y>.66f?-.32f:ker?-.3f:.3f);
            if(ker&&w.objects.at(f.to).presentationRank&&p.freeWord&&f.relation==Relation::Projection){
                // The long relator label should not land on the basis inclusion.
                float best=-1;
                for(int j=0;j<16;j++){
                    float angle=6.2831853f*j/16;
                    Point t{p.x+.37f*std::cos(angle),p.y+.34f*std::sin(angle)};
                    if(t.x<.17f||t.x>.83f||t.y<.09f||t.y>.91f)continue;
                    float gap=.45f;
                    for(auto& [i,other]:w.objects)if(i!=k&&i!=base&&!hidden(i))
                        gap=std::min(gap,std::hypot(t.x-other.x,t.y-other.y));
                    for(auto& [i,r]:w.arrows)if(i!=link&&!hidden(r.from)&&!hidden(r.to)){
                        auto& a=w.objects.at(r.from);auto& b=w.objects.at(r.to);
                        float dx=b.x-a.x,dy=b.y-a.y;
                        float u=std::clamp(((t.x-a.x)*dx+(t.y-a.y)*dy)/std::max(1e-6f,dx*dx+dy*dy),0.f,1.f);
                        gap=std::min(gap,std::hypot(t.x-a.x-u*dx,t.y-a.y-u*dy));
                    }
                    if(gap>best){best=gap;g.x=t.x;g.y=t.y;}
                }
            }
            properties[link]=ker?Mono:Epi;
            edgeTex[link]=ker?"\\iota":"\\pi";
            auxiliary[k]=id;
        };
        if(kernel)attach(e.kernel,true);
        if(cokernel)attach(e.cokernel,false);
        nameEnds(id);
    }
    int curry(int id){
        auto& action=w.arrows.at(id);
        if(action.relation!=Relation::Action)return 0;
        if(curried.contains(id)&&w.arrows.contains(curried.at(id)))return curried.at(id);
        auto& domain=w.objects.at(action.from);auto& space=w.objects.at(action.to);
        Group group{Kind::Abstract,1,1},sym=group;
        group.form=sym.form=Form::Group;
        group.tex="G";sym.tex="\\mathrm{Sym}("+notation(action.to)+")";
        Map image;
        if(!domain.abstract()){
            group={Kind::Cyclic,domain.size()/space.size(),1};
            sym=Algebra::permutations(space.size(),false);
            // permutations() uses lexicographic order.
            for(int g=0;g<group.size();g++){
                auto first=action.image.begin()+g*space.size();
                Map p(first,first+space.size());
                int rank=0;
                for(int j=0;j<space.size();j++)
                    rank=rank*(space.size()-j)+int(std::count_if(p.begin()+j,p.end(),[&](int a){return a<p[j];}));
                image.push_back(rank);
            }
            if(!Algebra::validMap(group,sym,image,Morph::Group))return 0;
        }
        int a=w.add(group),b=w.add(sym);
        w.objects.at(a).x=domain.x;w.objects.at(b).x=space.x;
        w.objects.at(a).y=domain.y+(domain.y>.5f?-.39f:.39f);
        w.objects.at(b).y=space.y+(space.y>.5f?-.39f:.39f);
        int k=image.empty()?w.byRule(a,b,Morph::Group,{},{"x\\mapsto gx"}):w.link(a,b,image);
        if(image.empty())w.arrows.at(k).representatives={{"e","1"},{"g","L_g"},{"h","L_h"},{"gh","L_g L_h"}};
        edgeTex[k]="\\rho";
        curried[id]=k;
        return k;
    }
    void diagramMenu(View& v){
        if(v.editPending){
            v.editPending=false;
            if(w.arrows.contains(v.editing)){
                selectArrow(v.editing);
                ImGui::OpenPopup("newMap");
            }
        }
        ImGui::SetNextWindowSizeConstraints({0,0},{FLT_MAX,std::max(100.f,ImGui::GetIO().DisplaySize.y-32)});
        ImGui::SetNextWindowSize({std::min(400.f,ImGui::GetIO().DisplaySize.x-16),0});
        if(ImGui::BeginPopup("newMap")){
            if(w.objects.contains(object)&&w.objects.contains(target))links(w.objects.at(object),true,v.editing);
            ImGui::EndPopup();
        }
        if(ImGui::BeginPopup("blankDiagram")){
            composeMenu();
            ImGui::Checkbox("Computed kernels and cokernels",&computed);
            if(ImGui::MenuItem("Paste",nullptr,false,bool(clipboard)))pasteDiagram(v.insertion);
            if(ImGui::MenuItem("Undo",nullptr,false,!histories[active].undo.empty()))historyStep(false);
            if(ImGui::MenuItem("Redo",nullptr,false,!histories[active].redo.empty()))historyStep(true);
            ImGui::EndPopup();
        }
        ImGui::SetNextWindowSizeConstraints({290,60},{440,460});
        if(!ImGui::BeginPopup("inspectDiagram"))return;
        ImGui::PushItemWidth(210);
        composeMenu();
        if(edgeMenu && w.arrows.contains(edgeMenu)){
            auto& f=w.arrows.at(edgeMenu);
            MathNotation::expression(edge(edgeMenu)+": "+notation(f.from)+"\\to "+notation(f.to),18);
            if(f.universalKind)ImGui::TextDisabled("%s",!f.basisRule.empty()?"Universal property (generator images checked)":f.image.empty()&&!f.emptyMap?"Universal property (symbolic; unchecked)":"Universal property (commuting finite maps checked)");
            if(!f.first&&f.relation!=Relation::Action&&ImGui::MenuItem("Edit morphism")){
                requestMorphismEdit(edgeMenu);
            }
            if(f.first&&ImGui::BeginMenu("Edit factors")){
                for(auto& [key,base]:w.arrows){
                    if(base.first||base.relation==Relation::Action)continue;
                    auto uses=[&](auto&& self,int k)->bool{
                        auto& part=w.arrows.at(k);
                        return k==key||(part.first&&(self(self,part.first)||self(self,part.second)));
                    };
                    if(uses(uses,edgeMenu)&&ImGui::MenuItem(title(key).c_str())){
                        requestMorphismEdit(key);
                    }
                }
                ImGui::EndMenu();
            }
        if(edges.size()==1&&f.type!=Morph::Formal){
            if(ImGui::MenuItem("Create graph of function")){
                try{
                    int k=*edges.begin();auto f=w.arrows.at(k);
                    auto r=FiniteDiagram::graph(w,k,edgeName(k),notation(f.from),notation(f.to));
                    edgeTex[r.first]="p_1";edgeTex[r.second]="p_2";edgeTex[r.inclusion]="\\iota";
                    auto& p=w.objects.at(r.product);for(size_t j=0;j<p.constructionArrows.size();j++)edgeTex[p.constructionArrows[j]]="\\pi_{"+std::to_string(j+1)+"}";
                    properties[r.inclusion]=Mono;selectNode(r.object);categoricalMessage.clear();
                }catch(const std::exception& e){categoricalMessage=e.what();}
                ImGui::PopItemWidth();ImGui::EndPopup();return;
            }
        }
            if(ImGui::InputTextWithHint("##renameEdge","Map name (LaTeX)",&edgeTex[edgeMenu])&&ends.contains(edgeMenu))nameEnds(edgeMenu);
            if(f.relation==Relation::Action&&ImGui::MenuItem("Curry action")){
                if(int k=curry(edgeMenu))finishMap(k,false);
            }
            if(f.relation==Relation::Action&&!f.image.empty()&&ImGui::MenuItem("Edit action via permutations")){
                if(int k=curry(edgeMenu))requestMorphismEdit(k);
            }
            if(auto ends=latticeEnds(edgeMenu)){
                MathNotation::expression("\\ker "+edge(edgeMenu)+"="+ends->first,17);
                MathNotation::expression("\\coker "+edge(edgeMenu)+"="+ends->second,17);
            }
            for(auto& [x,y]:f.representatives)MathNotation::expression(x+"\\mapsto "+y,17);
            if(f.type==Morph::Function){
                if(ImGui::MenuItem("Copy"))copyDiagram();
                if(ImGui::MenuItem("Duplicate"))duplicateDiagram();
                ImGui::TextDisabled("Function / no group kernel");
                if(!f.image.empty())setFormula("\\im",edgeMenu,w.objects.at(f.to),Algebra::image(f));
                ImGui::PopItemWidth();ImGui::EndPopup();return;
            }
            if(!f.image.empty()){
                setFormula("\\ker",edgeMenu,w.objects.at(f.from),Algebra::kernel(f));
                auto& targetGroup=w.objects.at(f.to);
                auto image=Algebra::image(f);
                setFormula("\\im",edgeMenu,targetGroup,image);
                auto q=Algebra::quotient(targetGroup,Algebra::normalClosure(targetGroup,image));
                MathNotation::expression("\\coker "+edge(edgeMenu)+"="+groupFormula(q.group),17);
            }else if(canDeclareMorphismProperty(edgeMenu)){
                int flags=morphism(edgeMenu);
                ImGui::SetNextItemWidth(155);
                int type=flags==Iso?4:flags;
                if(UiTheme::combo("Property",&type,"Unspecified\0Mono\0Epi\0Mono + epi\0Iso\0")){
                    properties[edgeMenu]=type==4?Iso:type;
                    for(auto& [key,e]:ends)if(w.arrows.contains(key))nameEnds(key);
                }
            }
            if(f.type!=Morph::Function){
                const auto state=ends.contains(edgeMenu)?ends.at(edgeMenu):Ends{};
                if(ImGui::MenuItem(state.showKernel?"Hide kernel":"Show kernel"))toggleEnds(edgeMenu,true,false);
                if(ImGui::MenuItem(state.showCokernel?"Hide cokernel":"Show cokernel"))toggleEnds(edgeMenu,false,true);
            }
            if(!f.image.empty()){
                if(ImGui::MenuItem("Build short exact sequence")){
                    chain=w.shortExact(edgeMenu);arrangeChain();
                }
                if(ImGui::MenuItem("Start chain here")){chain={edgeMenu};arrangeChain();}
                if(!chain.empty() && w.arrows.at(chain.back()).to==f.from && ImGui::MenuItem("Append to chain")){
                    chain.push_back(edgeMenu);arrangeChain();
                }
            }
        }else if(nodeMenu && w.objects.contains(nodeMenu)){
            auto& g=w.objects.at(nodeMenu);
            MathNotation::expression(notation(nodeMenu),19);
            if(!definition(nodeMenu).empty()||g.form!=Form::Category)
                ImGui::Checkbox("Show full definition",&g.fullDefinition);
            ImGui::InputTextWithHint("##rename","Name (LaTeX)",&names[nodeMenu]);
            if(!g.abstract())ImGui::Text(g.set()?"Cardinality %d":"Order %d",g.size());
            familyElements(g);
            if(g.freeBasis&&ownedBasis.contains(g.freeBasis)&&w.objects.contains(g.freeBasis)){
                bool show=shownBasis.contains(g.freeBasis);
                if(ImGui::MenuItem(show?"Hide generating set":"Show generating set")){
                    if(show)shownBasis.erase(g.freeBasis);else shownBasis.insert(g.freeBasis);
                }
            }
            if(g.presentationRank){
                if(g.abstract())ImGui::TextWrapped("Order unresolved. Relations are checked in finite targets.");
                for(auto& r:g.relators)MathNotation::expression(GroupConstructions::wordLabel(r)+"=1",16);
            }
            if(g.freeWord&&ImGui::MenuItem("Quotient by relations")){
                presentationSource=nodeMenu;family=21;v.configurePresentation=true;
                relations=g.rank==1?"a^6":"a^3, b^2, baba";
            }
            if(g.form!=Form::Category&&ImGui::MenuItem("Generate free group on this carrier"))generateFree(nodeMenu);
            if(g.symbolicFree)ImGui::TextDisabled("Symbolic reduced words; basis not enumerated.");
            for(auto& [j,f]:w.arrows){
                if(f.to!=nodeMenu && f.from!=nodeMenu)continue;
                if(hidden(f.to)||hidden(f.from))continue;
                if(ImGui::MenuItem(title(j).c_str()))selectArrow(j);
                if(f.image.empty()||f.type==Morph::Function)continue;
                if(f.to==nodeMenu)setFormula("\\im",j,g,Algebra::image(f));
                if(f.from==nodeMenu)setFormula("\\ker",j,g,Algebra::kernel(f));
            }
            if(!g.abstract())for(auto& [i,f]:w.arrows)if(!f.image.empty()&&f.type!=Morph::Function&&f.to==nodeMenu && !hidden(f.from))
                for(auto& [j,h]:w.arrows)if(!h.image.empty()&&h.type!=Morph::Function&&h.from==nodeMenu && !hidden(h.to)){
                    auto test=w.junction(i,j);
                    ImGui::Text("%s / %s   %s",fid(i).c_str(),fid(j).c_str(),
                        test.exact()?"Exact":test.complex()?"Complex only":"Nonzero composite");
                }
        }
        ImGui::Separator();
        if(ImGui::MenuItem("Copy"))copyDiagram();
        if(ImGui::MenuItem("Duplicate"))duplicateDiagram();
        ImGui::PopItemWidth();
        ImGui::EndPopup();
    }
    void chainInspector() {
        if(ImGui::Button("Start over")) chain.clear();
        ImGui::SameLine();
        if(ImGui::Button("Undo last") && !chain.empty()) chain.pop_back();
        ImGui::SameLine();
        ImGui::SetNextItemWidth(145);
        if(UiTheme::beginCombo("##extend","Append map")) {
            bool any=false;
            for(auto& [j,f]:w.arrows) if(f.type!=Morph::Function&&!f.image.empty() && (chain.empty() || w.arrows.at(chain.back()).to==f.from)) {
                if(ImGui::Selectable(title(j).c_str())) {chain.push_back(j);arrangeChain();}
                any=true;
            }
            if(!any) ImGui::TextDisabled("Create an outgoing map first.");
            ImGui::EndCombo();
        }
        if(chain.empty()) {
            ImGui::TextDisabled("Empty chain");
            return;
        }
        auto first=w.arrows.at(chain.front()).from;
        Str code="\\begin{tikzcd}\n"+notation(first);
        for(int j:chain)code+=" \\arrow[r,\""+edge(j)+"\"] & "+notation(w.arrows.at(j).to);
        if(ImGui::SmallButton("Copy tikz-cd")) ImGui::SetClipboardText((code+"\n\\end{tikzcd}").c_str());
        bool exact=chain.size()>1;
        ImGui::BeginChild("checks",{0,0});

        for(int k=1;k<int(chain.size());++k) {
            auto i=chain[k-1],j=chain[k];
            auto& f=w.arrows.at(i); auto& g=w.arrows.at(j);
            auto& middle=w.objects.at(f.to);
            auto test=w.junction(i,j);
            exact&=test.exact();
            ImGui::PushID(k);
            ImGui::SeparatorText(("At "+name(f.to)).c_str());
            ImGui::TextColored(test.exact()?ImVec4{.12f,.64f,.43f,1}:ImVec4{.95f,.41f,.21f,1},
                "%s",test.exact()?"Exact":test.complex()?"Complex, not exact":"Composite is not zero");
            setFormula("\\im",i,middle,test.incoming);
            setFormula("\\ker",j,middle,test.outgoingKernel);
            if(!test.complex()) {
                for(int u:test.incoming) if(g.image[u]) {
                    ImGui::TextWrapped("Witness: %s belongs to the image but maps to %s.",
                        middle.label(u).c_str(),w.objects.at(g.to).label(g.image[u]).c_str());break;
                }
            } else {
                bool normal=true;
                for(int a:test.outgoingKernel) for(int b:test.incoming) {
                    int c=middle.mul(middle.mul(a,b),middle.power(a,middle.order(a)-1));
                    if(!std::binary_search(test.incoming.begin(),test.incoming.end(),c)) normal=false;
                }
                if(normal) {
                    ImGui::Text("Homology order  %d",int(test.outgoingKernel.size()/test.incoming.size()));
                    if(ImGui::SmallButton("+ Homology quotient")) selectArrow(w.homology(i,j));
                }
                else ImGui::TextWrapped("Image not normal in kernel. No group quotient.");
                if(!test.exact()) for(int a:test.outgoingKernel)
                    if(!std::binary_search(test.incoming.begin(),test.incoming.end(),a)) {
                        ImGui::Text("Missing preimage for %s",middle.label(a).c_str());break;
                    }
            }
            if(ImGui::SmallButton("Inspect incoming")) selectArrow(i);
            ImGui::SameLine();if(ImGui::SmallButton("Inspect outgoing")) selectArrow(j);
            ImGui::PopID();
        }
        if(exact) {
            bool shortSeq=chain.size()==4 && w.objects.at(first).size()==1 &&
                w.objects.at(w.arrows.at(chain.back()).to).size()==1;
            ImGui::Separator();ImGui::TextWrapped("%s",shortSeq?"Short exact sequence":"Exact at every interior object");
            if(shortSeq) {
                int id=chain[2];
                if(testedProjection!=id) {
                    section=w.section(id);
                    testedProjection=id;
                }
                if(section.empty()) ImGui::TextWrapped("Non-split: no homomorphic section.");
                else {
                    ImGui::TextWrapped("Split: a section s satisfies %s o s = id.",fid(id).c_str());
                    auto& p=w.arrows.at(id);
                    if(ImGui::SmallButton("+ Add section to diagram")) {
                        int k=w.link(p.to,p.from,section);
                        edgeTex[k]="s";
                        selectArrow(k);
                    }
                }
            }
        }
        ImGui::EndChild();
    }
    static Point snapPoint(Point point,Point base,bool axis,bool standard,float length){
        float dx=point.x-base.x,dy=point.y-base.y;
        if(axis){if(std::abs(dx)>std::abs(dy))dy=0;else dx=0;}
        float len=std::hypot(dx,dy);
        if(standard&&len>.01f){dx*=length/len;dy*=length/len;}
        return {base.x+dx,base.y+dy};
    }
    void diagram(Canvas& c,View& v) {
        auto pos=[&](int i) {
            auto& g=w.objects.at(i);
            return Point{(g.x-.5f)*c.width,(g.y-.5f)*c.height};
        };
        auto& io=ImGui::GetIO();

        bool clicked=c.hover&&ImGui::IsMouseClicked(0),claimed=false;
        if(!ImGui::IsMouseDown(0)){
            if(v.pressedNode&&w.objects.contains(v.pressedNode)&&
               std::hypot(io.MousePos.x-v.pressPosition.x,io.MousePos.y-v.pressPosition.y)<5.f)selectNode(v.pressedNode);
            v.pressedNode=v.dragging=0;
        }
        bool right=c.hover&&ImGui::IsMouseClicked(1),context=false;
        bool adding=!io.KeyAlt&&(io.KeyShift||io.KeyCtrl);
        if(!w.objects.contains(v.source)||ImGui::IsKeyPressed(ImGuiKey_Escape)||right)v.source=0;
        bool building=v.source!=0;
        if(building){
            Point a=pos(v.source);
            c.dl->AddLine(c.at(a.x,a.y),io.MousePos,mint,1.8f);
            c.tip(c.mouse.x,c.mouse.y,c.mouse.x-a.x,c.mouse.y-a.y,mint);
        }
        bool resize=c.hover&&io.KeyAlt&&io.KeyCtrl&&io.MouseWheel!=0;
        if(resize)v.length=std::clamp(v.length+20.f*io.MouseWheel,60.f,1200.f);
        if(io.KeyAlt&&(io.KeyShift||io.KeyCtrl)&&!io.WantTextInput&&!v.dragging&&!v.boxing&&
           (resize||((c.hover||ImGui::IsWindowFocused())&&
           (ImGui::IsKeyPressed(ImGuiKey_LeftAlt,false)||ImGui::IsKeyPressed(ImGuiKey_RightAlt,false)||
            ImGui::IsKeyPressed(ImGuiKey_LeftShift,false)||ImGui::IsKeyPressed(ImGuiKey_RightShift,false)||
            ImGui::IsKeyPressed(ImGuiKey_LeftCtrl,false)||ImGui::IsKeyPressed(ImGuiKey_RightCtrl,false))))){
            std::set<int> moved;
            for(auto& [i,f]:w.arrows){
                if(!edges.empty()?!edges.contains(i):(!nodes.contains(f.from)&&!nodes.contains(f.to)))continue;
                if(hidden(f.from)||hidden(f.to)||f.from==f.to)continue;
                int k=nodes.contains(f.from)&&!nodes.contains(f.to)?f.from:f.to;
                if(!moved.insert(k).second)continue;
                Point a=pos(k),b=pos(k==f.from?f.to:f.from);
                Point dest=snapPoint(a,b,io.KeyShift,io.KeyCtrl,v.length);
                auto& g=w.objects.at(k);
                g.x+=(dest.x-a.x)/c.width;g.y+=(dest.y-a.y)/c.height;
            }
        }
        if(w.objects.contains(v.dragging)){
            auto a=pos(v.dragging);
            Point goal{c.mouse.x+v.offset.x,c.mouse.y+v.offset.y};
            float best=FLT_MAX;
            Point snap=goal;
            for(auto& [j,f]:w.arrows)if(io.KeyAlt&&(io.KeyShift||io.KeyCtrl)){
                int k=f.from==v.dragging?f.to:f.to==v.dragging?f.from:0;
                if(!k||nodes.contains(k)||hidden(k))continue;
                auto b=pos(k);
                auto candidate=snapPoint(goal,b,io.KeyShift,io.KeyCtrl,v.length);
                float d=std::hypot(candidate.x-goal.x,candidate.y-goal.y);
                if(d<best){best=d;snap=candidate;}
            }
            if(io.KeyAlt&&!io.KeyCtrl&&!io.KeyShift){
                float tol=8.f/c.z,dx=tol,dy=tol;
                for(auto& [i,other]:w.objects)if(!hidden(i)&&!nodes.contains(i)){
                    Point p=pos(i);
                    if(std::abs(goal.x-p.x)<dx){dx=std::abs(goal.x-p.x);snap.x=p.x;}
                    if(std::abs(goal.y-p.y)<dy){dy=std::abs(goal.y-p.y);snap.y=p.y;}
                }
                constexpr Color guide=IM_COL32(251,98,204,215);
                if(dx<tol)c.dl->AddLine({c.at(snap.x,0).x,c.dl->GetClipRectMin().y},{c.at(snap.x,0).x,c.dl->GetClipRectMax().y},guide);
                if(dy<tol)c.dl->AddLine({c.dl->GetClipRectMin().x,c.at(0,snap.y).y},{c.dl->GetClipRectMax().x,c.at(0,snap.y).y},guide);
            }
            for(int k:nodes)if(w.objects.contains(k)){
                auto& g=w.objects.at(k);
                g.x+=(snap.x-a.x)/c.width;g.y+=(snap.y-a.y)/c.height;
            }
        }
        bool crossing=c.mouse.x<v.anchor.x;
        Point lo{std::min(v.anchor.x,c.mouse.x),std::min(v.anchor.y,c.mouse.y)};
        Point hi{std::max(v.anchor.x,c.mouse.x),std::max(v.anchor.y,c.mouse.y)};
        if(v.boxing){
            nodes=v.previousNodes;edges=v.previousEdges;
            Color col=crossing?mint:blue;
            c.dl->AddRectFilled(c.at(lo.x,lo.y),c.at(hi.x,hi.y),(col&0xffffff)|0x26000000);
            c.dl->AddRect(c.at(lo.x,lo.y),c.at(hi.x,hi.y),col);
        }
        auto inside=[&](Point p){return lo.x<=p.x&&p.x<=hi.x&&lo.y<=p.y&&p.y<=hi.y;};
        auto intersects=[&](Point a,Point b){
            float t=0,u=1;
            auto clip=[&](float x,float dx,float l,float h){
                if(std::abs(dx)<.00001f)return x>=l&&x<=h;
                float r=(l-x)/dx,s=(h-x)/dx;
                t=std::max(t,std::min(r,s));u=std::min(u,std::max(r,s));return t<=u;
            };
            return clip(a.x,b.x-a.x,lo.x,hi.x)&&clip(a.y,b.y-a.y,lo.y,hi.y);
        };
        auto chooseEdge=[&](int i){
            if(claimed||building)return;
            claimed=true;context=right;pickEdge(i,right);
        };
        std::map<Morph,int> freq;
        int top=0;
        for(auto& [i,f]:w.arrows)if(!hidden(f.from)&&!hidden(f.to))top=std::max(top,++freq[f.type]);
        std::map<std::pair<int,int>,int> counts;
        for (auto& [i,f] : w.arrows) {
            if(hidden(f.from)||hidden(f.to))continue;
            Point a=pos(f.from), b=pos(f.to);
            int lane=counts[{f.from,f.to}]++;
            bool dark=ImGui::GetStyleColorVec4(ImGuiCol_Text).x>.5f;
            Color color=dark?(arrow==i?gold:ink):(arrow==i?IM_COL32(23,110,174,255):IM_COL32(30,35,48,255));
            float dx=b.x-a.x,dy=b.y-a.y,len=std::max(1.f,std::hypot(dx,dy));
            bool reverse=std::any_of(w.arrows.begin(),w.arrows.end(),[&](auto& p){
                return p.second.from==f.to && p.second.to==f.from;
            });
            if(edges.contains(i))color=dark?gold:IM_COL32(23,110,174,255);
            if(i==snakeLink){
                Color mint=edges.contains(i)?gold:MathSandbox::mint;
                float x=c.width*.465f,l=-x,mid=-c.height*.068f;
                Point points[]={{a.x+42,a.y},{x,a.y},{x,mid},{l,mid},{l,b.y},{b.x-55,b.y}};
                if(v.boxing){
                    bool hit=!crossing;
                    for(int k=1;k<6;k++)if(crossing)hit|=intersects(points[k-1],points[k]);else hit&=inside(points[k-1])&&inside(points[k]);
                    if(hit)edges.insert(i);
                }
                for(int k=1;k<6;k++)c.dl->AddLine(c.at(points[k-1].x,points[k-1].y),c.at(points[k].x,points[k].y),mint,1.8f*c.z);
                c.tip(b.x-55,b.y,1,0,mint);
                int type=v.decorated?morphism(i):Plain;
                if(type==Iso)c.formula(c.width*.14f,mid+11,"\\sim",mint,20);
                else{
                    if(type&Epi)c.tip(b.x-64,b.y,1,0,mint);
                    if(type&Mono)c.dl->AddBezierCubic(c.at(a.x+42,a.y),c.at(a.x+35,a.y),
                        c.at(a.x+35,a.y-9),c.at(a.x+42,a.y-9),mint,2*c.z);
                }
                c.formula(c.width*.14f,mid-15,"\\delta",mint,24);
                if(c.hit(c.width*.14f,mid-15,25,15)||c.hit(0,mid,x,6)){
                    if(clicked&&!building)chooseEdge(i);
                    if(ImGui::IsMouseClicked(1)){chooseEdge(i);edgeMenu=i;nodeMenu=0;ImGui::OpenPopup("inspectDiagram");}
                }
                continue;
            }
            float bend=(reverse?28.f:0.f)+lane*46.f;
            if(f.first&&w.arrows.contains(f.first)&&f.from!=f.to){
                auto middle=pos(w.arrows.at(f.first).to);
                float offset=((middle.x-a.x)*dy-(middle.y-a.y)*dx)/len;
                if(std::abs(offset)<45)bend+=(offset>0?-84:84);
            }
            Point p{a.x+dx*.33f+dy*bend/len,a.y+dy*.33f-dx*bend/len};
            Point q{b.x-dx*.33f+dy*bend/len,b.y-dy*.33f-dx*bend/len};
            if (f.from==f.to) {
                p={a.x-68,a.y-75-45.f*lane};
                q={a.x+68,a.y-75-45.f*lane};
            }
            auto trim=[&](Point& end,Point ctrl,int id) {
                float x=ctrl.x-end.x,y=ctrl.y-end.y;
                float scale=1/std::max({.01f,std::abs(x)/std::max(26.f,MathNotation::label(nullptr,{},29,color,notation(id))/2+9),std::abs(y)/21});
                end.x+=x*scale; end.y+=y*scale;
            };
            trim(a,p,f.from); trim(b,q,f.to);
            if(f.universalKind)c.dashedBezier(a,p,q,b,color);
            else c.dl->AddBezierCubic(c.at(a.x,a.y),c.at(p.x,p.y),c.at(q.x,q.y),c.at(b.x,b.y),color,c.z*2);
            c.tip(b.x,b.y,b.x-q.x,b.y-q.y,color);
            int traceLane=0;for(auto& t:elementTraces)if(auto it=t.arrows.find(i);it!=t.arrows.end()&&!it->second.empty()){
                float off=(++traceLane)*3.f;Point shift{dy/len*off,-dx/len*off};
                auto pt=[&](Point r){return c.at(r.x+shift.x,r.y+shift.y);};
                c.dl->AddBezierCubic(pt(a),pt(p),pt(q),pt(b),ElementProbes::faded(ElementProbes::color(t.pin.slot),it->second.front().numerical),1.6f*c.z);
            }
            if(v.decorated){
                int flags=morphism(i);
                if(flags==Iso){
                    // A small wave beside the shaft, opposite the map name.
                    float tx=q.x-p.x+b.x-a.x,ty=q.y-p.y+b.y-a.y;
                    float norm=std::max(.01f,std::hypot(tx,ty));tx/=norm;ty/=norm;
                    float side=dx<0&&!reverse?-1.f:1.f;
                    auto wave=[&](float u,float v){
                        v+=side*8;
                        return c.at((a.x+b.x+3*(p.x+q.x))/8+tx*u-ty*v,
                                    (a.y+b.y+3*(p.y+q.y))/8+ty*u+tx*v);
                    };
                    c.dl->AddBezierCubic(wave(-8,0),wave(-2,-8),wave(2,8),wave(8,0),color,1.8f*c.z);
                }else{
                    if(flags&Mono){
                        float l=std::max(.01f,std::hypot(p.x-a.x,p.y-a.y));
                        float u=(p.x-a.x)/l,v=(p.y-a.y)/l;
                        auto hook=[&](float x,float y){return c.at(a.x+u*x-v*y,a.y+v*x+u*y);};
                        c.dl->AddBezierCubic(hook(0,0),hook(-7,0),hook(-7,-9),hook(0,-9),color,2*c.z);
                    }
                    if(flags&Epi){
                        float u=b.x-q.x,v=b.y-q.y,l=std::max(.01f,std::hypot(u,v));
                        c.tip(b.x-9*u/l,b.y-9*v/l,u,v,color);
                    }
                }
            }
            float x=(a.x+b.x+3*(p.x+q.x))/8, y=(a.y+b.y+3*(p.y+q.y))/8;
            float half=MathNotation::label(nullptr,{},22,color,edge(i))*.5f;
            // Put labels perpendicular to the shaft, including vertical maps.
            if(f.from==f.to)y-=17;
            else{
                float direction=dx<0 && !reverse?-1.f:1.f;
                x+=direction*dy/len*(half+10);
                y-=direction*dx/len*17;
            }
            MathNotation::label(c.dl,c.at(x,y),22*c.z,color,edge(i));
            if(analysisLab.arrow==i&&AnalysisLab::supports(w,i,analysisLab.mode)){
                c.text(x,y+21,AnalysisLab::summary(analysisLab),
                    AnalysisLab::statusColor(AnalysisLab::derive(w,analysisLab).evidence),11);
            }
            if(freq.size()>1&&(freq[f.type]<top||std::count_if(freq.begin(),freq.end(),[&](auto& p){return p.second==top;})>1)){
                float mx=(a.x+b.x+3*(p.x+q.x))/8,my=(a.y+b.y+3*(p.y+q.y))/8;
                c.text(2*mx-x,2*my-y,Str("(")+typeName(f.type)+")",IM_COL32(138,148,166,255),13);
            }
            bool shaft=false,boxed=!crossing&&inside(a);
            Point prev=a;
            for(int j=1;(c.hover||v.boxing) && j<=24;++j){
                float t=j/24.f,r=1-t;
                Point cur{r*r*r*a.x+3*r*r*t*p.x+3*r*t*t*q.x+t*t*t*b.x,
                          r*r*r*a.y+3*r*r*t*p.y+3*r*t*t*q.y+t*t*t*b.y};
                if(v.boxing){if(crossing)boxed|=intersects(prev,cur);else boxed&=inside(cur);}
                float ux=cur.x-prev.x,uy=cur.y-prev.y;
                float z=std::clamp(((c.mouse.x-prev.x)*ux+(c.mouse.y-prev.y)*uy)/std::max(.00001f,ux*ux+uy*uy),0.f,1.f);
                if(std::hypot(c.mouse.x-prev.x-z*ux,c.mouse.y-prev.y-z*uy)<8){shaft=true;if(!v.boxing)break;}
                prev=cur;
            }
            if(v.boxing&&boxed)edges.insert(i);
            if(c.hover && (shaft||c.hit(x,y,std::max(16.f,half),12))){
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if(clicked&&!building)chooseEdge(i);
                if(ImGui::IsMouseClicked(1)){
                    chooseEdge(i);edgeMenu=i;nodeMenu=0;ImGui::OpenPopup("inspectDiagram");
                }
            }
        }
        for (auto& [i,g] : w.objects) {
            if(hidden(i))continue;
            Point a=pos(i);
            Color col=ImGui::GetStyleColorVec4(ImGuiCol_Text).x>.5f?(nodes.contains(i)?blue:ink):
                (nodes.contains(i)?IM_COL32(18,107,164,255):IM_COL32(21,27,42,255));
            MathNotation::label(c.dl,c.at(a.x,a.y),29*c.z,col,notation(i));
            float rx=std::max(16.f,MathNotation::label(nullptr,{},29,col,notation(i))/2+5);
            if(v.boxing&&(crossing?(a.x+rx>=lo.x&&a.x-rx<=hi.x&&a.y+17>=lo.y&&a.y-17<=hi.y):
                (inside({a.x-rx,a.y-17})&&inside({a.x+rx,a.y+17}))))nodes.insert(i);
            if(nodes.contains(i))c.dl->AddRect(c.at(a.x-rx,a.y-17),c.at(a.x+rx,a.y+17),blue,4);
            int probeLane=0;for(auto& t:elementTraces)if(auto it=t.nodes.find(i);it!=t.nodes.end()&&!it->second.empty()){
                auto& hits=it->second;auto& h=hits.front();float yy=a.y-8+18*probeLane++;
                Str label="P_{"+std::to_string(t.pin.slot+1)+"}: "+ElementProbes::label(w,i,h.value);
                if(hits.size()>1)label+=" +"+std::to_string(hits.size()-1);
                auto color=ElementProbes::faded(ElementProbes::color(t.pin.slot),h.numerical);
                float width=std::min(112.f,std::max(40.f,MathNotation::label(nullptr,{},14,color,label)+10));
                float side=a.x+rx+width+9<c.width*.5f?1.f:-1.f;
                float x=a.x+side*(rx+width*.5f+6);
                c.box(x,yy,width*.5f,8,MathCanvasStyle::shade(246),RibbonVisual::fade(color,120));
                c.formula(x,yy,label,color,14);
            }
            if(c.hit(a.x,a.y,rx,17)){

                if(ImGui::IsMouseClicked(1)){
                    context=true;if(nodes.contains(i)&&(nodes.size()>1||!edges.empty())){object=i;arrow=0;target=i;cachedPair={};}else selectNode(i);nodeMenu=i;edgeMenu=0;ImGui::OpenPopup("inspectDiagram");
                }
            }
            if (c.hit(a.x,a.y,rx,17) && clicked) {
                claimed=true;
                if(building){
                    if(v.source){
                        selectNode(v.source);target=i;
                        v.editing=v.source=v.dragging=0;ImGui::OpenPopup("newMap");
                    }
                    continue;
                }
                if(adding&&io.KeyCtrl&&nodes.contains(i)){nodes.erase(i);continue;}
                if(!adding&&!nodes.contains(i)){nodes.clear();edges.clear();}
                if(!adding){v.pressedNode=i;v.pressPosition=io.MousePos;}
                nodes.insert(i);object=i;arrow=0;target=i;cachedPair={};
                if(!adding&&ImGui::IsMouseDoubleClicked(0)){v.source=i;v.pressedNode=v.dragging=0;continue;}
                v.offset={a.x-c.mouse.x,a.y-c.mouse.y};
                v.dragging=i;
            }
        }
        if(right&&!context){v.insertion=diagramCursor(v);ImGui::OpenPopup("blankDiagram");}
        if(clicked&&building){v.source=0;if(claimed)return;}
        if(v.boxing&&!ImGui::IsMouseDown(0)){
            if(std::hypot(hi.x-lo.x,hi.y-lo.y)<2){edges=v.previousEdges;nodes=v.previousNodes;}
            v.boxing=false;
            if(!nodes.empty()){object=*nodes.begin();arrow=0;target=object;}else if(!edges.empty())selectArrow(*edges.begin());
        }
        if(clicked&&!claimed){
            if(ElementProbes::pinGesture()){clearProbes();return;}
            v.boxing=true;v.anchor=c.mouse;
            if(!adding){edges.clear();nodes.clear();arrow=firstPick=0;cachedPair={};v.pressedNode=v.dragging=0;}
            v.previousNodes=nodes;v.previousEdges=edges;
        }
    }
    void construct(){
        const auto& card=atlas.card();
        layout=3;views[0]={Ribbons};views[1]={Proof};views[2]={Diagram};views[3]={Animation};
        bool authored=MathAtlasDocument::build(*this,{card.id,card.section,card.preset,card.model,card.symbols,card.example,card.element,card.exercise?&*card.exercise:nullptr});
        start=ImGui::GetTime();cachedPair={};
        if(authored&&AnalysisAtlas::supported(card.id)){
            for(auto& v:views)v.epsilon=float(analysisInputs.epsilon);
            if(analysisOpen)initializeAnalysisAtlas();
        }
    }
    void applyParameter(){
        if(!bindings.empty())return;
        auto& preset=atlas.card().preset;
        int k=atlas.parameter();
        if(!w.objects.contains(1))return;
        if(preset=="cyclic"){
            select(1);
            k%=w.objects.at(1).size();
            w.objects.at(1).a=k;
            if(w.arrows.contains(1)){
                auto& shift=w.arrows.at(1).image;
                for(int i=0;i<int(shift.size());i++)shift[i]=(i+k)%int(shift.size());
                edgeTex[1]="L_{"+std::to_string(k)+"}";
                selectArrow(1);
            }
        }else if(preset=="map"){
            int dst=2;
            if(!w.objects.contains(dst))return;
            if(!w.arrows.contains(examples[k])){
                Map values;
                for(int i=0;i<w.objects.at(1).size();i++)values.push_back(i*k%w.objects.at(dst).size());
                examples[k]=w.link(1,dst,values);
                edgeTex[examples[k]]=(dst==2?"\\phi_":"m_")+std::to_string(k);
            }
            selectArrow(examples[k]);
        }
        start=ImGui::GetTime();
    }
    void synchronize(){
        Str key=atlas.open?atlas.card().id+(atlas.card().example?"#example":""):"";
        if(active!=key){
            propertiesPanel.liveNotice.clear();propertiesPanel.liveDetails.clear();
            captureHistory();
            auto& self=static_cast<MathDocument&>(*this);
            bool showComputed=computed;
            documents[active]=std::move(self);
            auto& previous=documents.at(active);
            active=key;
            if(auto it=documents.find(key);it!=documents.end()){
                self=std::move(it->second);
                documents.erase(it);
            }else{
                self=MathDocument{};
                construct();
            }
            computed=showComputed;
            auto resetGesture=[](View& v){
                v.editPending=false;v.pending.reset();v.source=v.dragging=v.pressedNode=v.binding=v.editing=0;v.boxing=false;v.error.clear();
                v.previousNodes.clear();v.previousEdges.clear();
            };
            for(auto& [id,view]:windows){resetGesture(view);view.scroll.clear();view.prefixes.clear();view.plotOptions.clear();}
            // Match by mode, since the atlas and workspace have different layouts.
            std::set<int> used;
            for(auto& v:views){
                resetGesture(v);
                if(v.mode!=Ribbons&&v.mode!=Diagram)continue;
                for(int j=0;j<4;j++){
                    auto& old=previous.views[j];
                    if(old.mode!=v.mode||used.contains(j))continue;
                    used.insert(j);
                    v.whole=old.whole;v.expandInclusions=old.expandInclusions;v.plotMode=old.plotMode;v.stackedProducts=old.stackedProducts;
                    v.decorated=old.decorated;v.product=old.product;v.length=old.length;
                    v.zoom=old.zoom;v.pan=old.pan;v.yaw=old.yaw;v.tilt=old.tilt;
                    v.rangeRadius=old.rangeRadius;v.rangeCenter=old.rangeCenter;
                    v.domainRadius=old.domainRadius;v.domainCenter=old.domainCenter;v.epsilon=old.epsilon;
                    break;
                }
            }
        }
        if(!atlas.open||lastStep==atlas.frame())return;
        lastStep=atlas.frame();
        if(lastStep>=0&&lastStep<int(bindings.size())){
            nodes.clear(); edges.clear();
            auto& refs=bindings[lastStep].arrows;
            for(int k:refs)if(w.arrows.contains(k))edges.insert(k);
            for(int k:refs)if(edges.contains(k)){selectArrow(k);break;}
        }else if(!highlights.empty()){
            int k=highlights[std::min(lastStep,int(highlights.size()-1))];
            if(w.arrows.contains(k)){nodes.clear();edges={k};selectArrow(k);}
        }
        if(w.objects.empty())return;
        auto& g=w.objects.at(object);
        if(!g.abstract()&&g.size()>0)g.a=atlas.card().preset=="cyclic"?atlas.parameter():(lastStep+1)%g.size();
        start=ImGui::GetTime();
    }
    void showDraftStep(int i){
        auto& step=draft.at(i);
        currentStep=i;
        if(i<int(bindings.size())){
            nodes.clear();edges.clear();for(int k:bindings[i].arrows)if(w.arrows.contains(k)&&!hidden(w.arrows.at(k).from)&&!hidden(w.arrows.at(k).to))edges.insert(k);
            if(!edges.empty())selectArrow(*edges.begin());
        }else if(w.arrows.contains(step.map))finishMap(step.map,false);
        else if(w.objects.contains(step.node))selectNode(step.node);
    }
    ProofMotion::Clock playback;
    void animateProof(){
        int selected=atlas.open?atlas.frame():currentStep;
        int count=int(atlas.open?atlas.card().steps.size():draft.size());
        if(!count)return;
        playback.controls(active,selected,count);
        auto size=ImGui::GetContentRegionAvail();
        if(size.x<8||size.y<8)return;
        auto origin=ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##stage",size);
        if(ImGui::IsItemClicked())playback.toggle(count);
        int i=playback.index;
        if(selected!=i){
            if(atlas.open){atlas.seek(i);synchronize();}
            else showDraftStep(i);
        }
        Map refs;
        if(i<int(bindings.size()))refs=bindings[i].arrows;
        else if(!atlas.open&&draft[i].map)refs.push_back(draft[i].map);
        else if(!highlights.empty())refs.push_back(highlights[std::min(i,int(highlights.size())-1)]);
        auto tex=[&](int k)->Str{return k<0?Str{}:atlas.open?atlas.card().frames.at(k):draft.at(k).tex;};
        auto title=atlas.open?atlas.card().title:Str{};
        if(!atlas.open&&tex(i).empty()&&draft[i].reason.empty()&&refs.empty()){
            ImGui::GetWindowDrawList()->AddText({origin.x+6,origin.y+8},ProofMotion::white,"Add a formula or link a map in Proof.");
            return;
        }
        ProofMotion::Stage stage{ImGui::GetWindowDrawList(),origin,size.x,size.y,playback.phase,i};
        const auto* card=atlas.open?&atlas.card():nullptr;
        static const std::vector<Str> empty;
        stage.render(card?card->id:"",title,card?card->model:"",card?card->labels:empty,
            tex(i-1),tex(i),card&&i<int(card->details.size())?card->details[i].lines:empty,w,refs,[&](int k){return notation(k);},[&](int k){return edge(k);});
    }
    void notebook(bool formulas){
        ImGui::PushFont(MathNotation::reader);
        ImGui::BeginChild("notebook");
        if(ImGui::Button("Копировать LaTeX")){
            Str src=statement+"\n\\begin{proof}\n";
            for(auto& step:draft){
                src+=step.reason+"\n";
                if(!step.tex.empty())src+="\\["+step.tex+"\\]\n";
            }
            ImGui::SetClipboardText((src+"\\end{proof}\n").c_str());
        }
        if(!formulas){
            ImGui::SeparatorText("Утверждение");
            ImGui::InputTextMultiline("##claim",&statement,{-1,60});
            MathNotation::paragraph(statement);
            ImGui::SeparatorText("Доказательство");
            if(ImGui::Button("+ Шаг")){
                bindings.clear();draft.insert(draft.begin()+currentStep+1,ProofStep{});
                ++currentStep;
            }
            ImGui::SameLine();
            if(ImGui::Button("Вверх")&&currentStep>0){bindings.clear();std::swap(draft[currentStep],draft[currentStep-1]);--currentStep;}
            ImGui::SameLine();
            if(ImGui::Button("Вниз")&&currentStep+1<int(draft.size())){bindings.clear();std::swap(draft[currentStep],draft[currentStep+1]);++currentStep;}
            ImGui::SameLine();
            if(ImGui::Button("Удалить")&&draft.size()>1){
                bindings.clear();draft.erase(draft.begin()+currentStep);currentStep=std::min(currentStep,int(draft.size())-1);
            }
            auto& step=draft[currentStep];
            ImGui::PushID(currentStep);
            ImGui::Text("Шаг %d",currentStep+1);
            ImGui::InputTextMultiline("##reason",&step.reason,{-1,58});
            ImGui::SetNextItemWidth(-1);
            ImGui::InputTextWithHint("##formula","LaTeX без $",&step.tex);
            bool firstToken=true;
            for(auto token:{"\\forall ","\\exists ","\\in ","\\to ","\\Rightarrow ","\\ker ","\\im ","\\subseteq ","\\cong ","\\mathbb{Z}"}){
                if(!firstToken&&ImGui::GetItemRectMax().x+110<ImGui::GetWindowPos().x+ImGui::GetWindowWidth())ImGui::SameLine();
                firstToken=false;
                if(ImGui::SmallButton(token))step.tex+=token;
            }
            if(object&&ImGui::Button("Объект")){bindings.clear();step.node=object;step.map=0;step.tex+=notation(object);}
            if(arrow){
                ImGui::SameLine();
                if(ImGui::Button("Стрелка")){
                    bindings.clear();auto& f=w.arrows.at(arrow);step.map=arrow;step.node=0;
                    step.tex+=edge(arrow)+": "+notation(f.from)+"\\to "+notation(f.to);
                }
            }
            ImGui::PopID();
            ImGui::Separator();
        }
        for(int i=0;i<int(draft.size());++i){
            auto& step=draft[i];
            ImGui::PushID(i);
            if(ImGui::Selectable(("Шаг "+std::to_string(i+1)).c_str(),currentStep==i)){
                showDraftStep(i);
            }
            if(!formulas&&!step.reason.empty())MathNotation::paragraph(step.reason);
            if(!step.tex.empty())MathNotation::expression(step.tex,22);
            ImGui::PopID();
        }
        ImGui::EndChild();
        ImGui::PopFont();
    }
    RibbonVisual::Slice ribbonSlice(View& v)const{
        return RibbonVisual::scope(w,object,arrow,nodes,edges,v.whole,v.expandInclusions,[&](int i){return hidden(i);});
    }
    bool ribbonTools(View& v,RibbonVisual::Slice& scope){
        UiTheme::toggleButton("Whole diagram",&v.whole);
        if(ImGui::GetContentRegionAvail().x>117)ImGui::SameLine();
        if(UiTheme::toolButton("From Diagram")){v.syncPositions(w);v.whole=true;}
        scope=ribbonSlice(v);
        if(ImGui::GetContentRegionAvail().x>145)ImGui::SameLine();
        ImGui::SetNextItemWidth(116);
        UiTheme::combo("##ribbonProjection",&v.plotMode,"Bands\0Plot\0Hybrid\0");
        if(v.plotMode!=MapPlot::Bands){
            int id=arrow&&scope.arrows.contains(arrow)&&MapPlot::kind(w,arrow)!=MapPlot::Kind::None?arrow:0;
            if(!id&&scope.objects.size()==1&&w.objects.contains(object)){
                int k=w.objects.at(object).graphOf;if(k&&MapPlot::kind(w,k)!=MapPlot::Kind::None)id=k;
            }
            if(!id)for(int k:scope.arrows)if(MapPlot::kind(w,k)!=MapPlot::Kind::None){id=k;break;}
            if(id){
                auto& f=w.arrows.at(id);auto& g=w.objects.at(f.from);auto& h=w.objects.at(f.to);
                auto& opt=v.plotOptions.try_emplace(id,MapPlot::defaults(w,id)).first->second;
                if(ImGui::GetContentRegionAvail().x>85)ImGui::SameLine();
                if(SpatialPlot::eligible(w,id)){
                    UiTheme::toggleButton("3D",&opt.space.enabled);
                    if(ImGui::GetContentRegionAvail().x>85)ImGui::SameLine();
                }
                if(ImGui::Button("Plot range"))ImGui::OpenPopup("plot-range");
                if(ImGui::BeginPopup("plot-range")){
                    ImGui::TextUnformatted(edge(id).c_str());
                    auto adjust=[&](const char* label,double& x,float lo,float hi,float speed){
                        float value=float(x);ImGui::SetNextItemWidth(150);
                        if(ImGui::DragFloat(label,&value,speed,lo,hi,"%.4g",ImGuiSliderFlags_AlwaysClamp))x=value;
                    };
                    if(g.abstract()&&g.form!=Form::Interval){
                        adjust("x center",opt.center,-100000,100000,.1f);
                        adjust("x radius",opt.radius,.00001f,100000,.1f);
                    }else{
                        adjust("x center",opt.center,-100000,100000,.1f);
                        adjust("x radius",opt.radius,.00001f,100000,.1f);
                    }
                    if(opt.space.enabled&&SpatialPlot::eligible(w,id)){
                        int n=Algebra::coordinateDimension(g),m=Algebra::coordinateDimension(h);
                        opt.space.axes=SpatialPlot::validAxes(opt.space.axes,n+m);
                        if(n+m>3)ImGui::TextDisabled("Three-coordinate projection; other inputs held fixed");
                        for(int j=0;j<3;j++){
                            ImGui::PushID(j);ImGui::SetNextItemWidth(150);
                            if(UiTheme::beginCombo("Axis",SpatialPlot::axisName(opt.space.axes[j],n).c_str())){
                                for(int k=0;k<n+m;k++)if(ImGui::Selectable(SpatialPlot::axisName(k,n).c_str(),opt.space.axes[j]==k)){
                                    for(int u=0;u<3;u++)if(u!=j&&opt.space.axes[u]==k)opt.space.axes[u]=opt.space.axes[j];
                                    opt.space.axes[j]=k;
                                }
                                ImGui::EndCombo();
                            }
                            ImGui::PopID();
                        }
                        auto varied=SpatialPlot::variedAxes(opt.space.axes,n);
                        for(int k=0;k<n;k++)if(std::find(varied.begin(),varied.end(),k)==varied.end()){
                            std::string label="Fixed x"+std::to_string(k+1);
                            adjust(label.c_str(),opt.space.fixed[k],-100000,100000,.1f);
                            opt.space.fixed[k]=SpatialPlot::fixedValue(g,opt.space.fixed[k],std::clamp(opt.denominator,1,16));
                        }
                        ImGui::TextDisabled("Right drag: rotate | Middle drag: pan");
                    }else{
                        adjust("y center",opt.rangeCenter,-1e9f,1e9f,.1f);
                        adjust("y radius (0 = auto)",opt.rangeRadius,0,1e9f,.1f);
                        if(g.abstract()&&g.rank>1){
                            ImGui::SliderInt("Input coordinate",&opt.xCoordinate,0,g.rank-1);
                            ImGui::SliderInt("Other coordinates",&opt.slice,-64,64);
                            ImGui::Checkbox("Sample second coordinate too",&opt.scatter);
                        }
                        if(h.abstract()&&h.rank>1)ImGui::SliderInt("Output coordinate",&opt.yCoordinate,0,h.rank-1);
                    }
                    if(MapPlot::kind(w,id)==MapPlot::Kind::Rational||g.base=="Q")ImGui::SliderInt("Sample denominator",&opt.denominator,1,16);
                    if(ImGui::Button("Reset plot range")){bool spatial=opt.space.enabled;opt=MapPlot::defaults(w,id);opt.space.enabled=spatial;}
                    ImGui::EndPopup();
                }
            }
            // Plot and Hybrid use the shared canvas below (including zoom,
            // pan, clipping and the actual construction). If there is no
            // evaluable map, the ordinary ribbon representation remains.
            if(id){if(ImGui::GetContentRegionAvail().x>90)ImGui::SameLine();return false;}
        }
        bool hasChain=scope.chain||(arrow&&w.arrows.at(arrow).relation==Relation::Inclusion);
        if(!v.whole&&!hasChain)for(auto& [j,f]:w.arrows)
            if(!arrow&&f.relation==Relation::Inclusion&&(f.from==object||f.to==object))hasChain=true;
        if(!v.whole&&hasChain){
            if(ImGui::GetContentRegionAvail().x>110)ImGui::SameLine();
            if(UiTheme::toggleButton("Chain",&v.expandInclusions))scope=ribbonSlice(v);
        }
        if(!(analysisLab.arrow&&scope.arrows.contains(analysisLab.arrow)&&AnalysisLab::supports(w,analysisLab.arrow,analysisLab.mode))&&
           !v.whole&&scope.arrows.size()==1&&arrow&&scope.arrows.contains(arrow)&&
           scope.objects.size()==size_t(w.arrows.at(arrow).from==w.arrows.at(arrow).to?1:2)){
            auto& f=w.arrows.at(arrow);
            auto& g=w.objects.at(f.from);
            if((f.relation==Relation::Sequence||g.base=="N"&&g.rank==1)&&w.realMap(arrow)&&
               w.objects.at(f.to).form!=Form::Interval&&!w.objects.at(f.to).excludesZero()){
                ImGui::BeginChild("sequence");
                MathNotation::expression(edge(arrow)+"(n)"+(f.formula.valid()?"="+f.formula.source:""),19);
                double l=0;bool mark=w.objects.at(f.to).base!="N";
                if(atlas.open&&AnalysisAtlas::supported(atlas.card().id)){
                    const auto& id=atlas.card().id;auto& p=analysisInputs;l=p.center;
                    if(id=="A.2.7"){mark=mark&&f.first;l+=p.radius;}
                    if(id=="A.3.2"&&f.first)l=p.other;
                    if(id=="A.2.9"){if(arrow==3)l=p.center+p.other;if(arrow==4)l=p.center*p.other;}
                }
                v.realAxesDrawn=w.objects.at(f.to).realLine()?1:0;
                bool handled=false;
                RibbonVisual::sequence([&](double n){return w.evaluateReal(arrow,n).value_or(NAN);},
                    notation(f.from),notation(f.to),v.epsilon,l,mark,w.objects.at(f.to).realLine(),
                    [&](auto& p,double x,double y,Point a,Point b,bool sourceHit,bool targetHit,bool targetVisible){
                        auto from=ElementProbes::scalar(w,f.from,x),to=ElementProbes::scalar(w,f.to,y);
                        if(!handled&&ElementProbes::pinGesture()&&(sourceHit||targetHit)){
                            auto value=sourceHit?from:to;if(value){toggleProbe(sourceHit?f.from:f.to,*value);handled=true;}
                        }
                        for(auto& t:elementTraces){
                            auto col=ElementProbes::color(t.pin.slot);float radius=5+t.pin.slot*.8f;
                            auto ah=from?t.find(f.from,*from):nullptr,bh=to?t.find(f.to,*to):nullptr;
                            bool linked=false;if(from&&to)if(auto it=t.arrows.find(arrow);it!=t.arrows.end())for(auto& path:it->second)if(ElementProbes::match(*from,path.from)&&ElementProbes::match(*to,path.to)){linked=true;break;}
                            bool sampledInverse=from&&to&&t.canReverse(f.to,*to)&&!ah;
                            if(targetVisible&&(linked||sampledInverse))p.dl->AddLine(a,b,ElementProbes::faded(col,true),1.75f);
                            if(ah||sampledInverse)p.dl->AddCircle(a,radius,ElementProbes::faded(col,!ah||ah->numerical),20,1.8f);
                            if(targetVisible&&bh)p.dl->AddCircle(b,radius,ElementProbes::faded(col,bh->numerical),20,1.8f);
                        }
                    },&v.rangeCenter);
                clearProbesOnBackground(ImGui::IsItemHovered());
                if(mark)ImGui::SliderFloat("##epsilon",&v.epsilon,.01f,2.f,"epsilon = %.3f");
                ImGui::EndChild();return true;
            }
            if(g.realLine()&&w.objects.at(f.to).realLine()&&g.form!=Form::Interval&&w.objects.at(f.to).form!=Form::Interval&&
               !g.excludesZero()&&!w.objects.at(f.to).excludesZero()&&w.realMap(arrow)){
                if(ImGui::GetContentRegionAvail().x>120)ImGui::SameLine();
                if(ImGui::Button("Range"))ImGui::OpenPopup("realRange");
                if(ImGui::BeginPopup("realRange")){
                    ImGui::SetNextItemWidth(125);ImGui::DragFloat("x center",&v.domainCenter,.025f,-1e6f,1e6f);
                    ImGui::SetNextItemWidth(125);ImGui::DragFloat("x radius",&v.domainRadius,.025f,.0001f,1e6f,"%.5g",ImGuiSliderFlags_AlwaysClamp);
                    ImGui::SetNextItemWidth(125);ImGui::DragFloat("y center",&v.rangeCenter,.025f,-1e6f,1e6f);
                    ImGui::SetNextItemWidth(125);ImGui::DragFloat("y radius",&v.rangeRadius,.025f,0,1e6f,v.rangeRadius?"%.5g":"Auto",ImGuiSliderFlags_AlwaysClamp);
                    if(ImGui::Button("Reset")){v.domainCenter=v.rangeCenter=v.rangeRadius=0;v.domainRadius=3.14159265f;}
                    ImGui::EndPopup();
                }
                Str rule=f.formula.valid()?f.formula.source:f.polynomial.size()==4?realFormulaText(f.polynomial.data()):f.path.empty()?"x":"";
                MathNotation::expression(edge(arrow)+"(x)"+(rule.empty()?"":"="+rule),19);
                double l=v.domainCenter-v.domainRadius,r=v.domainCenter+v.domainRadius;
                if(g.form==Form::Interval){
                    l=g.lowerOpen()?std::nextafter(g.lo,g.hi):g.lo;
                    r=g.upperOpen()?std::nextafter(g.hi,g.lo):g.hi;
                }
                float height=std::max(120.f,ImGui::GetContentRegionAvail().y-4);
                v.realAxesDrawn=2;v.probe=RibbonVisual::realBands([&](double x){return w.evaluateReal(arrow,x).value_or(NAN);},
                    notation(f.from),notation(f.to),edge(arrow),height,(l+r)/2,std::max(1e-8,(r-l)/2),v.rangeRadius,v.rangeCenter,
                    [&](auto& p,auto X,auto Y,float top,float bottom,double xmin,double xmax,double ymin,double ymax,const auto& hover){
                        if(hover.side&&ElementProbes::pinGesture())if(auto value=ElementProbes::scalar(w,hover.side==1?f.from:f.to,hover.side==1?hover.x:hover.y))toggleProbe(hover.side==1?f.from:f.to,*value);
                        for(auto& t:elementTraces){auto col=ElementProbes::color(t.pin.slot);
                            for(bool target:{false,true})if(auto it=t.nodes.find(target?f.to:f.from);it!=t.nodes.end())for(auto& h:it->second)if(auto x=ElementProbes::asScalar(h.value)){
                                if(target?*x>=ymin&&*x<=ymax:*x>=xmin&&*x<=xmax)p.dl->AddCircle(p.pt(target?Y(*x):X(*x),target?bottom:top),6+t.pin.slot*.8f,ElementProbes::faded(col,h.numerical),20,1.8f);
                            }
                            if(auto it=t.arrows.find(arrow);it!=t.arrows.end())for(auto& path:it->second){auto x=ElementProbes::asScalar(path.from),y=ElementProbes::asScalar(path.to);
                                if(x&&y&&*x>=xmin&&*x<=xmax&&*y>=ymin&&*y<=ymax)p.dl->AddBezierCubic(p.pt(X(*x),top),p.pt(X(*x),.41f),p.pt(Y(*y),.48f),p.pt(Y(*y),bottom),ElementProbes::faded(col,path.numerical),2.1f,24);
                            }
                        }
                    },&v.domainCenter,&v.rangeCenter,&v.rangeRadius);
                clearProbesOnBackground(ImGui::IsItemHovered()&&!v.probe.side);
                return true;
            }
        }
        if(ImGui::GetContentRegionAvail().x>100)ImGui::SameLine();
        return false;
    }
    using SceneJson=MathSceneCodec::SceneJson;
    using LoadedScene=MathSceneCodec::LoadedScene;
    static SceneJson saveView(const View& v){return MathSceneCodec::saveView(v);}
    static View loadView(const SceneJson& j){return MathSceneCodec::loadView(j);}
    static LoadedScene decodeScene(const SceneJson& j){return MathSceneCodec::decodeScene(j);}
    SceneJson sceneJson()const{
        if(!atlas.open)return MathSceneCodec::encode(*this,statement,leanDraft,draft,currentStep,windows);
        std::vector<ProofStep> proof;
        const auto& card=atlas.card();
        for(size_t i=0;i<card.steps.size();i++){
            int f=i<bindings.size()&&!bindings[i].arrows.empty()?bindings[i].arrows.front():highlights.empty()?0:highlights[std::min(i,highlights.size()-1)];
            proof.push_back({card.steps[i],card.frames[i],0,f});
        }
        return MathSceneCodec::encode(*this,card.statement,card.code,proof,atlas.frame(),windows);
    }
    void installScene(LoadedScene out,bool remember=true){
        // No changes occur until every field and relationship has validated.
        if(remember)sceneNavigation.opened(sceneJson());
        atlas.open=false;synchronize();captureHistory();
        auto& h=histories[active];h.undo.clear();h.redo.clear(); // scene replacement preserves its own previous-document snapshot
        static_cast<MathDocument&>(*this)=std::move(out.doc);
        playback.index=-1;
        statement=std::move(out.claim);leanDraft=std::move(out.lean);draft=std::move(out.proof);currentStep=out.step;
        windows.clear();for(auto& v:out.extra)windows.emplace(++serial,std::move(v));
        h.baseline=static_cast<const MathDocument&>(*this);h.gesture=false;
    }
    static constexpr auto demoTitles=MathSceneDemos::demoTitles;
    static LoadedScene demoScene(const Str& title){return MathSceneDemos::demoScene(title);}
    bool navigateScene(bool next=false){
        const auto* target=sceneNavigation.peek(next);
        if(!target)return false;
        auto out=decodeScene(*target);auto previous=sceneJson();
        installScene(std::move(out),false);
        sceneNavigation.navigated(std::move(previous),next);
        return true;
    }
    void sceneTools(){
        if(UiTheme::toolButton("Scenes"))ImGui::OpenPopup("scene-documents");
        if(!ImGui::BeginPopup("scene-documents"))return;
        if(ImGui::InputTextWithHint("##sceneName","Scene name",&sceneName))overwriteScene=false;
        try{
            auto dir=MathSceneIO::directory();
            if(std::filesystem::exists(dir)){
                std::vector<Str> sceneNames;
                for(auto& item:std::filesystem::directory_iterator(dir)){
                    if(!item.is_regular_file()||item.path().extension()!=".json")continue;
                    auto u=item.path().stem().u8string();sceneNames.emplace_back(u.begin(),u.end());
                }
                std::sort(sceneNames.begin(),sceneNames.end());
                ImGui::BeginChild("saved-scenes",{320,120},true);
                for(auto& name:sceneNames)if(ImGui::Selectable(name.c_str(),name==sceneName)){sceneName=name;overwriteScene=false;}
                ImGui::EndChild();
            }
            auto path=MathSceneIO::location(sceneName);bool exists=std::filesystem::exists(path);
            if(exists)ImGui::Checkbox("Replace existing saved scene",&overwriteScene);
            ImGui::BeginDisabled(exists&&!overwriteScene);bool save=ImGui::Button("Save");ImGui::EndDisabled();
            ImGui::SameLine();ImGui::BeginDisabled(!exists);bool load=ImGui::Button("Load into workspace");ImGui::EndDisabled();
            if(save){
                auto data=sceneJson();decodeScene(data);MathSceneIO::write(path,data,overwriteScene);
                sceneMessage="Saved: "+sceneName;overwriteScene=false;
            }
            if(load){
                auto loaded=decodeScene(MathSceneIO::read(path));installScene(std::move(loaded));sceneMessage="Loaded: "+sceneName;
                overwriteScene=false;ImGui::CloseCurrentPopup();
            }
        }catch(const std::exception& e){sceneMessage=e.what();}
        if(sceneNavigation.peek()&&ImGui::Button("Restore previous workspace")){
            try{navigateScene();sceneMessage="Previous workspace restored";ImGui::CloseCurrentPopup();}
            catch(const std::exception& e){sceneMessage=e.what();}
        }
        if(sceneNavigation.peek(true)){
            ImGui::SameLine();
            if(ImGui::Button("Restore next workspace")){
                try{navigateScene(true);sceneMessage="Next workspace restored";ImGui::CloseCurrentPopup();}
                catch(const std::exception& e){sceneMessage=e.what();}
            }
        }
        ImGui::SeparatorText("Ready-made scenes");
        ImGui::BeginChild("demo-scenes",{420,std::min(260.f,ImGui::GetTextLineHeightWithSpacing()*float(demoTitles.size())+12)},true);
        for(auto title:demoTitles){
            if(ImGui::Selectable(title)){try{auto out=demoScene(title);installScene(std::move(out));sceneName=title;sceneMessage="Opened: "+sceneName;ImGui::CloseCurrentPopup();}
                catch(const std::exception& e){sceneMessage=e.what();}}
        }
        ImGui::EndChild();
        if(!sceneMessage.empty())ImGui::TextWrapped("%s",sceneMessage.c_str());
        ImGui::EndPopup();
    }
    void helpWindow(){
        if(!helpOpen)return;ImGui::SetNextWindowSize({580,480},ImGuiCond_FirstUseEver);
        Str title="Math workspace controls###math-help"+std::to_string(reinterpret_cast<uintptr_t>(this));
        if(ImGui::Begin(title.c_str(),&helpOpen,ImGuiWindowFlags_NoSavedSettings)){
            ImGui::SeparatorText("Diagram");
            ImGui::TextWrapped("Click: select a node or arrow. Ctrl/Shift+click: extend selection. Drag nodes or drag empty space to box-select. Double-click a node and click a target to make a map. Shift+A: insert object. Right-click a node or arrow: rename, inspect, generate free group, show basis or edit map.");
            ImGui::TextWrapped("Ctrl+A selects visible items; Delete removes selection; Escape cancels. Ctrl+Z undo; Ctrl+Y or Ctrl+Shift+Z redo. Alt snaps alignment; Alt+Shift/Ctrl snaps paths; Alt+Ctrl+wheel adjusts link length.");
            ImGui::SeparatorText("Ribbons and views");
            ImGui::TextWrapped("Right-click a map to create its graph as an object, with its two projections and inclusion into the ambient product. Select parallel arrows for equalizer/coequalizer, or arrows with a shared target/source for pullback/pushout. A cone or cocone family can induce a checked unique morphism; symbolic rules remain unchecked.");
            ImGui::TextWrapped("Select multiple objects, then right-click a selected object (or empty diagram space) to construct their product or coproduct in the largest common supported category. Select a matching family of arrows and right-click for a unique universal morphism. Dashed arrows with an existence/uniqueness label are mediators; their context menu distinguishes checked finite maps from symbolic universal rules.");
            ImGui::TextWrapped("Wheel over a number strip or real number line scrolls independently; Ctrl+wheel changes the rational sample or real line scale, or complex imaginary slice. Wheel over a countable free module scrolls coefficients; Ctrl+wheel changes its basis rows. Hover elements to trace images and preimages. Alt+click an element, graph point or table entry to fix a colored probe; repeat on the same element to remove it. Probes panel also supports entering a full coordinate tuple, removing pins or clearing all. Alt+click on a real coordinate ribbon selects that coordinate with other coordinates zero; Alt+click a plotted point to pin its complete tuple, including fixed slice coordinates. Traces follow forward and reverse compositions separately; numerical inverse search is bounded and not a proof. General multidimensional inverse solving is not inferred from a projection. Middle drag pans; wheel outside strips zooms; Fit resets view. Right drag rotates free-group charts, including embedded graphs. Scroll over a rank > 3 or countable free-group basis ribbon: its charts and stretched generators move together, fading into their own projected silhouettes at the edges. A visible basis shares the same position; the closed ellipsis silhouette denotes remaining countable generators, not a finite group.");
            ImGui::TextWrapped("Products display ordered factor drums with equal-sized cells and compact stacking; the upper drum is in front where they overlap. Scroll a finite drum to rotate its cells; the front cells determine the current tuple. Hover a component to trace the resulting tuple; Alt+click pins the complete finite tuple. Ctrl+wheel moves through factor rows, and scrolling below the drums moves the tuple window. An ellipsis on a distant arc denotes omitted elements, not a component. Infinite factors are horizontal scrollable rows; real factors are continuous. Symbolic factor stacks do not infer element maps. Free products display tagged reduced words; quotient representatives may coincide when no finite evaluator is available. Bands retains element ribbons; Plot draws a graph on perpendicular axes for an evaluable map; Whole + Plot uses collision-free plot cards in place of each eligible map's normal beam bundle; hovering an element still traces its paths. Hybrid retains ribbon links and a focused plot card. Plot range sets numerical windows, coordinate axes and the remaining coordinates' value. Wheel inside a plot card zooms around the cursor; middle drag pans its numerical viewport. Both rebuild the plotted values, independent of other cards and the diagram canvas. Fit in an isolated Plot resets its range; Fit in Whole/Hybrid resets the canvas. Sample the second coordinate for a cloud. Hover graph points to inspect actual evaluations; click a card to select its map. Graph curves are sampled, may miss narrow discontinuities and do not prove continuity. Finite indices and integer probes are not real-valued extensions. For numeric products, 3D plots select three distinct coordinates of (x,f(x)); remaining input coordinates can be fixed in Plot range. Drag right to rotate the chart, middle to pan, wheel to resample the input window. A projected graph is not a full embedding in higher dimensions and its surface is numerical, not a continuity proof.");
            ImGui::SeparatorText("Categories and functors");
            ImGui::TextWrapped("Open Categories to create a finite free DAG index category or a one-object relation preset. Identities and composites are generated; a directed cycle in a free graph is rejected. Assign each object and generating morphism to a real object/map in the selected workspace category, or to another finite category. Matching relations are checked; symbolic workspace maps are explicitly unchecked. Find limit/colimit builds a cone in Diagram for supported workspace targets, or checks all cones and unique mediators in a finite target category within a search budget. The finite cospan example creates a ready-to-use functor.");
            ImGui::SeparatorText("Mathematical properties");
            ImGui::TextWrapped("Select an object or morphism to see its evidence in Mathematical properties in the left sidebar. Expand Edit morphism to modify a selected map. Exact finite checks list witnesses; symbolic declarations and numerical samples are not proofs. An old categorical result is retained as a detached snapshot when its defining data changes.");
            ImGui::SeparatorText("Documents and proof");
            ImGui::TextWrapped("Analysis: attach an investigation to a computable real-valued map. Epsilon-delta, sequence tail, tangent candidate, signed Riemann sums and finite open covers update the shared plot annotations. Show linked plot fits a Ribbons view. Numerical tests are not proof; a finite open cover uses strict endpoint inequalities.");
            ImGui::TextWrapped("Scenes: save a named editable scene, load it, or open a ready-made example. Proof: draft a statement and steps, associate each with a node or arrow, or copy LaTeX. Atlas example checks are not general mathematical proofs.");
        }ImGui::End();
    }
    void pane(View& v) {
        v.plottedArrows=v.plottedPoints=v.realAxesDrawn=0;
        v.canvasMin=v.canvasMax={};
        v.plotCaptured=false;v.plotRects.clear();if(!ImGui::IsMouseDown(2))v.plotDrag=0;if(!ImGui::IsMouseDown(1))v.plotRotate=0;
        ImGui::SetNextItemWidth(125);
        UiTheme::combo("##mode",&v.mode,"Cayley graph\0Cayley table\0Map ribbons\0Diagram\0Proof\0Animation\0");
        ImGui::SameLine();
        if(v.mode==Animation){animateProof();return;}
        if(v.mode==Proof){
            for(auto mode:{StudyAtlas::Proof,StudyAtlas::Formulae,StudyAtlas::Lean}){
                const char* text=mode==StudyAtlas::Proof?"Text":mode==StudyAtlas::Lean?"Lean 4":"Formula steps";
                if(UiTheme::toolButton(text,v.reading==mode))v.reading=mode;
                if(ImGui::GetContentRegionAvail().x>135)ImGui::SameLine();
            }
            if(!atlas.open){
                if(v.reading==StudyAtlas::Lean){
                    if(ImGui::Button("Copy Lean"))ImGui::SetClipboardText(leanDraft.c_str());
                    ImGui::InputTextMultiline("##leanDraft",&leanDraft,{-1,-1},ImGuiInputTextFlags_AllowTabInput);
                }else notebook(v.reading==StudyAtlas::Formulae);
                return;
            }
            if(v.reading!=StudyAtlas::Lean){
                auto i=atlas.frame();
                if(i>=0&&i<int(bindings.size())){
                    auto& b=bindings[i];
                    ImGui::TextDisabled("%s",AtlasSemantics::caption(b.status(w)));
                    if(!atlas.card().exercise)ImGui::TextWrapped("В исходной сцене: %s",b.witness.c_str());
                }else ImGui::TextDisabled("%s",AtlasSemantics::caption(AtlasSemantics::Evidence::Unchecked));
            }
            // The Lean reader has no evidence badge on the same row.
            if(v.reading==StudyAtlas::Lean)ImGui::NewLine();
            ImGui::PushID(active.c_str());
            atlas.panel(v.reading);
            ImGui::PopID();
            synchronize();
            return;
        }
        RibbonVisual::Slice scope;
        if(v.mode!=Ribbons||v.binding!=arrow)v.binding=0;
        if(v.mode!=Ribbons)v.ribbonDrag=0;
        if(v.mode==Ribbons&&ribbonTools(v,scope))return;
        if(w.objects.empty()&&v.mode!=Diagram&&v.mode!=Ribbons){ImGui::NewLine();return;}
        if (UiTheme::toolButton("Fit")) {
            int id=v.mode==Ribbons&&v.plotMode==MapPlot::Plot&&!v.whole&&!scope.chain&&scope.arrows.size()==1?*scope.arrows.begin():0;
            if(id&&MapPlot::kind(w,id)!=MapPlot::Kind::None){
                bool spatial=v.plotOptions.contains(id)?v.plotOptions.at(id).space.enabled:SpatialPlot::eligible(w,id);
                v.plotOptions[id]=MapPlot::defaults(w,id);v.plotOptions[id].space.enabled=spatial;
            }
            else{v.zoom=1;v.pan={};v.detailOffsets.clear();v.focusPositions.clear();v.scroll.clear();v.prefixes.clear();v.railFrames.clear();v.yaw=.58f;v.tilt=.42f;}
        }
        if(!w.objects.empty()&&((v.mode!=Diagram&&v.mode!=Ribbons)||arrow||!nodes.empty()||!edges.empty())){
            ImGui::SameLine();
            auto p=ImGui::GetCursorScreenPos();
            float width=MathNotation::label(nullptr,{},17,0,notation(object));
            MathNotation::label(ImGui::GetWindowDrawList(),{p.x+width*.5f,p.y+9},17,ImGui::GetColorU32(ImGuiCol_Text),notation(object));
            ImGui::Dummy({width,18});
        }
        if(v.mode==Diagram&&w.objects.empty())ImGui::Dummy({1,20});
        if(v.mode==Diagram&&!w.objects.empty()) {
            UiTheme::toggleButton("Decorated",&v.decorated);

            ImGui::SameLine();
            if(UiTheme::toolButton("Chains"))ImGui::OpenPopup("Chain tools");
            ImGui::SetNextWindowSize({410,370},ImGuiCond_Appearing);
            if(ImGui::BeginPopup("Chain tools")){chainInspector();ImGui::EndPopup();}
        }
        if(v.mode==Table&&w.objects.at(object).ring()){ImGui::SameLine();UiTheme::toggleButton("Multiply",&v.product);}
        Point size=ImGui::GetContentRegionAvail(), p=ImGui::GetCursorScreenPos();
        if (size.x<5 || size.y<5) return;
        v.canvasMin=p;v.canvasMax={p.x+size.x,p.y+size.y};
        ImGui::InvisibleButton("canvas",size,ImGuiButtonFlags_MouseButtonLeft |
            ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
        auto& io=ImGui::GetIO();
        bool hover=ImGui::IsItemHovered();
        v.rowHover=false;
        bool useWheel=(v.mode==Diagram&&io.KeyAlt&&io.KeyCtrl)||v.mode==Ribbons;
        if (hover && io.MouseWheel&&!useWheel){
            if(v.mode==Diagram)v.zoomAt(io.MousePos,io.MouseWheel);
            else v.zoom=std::clamp(v.zoom*std::pow(1.13f,io.MouseWheel),.25f,5.f);
        }
        bool canvasDragging=ImGui::IsItemActive()&&ImGui::IsMouseDragging(2);
        auto dl=ImGui::GetWindowDrawList();
        Point end{p.x+size.x,p.y+size.y};
        dl->PushClipRect(p,end,true);
        bool lightCanvas=v.mode==Diagram&&ImGui::GetStyleColorVec4(ImGuiCol_Text).x<.5f;
        dl->AddRectFilled(p,end,lightCanvas?MathCanvasStyle::paper:bg,5);
        if(v.mode==Diagram||v.mode==Ribbons){
            if(v.mode==Diagram)diagramShortcuts(v,hover);
            else if(hover&&diagramShortcuts(v,hover)){
                v.pressedNode=v.ribbonDrag=0;scope=ribbonSlice(v);
            }
            if(hover && io.KeyShift && !io.KeyAlt && !io.KeyCtrl && !io.WantTextInput &&
               ImGui::IsKeyPressed(ImGuiKey_A,false)){
                v.insertion=diagramCursor(v);
                v.source=v.dragging=0;v.boxing=false;
                ImGui::OpenPopup("objects");
            }
            int oldNext=w.nextObject;
            addObject(v);
            if(v.mode==Ribbons){
                v.ribbonClaimed=false;
                if(!ImGui::IsMouseDown(0)){
                    if(v.pressedNode&&w.objects.contains(v.pressedNode)&&
                       std::hypot(io.MousePos.x-v.pressPosition.x,io.MousePos.y-v.pressPosition.y)<5.f)selectNode(v.pressedNode);
                    v.pressedNode=v.ribbonDrag=0;
                }
                if(w.nextObject!=oldNext){v.whole=true;scope=ribbonSlice(v);}
                if(v.focusObjects!=scope.objects){v.focusPositions.clear();v.detailOffsets.clear();v.focusObjects=scope.objects;}
                if(w.objects.empty()){MathCanvasStyle::dots(dl,p,end,{p.x+size.x*.5f+v.pan.x,p.y+size.y*.5f+v.pan.y},v.zoom,false);dl->PopClipRect();return;}
            }
            if(w.objects.empty()){
                MathCanvasStyle::dots(dl,p,end,{p.x+size.x*.5f+v.pan.x,p.y+size.y*.5f+v.pan.y},v.zoom,lightCanvas);
                if(hover&&ImGui::IsMouseClicked(1)){v.insertion=diagramCursor(v);ImGui::OpenPopup("blankDiagram");}
                dl->PopClipRect();diagramMenu(v);return;
            }
        }
        auto& g=w.objects.at(object);
        float minSize=300;
        if (v.mode==Table) minSize=(g.size()+1)*24.f+24;
        if (v.mode==Cayley) minSize=std::max(340.f,g.size()*14.f);
        float minWidth=v.mode==Diagram?(snakeLink?820.f:480.f):minSize;
        if(v.mode==Cayley)minWidth=g.symbolicFree?690.f:g.freeWord?std::max(380.f,220.f*((g.rank+2)/3)):minSize+165;
        if(v.mode==Diagram&&snakeLink)minSize=405;
        bool complexStrip=g.freeWord||(g.strips()&&g.form!=Form::Interval)||samples.contains(object);
        if(arrow){
            auto& h=w.objects.at(w.arrows.at(arrow).to);
            complexStrip|=h.freeWord||(h.strips()&&h.form!=Form::Interval)||samples.contains(w.arrows.at(arrow).to);
        }
        if(arrow&&w.arrows.at(arrow).image.empty()){
            auto& rel=w.arrows.at(arrow);
            if(!rel.first&&!g.freeWord&&!w.objects.at(rel.to).freeWord&&rel.columns.empty()
               &&!rel.path.empty()&&rel.rules.empty())complexStrip=false;
        }
        bool numericWindow=std::any_of(scope.objects.begin(),scope.objects.end(),[&](int i){
            return w.objects.at(i).numbers()!=Algebra::NumberDomain::None;
        });
        bool realWindow=std::any_of(scope.objects.begin(),scope.objects.end(),[&](int i){
            auto& g=w.objects.at(i);return RibbonVisual::realCarrier(g,g.numbers(),notation(i))||
                (g.abstract()&&!g.freeWord&&g.base=="R"&&g.rank!=0);
        });
        bool moduleWindow=std::any_of(scope.objects.begin(),scope.objects.end(),[&](int i){
            auto& g=w.objects.at(i);return g.module()&&g.strips();
        });
        bool symbolicWindow=std::any_of(scope.objects.begin(),scope.objects.end(),[&](int i){return w.objects.at(i).symbolicFree;});
        int plotArrow=0;
        if(v.mode==Ribbons&&v.plotMode!=MapPlot::Bands){
            if(arrow&&scope.arrows.contains(arrow)&&MapPlot::kind(w,arrow)!=MapPlot::Kind::None)plotArrow=arrow;
            else for(int k:scope.arrows)if(MapPlot::kind(w,k)!=MapPlot::Kind::None){plotArrow=k;break;}
        }
        bool graphPlot=v.mode==Ribbons&&!v.whole&&!scope.chain&&g.graphOf&&w.arrows.contains(g.graphOf)&&
            MapPlot::kind(w,g.graphOf)!=MapPlot::Kind::None&&scope.objects.size()==1;
        if(graphPlot)plotArrow=g.graphOf;
        bool standalonePlot=graphPlot||plotArrow&&v.plotMode==MapPlot::Plot&&!v.whole&&!scope.chain&&scope.arrows.size()==1&&scope.objects.size()<=2;
        bool rollingWindow=std::any_of(scope.objects.begin(),scope.objects.end(),[&](int i){return FreeCayley::railSpec(w,i).has_value();});
        bool stackWindow=v.stackedProducts&&std::any_of(scope.objects.begin(),scope.objects.end(),[&](int i){return RibbonVisual::productSpec(w,i).has_value();});
        bool groupWindow=std::any_of(scope.objects.begin(),scope.objects.end(),[&](int i){
            if(GroupRibbon::preview(w,i))return true;
            if(auto it=derived.find(i);it!=derived.end()&&it->second.second)return GroupRibbon::canonicalProject(w,it->second.first);
            return false;
        });
        bool basisWindow=std::any_of(scope.arrows.begin(),scope.arrows.end(),[&](int k){
            auto& f=w.arrows.at(k);return !f.basisRule.empty()||(f.first&&Algebra::basisEndpoints(w.objects.at(f.from),w.objects.at(f.to)));
        });
        bool infinite=!basisWindow&&!stackWindow&&!groupWindow&&!plotArrow&&!symbolicWindow&&!rollingWindow&&!realWindow&&v.mode==Ribbons&&(!numericWindow||moduleWindow)&&!v.whole&&!scope.chain&&scope.arrows.size()<=1&&
            scope.objects.size()<=(arrow?2:1)&&complexStrip;
        if (v.mode==Ribbons) {
            if(infinite||((plotArrow&&v.plotMode==MapPlot::Hybrid||realWindow)&&!v.whole&&moduleWindow)){
                auto rows=ribbonRows;
                minWidth=536;
                minSize=std::max(minSize,40.f*rows(g)+(arrow?40.f*rows(w.objects.at(w.arrows.at(arrow).to))+130:48));
                for(auto* obj:{&g,arrow?&w.objects.at(w.arrows.at(arrow).to):nullptr})if(obj&&obj->freeWord){
                    minWidth=std::max(minWidth,180.f+obj->rank*40.f);
                    minSize+=260;
                }
            }
            auto displayCount=[&](int id){const auto& obj=w.objects.at(id);return v.stackedProducts&&RibbonVisual::productSpec(w,id)?std::min(obj.size(),16):obj.size();};
            int count=displayCount(object);
            if (v.mode==Ribbons && arrow) count=std::max(count,displayCount(w.arrows.at(arrow).to));
            if(groupWindow&&!v.whole){
                minWidth=std::max(minWidth,570.f);
                minSize=std::max(minSize,scope.objects.size()==1?150.f:315.f);
            }
            if(stackWindow&&!v.whole){int stackedRows=0;for(int id:scope.objects)if(auto p=RibbonVisual::productSpec(w,id))stackedRows+=std::min(8,p->coordinate?w.objects.at(id).rank:p->count());
                minSize=std::max(minSize,72.f*stackedRows+80.f);}
            if(v.whole){
                minWidth=560;
                for(int id:scope.objects){
                    auto& obj=w.objects.at(id);
                    if(obj.strips())minSize=std::max(minSize,90.f+56*ribbonRows(obj));
                    minWidth=std::max(minWidth,32.f*std::min(12,displayCount(id))+90);
                }
            }else minWidth=std::max(minWidth,count*32.f+150);
        }
        float z=v.zoom*std::min({1.f,size.x/minWidth,size.y/minSize});
        Point center{p.x+size.x*.5f+v.pan.x,p.y+size.y*.5f+v.pan.y};
        Canvas c{dl,center,{(io.MousePos.x-center.x)/z,(io.MousePos.y-center.y)/z},
            size.x*v.zoom/z,size.y*v.zoom/z,z,hover};
        if(v.mode==Diagram||v.mode==Ribbons)MathCanvasStyle::dots(dl,p,end,center,z,lightCanvas);
        RibbonVisual::Hits hits;
        int chosen=0;
        if(standalonePlot){
            auto& options=v.plotOptions.try_emplace(plotArrow,MapPlot::defaults(w,plotArrow)).first->second;
            auto data=MapPlot::build(w,plotArrow,options);
            auto& f=w.arrows.at(plotArrow);
            MapPlot::Box box{0,0,c.width-12,c.height-12};
            if(MapPlot::navigate(c,w,data,box,options,v))data=MapPlot::build(w,plotArrow,options);
            MapPlot::draw(c,w,data,box,notation(f.from),notation(f.to),graphPlot?notation(object):edge(plotArrow),true,graphPlot);
            if(!data.spatial)AnalysisLab::drawOverlay(c,w,data,box,&analysisLab);
            ElementProbes::plot(c,w,data,box,elementTraces,[&](int id,auto value){toggleProbe(id,std::move(value));},graphPlot?object:0);
            v.plottedArrows=1;v.plottedPoints=int(data.points.size());
        }else if (v.mode==Diagram) diagram(c,v);
        else if(v.mode==Cayley&&(g.freeWord||g.symbolicFree)){
            auto opt=FreeCayley::overviewOptions(w,object);
            FreeCayley::Preview probePreview;
            FreeCayley::draw(c,v,g,object,12-c.height*.5f,c.height*.5f-12,{},0,nullptr,&probePreview,opt);
            if(!g.symbolicFree){
                if(probePreview.hover&&ElementProbes::pinGesture())if(auto value=ElementProbes::discrete(w,object,probePreview.hover->word))toggleProbe(object,*value);
                for(auto& t:elementTraces)if(auto it=t.nodes.find(object);it!=t.nodes.end())for(auto& h:it->second)if(auto point=probePreview.locate(h.value.coordinates))
                    ElementProbes::marker(c,point->x,point->y,5+t.pin.slot*.8f,t.pin.slot,h.numerical);
            }
            if(g.symbolicFree)c.text(0,c.height*.5f-8,opt.schematic?"schematic basis charts":"sampled basis charts",muted,12);
        }
        else if(infinite)infiniteRibbons(c,v);
        else if(v.mode==Ribbons)RibbonVisual::diagram(c,w,scope,nodes.empty()&&!arrow?0:object,arrow,
            [&](int i){return notation(i);},[&](int i){return edge(i);},
            [&](int i){return tint(i);},[&](int i){v.ribbonClaimed=true;chosen=i;},v,
            [&](int id,const Map& val,float x,float y,int role,int coord=-1){return ribbonHit(v,id,val,x,y,role,coord);},
            [&](int id){hits.label=id;},elementTraces,[&](int id,auto value){toggleProbe(id,std::move(value));},&analysisLab,&derived,nodes,edges,&hits);
        else if(g.abstract()){
            c.formula(0,-52,notation(object),mint,28);
            if(samples.contains(object))c.formula(0,10,samples.at(object));
            if(g.freeWord){auto word=Algebra::word(inputWord,g.rank);if(word)c.formula(0,99,Algebra::element(g,*word),gold);}
        }else if(g.set()&&v.mode!=Ribbons){
            c.formula(0,-112,notation(object),mint);
            for(int i=0;i<g.size();++i){
                float x=(i%6-2.5f)*44,y=(i/6-1.5f)*46;
                c.dl->AddCircle(c.at(x,y),17*z,blue);
                c.formula(x,y,g.label(i),ink,16);
                if(c.hit(x,y,17,17)&&ElementProbes::pinGesture())toggleProbe(object,{{i},{}});
                ElementProbes::highlight(c,elementTraces,object,{{i},{}},x,y,19);
            }
        }
        else if (v.mode==Cayley) graph(c,g);
        else if (v.mode==Table) table(c,g,g.ring()&&v.product);

        if(v.mode==Ribbons){
            ribbonMouse(c,v,hits,chosen);
            if(v.source&&v.ribbonPositions.contains(v.source)){
                auto pos=v.ribbonPositions.at(v.source);
                Point a{(pos.x-.5f)*c.width,(pos.y-.5f)*c.height};
                dl->AddLine(c.at(a.x,a.y),io.MousePos,mint,1.8f);
                c.tip(c.mouse.x,c.mouse.y,c.mouse.x-a.x,c.mouse.y-a.y,mint);
            }
            if(v.pending){
                updateMap(v.binding,std::move(*v.pending));v.pending.reset();v.binding=0;
            }
            if(!w.arrows.contains(v.binding)||ImGui::IsKeyPressed(ImGuiKey_Escape)||ImGui::IsMouseClicked(1))v.binding=0;
            if(v.binding){
                dl->AddLine(c.at(v.wire.x,v.wire.y),io.MousePos,gold,2);
                c.tip(c.mouse.x,c.mouse.y,c.mouse.x-v.wire.x,c.mouse.y-v.wire.y,gold);
                c.formula(c.mouse.x+16,c.mouse.y-14,edge(v.binding),gold,17);
            }
            if(ImGui::GetTime()<v.errorUntil)dl->AddText({p.x+12,p.y+12},gold,v.error.c_str());
        }
        dl->PopClipRect();
        if(v.mode==Diagram||v.mode==Ribbons)diagramMenu(v);
        if(canvasDragging&&!v.plotCaptured){v.pan.x+=io.MouseDelta.x;v.pan.y+=io.MouseDelta.y;}
        if(v.mode==Ribbons&&hover&&io.MouseWheel&&!v.rowHover&&!v.plotCaptured)
            v.zoomAt(io.MousePos,io.MouseWheel);
    }

    void initializeAnalysisAtlas(){
        if(!atlas.open||!AnalysisAtlas::supported(atlas.card().id))return;
        const auto& id=atlas.card().id;auto& p=analysisInputs;
        int mode=id.starts_with("A.2.")||id=="A.4.3"?AnalysisLab::Tail:
            id.starts_with("A.3.")?AnalysisLab::EpsilonDelta:
            id=="A.4.6"||id=="A.4.7"?AnalysisLab::Cover:-1;
        if(mode<0)return;
        int candidate=0;
        for(auto& [k,f]:w.arrows)if(AnalysisLab::supports(w,k,mode)){
            if(mode==AnalysisLab::Cover&&w.objects.at(f.from).form!=Form::Interval)continue;
            if(!candidate)candidate=k;
            if(id=="A.2.7"&&f.first){candidate=k;break;}
        }
        if(!candidate)return;
        analysisLab=AnalysisLab::bind(w,candidate,mode);
        analysisLab.epsilon=p.epsilon;analysisLab.delta=std::min(p.radius*.5,1.);
        if(mode==AnalysisLab::Tail){
            analysisLab.limit=p.center+(id=="A.2.7"?p.radius:0);
            analysisLab.tail=8;analysisLab.count=24;
        }else if(mode==AnalysisLab::EpsilonDelta){
            analysisLab.x=p.center;
            if(auto y=MapPlot::evaluateScalar(w,candidate,p.center);y&&std::abs(*y)<=10000)analysisLab.limit=*y;
        }
    }
    void addAnalysisExample(){
        using namespace Algebra;
        auto& p=analysisLab;int mode=p.mode;
        Group a{Kind::Abstract,1,1},b{Kind::Abstract,1,1};
        a.structure=b.structure=Structure::Set;a.form=b.form=Form::Set;
        a.base=mode==AnalysisLab::Tail?"N":"R";b.base="R";a.rank=b.rank=1;
        a.tex=mode==AnalysisLab::Tail?"\\mathbb{N}":"\\mathbb{R}";b.tex="\\mathbb{R}";
        a.x=.20f;a.y=.33f;b.x=.76f;b.y=.33f;
        if(mode==AnalysisLab::Cover){
            a.form=Form::Interval;a.lo=-1;a.hi=1;a.tex="[-1,1]";
        }
        int ai=w.add(a),bi=w.add(b);
        int k=w.byRule(ai,bi,Morph::Function,{});
        auto& f=w.arrows.at(k);
        f.formula=RealMath::Formula(mode==AnalysisLab::Tail?"(-1)^x/(x+1)":mode==AnalysisLab::Cover?"x":"x^2");
        if(mode==AnalysisLab::Tail)f.relation=Relation::Sequence;
        if(mode==AnalysisLab::Cover){f.relation=Relation::Inclusion;w.objects.at(ai).parent=bi;}
        edgeTex[k]=mode==AnalysisLab::Tail?"x_n":mode==AnalysisLab::Cover?"\\iota":"f";
        analysisLab=AnalysisLab::bind(w,k,mode);
        if(mode==AnalysisLab::Tail){analysisLab.limit=0;analysisLab.count=28;}
        nodes.clear();edges={k};selectArrow(k);
    }
    void focusAnalysisPlot(){
        auto& p=analysisLab;if(!AnalysisLab::supports(w,p.arrow,p.mode))return;
        nodes.clear();edges={p.arrow};selectArrow(p.arrow);
        int activeViews=layout==3?4:layout?2:1;
        bool found=false;
        auto fit=[&](View& v){if(v.mode==Ribbons){
            if(!v.whole)v.plotMode=MapPlot::Plot;else if(v.plotMode==MapPlot::Bands)v.plotMode=MapPlot::Hybrid;
            v.plotOptions[p.arrow]=AnalysisLab::frameOptions(w,p);found=true;
        }};
        for(int i=0;i<activeViews;i++)fit(views[i]);for(auto& [k,v]:windows)fit(v);
        if(!found){views[0].mode=Ribbons;views[0].whole=false;fit(views[0]);}
    }
    void analysisWindow(const Str& suffix){
        if(!analysisOpen)return;
        ImGui::SetNextWindowSize({540,715},ImGuiCond_FirstUseEver);
        Str title="Dynamic analysis###analysis"+suffix.substr(3);
        if(ImGui::Begin(title.c_str(),&analysisOpen,ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoDocking)){
            auto& p=analysisLab;
            int mode=p.mode;
            if(UiTheme::combo("Investigation",&mode,"Epsilon-delta\0Sequence tail\0Secant / tangent\0Riemann sums\0Open covers\0")){
                int k=AnalysisLab::supports(w,p.arrow,mode)?p.arrow:AnalysisLab::supports(w,arrow,mode)?arrow:0;
                p=AnalysisLab::bind(w,k,mode);
            }
            Str selected=p.arrow&&w.arrows.contains(p.arrow)?edgeName(p.arrow)+" ["+std::to_string(p.arrow)+"]":"Choose a map";
            if(UiTheme::beginCombo("Actual map",selected.c_str())){
                for(auto& [k,f]:w.arrows)if(!hidden(f.from)&&!hidden(f.to)&&AnalysisLab::supports(w,k,p.mode)){
                    ImGui::PushID(k);
                    Str label=edgeName(k)+" : "+notation(f.from)+" -> "+notation(f.to)+" ["+std::to_string(k)+"]";
                    if(ImGui::Selectable(label.c_str(),p.arrow==k))p=AnalysisLab::bind(w,k,p.mode);
                    ImGui::PopID();
                }
                ImGui::EndCombo();
            }
            if(ImGui::Button("Add example map"))addAnalysisExample();
            analysisExampleMin=ImGui::GetItemRectMin();analysisExampleMax=ImGui::GetItemRectMax();
            ImGui::SameLine();
            ImGui::BeginDisabled(!AnalysisLab::supports(w,p.arrow,p.mode));
            if(ImGui::Button("Show linked plot"))focusAnalysisPlot();
            analysisFocusMin=ImGui::GetItemRectMin();analysisFocusMax=ImGui::GetItemRectMax();
            ImGui::EndDisabled();
            if(AnalysisLab::supports(w,p.arrow,p.mode)){
                auto& f=w.arrows.at(p.arrow);
                ImGui::Separator();
                MathNotation::expression(edge(p.arrow)+": "+notation(f.from)+"\\to "+notation(f.to),19);
                if(f.formula.valid())ImGui::TextWrapped("f(x) = %s",f.formula.source.c_str());
                auto field=[&](const char* label,double& d,float lo,float hi,float speed=.025f){
                    float value=float(d);
                    ImGui::SetNextItemWidth(std::min(260.f,ImGui::GetContentRegionAvail().x*.58f));
                    if(ImGui::DragFloat(label,&value,speed,lo,hi,"%.5g",ImGuiSliderFlags_AlwaysClamp)&&std::isfinite(value))
                        d=std::clamp(double(value),lo>0?std::max(.000001,double(lo)):double(lo),double(hi));
                    if(&d==&p.delta){analysisParameterMin=ImGui::GetItemRectMin();analysisParameterMax=ImGui::GetItemRectMax();}
                };
                if(p.mode==AnalysisLab::EpsilonDelta||p.mode==AnalysisLab::Tangent)
                    field("Point a",p.x,-10000,10000);
                if(p.mode==AnalysisLab::EpsilonDelta||p.mode==AnalysisLab::Tail){
                    field("Proposed limit L",p.limit,-10000,10000);
                    field("Epsilon",p.epsilon,.000001f,10000,.01f);
                    if(p.mode==AnalysisLab::EpsilonDelta)field("Delta",p.delta,.000001f,10000,.01f);
                    else{ImGui::SliderInt("Tail start N",&p.tail,0,100000,"%d",ImGuiSliderFlags_AlwaysClamp|ImGuiSliderFlags_Logarithmic);
                        ImGui::SliderInt("Sample count",&p.count,1,128);}
                }else if(p.mode==AnalysisLab::Tangent){
                    field("Step h",p.h,.000001f,10000,.01f);
                }else{
                    field("Closed interval left",p.left,-10000,10000);
                    field("Closed interval right",p.right,-10000,10000);
                    if(p.mode==AnalysisLab::Riemann){
                        ImGui::SliderInt("Partition size",&p.count,1,128);
                        UiTheme::combo("Sample rule",&p.rule,"Left\0Midpoint\0Right\0");
                    }else{
                        ImGui::SliderInt("Open intervals",&p.coverCount,1,24);
                        field("Open radius",p.coverRadius,.000001f,10000,.01f);
                    }
                }
                auto result=AnalysisLab::derive(w,p);
                ImGui::Separator();
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(AnalysisLab::statusColor(result.evidence)),"%s",result.headline.c_str());
                if(!result.detail.empty())ImGui::TextWrapped("%s",result.detail.c_str());
                auto start=ImGui::GetCursorScreenPos();float width=ImGui::GetContentRegionAvail().x;
                float height=std::max(210.f,std::min(300.f,ImGui::GetContentRegionAvail().y-10));
                Canvas c{ImGui::GetWindowDrawList(),{start.x+width*.5f,start.y+height*.5f},{},width,height,1,false};
                auto data=MapPlot::build(w,p.arrow,AnalysisLab::frameOptions(w,p));
                if(p.mode==AnalysisLab::Cover&&p.left<p.right){
                    // Covers live in ambient R; the map's curve still stops
                    // at the actual source-domain boundary. Show the complete
                    // open interval endpoints in the editor preview.
                    data.lo=std::min(data.lo,p.left-p.coverRadius*1.1);
                    data.hi=std::max(data.hi,p.right+p.coverRadius*1.1);
                }
                MapPlot::Box box{0,0,width-4,height-4};
                MapPlot::draw(c,w,data,box,notation(f.from),notation(f.to),edge(p.arrow),true);
                AnalysisLab::drawOverlay(c,w,data,box,&p);
                ImGui::Dummy({width,height});
                if(p.mode==AnalysisLab::Cover&&ImGui::TreeNode("Candidate intervals")){
                    for(size_t i=0;i<result.intervals.size();i++){
                        auto v=result.intervals[i];
                        ImGui::Text("%s(%s, %s)",std::find(result.chosen.begin(),result.chosen.end(),int(i))!=result.chosen.end()?"* ":"",
                            AnalysisLab::display(v.lo).c_str(),AnalysisLab::display(v.hi).c_str());
                    }
                    ImGui::TreePop();
                }
                if(ImGui::Button("Clear investigation"))p.arrow=0;
            }else ImGui::TextWrapped("Select a computable scalar map of the matching domain. Tail uses N to R; other investigations use real-valued functions on R or intervals.");
        }
        ImGui::End();
    }
public:
    MathSandbox() {
        w.add({Kind::Cyclic,6,1,2,3});
        w.add({Kind::Cyclic,3,1});
        w.link(1,2,{0,1,2,0,1,2});
        start=ImGui::GetTime();
    }
    void categoryExample(){
        using namespace Algebra;
        if(categories.categories.size()>=CategoryDiagram::maxRecords||categories.functors.size()>=CategoryDiagram::maxRecords)
            throw std::invalid_argument("Category editor is full");
        auto c=CategoryDiagram::preset(2);int index=int(categories.categories.size());
        c.name="J_"+std::to_string(index+1);
        Group a{Kind::Cyclic,3,1},b{Kind::Cyclic,2,1},d{Kind::Cyclic,2,1};
        a.structure=b.structure=d.structure=Structure::Set;a.form=b.form=d.form=Form::Set;
        a.labels={"a_0","a_1","a_2"};b.labels={"b_0","b_1"};d.labels={"c_0","c_1"};
        a.tex="\\{a_0,a_1,a_2\\}";b.tex="\\{b_0,b_1\\}";d.tex="\\{c_0,c_1\\}";
        int ai=w.add(a),bi=w.add(b),di=w.add(d);
        names[ai]="A";names[bi]="B";names[di]="C";
        w.objects.at(ai).x=.22f;w.objects.at(ai).y=.28f;
        w.objects.at(bi).x=.78f;w.objects.at(bi).y=.28f;
        w.objects.at(di).x=.5f;w.objects.at(di).y=.73f;
        int x=w.link(ai,di,{0,1,1},false,Morph::Function),y=w.link(bi,di,{1,0},false,Morph::Function);
        edgeTex[x]="f";edgeTex[y]="g";
        auto f=CategoryDiagram::createFunctor(c,index);f.name="F_"+std::to_string(categories.functors.size()+1);
        f.objects={ai,bi,di};f.arrows={x,y};categories.categories.push_back(std::move(c));categories.functors.push_back(std::move(f));
        selectNode(ai);
    }
    Str categoryLimit(const CategoryDiagram::Category& c,const CategoryDiagram::Functor& f,bool colimit){
        using namespace CategoryDiagram;
        auto status=validate(w,c,f);
        if(status.evidence!=Checked&&status.evidence!=Symbolic)throw std::invalid_argument(status.message);
        FiniteDiagram::Diagram d;d.objects=f.objects;std::vector<Str> labels;
        for(int id:d.objects)labels.push_back(notation(id));
        for(size_t j=0;j<c.generators.size();j++)d.edges.push_back({c.generators[j].from,c.generators[j].to,f.arrows[j]});
        auto result=colimit?FiniteDiagram::buildColimit(w,d,f.target,labels):FiniteDiagram::buildLimit(w,d,f.target,labels);
        for(size_t j=0;j<result.arrows.size();j++)edgeTex[result.arrows[j]]=(colimit?Str("i_{"):Str("\\pi_{"))+std::to_string(j+1)+"}";
        nodeTex[result.object]=(colimit?Str("\\mathrm{colim}\\ "):Str("\\lim\\ "))+f.name;
        selectNode(result.object);
        return (colimit?Str("Colimit"):Str("Limit"))+" created in Diagram ("+(result.exact?"checked finite construction":"symbolic construction")+")";
    }
    void categoryWindow(const Str& suffix){
        CategoryPanel::draw(categoryPanel,categories,w,[&](int id){return notation(id)+" ["+std::to_string(id)+"]";},
            [&](int id){return edgeName(id)+" : "+notation(w.arrows.at(id).from)+" -> "+notation(w.arrows.at(id).to)+" ["+std::to_string(id)+"]";},
            [&](const auto& c,const auto& f,bool colimit){return categoryLimit(c,f,colimit);},
            [&](){categoryExample();},suffix);
    }
    void Draw(float inset) override {
        auto vp=ImGui::GetMainViewport();
        ImGui::SetNextWindowPos({vp->WorkPos.x,vp->WorkPos.y+inset});
        ImGui::SetNextWindowSize({vp->WorkSize.x,vp->WorkSize.y-inset});
        Str suffix="###math"+std::to_string(reinterpret_cast<uintptr_t>(this));
        ImGui::Begin(suffix.c_str(),nullptr,ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
        captureHistory();
        // Keep the navigation surface distinct and responsive. It is not a custom
        // overlay: its entire content still scrolls and receives native input.
        float sidebar=std::min(std::clamp(vp->WorkSize.x*.185f,242.f,318.f),vp->WorkSize.x*.42f);
        ImGui::BeginChild("tree",{sidebar,0},true);
        // Independent scroll regions keep the inspector reachable even in
        // a long construction tree or while browsing the atlas.
        float available=ImGui::GetContentRegionAvail().y;
        float constructionHeight=std::clamp(constructionContentHeight,
            std::min(100.f,std::max(40.f,available*.45f)),std::max(40.f,available*.45f));
        ImGui::BeginChild("construction",{0,constructionHeight},false);
        if(atlas.open){
            synchronize();
            if(bindings.empty()&&atlas.editParameter())applyParameter();
            atlas.sidebar();
        }
        synchronize();
        if(!atlas.open || !atlas.browsing())tree();
        constructionContentHeight=ImGui::GetCursorPosY()+ImGui::GetStyle().WindowPadding.y;
        ImGui::EndChild();
        ImGui::Separator();
        ImGui::BeginChild("mathematical-properties",{0,0},false);
        mathematicalProperties();
        ImGui::EndChild();
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginGroup();
        // A quiet command bar with a separate atlas navigation row when needed.
        // Wrapping uses measured available space rather than assuming a desktop width.
        ImGui::SetNextItemWidth(134);
        UiTheme::combo("##split",&layout,"Single\0Side by side\0Stacked\0Four views\0");
        layoutMin=ImGui::GetItemRectMin();layoutMax=ImGui::GetItemRectMax();
        toolbarSameLine(124);
        if(UiTheme::toolButton("+ View window"))windows.emplace(++serial,View{Proof});
        newViewMin=ImGui::GetItemRectMin();newViewMax=ImGui::GetItemRectMax();
        toolbarSameLine(132);
        if(!atlas.available())ImGui::TextDisabled("Atlas data missing");
        if(atlas.available()&&UiTheme::primaryButton(atlas.open?"My workspace":"Study Atlas")){
            atlas.open=!atlas.open;synchronize();
        }
        atlasButtonMin=ImGui::GetItemRectMin();atlasButtonMax=ImGui::GetItemRectMax();
        toolbarSameLine(100);tableTools();
        toolbarSameLine(70);sceneTools();
        toolbarSameLine(100);
        if(UiTheme::toolButton("Categories",categoryPanel.open))categoryPanel.open=!categoryPanel.open;
        toolbarSameLine(100);
        if(UiTheme::toolButton(("Probes ("+std::to_string(elementPins.size())+")").c_str(),probesOpen))probesOpen=!probesOpen;
        toolbarSameLine(85);
        if(UiTheme::toolButton("Analysis",analysisOpen)){
            analysisOpen=!analysisOpen;
            if(analysisOpen&&!analysisLab.arrow){
                initializeAnalysisAtlas();
                if(!analysisLab.arrow&&AnalysisLab::supports(w,arrow,analysisLab.mode))
                    analysisLab=AnalysisLab::bind(w,arrow,analysisLab.mode);
            }
        }
        analysisButtonMin=ImGui::GetItemRectMin();analysisButtonMax=ImGui::GetItemRectMax();
        toolbarSameLine(55);if(UiTheme::toolButton("Help",helpOpen))helpOpen=!helpOpen;
        if(atlas.open){
            // A second row is deliberate: chapter/step controls should not
            // compete visually with window and tool actions.
            atlas.navigate();synchronize();exampleInputs();
        }
        ImGui::Separator();
        ElementProbes::prune(elementPins,w);refreshProbes();
        Point p=ImGui::GetCursorScreenPos(), size=ImGui::GetContentRegionAvail();
        bool cols=layout==1 || layout==3, rows=layout>=2;
        float x=cols?size.x*ratio:size.x, y=rows?size.y*(cols?.5f:ratio):size.y;
        if (layout && size.x>120 && size.y>120) {
            ImGui::SetCursorScreenPos({p.x+(cols?x-4:0),p.y+(cols?0:y-4)});
            ImGui::InvisibleButton("splitter",cols?Point{8,size.y}:Point{size.x,8});
            if (ImGui::IsItemHovered() || ImGui::IsItemActive())
                ImGui::SetMouseCursor(cols?ImGuiMouseCursor_ResizeEW:ImGuiMouseCursor_ResizeNS);
            if (ImGui::IsItemActive()) {
                auto d=ImGui::GetIO().MouseDelta;
                ratio=std::clamp(ratio+(cols?d.x/size.x:d.y/size.y),.2f,.8f);
            }
        }
        for (int i=0;i<(layout==3?4:layout?2:1);++i) {
            bool right=cols && i%2, bottom=rows && i>=(cols?2:1);
            ImGui::SetCursorScreenPos({p.x+(right?x+4:0),p.y+(bottom?y+4:0)});
            Point area{std::max(1.f,(right?size.x-x:x)-(cols?4:0)),
                       std::max(1.f,(bottom?size.y-y:y)-(rows?4:0))};
            if (ImGui::BeginChild(i+1,area,true,ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
                pane(views[i]);
            ImGui::EndChild();
        }
        ImGui::EndGroup();
        ImGui::End();
        for (auto it=windows.begin();it!=windows.end();) {
            bool open=true;
            ImGui::SetNextWindowSize({560,440},ImGuiCond_FirstUseEver);
            Str label="Math view "+std::to_string(it->first)+suffix+"_"+std::to_string(it->first);
            if (ImGui::Begin(label.c_str(),&open,ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking))
                pane(it->second);
            ImGui::End();
            if (!open) it=windows.erase(it); else ++it;
        }
        categoryWindow(suffix);
        probeWindow(suffix);
        analysisWindow(suffix);
        captureHistory();
        helpWindow();
    }
};
