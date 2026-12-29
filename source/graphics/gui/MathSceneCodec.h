#pragma once
#include "MathDocument.h"
#include "AnalysisLab.h"

// Portable scene codec. The reader/atlas widget resolves the selected proof
// into an ordinary record before encoding; no pane is drawn by this service.
struct MathSceneCodec {
    using Str=MathDocument::Str;
    using Map=MathDocument::Map;
    using View=MathDocument::View;
    using Ends=MathDocument::Ends;
    using Polynomial=MathDocument::Polynomial;
    static constexpr int Cayley=MathDocument::Cayley,Proof=MathDocument::Proof;
    struct ProofStep {Str reason,tex;int node=0,map=0;};
    using SceneJson=MathSceneIO::Json;
    template<class T> static std::map<int,T> keepIds(const std::map<int,T>& source,const auto& valid){
        std::map<int,T> out;for(auto& [key,value]:source)if(valid(key))out.emplace(key,value);return out;
    }
    static SceneJson saveView(const View& v){
        SceneJson positions=SceneJson::array();
        for(auto& [i,p]:v.ribbonPositions)positions.push_back({i,p.x,p.y});
        SceneJson scroll=SceneJson::array();
        for(auto& [key,value]:v.scroll)scroll.push_back({key.first,key.second,value.goal});
        SceneJson plots=SceneJson::array();
        for(auto& [id,p]:v.plotOptions)plots.push_back({id,p.center,p.radius,p.rangeCenter,p.rangeRadius,p.xCoordinate,p.yCoordinate,p.slice,p.denominator,p.scatter,
            p.space.enabled,p.space.axes,p.space.fixed,p.space.yaw,p.space.pitch,p.space.panX,p.space.panY});
        return {{"plotMode",v.plotMode},{"stackedProducts",v.stackedProducts},{"plotOptions",plots},{"mode",v.mode},{"zoom",v.zoom},{"pan",{v.pan.x,v.pan.y}},{"length",v.length},
            {"decorated",v.decorated},{"product",v.product},{"whole",v.whole},{"reading",int(v.reading)},
            {"expandInclusions",v.expandInclusions},{"domainCenter",v.domainCenter},{"domainRadius",v.domainRadius},
            {"rangeCenter",v.rangeCenter},{"rangeRadius",v.rangeRadius},{"epsilon",v.epsilon},{"yaw",v.yaw},{"tilt",v.tilt},
            {"scroll",scroll},{"ribbonPositions",positions}};
    }
    static View loadView(const SceneJson& j){
        using namespace MathSceneIO;
        View v{};v.mode=integer(j.at("mode"),Cayley,MathDocument::Animation);v.zoom=number(j.at("zoom"),.25f,5.f);
        v.pan={number(j.at("pan").at(0),-100000,100000),number(j.at("pan").at(1),-100000,100000)};
        v.length=number(j.at("length"),1,2000);v.decorated=j.at("decorated").get<bool>();
        v.product=j.at("product").get<bool>();v.whole=j.at("whole").get<bool>();
        v.reading=StudyAtlas::Reading(integer(j.at("reading"),0,2));v.expandInclusions=j.at("expandInclusions").get<bool>();
        v.domainCenter=number(j.at("domainCenter"),-1e9f,1e9f);v.domainRadius=number(j.at("domainRadius"),.000001f,1e9f);
        v.rangeCenter=number(j.at("rangeCenter"),-1e9f,1e9f);v.rangeRadius=number(j.at("rangeRadius"),0,1e9f);
        v.epsilon=number(j.at("epsilon"),0,10);v.yaw=number(j.at("yaw"),-1e6f,1e6f);v.tilt=number(j.at("tilt"),-10,10);
        if(j.contains("ribbonPositions")){
            auto& coords=j.at("ribbonPositions");
            require(coords.is_array()&&coords.size()<=100000,"Invalid ribbon layout");
            for(auto& row:coords){
                int i=integer(row.at(0),1,100000000);
                v.ribbonPositions[i]={number(row.at(1),-100000,100000),number(row.at(2),-100000,100000)};
            }
        }
        if(j.contains("plotMode"))v.plotMode=integer(j.at("plotMode"),0,2);
        // All product views use their factor rows, including older scenes.
        if(j.contains("plotOptions")){
            auto& options=j.at("plotOptions");require(options.is_array()&&options.size()<=10000,"Invalid plot state");
            for(auto& a:options){
                MapPlot::Options p;
                int id=integer(a.at(0),1,100000000);
                p.center=number(a.at(1),-100000,100000);p.radius=number(a.at(2),.00001f,100000);
                p.rangeCenter=number(a.at(3),-1e9f,1e9f);p.rangeRadius=number(a.at(4),0,1e9f);
                p.xCoordinate=integer(a.at(5),0,25);p.yCoordinate=integer(a.at(6),0,25);
                p.slice=integer(a.at(7),-64,64);p.denominator=integer(a.at(8),1,16);p.scatter=a.at(9).get<bool>();
                if(a.size()>10){
                    require(a.size()==17,"Invalid spatial plot state");
                    p.space.enabled=a.at(10).get<bool>();
                    require(a.at(11).is_array()&&a.at(11).size()==3,"Invalid 3D axes");
                    for(int j=0;j<3;j++)p.space.axes[j]=integer(a.at(11).at(j),0,51);
                    require(p.space.axes[0]!=p.space.axes[1]&&p.space.axes[0]!=p.space.axes[2]&&p.space.axes[1]!=p.space.axes[2],"Duplicate 3D axes");
                    require(a.at(12).is_array()&&a.at(12).size()==26,"Invalid slice coordinates");
                    for(int j=0;j<26;j++)p.space.fixed[j]=number(a.at(12).at(j),-100000,100000);
                    p.space.yaw=number(a.at(13),-6.284f,6.284f);p.space.pitch=number(a.at(14),-1.48f,1.48f);
                    p.space.panX=number(a.at(15),-.85f,.85f);p.space.panY=number(a.at(16),-.85f,.85f);
                }
                v.plotOptions[id]=p;
            }
        }
        require(j.at("scroll").is_array()&&j.at("scroll").size()<=10000,"Invalid scroll state");
        for(auto& row:j.at("scroll")){
            int a=integer(row.at(0),-100000000,100000000),b=integer(row.at(1),-1000,1000000);
            float x=number(row.at(2),-100000,100000);v.scroll[{a,b}]={x,x};
        }
        return v;
    }
    static SceneJson encode(const MathDocument& d,const Str& statement,const Str& lean,
                            const std::vector<ProofStep>& draft,int currentStep,const std::map<int,View>& windows){
        const auto& w=d.w;
        const auto& names=d.names;
        const auto& nodeTex=d.nodeTex;
        const auto& edgeTex=d.edgeTex;
        const auto& samples=d.samples;
        const auto& properties=d.properties;
        const auto& ownedBasis=d.ownedBasis;
        const auto& derived=d.derived;
        const auto& auxiliary=d.auxiliary;
        const auto& curried=d.curried;
        const auto& object=d.object;
        const auto& arrow=d.arrow;
        const auto& target=d.target;
        const auto& snakeLink=d.snakeLink;
        const auto& layout=d.layout;
        const auto& ratio=d.ratio;
        const auto& computed=d.computed;
        const auto& categories=d.categories;
        const auto& elementPins=d.elementPins;
        const auto& analysisLab=d.analysisLab;
        const auto& groupExampleChoice=d.groupExampleChoice;
        const auto& shownBasis=d.shownBasis;
        const auto& nodes=d.nodes;
        const auto& edges=d.edges;
        const auto& chain=d.chain;
        const auto& ends=d.ends;
        const auto& polys=d.polys;
        const auto& bindings=d.bindings;
        const auto& views=d.views;

        auto isNode=[&](int k){return w.objects.contains(k);};
        auto isArrow=[&](int k){return w.arrows.contains(k);};
        SceneJson js={{"names",keepIds(names,isNode)},{"nodeTex",keepIds(nodeTex,isNode)},
            {"edgeTex",keepIds(edgeTex,isArrow)},{"samples",keepIds(samples,isNode)},{"properties",keepIds(properties,isArrow)},
            {"ownedBasis",keepIds(ownedBasis,[&](int k){return isNode(k)&&isNode(ownedBasis.at(k));})},
            {"shownBasis",SceneJson::array()},{"derived",keepIds(derived,[&](int k){return isNode(k)&&isArrow(derived.at(k).first);})},
            {"auxiliary",keepIds(auxiliary,[&](int k){return isNode(k)&&isArrow(auxiliary.at(k));})},
            {"curried",keepIds(curried,[&](int k){return isArrow(k)&&isArrow(curried.at(k));})},
            {"object",isNode(object)?object:0},{"arrow",isArrow(arrow)?arrow:0},{"target",isNode(target)?target:0},
            {"nodes",SceneJson::array()},{"edges",SceneJson::array()},{"chain",SceneJson::array()},{"snakeLink",isArrow(snakeLink)?snakeLink:0},
            {"ends",SceneJson::array()},{"polys",SceneJson::array()},{"bindings",SceneJson::array()},
            {"layout",layout},{"ratio",ratio},{"computed",computed},{"views",SceneJson::array()},{"windows",SceneJson::array()},
            {"statement",statement},{"lean",lean},
            {"proof",SceneJson::array()},{"currentStep",currentStep},
            {"categoryRecords",CategoryDiagram::encode(categories,w)}};
        js["historicalEnds"]=SceneJson::array();
        for(int k:d.historicalEnds)if(isNode(k))js["historicalEnds"].push_back(k);
        js["elementPins"]=SceneJson::array();
        for(auto& pin:elementPins)if(ElementProbes::canonical(w,pin.object,pin.value))
            js["elementPins"].push_back({pin.object,pin.slot,pin.value.coordinates,pin.value.scalar?SceneJson(*pin.value.scalar):SceneJson(nullptr),pin.value.tuple});
        js["analysisLab"]=AnalysisLab::encode(analysisLab,w);
        js["groupExampleChoice"]=groupExampleChoice;
        for(int k:shownBasis)if(isNode(k)&&ownedBasis.contains(k))js["shownBasis"].push_back(k);
        for(int k:nodes)if(isNode(k))js["nodes"].push_back(k);
        for(int k:edges)if(isArrow(k))js["edges"].push_back(k);
        for(int k:chain)if(isArrow(k))js["chain"].push_back(k);
        for(auto& [k,e]:ends)if(isArrow(k)&&(!e.kernel||isArrow(e.kernel))&&(!e.cokernel||isArrow(e.cokernel)))
            js["ends"].push_back({k,e.kernel,e.cokernel,e.showKernel,e.showCokernel});
        for(auto& [k,p]:polys)if(isNode(k))js["polys"].push_back({k,std::vector<int>(p.a,p.a+4),std::vector<int>(p.b,p.b+4),p.x,p.op});
        for(auto& b:bindings){
            Map ids;for(int k:b.arrows)if(isArrow(k))ids.push_back(k);
            auto compare=b.equality;if(!isArrow(compare.first)||!isArrow(compare.second))compare={};
            js["bindings"].push_back({ids,b.witness,int(b.evidence),compare});
        }
        for(auto& v:views)js["views"].push_back(saveView(v));for(auto& [k,v]:windows)js["windows"].push_back(saveView(v));
        auto proof=[&](const ProofStep& p){js["proof"].push_back({p.reason,p.tex,isNode(p.node)?p.node:0,isArrow(p.map)?p.map:0});};
        for(auto& p:draft)proof(p);
        return MathSceneIO::document(w,std::move(js));
    }
    struct LoadedScene {
        MathDocument doc;
        Str claim,lean;
        std::vector<ProofStep> proof;
        int step=0;
        std::vector<View> extra;
    };
    static LoadedScene decodeScene(const SceneJson& j){
        using namespace MathSceneIO;
        LoadedScene out;auto& d=out.doc;d.w=decode(j);
        auto& m=j.at("document");
        if(m.contains("categoryRecords"))d.categories=CategoryDiagram::decode(m.at("categoryRecords"),d.w);
        if(m.contains("elementPins")){
            auto& pins=m.at("elementPins");require(pins.is_array()&&pins.size()<=ElementProbes::maxPins,"Invalid element probes");
            std::set<int> slots;
            for(auto& p:pins){require(p.is_array()&&(p.size()==4||p.size()==5),"Invalid probe record");int id=integer(p.at(0),1,100000000),slot=integer(p.at(1),0,ElementProbes::maxPins-1);
                integers(p.at(2),128,-100000000,100000000);ElementProbes::Value v{p.at(2).get<Map>(),{}};
                if(!p.at(3).is_null()){require(p.at(3).is_number(),"Invalid numerical probe");v.scalar=p.at(3).get<double>();}
                if(p.size()==5){require(p.at(4).is_array()&&p.at(4).size()<=52,"Invalid real tuple");for(auto& x:p.at(4)){require(x.is_number()&&std::isfinite(x.get<double>()),"Invalid tuple coordinate");v.tuple.push_back(x.get<double>());}}
                auto cv=ElementProbes::canonical(d.w,id,v);require(cv.has_value()&&slots.insert(slot).second,"Invalid or duplicate probe");
                // Old records encoded integral coordinates in R^n; normalize
                // those into the numerical tuple representation without loss.
                require(*cv==v||p.size()==4&&!cv->tuple.empty(),"Noncanonical probe value");
                require(std::none_of(d.elementPins.begin(),d.elementPins.end(),[&](auto& x){return x.object==id&&x.value==*cv;}),"Duplicate element probe");
                d.elementPins.push_back({id,slot,std::move(*cv)});
            }
        }
        if(m.contains("analysisLab"))d.analysisLab=AnalysisLab::decode(m.at("analysisLab"),d.w);
        if(m.contains("groupExampleChoice"))d.groupExampleChoice=integer(m.at("groupExampleChoice"),0,255);
        auto node=[&](int k){require(!k||d.w.objects.contains(k),"Unknown object in document");};
        auto arr=[&](int k){require(!k||d.w.arrows.contains(k),"Unknown arrow in document");};
        auto getMap=[&](auto& target,const char* key,const auto& check){
            const auto& input=m.at(key);require(input.is_array()&&input.size()<=4096,"Invalid metadata map");
            for(auto& item:input){
                int k=integer(item.at(0),1,100000000);check(k);
                using T=typename std::remove_reference_t<decltype(target)>::mapped_type;
                require(target.emplace(k,item.at(1).get<T>()).second,"Duplicate metadata ID");
            }
        };
        getMap(d.names,"names",node);getMap(d.nodeTex,"nodeTex",node);getMap(d.samples,"samples",node);getMap(d.edgeTex,"edgeTex",arr);
        getMap(d.properties,"properties",arr);for(auto& [k,p]:d.properties)require(p==0||p==1||p==2||p==3||p==7,"Invalid morphism property");
        getMap(d.ownedBasis,"ownedBasis",node);for(auto [k,v]:d.ownedBasis){node(v);require(v&&d.w.objects.at(v).freeBasis==k,"Invalid basis ownership");}
        getMap(d.derived,"derived",node);for(auto [k,v]:d.derived)arr(v.first);
        getMap(d.auxiliary,"auxiliary",node);for(auto [k,v]:d.auxiliary)arr(v);
        getMap(d.curried,"curried",arr);for(auto [k,v]:d.curried)arr(v);
        auto ids=[&](auto& target,const char* key,const auto& check){
            const auto& list=m.at(key);require(list.is_array()&&list.size()<=4096,"Invalid ID list");
            for(auto& val:list){int k=integer(val,1,100000000);check(k);if constexpr(requires{target.insert(k);})target.insert(k);else target.push_back(k);}
        };
        if(m.contains("historicalEnds")){ids(d.historicalEnds,"historicalEnds",node);for(int k:d.historicalEnds)require(!d.derived.contains(k)&&!d.auxiliary.contains(k),"Historical endpoint cannot be current");}
        ids(d.shownBasis,"shownBasis",node);for(int k:d.shownBasis)require(d.ownedBasis.contains(k),"Unknown hidden basis");
        ids(d.nodes,"nodes",node);ids(d.edges,"edges",arr);ids(d.chain,"chain",arr);
        for(size_t i=1;i<d.chain.size();i++)require(d.w.arrows.at(d.chain[i-1]).to==d.w.arrows.at(d.chain[i]).from,"Disconnected chain");
        for(auto& row:m.at("ends")){
            int k=integer(row.at(0),1,100000000),a=integer(row.at(1),0,100000000),b=integer(row.at(2),0,100000000);
            arr(k);arr(a);arr(b);require(d.ends.emplace(k,Ends{a,b,row.at(3).get<bool>(),row.at(row.size()>4?4:3).get<bool>()}).second,"Duplicate kernel/cokernel");
            if(a)require(d.w.arrows.at(a).to==d.w.arrows.at(k).from,"Invalid kernel endpoint");
            if(b)require(d.w.arrows.at(b).from==d.w.arrows.at(k).to,"Invalid cokernel endpoint");
        }
        for(auto& row:m.at("polys")){
            int k=integer(row.at(0),1,100000000);node(k);Polynomial p;
            integers(row.at(1),4,-1000,1000);integers(row.at(2),4,-1000,1000);
            require(row.at(1).size()==4&&row.at(2).size()==4,"Invalid polynomial editor");
            for(int i=0;i<4;i++){p.a[i]=row.at(1).at(i).get<int>();p.b[i]=row.at(2).at(i).get<int>();}
            p.x=integer(row.at(3),-100,100);p.op=integer(row.at(4),0,2);d.polys[k]=p;
        }
        for(auto& row:m.at("bindings")){
            AtlasSemantics::Step b;integers(row.at(0),4096,1,100000000);b.arrows=row.at(0).get<Map>();for(int k:b.arrows)arr(k);
            b.witness=row.at(1).get<Str>();b.evidence=AtlasSemantics::Evidence(integer(row.at(2),0,int(AtlasSemantics::Evidence::Mismatch)));
            b.equality=row.at(3).get<std::pair<int,int>>();arr(b.equality.first);arr(b.equality.second);d.bindings.push_back(std::move(b));
        }
        d.object=integer(m.at("object"),0,100000000);d.arrow=integer(m.at("arrow"),0,100000000);d.target=integer(m.at("target"),0,100000000);
        d.snakeLink=integer(m.at("snakeLink"),0,100000000);node(d.object);node(d.target);arr(d.arrow);arr(d.snakeLink);
        if(!d.w.objects.empty()&&!d.object)d.object=d.w.objects.begin()->first;
        if(!d.target)d.target=d.object;
        require(!d.arrow||d.w.arrows.at(d.arrow).from==d.object,"Invalid selected arrow");
        d.layout=integer(m.at("layout"),0,3);d.ratio=number(m.at("ratio"),.2f,.8f);d.computed=m.at("computed").get<bool>();
        require(m.at("views").is_array()&&m.at("views").size()==4,"Invalid panel layout");
        for(int i=0;i<4;i++)d.views[i]=loadView(m.at("views").at(i));
        require(m.at("windows").is_array()&&m.at("windows").size()<=16,"Too many extra windows");
        for(auto& row:m.at("windows"))out.extra.push_back(loadView(row));
        text(m.at("statement"));text(m.at("lean"));out.claim=m.at("statement").get<Str>();out.lean=m.at("lean").get<Str>();
        require(m.at("proof").is_array()&&m.at("proof").size()>=1&&m.at("proof").size()<=1000,"Invalid proof steps");
        for(auto& row:m.at("proof")){
            text(row.at(0));text(row.at(1));ProofStep p{row.at(0).get<Str>(),row.at(1).get<Str>(),integer(row.at(2),0,100000000),integer(row.at(3),0,100000000)};
            node(p.node);arr(p.map);out.proof.push_back(std::move(p));
        }
        out.step=integer(m.at("currentStep"),0,int(out.proof.size())-1);return out;
    }
};
