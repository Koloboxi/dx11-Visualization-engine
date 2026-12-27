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
        auto mixedFinite=Categorical::construct(w,{a,ri},Categorical::Product);
        auto mixedSpec=productSpec(w,mixedFinite.object);assert(mixedSpec&&!mixedSpec->finite&&!mixedSpec->coordinate);
        auto freeKnownArrow=w.freeGroup(ni);
        int freeKnown=w.arrows.at(freeKnownArrow).to;
        Algebra::Group any=finite(1);any.kind=Kind::Abstract;any.tex="S";
        auto freeUnknownArrow=w.freeGroup(w.add(any));
        int freeUnknown=w.arrows.at(freeUnknownArrow).to;
        auto freeMix=Categorical::construct(w,{freeUnknown,freeKnown},Categorical::Product);
        auto freeSpec=productSpec(w,freeMix.object);assert(freeSpec&&!freeSpec->finite);
        auto cart=FiniteDiagram::buildLimit(w,{{ri,ri2},{}},Morph::Function);
        auto coord=productSpec(w,cart.object);assert(coord&&coord->coordinate&&!coord->finite);

        MathSandbox s; s.w=w;s.selectNode(r.object);s.views[0]={MathDocument::Ribbons};
        s.views[0].stackedProducts=true;s.views[0].scroll[{r.object,-80}]={5,5};
        auto j=s.sceneJson();auto loaded=s.decodeScene(j);
        assert(loaded.doc.views[0].stackedProducts&&loaded.doc.views[0].scroll.at({r.object,-80}).goal==5);
        auto saved=MathSandbox::saveView(s.views[0]);saved.erase("stackedProducts");assert(MathSandbox::loadView(saved).stackedProducts);

        // Large carriers replace only the remote arc with a single
        // non-element ellipsis, while phase scrolling changes real labels.
        auto big=productDrum(37,12,0,0,0,330,12);
        assert(big.slots.size()<37&&big.slots.front().value<0);
        assert(std::abs(big.slots.front().x)<1e-3&&big.slots.front().y<0);
        std::set<int> largeValues;
        for(auto& slot:big.slots)if(slot.value>=0)assert(largeValues.insert(slot.value).second);
        assert(largeValues.contains(12));
        auto turned=productDrum(37,13,0,0,0,330,12);assert(turned.slots.back().value==13);
        assert(productDrum(4,0,0,0,0,330,12).radius<big.radius);
        // A complete rotation never raises a rear slot by more than
        // half a cell height. Front and back can overlap at the same x.
        for(float hh:{5.f,12.f,18.f})for(int n:{1,2,3,4,6,10,37})
        for(float phase:{-.49f,-.2f,0.f,.2f,.49f}){
            auto drum=productDrum(n,0,phase,0,17,338,hh);
            assert(drum.depth==(n==1?0.f:hh*.5f));
            float front=17+drum.depth;
            for(auto& c:drum.slots){
                assert(c.hw==productPitch(338)*.47f&&c.hh==hh);
                assert(front-c.y>=-.001f&&front-c.y<=hh+.001f);
            }
            if(n>1&&n%2==0&&phase==0)
                assert(std::abs(drum.slots.back().y-drum.slots.front().y-hh)<.001f);
        }
        auto& io=ImGui::GetIO();std::optional<ElementProbes::Value> pinned;
        MathDocument::View v{MathDocument::Ribbons};v.stackedProducts=true;v.scroll[{r.object,-80}]={5,5};
        Slice slice;slice.objects.insert(r.object);
        auto label=[&](int i){return i==r.object?std::string("A\\times B"):i==a?std::string("A"):std::string("B");};
        float width=338.f; // same width as the isolated one-node layout
        ImVec2 hit,footerHit,overlapHit;Map overlapTuple;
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
                assert(product.productLayers[0].slots.size()==4&&product.productLayers[1].slots.size()==6);
                assert(product.productLayers[0].radius<product.productLayers[1].radius);
                assert(product.productRowStep==2*product.productHH+4);
                assert(std::abs(product.productLayers[1].y+product.productLayers[1].depth-product.productLayers[0].y-product.productLayers[0].depth-product.productRowStep)<1e-4);
                // Compact upper and lower drum footprints overlap.
                // Find a genuine overlap and click through the normal live
                // diagram below: upper z-order must win.
                auto& upperSlots=product.productLayers[0].slots;
                for(auto it=upperSlots.rbegin();it!=upperSlots.rend();++it)for(auto& lower:product.productLayers[1].slots){
                    const auto& upper=*it;
                    float l=std::max(upper.x-upper.hw,lower.x-lower.hw),r=std::min(upper.x+upper.hw,lower.x+lower.hw);
                    float t=std::max(upper.y-upper.hh,lower.y-lower.hh),b=std::min(upper.y+upper.hh,lower.y+lower.hh);
                    if(r-l>3&&b-t>3&&overlapTuple.empty()){
                        overlapHit=c.at((l+r)*.5f,(t+b)*.5f);
                        overlapTuple=product.values[upper.tuple];
                    }
                }
                assert(!overlapTuple.empty());
                for(auto& row:product.productLayers){
                    std::set<int> seen;bool front=false,back=false;
                    for(auto& cell:row.slots){
                        assert(cell.hw==product.pitch*.47f&&cell.hh==product.productHH);
                        assert(seen.insert(cell.value).second);
                        auto tuple=productTuple(w,*p,product.values[cell.tuple][0]);
                        assert(tuple[row.factor]==cell.value);
                        const auto& factor=w.objects.at(p->factors[row.factor]);
                        assert(cell.label==factor.label(cell.value));
                        float ellipse=std::pow((cell.x-product.productCenter)/row.radius,2)+std::pow((cell.y-row.y)/row.depth,2);
                        assert(std::abs(ellipse-1)<1e-4);
                        front|=cell.y>row.y+1;back|=cell.y<row.y-1;
                    }
                    assert(front&&back&&seen.size()==size_t(p->sizes[row.factor]));
                }

                // Mixed finite/infinite products keep the finite circle
                // and a continuous horizontal real-number ribbon.
                Strip mixed;mixed.x=54;mixed.y=8;
                stackedRow(c,v,mixed,w,mix.object,mix.object,*symbolic,338,18,340,label);
                assert(mixed.productLayers[0].horizontal&&!mixed.productLayers[0].continuous);
                assert(mixed.productLayers[1].horizontal&&mixed.productLayers[1].continuous);
                assert(mixed.productLayers[0].radius==0&&mixed.productLayers[1].radius==0);
                assert(mixed.values.empty()); // no fabricated tuples
                Strip partiallyFinite;partiallyFinite.x=54;partiallyFinite.y=8;
                stackedRow(c,v,partiallyFinite,w,mixedFinite.object,mixedFinite.object,*mixedSpec,338,18,340,label);
                assert(!partiallyFinite.productLayers[0].horizontal&&partiallyFinite.productLayers[0].radius>0);
                assert(partiallyFinite.productLayers[0].slots.size()==4&&partiallyFinite.productLayers[1].horizontal);
                // Mixed finite/continuous front rows stay visibly distinct.
                assert(std::abs(partiallyFinite.productLayers[1].y-partiallyFinite.productLayers[0].y-
                    partiallyFinite.productLayers[0].depth-partiallyFinite.productRowStep)<1e-4);
                Strip freeProduct;freeProduct.x=54;freeProduct.y=8;
                v.scroll[{freeMix.object,-101}]={7,7};
                stackedRow(c,v,freeProduct,w,freeMix.object,freeMix.object,*freeSpec,338,18,340,label);
                assert(freeProduct.productLayers[0].horizontal&&freeProduct.productLayers[0].sampleCaption=="schematic words");
                assert(freeProduct.productLayers[1].horizontal&&freeProduct.productLayers[1].sampleCaption=="generator samples");
                assert(std::any_of(freeProduct.productLayers[1].slots.begin(),freeProduct.productLayers[1].slots.end(),[](auto& cell){return cell.label=="[6]";}));
                assert(freeProduct.values.empty());
                Strip target;target.cells=elements(w.objects.at(a));
                auto flow=connect(w,r.arrows[0],product,target);assert(flow.paths.size()==product.values.size());
                for(auto path:flow.paths)assert(path.to==product.values[path.from][0]%4);
                target.cells=elements(w.objects.at(b));flow=connect(w,r.arrows[1],product,target);
                for(auto path:flow.paths)assert(path.to==product.values[path.from][0]/4);
                int h=w.link(a,r.object,{5,6,7,8},false,Morph::Function);Strip origin;origin.cells=elements(w.objects.at(a));
                flow=connect(w,h,origin,product);assert(flow.paths.size()==4);
                for(auto path:flow.paths)assert(product.values[path.to]==Map{path.from+5});
                // Select a real back-facing cell on the first drum;
                // the second factor remains the current focus.
                auto slot=product.productLayers[0].cell(3);assert(slot&&slot->depth<0);
                assert(product.values[slot->tuple]==Map{7});
                // The nearest cell covers the lower half of the rear cell.
                hit=c.at(slot->x,slot->y-slot->hh*.5f);footerHit=c.at(product.productCenter,product.y+product.half+12);
            }
            diagram(c,w,slice,r.object,0,label,[](int i){return std::to_string(i);},
                [](int){return mint;},[](int){},v,[](int,const Map&,float,float,int,int){return false;},[](int){},
                {},[&](int node,ElementProbes::Value value){assert(node==r.object);pinned=value;});
            ImGui::End();ImGui::Render();assert(ImGui::GetDrawData()->TotalVtxCount>0);
        };
        frame(true);frame();
        io.AddMousePosEvent(overlapHit.x,overlapHit.y);frame();
        io.AddKeyEvent(ImGuiMod_Alt,true);frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();
        io.AddKeyEvent(ImGuiMod_Alt,false);frame();
        assert(pinned&&pinned->coordinates==overlapTuple);
        pinned.reset();
        io.AddMousePosEvent(hit.x,hit.y);frame();
        io.AddKeyEvent(ImGuiMod_Alt,true);frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();
        io.AddKeyEvent(ImGuiMod_Alt,false);frame();
        assert(pinned&&pinned->coordinates==Map{7}); // click the rear first-layer cell pins the full tuple
        auto tr=ElementProbes::trace(w,{r.object,0,*pinned});
        assert(tr.find(a,{{3},{}})&&tr.find(b,{{1},{}})); // other actual paths are allowed in the extended graph
        io.AddMousePosEvent(overlapHit.x,overlapHit.y);frame();
        io.AddMouseWheelEvent(0,-2);frame();auto spin=v.scroll.at({r.object,-100});
        assert(spin.goal==2&&spin.offset>0&&spin.offset<spin.goal);
        assert(v.scroll.at({r.object,-101}).goal==0);
        io.AddMousePosEvent(footerHit.x,footerHit.y);frame();io.AddMouseWheelEvent(0,-2);frame();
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
        std::cout<<"Stacked products: ordered and repeated factors; actual projected tuple links and rear-cell whole tuple pin; scroll; symbolic/coordinate carriers; Whole/Hybrid/isolated and scene roundtrip passed\n";
    }
};
int main(){
    ImGui::CreateContext();UiTheme::apply(false);auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1680,1000};io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;
    MathNotation::fonts();unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    SandboxTest::run();ImGui::DestroyContext();
}
