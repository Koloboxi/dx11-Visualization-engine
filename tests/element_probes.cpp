class Scene;
#include "../source/graphics/gui/MathSandbox.h"
#include "../source/graphics/imgui/imgui_internal.h"
#include <cassert>
#include <cstdio>

namespace EP=ElementProbes;
using namespace Algebra;
static Group finite(int n){Group g{Kind::Cyclic,n,1};g.structure=Structure::Set;g.form=Form::Set;return g;}
static Group real(){auto g=finite(1);g.kind=Kind::Abstract;g.rank=1;g.base="R";g.tex="\\mathbb{R}";return g;}
static void traces(){
    Workspace w;int a=w.add(finite(4)),b=w.add(finite(3)),c=w.add(finite(2));
    int f=w.link(a,b,{0,1,1,2},false,Morph::Function),g=w.link(b,c,{0,1,1},false,Morph::Function),h=w.combine(f,g);
    EP::Value one{{1},{}},two{{2},{}},three{{3},{}};
    auto t=EP::trace(w,{a,0,one});
    assert(t.find(a,one)&&!t.find(a,two)&&t.find(b,one)&&t.find(c,one)); // no forward then reverse sibling
    assert(t.count==3&&t.arrows.contains(h)&&!t.sampled&&!t.truncated&&!t.canReverse(b,one));
    t=EP::trace(w,{c,0,one});assert(t.find(a,one)&&t.find(a,two)&&t.find(a,three)&&!t.find(a,{{0},{}}));
    assert(t.find(b,one)&&t.find(b,two)&&t.count==6&&t.canReverse(b,one));
    auto next=w.arrows.at(f);next.image={1,0,0,2};w.replace(f,next);
    t=EP::trace(w,{c,0,one});assert(!t.find(a,one)&&!t.find(a,two)&&t.find(a,{{0},{}})&&t.find(a,three));
    std::vector<EP::Pin> pins;assert(EP::toggle(pins,w,a,one)&&EP::toggle(pins,w,a,two));
    assert(pins.size()==2&&pins[0].slot!=pins[1].slot);assert(EP::toggle(pins,w,a,one)&&pins.size()==1&&pins[0].slot==1);
    assert(!EP::toggle(pins,w,a,{{99},{}}));
    auto zero=real();int r=w.add(zero),s=w.add(zero),u=w.add(zero);
    int square=w.byRule(r,s,Morph::Function,{}),plus=w.byRule(s,u,Morph::Function,{});w.arrows.at(square).formula=RealMath::Formula("x^2");w.arrows.at(plus).formula=RealMath::Formula("x+1");
    w.combine(square,plus);
    auto four=*EP::scalar(w,s,4);t=EP::trace(w,{s,0,four});
    assert(t.sampled&&t.find(r,*EP::scalar(w,r,-2))&&t.find(r,*EP::scalar(w,r,2))&&t.find(u,*EP::scalar(w,u,5)));
    assert(!t.find(r,*EP::scalar(w,r,0)));
    t=EP::trace(w,{r,0,*EP::scalar(w,r,2)});assert(!t.find(r,*EP::scalar(w,r,-2))&&t.find(u,*EP::scalar(w,u,5)));
    w.arrows.at(square).formula=RealMath::Formula("1/x");
    t=EP::trace(w,{r,0,*EP::scalar(w,r,0)});assert(!t.nodes.contains(s));
    auto n=real();n.base="N";n.tex="\\mathbb{N}";int ni=w.add(n);assert(!EP::scalar(w,ni,-1)&&!EP::scalar(w,ni,.5));
    auto graph=FiniteDiagram::graph(w,square,"f",zero.tex,zero.tex);assert(!EP::scalar(w,graph.object,0));
    auto point=EP::scalar(w,graph.object,2);assert(point);auto trace=EP::trace(w,{graph.object,0,*point});
    assert(trace.find(r,*EP::scalar(w,r,2))&&trace.find(s,*EP::scalar(w,s,.5)));
    auto z=real();z.base="Z";z.rank=2;int z1=w.add(z),z2=w.add(z);int lin=w.byRule(z1,z2,Morph::Function,{{1,0},{0,2}});
    auto latticeGraph=FiniteDiagram::graph(w,lin,"u","Z2","Z2");auto lp=EP::graphPoint(w,latticeGraph.object,{{3,4},{}});assert(lp&&lp->coordinates==Map({3,4,3,8}));
    assert(!EP::discrete(w,latticeGraph.object,{3,4,3,7}));auto lt=EP::trace(w,{latticeGraph.object,0,*lp});
    assert(lt.find(z1,{{3,4},{}})&&lt.find(z2,{{3,8},{}}));lt=EP::trace(w,{z1,0,{{3,4},{}}});assert(lt.find(latticeGraph.object,*lp));
    auto free=finite(1);free.kind=Kind::Abstract;free.freeWord=true;free.rank=2;
    int fr=w.add(free);auto reduced=EP::discrete(w,fr,{1,-1,2});assert(reduced&&reduced->coordinates==Map{2});
    assert(!EP::discrete(w,fr,{3}));
    int finiteGroup=w.add(Group{Kind::Cyclic,2,1});int wordMap=w.byRule(fr,finiteGroup,Morph::Group,{{1},{1}});
    auto words=EP::trace(w,{finiteGroup,0,{{1},{}}});assert(words.sampled&&words.find(fr,{{1},{}})&&words.find(fr,{{2},{}})&&words.find(fr,{{1,2,1},{}})&&!words.find(fr,{{1,2},{}}));
    auto latticeInverse=EP::trace(w,{z2,0,{{1,2},{}}});assert(latticeInverse.sampled&&latticeInverse.find(z1,{{1,1},{}}));
    // A nonlinear real surface, vector-valued curve and their composite.
    auto r2=real();r2.rank=2;int twoD=w.add(r2),oneD=w.add(real()),curveSource=w.add(real());
    int surface=w.byRule(twoD,oneD,Morph::Function,{}),curve=w.byRule(curveSource,twoD,Morph::Function,{});
    w.arrows.at(surface).coordinateFormulas={RealMath::Formula("x1^2+x2",2)};
    w.arrows.at(curve).coordinateFormulas={RealMath::Formula("x1/2"),RealMath::Formula("x1+0.25")};
    int composition=w.combine(curve,surface);
    auto realPoint=EP::realTuple(w,twoD,{.25,1.5});assert(realPoint&&realPoint->tuple==std::vector<double>({.25,1.5}));
    auto surfaceValue=EP::image(w,surface,*realPoint);assert(surfaceValue&&surfaceValue->numerical&&surfaceValue->value.scalar==1.5625);
    auto cv=EP::image(w,curve,*EP::scalar(w,curveSource,.75));assert(cv&&cv->numerical&&cv->value.tuple==std::vector<double>({.375,1.}));
    auto composed=EP::image(w,composition,*EP::scalar(w,curveSource,.75));assert(composed&&composed->value.scalar==1.140625);
    auto realGraph=FiniteDiagram::graph(w,surface,"s","R2","R");auto gp=EP::graphPoint(w,realGraph.object,*realPoint);
    assert(gp&&gp->tuple==std::vector<double>({.25,1.5,1.5625}));assert(!EP::realTuple(w,realGraph.object,{.25,1.5,1.5}));
    auto tr=EP::trace(w,{realGraph.object,0,*gp});assert(tr.find(twoD,*realPoint)&&tr.find(oneD,*EP::scalar(w,oneD,1.5625)));
    auto ambient=EP::realTuple(w,realGraph.product,gp->tuple);assert(ambient&&tr.find(realGraph.product,*ambient));auto back=EP::trace(w,{realGraph.product,0,*ambient});assert(back.find(realGraph.object,*gp));
    auto rt=EP::trace(w,{oneD,0,*EP::scalar(w,oneD,1.5625)});assert(rt.unknown); // no complete R² inverse invented
    assert(!EP::realTuple(w,twoD,{.25})&&!EP::realTuple(w,twoD,{.25,INFINITY})&&!EP::realTuple(w,ni,{2.25}));
    assert(EP::discrete(w,twoD,{2,3})->tuple==std::vector<double>({2,3}));
    // Five-input slice: a hidden coordinate changed, even though its formula
    // is independent of it and its three projected coordinates coincide.
    auto r5=real();r5.rank=5;int five=w.add(r5);int high=w.byRule(five,oneD,Morph::Function,{});w.arrows.at(high).coordinateFormulas={RealMath::Formula("x1+x2",5)};
    auto opt=MapPlot::defaults(w,high);opt.space.enabled=true;opt.space.axes={0,1,5};opt.space.fixed[2]=.125;opt.space.fixed[3]=-.75;opt.space.fixed[4]=.5;
    auto d=MapPlot::build(w,high,opt);assert(d.spatial&&d.xdim==5);auto sample=std::find_if(d.points.begin(),d.points.end(),[&](auto& p){return MapPlot::visible(p,d);});assert(sample!=d.points.end());
    auto input=EP::pointValue(w,five,*sample,false,d.xdim),output=EP::pointValue(w,oneD,*sample,true,d.ydim);assert(input&&output&&EP::projectedPoint(w,d,*input,*output));
    auto changed=input->tuple;changed[3]+=.25;auto changedInput=EP::realTuple(w,five,changed);assert(changedInput&&!EP::onSlice(w,d,*changedInput)&&!EP::projectedPoint(w,d,*changedInput,*output));
    std::puts("Probe trace: exact finite images and preimages, no mixed directions, recomputed composites, numeric roots and poles, full real tuples and surfaces, graph projections, slice identity, input validation");
}
struct SandboxTest {
    static void run(){
        auto& io=ImGui::GetIO();MathSandbox s;
        auto frame=[&](){ImGui::NewFrame();s.Draw(0);ImGui::Render();};frame();frame();
        s.w={};s.nodes.clear();s.edges.clear();s.names.clear();s.nodeTex.clear();s.edgeTex.clear();s.elementPins.clear();
        int a=s.w.add(finite(4)),b=s.w.add(finite(3)),c=s.w.add(finite(2));
        int f=s.w.link(a,b,{0,1,1,2},false,Morph::Function),g=s.w.link(b,c,{0,1,1},false,Morph::Function);
        s.w.combine(f,g);s.selectArrow(f);s.layout=0;s.views[0]={MathDocument::Ribbons};s.views[0].plotMode=MapPlot::Plot;
        frame();frame();auto& v=s.views[0];assert(v.plotRects.contains(f));
        auto pinPlot=[&](int input){
            auto d=MapPlot::build(s.w,f,v.plotOptions.at(f));auto r=v.plotRects.at(f);
            auto point=std::find_if(d.points.begin(),d.points.end(),[&](auto& p){return p.valid&&p.input==Map{input};});assert(point!=d.points.end());
            float x=r[0]+37+(point->x-d.lo)/(d.hi-d.lo)*(r[2]-r[0]-49),y=r[3]-32-(point->y-d.bottom)/(d.top-d.bottom)*(r[3]-r[1]-58);
            io.AddMousePosEvent(x,y);frame();io.AddKeyEvent(ImGuiMod_Alt,true);frame();io.AddMouseButtonEvent(0,true);frame();
            io.AddMouseButtonEvent(0,false);frame();io.AddKeyEvent(ImGuiMod_Alt,false);frame();
        };
        pinPlot(1);assert(s.elementPins.size()==1&&s.elementPins[0].object==a&&s.elementPins[0].value.coordinates==Map{1});
        pinPlot(2);assert(s.elementPins.size()==2&&s.elementPins[0].slot!=s.elementPins[1].slot);
        auto serialized=s.sceneJson();auto loaded=s.decodeScene(serialized);assert(loaded.doc.elementPins==s.elementPins);
        auto old=serialized;old["document"].erase("elementPins");assert(s.decodeScene(old).doc.elementPins.empty());
        auto invalid=serialized;invalid["document"]["elementPins"][0][2][0]=999;bool rejected=false;try{s.decodeScene(invalid);}catch(...){rejected=true;}assert(rejected);
        // Same pins visible after changing selected pane and projection; actual
        // ImGui vertex colors confirm both independent highlight palettes.
        auto paletteVisible=[&](){std::set<ImU32> colors;auto* d=ImGui::GetDrawData();for(int i=0;i<d->CmdListsCount;i++)for(auto& p:d->CmdLists[i]->VtxBuffer)if((p.col>>24)>0)colors.insert(p.col&0xffffff);return colors.contains(EP::color(0)&0xffffff)&&colors.contains(EP::color(1)&0xffffff);};
        io.AddMousePosEvent(-FLT_MAX,-FLT_MAX);frame();assert(paletteVisible());
        v.whole=true;v.plotMode=MapPlot::Hybrid;frame();assert(paletteVisible());
        v.mode=MathDocument::Diagram;frame();assert(paletteVisible());
        v.mode=MathDocument::Table;s.selectNode(a);frame();assert(paletteVisible());
        v.mode=MathDocument::Cayley;frame();assert(paletteVisible());
        // Exercise the real multiplication table and Cayley rendering (not
        // merely the set-element fallback in those two views).
        s.w={};s.elementPins.clear();s.nodes.clear();s.edges.clear();s.names.clear();s.nodeTex.clear();s.edgeTex.clear();
        int group=s.w.add(Group{Kind::Cyclic,6,1});s.selectNode(group);s.toggleProbe(group,{{1},{}});s.toggleProbe(group,{{4},{}});
        v.mode=MathDocument::Table;frame();assert(paletteVisible());v.mode=MathDocument::Cayley;frame();assert(paletteVisible());
        // Save/load restores both colors and elements. A fresh document does not inherit them.
        s.installScene(std::move(loaded));frame();assert(s.elementPins.size()==2);
        MathSandbox fresh;assert(fresh.elementPins.empty());
        // Real UI interaction: choose an actual nonintegral sample on a 3D
        // surface. Screen location is exactly that used by the renderer.
        s.w={};s.elementPins.clear();s.nodes.clear();s.edges.clear();s.names.clear();s.nodeTex.clear();s.edgeTex.clear();
        auto r2=real();r2.rank=2;int a2=s.w.add(r2),b1=s.w.add(real()),c1=s.w.add(real());
        int surface=s.w.byRule(a2,b1,Morph::Function,{}),curve=s.w.byRule(c1,a2,Morph::Function,{});
        s.w.arrows.at(surface).coordinateFormulas={RealMath::Formula("sin(x1)+x2^2",2)};
        s.w.arrows.at(curve).coordinateFormulas={RealMath::Formula("x1/2"),RealMath::Formula("sin(x1)")};
        s.w.combine(curve,surface);s.selectArrow(surface);s.layout=0;s.views[0]={MathDocument::Ribbons};s.views[0].plotMode=MapPlot::Plot;
        frame();frame();auto& spatial=s.views[0];assert(spatial.plotRects.contains(surface));
        auto clickSpatial=[&](int arrowId){
            auto d=MapPlot::build(s.w,arrowId,spatial.plotOptions.at(arrowId));assert(d.spatial);
            auto r=spatial.plotRects.at(arrowId);MapPlot::Box box{0,0,r[2]-r[0],r[3]-r[1]};
            auto point=std::find_if(d.points.begin(),d.points.end(),[&](auto& p){if(!p.valid||p.realInput.empty())return false;auto q=MapPlot::screenPoint(d,box,p);auto nearest=MapPlot::nearest(d,box,q.x,q.y,12.f);return nearest&&&d.points[*nearest]==&p&&std::any_of(p.realInput.begin(),p.realInput.end(),[](double x){return x!=std::floor(x);});});
            assert(point!=d.points.end());auto q=MapPlot::screenPoint(d,box,*point);float x=(r[0]+r[2])*.5f+q.x,y=(r[1]+r[3])*.5f+q.y;
            io.AddMousePosEvent(x,y);frame();io.AddKeyEvent(ImGuiMod_Alt,true);frame();io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();io.AddKeyEvent(ImGuiMod_Alt,false);frame();
            return point->realInput;
        };
        auto chosen=clickSpatial(surface);assert(s.elementPins.size()==1&&s.elementPins[0].object==a2&&s.elementPins[0].value.tuple==chosen);
        auto stored=s.decodeScene(s.sceneJson());assert(stored.doc.elementPins==s.elementPins);
        auto legacy=s.sceneJson();auto& oldPin=legacy["document"]["elementPins"][0];oldPin.erase(oldPin.end()-1);oldPin[2]=Map{2,3};assert(s.decodeScene(legacy).doc.elementPins[0].value.tuple==std::vector<double>({2,3}));
        auto bad=s.sceneJson();bad["document"]["elementPins"][0][4]=std::vector<double>{.5};bool reject=false;try{s.decodeScene(bad);}catch(...){reject=true;}assert(reject);
        s.selectArrow(curve);frame();frame();auto parameter=clickSpatial(curve);assert(s.elementPins.size()==2&&s.elementPins[1].object==c1&&s.elementPins[1].value.scalar==parameter.front());
        auto computed=s.w.evaluateCoordinates(curve,parameter);assert(computed&&s.elementTraces[1].find(a2,*EP::realTuple(s.w,a2,*computed)));
        io.AddMousePosEvent(-FLT_MAX,-FLT_MAX);frame();bool curveColor=false;auto* draw=ImGui::GetDrawData();for(int i=0;i<draw->CmdListsCount;i++)for(auto& p:draw->CmdLists[i]->VtxBuffer)curveColor|=(p.col>>24)>0&&(p.col&0xffffff)==(EP::color(1)&0xffffff);assert(curveColor);
        std::puts("Spatial probe UI: actual non-integral R² surface and R→R² curve Alt-click; complete tuple persistence and legacy migration");
        std::puts("Probe UI: Alt-click on actual plotted points, two simultaneous colors, cross-view highlights, roundtrip and old-scene compatibility");
    }
};
int main(){traces();ImGui::CreateContext();UiTheme::apply(false);auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;MathNotation::fonts();unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);SandboxTest::run();ImGui::DestroyContext();}
