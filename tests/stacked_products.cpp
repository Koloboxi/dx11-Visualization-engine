class Scene;
#include "../source/graphics/gui/MathSandbox.h"
#include <cassert>
#include <iostream>

using namespace Algebra;
using namespace RibbonVisual;
static Group finite(int n){Group g{Kind::Cyclic,n,1};g.structure=Structure::Set;g.form=Form::Set;return g;}
static Group numeric(const std::string& base,int rank=1){auto g=finite(1);g.kind=Kind::Abstract;g.rank=rank;g.base=base;g.tex="\\mathbb{"+base+"}";return g;}

struct SandboxTest {
    static void run(){
        Workspace w;int a=w.add(finite(4)),b=w.add(finite(6));
        auto r=Categorical::construct(w,{a,b},Categorical::Product,{"A","B"});
        auto p=productSpec(w,r.object);assert(p&&p->finite&&p->count()==2);
        for(int i=0;i<24;i++)assert(productTuple(w,*p,i)==Map({i%4,i/4}));
        assert(p->projection(r.arrows[0])==0&&p->projection(r.arrows[1])==1);
        auto isolatedTrace=ElementProbes::trace(w,{r.object,0,{{7},{}}});
        assert(isolatedTrace.find(a,{{3},{}})&&isolatedTrace.find(b,{{1},{}})&&!isolatedTrace.find(r.object,{{3},{}}));
        assert(productWindow(24,7,90)==std::make_pair(17,7));
        auto square=FiniteDiagram::buildLimit(w,{{a,a},{}},Morph::Function);
        auto repeated=productSpec(w,square.object);assert(repeated&&repeated->finite&&productTuple(w,*repeated,9)==Map({1,2}));
        Group direct{Kind::Product,4,3};int q=w.add(direct);
        auto inherent=productSpec(w,q);assert(inherent&&inherent->cyclic&&productTuple(w,*inherent,10)==Map({2,2}));
        int arbitrary=w.add(finite(2));w.objects.at(arbitrary).labels={"(a,b)","(b,a)"};assert(!productSpec(w,arbitrary));
        auto f=w.link(a,b,{0,1,2,3},false,Morph::Function);
        auto constrained=FiniteDiagram::buildLimit(w,{{a,b},{{0,1,f}}},Morph::Function);assert(!productSpec(w,constrained.object));
        auto n=numeric("N"),real=numeric("R");int ni=w.add(n),ri=w.add(real),ri2=w.add(real);
        auto mix=Categorical::construct(w,{ni,ri},Categorical::Product);
        auto symbolic=productSpec(w,mix.object);assert(symbolic&&!symbolic->finite&&!symbolic->coordinate);
        auto cart=FiniteDiagram::buildLimit(w,{{ri,ri2},{}},Morph::Function);
        auto coord=productSpec(w,cart.object);assert(coord&&coord->coordinate&&!coord->finite);

        MathSandbox s; s.w=w;s.selectNode(r.object);s.views[0]={MathDocument::Ribbons};
        s.views[0].stackedProducts=true;s.views[0].scroll[{r.object,-80}]={5,5};
        auto j=s.sceneJson();auto loaded=s.decodeScene(j);
        assert(loaded.doc.views[0].stackedProducts&&loaded.doc.views[0].scroll.at({r.object,-80}).goal==5);
        auto saved=MathSandbox::saveView(s.views[0]);saved.erase("stackedProducts");assert(MathSandbox::loadView(saved).stackedProducts);

        auto& io=ImGui::GetIO();std::optional<ElementProbes::Value> pinned;
        MathDocument::View v{MathDocument::Ribbons};v.stackedProducts=true;v.scroll[{r.object,-80}]={5,5};
        Slice slice;slice.objects.insert(r.object);
        auto label=[&](int i){return i==r.object?std::string("A\\times B"):i==a?std::string("A"):std::string("B");};
        float width=338.f; // same width as the isolated one-node layout
        ImVec2 hit;
        auto frame=[&](bool inspect=false){
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({900,700});
            ImGui::Begin("stacked",nullptr,ImGuiWindowFlags_NoScrollWithMouse|ImGuiWindowFlags_NoScrollbar);
            ImVec2 center{450,350};
            MathSandbox::Canvas c{ImGui::GetWindowDrawList(),center,{io.MousePos.x-center.x,io.MousePos.y-center.y},500,460,1,true};
            if(inspect){
                Strip product;product.x=54;product.y=8;
                stackedRow(c,v,product,w,r.object,r.object,*p,width,18,340,label);
                assert(product.productLayers.size()==2&&product.values.front()==Map{5});
                for(int i=0;i<int(product.values.size());i++){
                    int x=product.values[i][0];auto t=productTuple(w,*p,x);
                    assert(product.productLayers[0].labels[i]==w.objects.at(a).label(t[0]));
                    assert(product.productLayers[1].labels[i]==w.objects.at(b).label(t[1]));
                }
                Strip target;target.cells=elements(w.objects.at(a));
                auto flow=connect(w,r.arrows[0],product,target);assert(flow.paths.size()==product.values.size());
                for(auto path:flow.paths)assert(path.to==product.values[path.from][0]%4);
                target.cells=elements(w.objects.at(b));flow=connect(w,r.arrows[1],product,target);
                for(auto path:flow.paths)assert(path.to==product.values[path.from][0]/4);
                int h=w.link(a,r.object,{5,6,7,8},false,Morph::Function);Strip origin;origin.cells=elements(w.objects.at(a));
                flow=connect(w,h,origin,product);assert(flow.paths.size()==4);
                for(auto path:flow.paths)assert(product.values[path.to]==Map{path.from+5});
                auto pos=product.pos(2);hit=c.at(pos.x,product.productLayers[1].y);
            }
            diagram(c,w,slice,r.object,0,label,[](int i){return std::to_string(i);},
                [](int){return mint;},[](int){},v,[](int,const Map&,float,float,int,int){return false;},[](int){},
                {},[&](int node,ElementProbes::Value value){assert(node==r.object);pinned=value;});
            ImGui::End();ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);
        };
        frame(true);frame();
        io.AddMousePosEvent(hit.x,hit.y);frame();
        io.AddKeyEvent(ImGuiMod_Alt,true);frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();
        io.AddKeyEvent(ImGuiMod_Alt,false);frame();
        assert(pinned&&pinned->coordinates==Map{7}); // click on second layer pins whole tuple, not just component 1
        auto tr=ElementProbes::trace(w,{r.object,0,*pinned});
        assert(tr.find(a,{{3},{}})&&tr.find(b,{{1},{}})); // other actual paths are allowed in the extended graph
        io.AddMouseWheelEvent(0,-2);frame();auto spin=v.scroll.at({r.object,-101});
        assert(spin.goal==2&&spin.offset>0&&spin.offset<spin.goal);
        assert(v.scroll.at({r.object,-100}).goal==0);
        io.AddMousePosEvent(hit.x,350+8+29+12);frame();io.AddMouseWheelEvent(0,-2);frame();
        auto shift=v.scroll.at({r.object,-80});assert(shift.goal==7&&shift.offset>5&&shift.offset<7);
        // Same renderer under actual whole/Hybrid product UI, save/load and
        // a symbolic product, preserving discrete and continuous semantics.
        s.w=w;s.selectNode(r.object);s.layout=0;s.views[0]={MathDocument::Ribbons};
        s.views[0].stackedProducts=true;s.views[0].whole=true;s.views[0].plotMode=MapPlot::Hybrid;
        io.AddMousePosEvent(-FLT_MAX,-FLT_MAX);auto full=[&](){ImGui::NewFrame();s.Draw(0);ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);};
        full();full();
        s.views[0].whole=false;s.views[0].plotMode=MapPlot::Bands;full();
        s.selectNode(mix.object);full();s.selectNode(cart.object);full();
        s.views[0].stackedProducts=false;full();
        std::cout<<"Stacked products: ordered and repeated factors; actual projected tuple links and pinned column click; scroll; symbolic/coordinate carriers; Whole/Hybrid/isolated and scene roundtrip passed\n";
    }
};
int main(){
    ImGui::CreateContext();UiTheme::apply(false);auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;
    MathNotation::fonts();unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    SandboxTest::run();ImGui::DestroyContext();
}
