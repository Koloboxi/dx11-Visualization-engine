// The production graphics header already declares the 3D ::Scene.
class Scene;
#include "../source/graphics/gui/MathSandbox.h"
#include "../source/graphics/gui/TabStripWindow.h"
#include <cassert>
#include "../source/graphics/imgui/imgui_internal.h"

struct Tab {
    int id;
    std::string title = "Math sandbox";
    bool Busy() const { return false; }
};

void testTabs() {
    std::vector<std::unique_ptr<Tab>> tabs;
    Tab* active = nullptr;
    Tab* closed=nullptr;
    WindowChrome::Command caption=WindowChrome::None;
    auto frame = [&](bool focus=false) {
        ImGui::NewFrame();
        auto action = TabStripWindow::Draw(tabs,active,focus);
        ImGui::Render();
        caption=action.caption;
        closed=action.close;
        active = action.select;
    };
    frame(true);
    for (int i=1;i<=16;++i) {
        tabs.push_back(std::make_unique<Tab>(i));
        active = tabs.back().get();
        frame(true);
        frame();
        frame();
        assert(active==tabs.back().get());
    }
    auto& io=ImGui::GetIO();
    io.AddKeyEvent(ImGuiMod_Ctrl,true);
    io.AddKeyEvent(ImGuiKey_N,true);
    frame();
    assert(!active);
    io.AddKeyEvent(ImGuiKey_N,false);
    io.AddKeyEvent(ImGuiMod_Ctrl,false);
    frame(true);
    frame();
    assert(!active);
    active=tabs[3].get();
    frame(true);
    frame();
    io.AddKeyEvent(ImGuiMod_Ctrl,true);
    io.AddKeyEvent(ImGuiKey_W,true);
    frame();
    io.AddKeyEvent(ImGuiKey_W,false);
    io.AddKeyEvent(ImGuiMod_Ctrl,false);
    frame();
    assert(!closed && GImGui->OpenPopupStack.Size==1);
    auto popup=GImGui->OpenPopupStack[0].Window;
    io.AddMousePosEvent(popup->Pos.x+58,popup->Pos.y+popup->Size.y-17);
    frame();
    io.AddMouseButtonEvent(0,true);
    frame();
    io.AddMouseButtonEvent(0,false);
    frame();
    assert(closed==tabs[3].get());
    frame();
    assert(WindowChrome::dragLeft<WindowChrome::dragRight);
    float pitch=(io.DisplaySize.x-WindowChrome::dragRight)/3;
    for(int i=0;i<3;i++){
        io.AddMousePosEvent(WindowChrome::dragRight+pitch*(i+.5f),WindowChrome::height*.5f);frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();
        assert(caption==WindowChrome::Command(i+1));
        assert(active==tabs[3].get());
    }
}

struct SandboxTest {
    static void notationRows(MathSandbox& s){
        auto width=[](const std::string& tex){return MathNotation::label(nullptr,{},18,0,tex);};
        ImGui::NewFrame();
        assert(std::abs(width("(U)\\times(V)")-width("(U) \\times (V)"))<.01f);
        assert(std::abs(width("(U)\\times_{B}(V)")-width("(U) \\times_{B} (V)"))<.01f);
        assert(std::abs(width("(U)*(V)")-width("(U) * (V)"))<.01f);
        assert(MathNotation::formulae.contains("\\langle R\\rangle^{F(S)}"));
        auto h=std::string("\\in\\,\\mathrm{Hom}_{Grp}(\\langle a^3,b^2,baba\\rangle^{F(S)},F(S))");
        auto rows=MathNotation::wrapLabel(h,18,width(h)-2.f);assert(rows.size()>1);
        for(size_t i=1;i<rows.size();++i)assert(!rows[i].empty()&&std::string(")]},;").find(rows[i][0])==std::string::npos);
        ImGui::SetNextWindowPos({40,60});ImGui::SetNextWindowSize({350,360});
        ImGui::Begin("Notation rows",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings);
        auto dl=ImGui::GetWindowDrawList();auto col=UiTheme::u32(UiTheme::current().muted);
        auto annotationEnd=[&](auto begin){float right=0;for(int j=begin;j<dl->VtxBuffer.Size;j++)if(dl->VtxBuffer[j].col==col)right=std::max(right,dl->VtxBuffer[j].pos.x);return right;};
        int start=dl->VtxBuffer.Size;s.mathRow("##one","X","\\in\\mathrm{Set}",false);float r1=annotationEnd(start);
        ImGui::Indent(20);
        start=dl->VtxBuffer.Size;s.mathRow("##two","Y","\\in\\mathrm{Grp}",false);float r2=annotationEnd(start);
        assert(r1>300&&std::abs(r1-r2)<2.5f);
        auto a=ImGui::GetCursorScreenPos();
        start=dl->VtxBuffer.Size;
        s.mathRow("##long","\\pi_1","\\in\\,\\mathrm{Hom}_{Grp}(F(S_1)\\times F(S_2)\\times F(S_3)\\times F(S_4),F(S_5))",false);
        float r3=annotationEnd(start);
        assert(std::abs(r1-r3)<3.f&&ImGui::GetCursorScreenPos().y-a.y>40.f);
        ImGui::Unindent(20);ImGui::End();ImGui::Render();
    }
    static void initialChrome(MathSandbox& s,auto& frame){
        auto& io=ImGui::GetIO();auto click=[&](ImVec2 a,ImVec2 b){
            io.AddMousePosEvent((a.x+b.x)*.5f,(a.y+b.y)*.5f);frame(s);
            io.AddMouseButtonEvent(0,true);frame(s);io.AddMouseButtonEvent(0,false);frame(s);frame(s);
        };
        frame(s);frame(s);click(s.layoutMin,s.layoutMax);
        assert(GImGui->OpenPopupStack.Size==1);auto* popup=GImGui->OpenPopupStack[0].Window;
        float y=popup->DC.CursorStartPos.y+ImGui::GetTextLineHeight()*.5f+3*ImGui::GetTextLineHeightWithSpacing();
        click({popup->DC.CursorStartPos.x+8,y-2},{popup->DC.CursorStartPos.x+40,y+2});
        assert(s.layout==3);auto before=s.windows.size();click(s.newViewMin,s.newViewMax);assert(s.windows.size()==before+1);
        // Keep the new window alive: switching Atlas must retain floating views.
        frame(s);bool was=s.atlas.open;click(s.atlasButtonMin,s.atlasButtonMax);assert(s.atlas.open!=was&&s.windows.size()==before+1);
    }
    static void checkDraw(const MathSandbox& s){
        auto* draw=ImGui::GetDrawData();
        assert(draw->Valid&&draw->CmdListsCount>0&&draw->TotalVtxCount>0);
        // A newly inserted node precedes its tree row by a frame.
        // Empty diagrams still render the pane toolbar and construction header.
        size_t visible=0;for(auto& [i,g]:s.w.objects)if(!s.hidden(i))++visible;
        assert(draw->TotalVtxCount>(visible<2?250:900));
    }
    static void categoryDiagramUI(MathSandbox& s,auto& frame){
        using namespace CategoryDiagram;
        s.w={};s.nodes.clear();s.edges.clear();s.names.clear();s.nodeTex.clear();s.edgeTex.clear();
        s.layout=0;s.views[0]={MathDocument::Diagram};s.categoryPanel.open=true;
        frame(s);frame(s);
        auto& io=ImGui::GetIO();auto a=s.categoryPanel.exampleMin,b=s.categoryPanel.exampleMax;
        assert(b.x>a.x&&b.y>a.y);
        io.AddMousePosEvent((a.x+b.x)*.5f,(a.y+b.y)*.5f);frame(s);
        io.AddMouseButtonEvent(0,true);frame(s);io.AddMouseButtonEvent(0,false);frame(s);
        assert(s.categories.categories.size()==1&&s.categories.functors.size()==1);
        auto& c=s.categories.categories[0];auto& f=s.categories.functors[0];
        assert(validate(s.w,c,f).evidence==Checked);
        auto before=s.sceneJson();auto loaded=s.decodeScene(before);assert(loaded.doc.categories==s.categories);
        auto title=std::string("Categories and functors###categoriesmath")+std::to_string(reinterpret_cast<uintptr_t>(&s));
        auto* editor=ImGui::FindWindowByName(title.c_str());assert(editor);
        editor->StateStorage.SetInt(editor->GetID("Objects and generating morphisms"),0);
        frame(s);frame(s);
        a=s.categoryPanel.limitMin;b=s.categoryPanel.limitMax;assert(b.x>a.x&&b.y>a.y);
        io.AddMousePosEvent((a.x+b.x)*.5f,(a.y+b.y)*.5f);frame(s);
        io.AddMouseButtonEvent(0,true);frame(s);io.AddMouseButtonEvent(0,false);frame(s);
        assert(s.categoryPanel.message.find("checked finite")!=std::string::npos);
        assert(s.w.objects.size()==4&&s.w.objects.at(s.object).size()==3);
        auto saved=s.decodeScene(s.sceneJson());assert(saved.doc.categories==s.categories&&saved.doc.w.sameState(s.w));
        s.captureHistory();assert(s.historyStep(false)&&s.w.objects.size()==3);
        assert(s.historyStep(true)&&s.w.objects.size()==4);
        auto result=s.categoryLimit(s.categories.categories[0],s.categories.functors[0],true);
        assert(result.find("checked finite")!=std::string::npos&&s.w.objects.at(s.object).size()==2);
        s.categoryPanel.open=false;
        io.AddMousePosEvent(-FLT_MAX,-FLT_MAX);frame(s);
    }
    static void finiteDiagramUI(MathSandbox& s,auto& frame){
        using namespace Algebra;using namespace FiniteDiagram;
        s.w={};s.nodes.clear();s.edges.clear();s.names.clear();s.nodeTex.clear();s.edgeTex.clear();
        Group real=carrier(1,Morph::Function);real.kind=Kind::Abstract;real.base="R";real.rank=1;real.tex="\\mathbb{R}";
        int a=s.w.add(real),b=s.w.add(real);int f=s.w.byRule(a,b,Morph::Function,{});
        s.w.arrows.at(f).formula=RealMath::Formula("1/x");s.edgeTex[f]="f";
        auto graph=FiniteDiagram::graph(s.w,f,"f",real.tex,real.tex);
        s.selectNode(graph.object);s.layout=0;s.views[0]={MathDocument::Ribbons};
        frame(s);frame(s);assert(s.views[0].plottedArrows>=1&&s.views[0].plotRects.contains(f));
        s.views[0].whole=true;s.views[0].plotMode=MapPlot::Bands;frame(s);
        assert(s.views[0].plottedArrows>=1&&s.views[0].plotRects.contains(f));
        auto empty=buildColimit(s.w,{{},{}},Morph::Function);
        s.selectNode(empty.object);s.views[0].whole=false;frame(s);assert(s.w.objects.at(empty.object).emptySet);
        s.views[0]={MathDocument::Diagram};frame(s);
        auto data=s.sceneJson();auto loaded=s.decodeScene(data);assert(loaded.doc.w.sameState(s.w));
    }
    static void categoricalUI(MathSandbox& s,auto& frame){
        using namespace Algebra;using namespace Categorical;
        s.w={};s.nodes.clear();s.edges.clear();s.names.clear();s.nodeTex.clear();s.edgeTex.clear();
        Group carrier{Kind::Cyclic,2,1};carrier.structure=Structure::Set;carrier.form=Form::Set;
        int a=s.w.add(carrier),b=s.w.add(carrier),x=s.w.add(carrier);
        s.w.objects.at(a).x=.22f;s.w.objects.at(a).y=.67f;s.w.objects.at(b).x=.78f;s.w.objects.at(b).y=.67f;
        s.w.objects.at(x).x=.5f;s.w.objects.at(x).y=.14f;
        s.selectNode(a);s.layout=0;s.views[0]={MathDocument::Diagram};
        frame(s);s.histories[s.active]={};s.captureHistory();
        s.nodes={a,b};int p=s.constructSelected(Product);s.captureHistory();
        assert(s.w.objects.at(p).size()==4&&s.nodes==std::set<int>{p});
        assert(s.historyStep(false)&&!s.w.objects.contains(p));assert(s.historyStep(true)&&s.w.objects.contains(p));
        int f=s.w.link(x,a,{0,1},false,Morph::Function),g=s.w.link(x,b,{1,0},false,Morph::Function);
        s.edges={f,g};s.pickEdge(f,true);assert(s.edges.size()==2);
        auto m=universal(s.w,p,{f,g});assert(m);int u=addMediator(s.w,*m);s.edgeTex[u]="u";s.finishMap(u,false);
        assert(s.edge(u)=="\\exists! u"&&s.edgeTex[u]=="u");
        frame(s);s.views[0]={MathDocument::Ribbons};s.views[0].whole=true;frame(s);
        auto data=s.sceneJson();auto loaded=s.decodeScene(data);assert(loaded.doc.w.sameState(s.w));
    }
    static void sceneDocuments(MathSandbox& s,auto& frame){
        using namespace Algebra;using namespace MathSceneIO;
        auto roundtrip=[&](){
            auto data=s.sceneJson();auto loaded=s.decodeScene(Json::parse(data.dump()));
            assert(loaded.doc.w.sameState(s.w));assert(loaded.doc.names==s.names&&loaded.doc.nodeTex==s.nodeTex);
            assert(loaded.doc.ownedBasis==s.ownedBasis&&loaded.doc.shownBasis==s.shownBasis);
            assert(loaded.doc.categories==s.categories&&loaded.doc.elementPins==s.elementPins&&loaded.doc.analysisLab==s.analysisLab);
            assert(loaded.claim==s.statement&&loaded.lean==s.leanDraft&&loaded.proof.size()==s.draft.size());
            return data;
        };
        // A -> demo B -> demo C: recover A, including its non-graph
        // content, independently of the 24-entry graph-edit history.
        frame(s);
        int unsaved=s.w.add({Kind::Cyclic,5,1});s.names[unsaved]="unsaved initial";
        s.selectNode(unsaved);s.views[0].zoom=1.41f;
        assert(ElementProbes::toggle(s.elementPins,s.w,unsaved,{{1},{}}));
        s.statement="Original unsaved proof";
        frame(s);auto original=roundtrip();
        s.installScene(s.demoScene("Products, projections and universal maps"));frame(s);
        s.names[s.object]="edited demo A";auto a=roundtrip();
        s.installScene(s.demoScene("A finite functor and its pullback"));frame(s);
        assert(s.navigateScene());frame(s);assert(s.names==s.decodeScene(a).doc.names);
        assert(s.navigateScene());frame(s);
        auto restored=s.decodeScene(original);
        assert(s.w.sameState(restored.doc.w)&&s.names.at(unsaved)=="unsaved initial"&&s.elementPins==restored.doc.elementPins);
        assert(s.statement=="Original unsaved proof"&&std::abs(s.views[0].zoom-1.41f)<1e-5f);
        assert(s.navigateScene(true));frame(s);assert(s.names==s.decodeScene(a).doc.names);
        assert(s.navigateScene(true));frame(s);assert(!s.sceneNavigation.peek(true));
        int demoIndex=0;
        assert(s.demoTitles.size()==11);
        for(auto title:s.demoTitles){
            s.installScene(s.demoScene(title));frame(s);auto data=roundtrip();
            if(demoIndex++>=6){
                assert(s.layout==1&&s.views[0].mode==MathDocument::Diagram&&s.views[1].mode==MathDocument::Ribbons&&s.views[1].whole);
                assert(s.w.objects.size()>=5&&s.w.arrows.size()>=9&&!s.elementPins.empty());
                for(const auto& [id,f]:s.w.arrows)if(!f.image.empty()||f.emptyMap)
                    assert(validMap(s.w.objects.at(f.from),s.w.objects.at(f.to),f.image,f.type));
                for(const auto& step:s.bindings)if(step.equality.first)assert(step.status(s.w)==AtlasSemantics::Evidence::Exact);
                for(const auto& [id,g]:s.w.objects)if(g.constructionKind){
                    if(g.constructionKind==FiniteDiagram::Graph)assert(FiniteDiagram::validGraph(s.w,id));
                    else if(g.constructionKind>=FiniteDiagram::Limit)assert(FiniteDiagram::validDiagramConstruction(s.w,id));
                    else assert(Categorical::validConstruction(s.w,id));
                }
                for(const auto& f:s.categories.functors)assert(CategoryDiagram::validate(s.w,s.categories.categories[f.index],f).evidence==CategoryDiagram::Checked);
                if(s.analysisLab.arrow){
                    assert(AnalysisLab::derive(s.w,s.analysisLab).sum.has_value()&&s.views[1].plotMode==MapPlot::Hybrid);
                    auto plot=MapPlot::build(s.w,s.arrow,s.views[1].plotOptions.at(s.arrow));assert(plot.spatial&&!plot.points.empty());
                    // On small canvases the Whole renderer may omit a card
                    // rather than overlap a carrier. The same saved surface
                    // must render in its isolated plot at every viewport.
                    auto whole=s.views[1];s.views[1].whole=false;s.views[1].plotMode=MapPlot::Plot;frame(s);
                    assert(s.views[1].plotRects.contains(s.arrow));s.views[1]=whole;frame(s);
                }
                auto originalView=s.views[0];s.views[0]={MathDocument::Ribbons};s.views[0].whole=true;s.views[0].stackedProducts=true;
                frame(s);frame(s);s.views[0]={MathDocument::Diagram};frame(s);s.views[0]=originalView;frame(s);
                data=roundtrip();
            }
            assert(s.w.objects.size()>=2&&s.w.arrows.size()>=1);
            s.names[s.object]=R"(Проверка \alpha)";s.statement="Утверждение";s.leanDraft="-- пользовательская заметка";
            s.draft[0].reason="Причина";s.draft[0].tex=R"(x\to y)";auto before=roundtrip();
            for(auto bad:{1,2,3,4,5}){
                auto corrupt=before;
                if(bad==1)corrupt["version"]=999;
                if(bad==2)corrupt["workspace"]["arrows"][0]["data"]["to"]=9999999;
                if(bad==3)corrupt["workspace"]["objects"][0]["data"]["n"]=0;
                if(bad==4)corrupt["document"]["proof"][0][3]=9999999;
                if(bad==5)corrupt["workspace"]["arrows"][0]["data"]["formula"]="1/(";
                bool rejected=false;try{s.installScene(s.decodeScene(corrupt));}catch(const std::exception&){rejected=true;}
                assert(rejected&&s.sceneJson()==before);
            }
            auto path=std::filesystem::temp_directory_path()/("atlas-scene-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))/"scene.json";
            write(path,before);assert(read(path)==before);
            bool rejected=false;try{write(path,data);}catch(const std::exception&){rejected=true;}
            assert(rejected&&read(path)==before);
            write(path,data,true);assert(read(path)==data);
            std::filesystem::remove(path);std::filesystem::remove(path.parent_path());
        }
        s.helpOpen=true;frame(s);s.helpOpen=false;frame(s);
        std::puts("Scene documents: 11 demos, connected rich scenes, finite equality and construction checks, pins/categories/analysis JSON round-trips, actual Diagram and Ribbons rendering, UTF-8 notes, malformed graph/proof rejection, atomic overwrite OK");
    }
    static void freeGraphOverview(MathSandbox& s,auto& frame){
        using namespace Algebra;using namespace RibbonVisual;
        s.w=Workspace{};s.nodes.clear();s.edges.clear();
        Group g{Kind::Abstract,1,1};g.freeWord=true;g.rank=6;g.tex="F_6";
        int a=s.w.add(g),b=s.w.add({Kind::Cyclic,6,1});
        s.w.objects.at(a).x=.32f;s.w.objects.at(a).y=.40f;
        s.w.objects.at(b).x=.78f;s.w.objects.at(b).y=.72f;
        int f=s.w.byRule(a,b,Morph::Group,{{1},{2},{3},{4},{5},{1}});
        s.addBasis(a);assert(s.hidden(s.w.objects.at(a).freeBasis));
        s.selectArrow(f);s.layout=0;s.views[0]={MathDocument::Ribbons};s.views[0].whole=true;
        frame(s);assert(s.ribbonSlice(s.views[0]).objects.size()==2);
        // Same renderer and region as Whole, with known geometry and no mouse.
        ImGui::NewFrame();ImGui::Begin("Free graph regression");
        MathSandbox::Canvas c{ImGui::GetWindowDrawList(),{675,400},{},1200,800,1,false};
        Strip source;source.x=-180;source.y=-50;
        freeRow(c,s.views[0],source,s.w,a,a,600,280);
        assert(source.freeGraph&&!source.symbolicGraph&&source.freePreview.charts.size()==2);
        auto checkAxisSides=[](const FreeCayley::Chart& chart){
            // Unit vertices of both tilted axes appear on the lower branches;
            // the positive vertical unit remains above the group identity.
            const auto& p=chart.points;
            assert(chart.dim==3&&p.size()>=7);
            assert(p[1].x<p[0].x&&p[1].y>p[0].y&&p[2].x>p[0].x&&p[2].y<p[0].y);
            assert(p[3].x==p[0].x&&p[3].y<p[0].y&&p[4].x==p[0].x&&p[4].y>p[0].y);
            assert(p[5].x>p[0].x&&p[5].y>p[0].y&&p[6].x<p[0].x&&p[6].y<p[0].y);
        };
        for(const auto& chart:source.freePreview.charts)checkAxisSides(chart);
        FreeCayley::Preview standalone;
        auto small=g;small.rank=3;
        FreeCayley::draw(c,s.views[0],small,-777,-150,150,{},0,nullptr,&standalone);
        assert(standalone.charts.size()==1);checkAxisSides(standalone.charts.front());
        small.rank=2;
        FreeCayley::draw(c,s.views[0],small,-777,-150,150,{},0,nullptr,&standalone);
        const auto& planar=standalone.charts.front().points;
        assert(planar[1].x>planar[0].x&&planar[1].y==planar[0].y&&planar[3].x==planar[0].x&&planar[3].y<planar[0].y);
        assert(source.freePreview.locate({1,2})&&source.freePreview.locate({4,5}));
        assert(!source.freePreview.locate({1,4})&&!source.freePreview.locate({7}));
        assert(addVisibleWord(source,s.w,a,{2,-1})>=0);
        Strip destination;destination.cells=elements(s.w.objects.at(b));
        auto links=connect(s.w,f,source,destination);assert(links.paths.size()==source.values.size());
        for(auto path:links.paths)assert(s.w.evaluate(f,source.values[path.from])==Map{path.to});
        // Countable group is still symbolic, not a rank-six finite object.
        Group n{Kind::Abstract,1,1};n.structure=Structure::Set;n.base="N";n.rank=1;n.tex="\\mathbb{N}";
        int basis=s.w.add(n),inc=s.w.freeGroup(basis),symbolic=s.w.arrows.at(inc).to;
        auto opt=FreeCayley::overviewOptions(s.w,symbolic);
        assert(opt.symbolic&&opt.continuation&&opt.names.front()=="[0]"&&opt.names.back()=="[5]");
        Strip graph;freeRow(c,s.views[0],graph,s.w,symbolic,symbolic,690,300);
        assert(graph.freeGraph&&graph.symbolicGraph&&graph.freePreview.charts.size()>=2&&s.w.objects.at(symbolic).rank==0);
        Strip numbers;numbers.cells={"0","1","2","3","4","5","6"};
        auto canonical=connect(s.w,inc,numbers,graph);assert(canonical.paths.size()==7);
        for(auto path:canonical.paths)assert(graph.cells[path.to]=="["+numbers.cells[path.from]+"]");
        auto spec=FreeCayley::railSpec(s.w,symbolic);assert(spec&&spec->basis==basis&&spec->natural);
        auto initial=FreeCayley::railWindow(*spec,0,690),moved=FreeCayley::railWindow(*spec,8.5f,690);
        assert(initial.offset==4&&moved.offset==8.5f&&initial.cells.front().index==0&&moved.cells.front().index>0);
        auto blockAt=[](const FreeCayley::RailWindow& rail,int k){return *std::find_if(rail.blocks.begin(),rail.blocks.end(),[&](auto b){return b.base==k;});};
        auto oldBlock=blockAt(initial,9),newBlock=blockAt(moved,9);
        assert(oldBlock.outline>oldBlock.body&&newBlock.body>newBlock.outline&&newBlock.x<oldBlock.x);
        FreeCayley::RailSpec finite{a,15,false,false};
        auto end=FreeCayley::railWindow(finite,10000,690);assert(end.offset==10&&end.cells.back().index==14);
        std::set<std::pair<int,int>> rationals;
        for(int j=0;j<100;j++){auto q=FreeCayley::rationalIndex(j);assert(std::gcd(std::abs(q.first),q.second)==1&&rationals.insert(q).second);}
        auto smallRank=FreeCayley::railWindow({a,6,false,false},100,690);assert(smallRank.offset==2.5f&&smallRank.cells.size()==6);
        // Same state is consumed once per frame, even when both visual
        // basis and graph are rendered and receive the same wheel event.
        auto& view=s.views[0];view.scroll.erase(spec->key());view.railFrames.clear();
        auto& io=ImGui::GetIO();io.MouseWheel=-3;
        float center1=FreeCayley::advanceRail(view,*spec,true),center2=FreeCayley::advanceRail(view,*spec,true);io.MouseWheel=0;
        assert(center1==center2&&view.scroll.at(spec->key()).goal==7);
        Strip basisStrip;basisStrip.x=-200;basisStrip.y=200;
        basisRow(c,view,basisStrip,s.w,*spec,690,18);
        Strip graphStrip;graphStrip.x=200;graphStrip.y=-50;
        freeRow(c,view,graphStrip,s.w,symbolic,symbolic,690,300);
        auto synced=connect(s.w,inc,basisStrip,graphStrip);
        assert(synced.paths.size()==basisStrip.cells.size());
        for(auto path:synced.paths){
            assert(graphStrip.cells[path.to]=="["+basisStrip.cells[path.from]+"]");
            assert(std::abs((graphStrip.positions[path.to].x-graphStrip.x)-(basisStrip.positions[path.from].x-basisStrip.x))<.001f);
        }
        auto hull=FreeCayley::silhouette({{0,0},{1,0},{1,1},{0,1},{.5f,.5f}});
        assert(hull.size()==4);
        ImGui::End();ImGui::Render();
        s.w.objects.at(symbolic).x=.65f;s.w.objects.at(symbolic).y=.34f;
        s.w.objects.at(basis).x=.22f;s.w.objects.at(basis).y=.78f;
        s.selectArrow(inc);frame(s);
        s.views[0].whole=false;s.nodes.clear();s.edges={inc};frame(s);
        s.selectNode(symbolic);frame(s);
        // Direct creation of a countably generated group also owns its N basis.
        Group direct{Kind::Abstract,1,1};direct.symbolicFree=true;
        int d=s.w.add(direct);s.addBasis(d);
        int hidden=s.w.objects.at(d).freeBasis;
        assert(hidden&&s.hidden(hidden)&&s.w.objects.at(hidden).base=="N");
        // Cartesian plots and free Cayley graphs may coexist in one selected
        // subdiagram; a free-word map itself has no invented numeric plot.
        Group real{Kind::Abstract,1,1};real.structure=Structure::Set;real.base="R";real.rank=1;real.tex="\\mathbb{R}";
        int r=s.w.add(real),t=s.w.add(real),h=s.w.byRule(r,t,Morph::Function,{});
        s.w.arrows.at(h).formula=RealMath::Formula("x^2");
        assert(MapPlot::kind(s.w,inc)==MapPlot::Kind::None&&MapPlot::kind(s.w,f)==MapPlot::Kind::None);
        assert(MapPlot::kind(s.w,h)==MapPlot::Kind::Continuous);
        s.selectArrow(h);s.nodes={basis,symbolic,r,t};s.edges={inc,h};
        s.views[0].whole=false;s.views[0].plotMode=MapPlot::Plot;frame(s);
        assert(s.views[0].plottedArrows==1&&s.views[0].plottedPoints>100&&s.views[0].realAxesDrawn==2);
        assert(ImGui::GetDrawData()->TotalVtxCount>3000);
        s.views[0].plotMode=MapPlot::Hybrid;frame(s);assert(s.views[0].plottedArrows==1);
        std::puts("Free overview: actual reduced-word chart anchors and images; shared continuous N basis, finite clamp, moving fade/silhouette; Whole and isolated rendering OK");
    }
    static void mathToolsTogether(MathSandbox& s,auto& frame){
        using namespace Algebra;
        using namespace ElementProbes;
        s.w={};s.nodes.clear();s.edges.clear();s.names.clear();s.nodeTex.clear();s.edgeTex.clear();
        s.atlas.open=false;s.analysisLab.mode=AnalysisLab::EpsilonDelta;s.addAnalysisExample();
        const int f=s.analysisLab.arrow;const auto initial=s.w.arrows.at(f);const int src=initial.from,dst=initial.to;
        s.layout=0;s.views[0]={MathDocument::Ribbons};s.views[0].plotMode=MapPlot::Plot;
        s.toggleProbe(src,*scalar(s.w,src,-1));s.toggleProbe(src,*scalar(s.w,src,1));
        s.probesOpen=true;s.analysisOpen=true;
        frame(s);frame(s);
        assert(s.views[0].plotRects.contains(f)&&s.elementTraces.size()==2);
        for(auto& trace:s.elementTraces)assert(trace.find(dst,*scalar(s.w,dst,1)));
        assert(AnalysisLab::derive(s.w,s.analysisLab).evidence==AnalysisLab::Numerical);
        auto sampledStatus=[&](){
            auto& rows=s.propertiesPanel.rows;
            auto found=std::find_if(rows.begin(),rows.end(),[](auto& row){return row.property=="Distinct sampled outputs";});
            assert(found!=rows.end());return found->status;
        };
        assert(sampledStatus()==MathProperties::Status::NumericalViolation);
        auto loaded=s.decodeScene(s.sceneJson());
        assert(loaded.doc.elementPins==s.elementPins&&loaded.doc.analysisLab==s.analysisLab);
        auto replacement=initial;replacement.formula=RealMath::Formula("x+1");
        s.updateMap(f,replacement);frame(s);frame(s);
        assert(s.elementTraces[0].find(dst,*scalar(s.w,dst,0))&&s.elementTraces[1].find(dst,*scalar(s.w,dst,2)));
        assert(AnalysisLab::derive(s.w,s.analysisLab).evidence==AnalysisLab::Counterexample);
        assert(sampledStatus()==MathProperties::Status::Numerical);
        s.analysisOpen=s.probesOpen=false;
        s.views[0].whole=true;s.views[0].plotMode=MapPlot::Hybrid;frame(s);assert(s.views[0].plottedArrows);
        std::puts("Combined mathematical tools: shared live map edits refresh probes, dynamic analysis and property evidence; joint document roundtrip OK");
    }
    static void plotNavigation(MathSandbox& s,auto& frame){
        using namespace Algebra;
        s.w=Workspace{};s.atlas.open=false;s.layout=0;s.views[0]={MathDocument::Ribbons};
        Group r{Kind::Abstract,1,1};r.base="R";r.rank=1;r.structure=Structure::Set;r.form=Form::Set;
        int a=s.w.add(r),b=s.w.add(r),c=s.w.add(r);
        s.w.objects.at(a).x=.15f;s.w.objects.at(a).y=.72f;
        s.w.objects.at(b).x=.50f;s.w.objects.at(b).y=.19f;
        s.w.objects.at(c).x=.85f;s.w.objects.at(c).y=.72f;
        int f=s.w.byRule(a,b,Morph::Function,{}),g=s.w.byRule(b,c,Morph::Function,{});
        s.w.arrows.at(f).formula=RealMath::Formula("x^2");s.w.arrows.at(g).formula=RealMath::Formula("x+1");
        s.selectArrow(f);s.nodes.clear();s.edges={f};
        auto& v=s.views[0];v.plotMode=MapPlot::Plot;
        auto& io=ImGui::GetIO();frame(s);frame(s);
        auto interact=[&](int id){
            assert(v.plotRects.contains(id));
            auto rect=v.plotRects.at(id);
            float mx=rect[0]+.66f*(rect[2]-rect[0]),my=rect[1]+.48f*(rect[3]-rect[1]);
            auto old=v.plotOptions.at(id);float zoom=v.zoom;auto pan=v.pan;
            auto sample=MapPlot::build(s.w,id,old);
            io.AddMousePosEvent(mx,my);frame(s);
            io.AddMouseWheelEvent(0,1);frame(s);
            auto scaled=v.plotOptions.at(id);auto changed=MapPlot::build(s.w,id,scaled);
            assert(scaled.radius<old.radius&&scaled.rangeRadius>0&&changed.points.front().x!=sample.points.front().x);
            assert(v.zoom==zoom&&v.pan.x==pan.x&&v.pan.y==pan.y);
            io.AddMouseButtonEvent(2,true);frame(s);
            io.AddMousePosEvent(mx+36,my+18);frame(s);
            io.AddMouseButtonEvent(2,false);frame(s);
            assert(v.plotOptions.at(id).center!=scaled.center&&v.plotOptions.at(id).rangeCenter!=scaled.rangeCenter);
            assert(v.zoom==zoom&&v.pan.x==pan.x&&v.pan.y==pan.y);
        };
        interact(f);
        v.whole=true;frame(s);frame(s);
        assert(v.plotRects.contains(f)&&v.plotRects.contains(g));
        auto other=v.plotOptions.at(g);interact(f);
        assert(v.plotOptions.at(g).center==other.center&&v.plotOptions.at(g).radius==other.radius&&
               v.plotOptions.at(g).rangeRadius==other.rangeRadius);
        v.plotMode=MapPlot::Hybrid;frame(s);frame(s);assert(v.plotRects.contains(f));
        interact(f);
        auto saved=s.loadView(s.saveView(v));
        assert(saved.plotMode==MapPlot::Hybrid&&std::abs(saved.plotOptions.at(f).center-v.plotOptions.at(f).center)<1e-5);
        std::puts("Plot navigation: independent standalone, Whole and Hybrid wheel/drag, sample rebuild and scene persistence OK");
    }
    static void spatialNavigation(MathSandbox& s,auto& frame){
        using namespace Algebra;
        s.w={};s.atlas.open=false;s.layout=0;s.views[0]={MathDocument::Ribbons};
        Group r{Kind::Abstract,1,1};r.base="R";r.rank=1;r.structure=Structure::Set;r.form=Form::Set;
        int a=s.w.add(r),b=s.w.add(r);r.rank=2;int c=s.w.add(r);
        s.w.objects.at(a).x=.13f;s.w.objects.at(a).y=.24f;
        s.w.objects.at(b).x=.5f;s.w.objects.at(b).y=.24f;
        s.w.objects.at(c).x=.86f;s.w.objects.at(c).y=.24f;
        int f=s.w.byRule(c,a,Morph::Function,{}),g=s.w.byRule(b,c,Morph::Function,{});
        s.w.arrows.at(f).coordinateFormulas={RealMath::Formula("sin(x1)*cos(x2)",2)};
        s.w.arrows.at(g).coordinateFormulas={RealMath::Formula("cos(x1)"),RealMath::Formula("sin(x1)")};
        s.selectArrow(f);s.nodes.clear();s.edges={f};
        auto& v=s.views[0];v.plotMode=MapPlot::Plot;auto& io=ImGui::GetIO();
        auto previousSize=io.DisplaySize;io.DisplaySize={1920,1080};
        frame(s);frame(s);assert(v.plotRects.contains(f)&&v.plottedPoints>500);
        auto interact=[&](int id){
            assert(v.plotOptions.at(id).space.enabled);
            auto box=v.plotRects.at(id);float x=(box[0]+box[2])*.5f,y=(box[1]+box[3])*.5f;
            float zoom=v.zoom;auto pan=v.pan;auto old=v.plotOptions.at(id);
            io.AddMousePosEvent(x,y);frame(s);io.AddMouseWheelEvent(0,1);frame(s);
            assert(v.plotOptions.at(id).radius<old.radius);
            io.AddMouseButtonEvent(1,true);frame(s);io.AddMousePosEvent(x+28,y+12);frame(s);
            io.AddMouseButtonEvent(1,false);frame(s);
            assert(v.plotOptions.at(id).space.yaw!=old.space.yaw&&v.plotOptions.at(id).space.pitch!=old.space.pitch);
            io.AddMouseButtonEvent(2,true);frame(s);io.AddMousePosEvent(x+13,y+29);frame(s);
            io.AddMouseButtonEvent(2,false);frame(s);
            assert(v.plotOptions.at(id).space.panX!=old.space.panX&&v.plotOptions.at(id).space.panY!=old.space.panY);
            assert(v.zoom==zoom&&v.pan.x==pan.x&&v.pan.y==pan.y);
            io.AddMousePosEvent(-FLT_MAX,-FLT_MAX);frame(s);
        };
        interact(f);
        v.whole=true;frame(s);frame(s);assert(v.plotRects.contains(f)&&v.plotRects.contains(g));
        auto other=v.plotOptions.at(g);interact(f);assert(v.plotOptions.at(g).space.yaw==other.space.yaw&&v.plotOptions.at(g).radius==other.radius);
        v.plotMode=MapPlot::Hybrid;frame(s);frame(s);interact(f);
        auto saved=s.decodeScene(s.sceneJson());assert(saved.doc.w.sameState(s.w));
        auto loaded=s.loadView(s.saveView(v));
        auto& p=loaded.plotOptions.at(f);auto& current=v.plotOptions.at(f);
        assert(p.space.enabled&&p.space.axes==current.space.axes&&std::abs(p.space.yaw-current.space.yaw)<1e-6&&std::abs(p.space.panX-current.space.panX)<1e-6);
        auto legacy=s.saveView(v);for(auto& row:legacy["plotOptions"])while(row.size()>10)row.erase(row.end()-1);
        assert(!s.loadView(legacy).plotOptions.at(f).space.enabled);
        io.DisplaySize=previousSize;
        std::puts("3D plotting: independent wheel, right-drag rotation and middle-drag pan in isolated/Whole/Hybrid; formula scene roundtrip and legacy view OK");
    }
    static void ribbonEditor(MathSandbox& s,auto& frame){
        using namespace Algebra;
        using namespace RibbonVisual;
        s.w=Workspace{};s.nodes.clear();s.edges.clear();
        Group n{Kind::Abstract,1,1};n.structure=Structure::Set;n.base="N";n.rank=1;n.tex="\\mathbb{N}";
        Group r=n;r.base="R";r.tex="\\mathbb{R}";
        int a=s.w.add(n),b=s.w.add(n),c=s.w.add(r);
        int f=s.w.byRule(a,b,Morph::Function,{}),g=s.w.byRule(b,c,Morph::Function,{});
        s.w.arrows.at(g).formula=RealMath::Formula("1/x");s.w.arrows.at(g).relation=Relation::Sequence;
        s.selectArrow(f);s.selectNode(a);
        assert(!s.arrow&&s.ribbonSlice(s.views[0]).objects==std::set<int>{a});
        s.layout=0;s.views[0]={MathDocument::Ribbons};s.views[0].whole=true;
        frame(s);auto scope=s.ribbonSlice(s.views[0]);assert(scope.objects.size()==3&&scope.arrows.size()==2);
        // Same window construction used by Whole, chain and multiselection.
        struct ProbeCanvas {bool over=true;bool hit(float,float,float,float){return over;}void text(float,float,const char*,ImU32,int){}};
        ProbeCanvas probe;auto& v=s.views[0];auto& io=ImGui::GetIO();
        Strip left,right,real;left.numeric=right.numeric=NumberDomain::Natural;real.numeric=NumberDomain::Real;
        io.MouseWheel=5;numericalRow(probe,v,left,a,320,18);
        assert(v.scroll.at({a,-10}).goal==0&&left.samples.front()==0);
        io.MouseWheel=-8;numericalRow(probe,v,left,a,320,18);io.MouseWheel=0;
        for(int i=0;i<30;i++)numericalRow(probe,v,left,a,320,18);
        numericalRow(probe,v,right,b,320,18);assert(left.samples.front()>0&&right.samples.front()==0);
        numericalRow(probe,v,real,c,320,18);assert(real.samples.front()<0&&real.samples.back()>0);
        assert(real.realAxis&&v.realAxesDrawn==1);
        int point=real.realAnchor(.137,true);assert(point>=0);
        assert(real.samples[point]==.137&&real.pos(point).y==real.y&&
               std::abs(real.valueAt(real.pos(point).x)-.137)<1e-7);
        // Interval endpoints live at their exact affine coordinates; open
        // ends never become model elements. R* excludes zero.
        Group interval=r;interval.form=Form::Interval;interval.lo=-1;interval.hi=2;interval.tex="(-1,2]";interval.setIntervalRestrictions(true,false);
        Strip segment;realRow(probe,v,segment,c,320,18,&interval);
        assert(segment.realAxis&&segment.boundedAxis&&!segment.containsReal(-1)&&segment.containsReal(2));
        assert(segment.realAnchor(-1,true)==-1&&segment.realAnchor(.53,true)>=0);
        assert(std::abs(segment.valueAt(segment.xAt(.53))-.53)<1e-7);
        Strip nonzero;realRow(probe,v,nonzero,c,320,18,nullptr,true);
        assert(nonzero.realAnchor(0,true)==-1&&nonzero.realAnchor(.137,true)>=0);
        // Computed image connects to its actual value, not any rounded tick.
        int rr=s.w.add(r),square=s.w.byRule(c,rr,Morph::Function,{});
        s.w.arrows.at(square).formula=RealMath::Formula("x^2");
        Strip targetLine;realRow(probe,v,targetLine,rr,320,18);
        int image=targetLine.realAnchor(.137*.137,true);assert(image>=0);
        auto paths=connect(s.w,square,real,targetLine);
        assert(std::any_of(paths.paths.begin(),paths.paths.end(),[&](auto q){return q.from==point&&q.to==image;}));
        s.selectNode(c);v.whole=false;frame(s);assert(v.realAxesDrawn==1);
        s.selectArrow(square);frame(s);assert(v.realAxesDrawn==2);
        v.plotMode=MapPlot::Hybrid;frame(s);assert(v.realAxesDrawn==2);
        v.whole=true;frame(s);assert(v.realAxesDrawn==2);
        v.plotMode=MapPlot::Bands;frame(s);assert(v.realAxesDrawn==2);
        // Multiplicative/additive real carriers share the same line rule.
        Group ring=r;ring.structure=Structure::Ring;Group group=r;group.structure=Structure::Group;
        assert(realCarrier(ring)&&realCarrier(group));
        auto old=v.scroll.at({a,-10}).offset;probe.over=false;numericalRow(probe,v,left,a,320,18);
        assert(std::abs(v.scroll.at({a,-10}).offset-old)<.01f);
        s.generateFree(a);int symbolic=s.object;assert(s.w.objects.at(symbolic).symbolicFree&&s.w.objects.at(symbolic).freeBasis==a);
        assert(!s.hidden(a));
        Group z{Kind::Cyclic,3,1};z.structure=Structure::Ring;int d=s.w.add(z);
        s.generateFree(d);auto free=s.object;
        assert(s.w.objects.at(free).freeWord&&s.w.objects.at(free).rank==3&&s.w.objects.at(free).freeBasis==d);
        int inc=s.w.nextArrow-1;assert(s.w.arrows.at(inc).generatorInclusion&&s.w.evaluate(inc,{2})==Map{3});
        Group q{Kind::Abstract,1,1};q.freeWord=true;q.rank=2;int e=s.w.add(q);s.addBasis(e);
        int basis=s.w.objects.at(e).freeBasis;assert(basis&&s.hidden(basis)&&s.w.objects.at(basis).size()==2);
        s.shownBasis.insert(basis);assert(!s.hidden(basis));
        s.selectNode(e);s.views[0].mode=MathDocument::Diagram;s.views[0].whole=false;
        frame(s);s.histories[s.active]={};s.captureHistory();
        float x=s.w.objects.at(e).x;s.w.objects.at(e).x=x+.1f;s.captureHistory();
        assert(s.historyStep(false)&&s.w.objects.at(e).x==x);
        assert(s.historyStep(true)&&std::abs(s.w.objects.at(e).x-x-.1f)<.001f);
        s.eraseSelection();s.captureHistory();assert(!s.w.objects.contains(e)&&!s.w.objects.contains(basis));
        assert(s.historyStep(false)&&s.w.objects.contains(e)&&s.w.objects.contains(basis));
        // Real UI keyboard shortcuts act on the graph as a whole.
        frame(s);io.AddMousePosEvent(850,450);frame(s);io.AddKeyEvent(ImGuiMod_Ctrl,true);
        io.AddKeyEvent(ImGuiKey_A,true);frame(s);io.AddKeyEvent(ImGuiKey_A,false);frame(s);
        assert(s.nodes.size()==s.w.objects.size());
        auto key=[&](ImGuiKey k){io.AddKeyEvent(k,true);frame(s);io.AddKeyEvent(k,false);frame(s);};
        auto original=s.w;
        key(ImGuiKey_C);key(ImGuiKey_V);
        assert(s.w.objects.size()==original.objects.size()*2&&s.w.arrows.size()==original.arrows.size()*2);
        for(int k:s.edges){
            auto& f=s.w.arrows.at(k);
            assert(s.nodes.contains(f.from)&&s.nodes.contains(f.to));
        }
        assert(MathSceneIO::decode(MathSceneIO::document(s.w)).sameState(s.w));
        key(ImGuiKey_Z);assert(s.w.sameState(original));
        s.nodes.clear();s.edges={square};s.selectArrow(square);
        key(ImGuiKey_D);assert(s.w.objects==original.objects&&s.w.arrows.size()==original.arrows.size()+1);
        assert(s.arrow!=square&&s.w.arrows.at(s.arrow).formula.source=="x^2");
        key(ImGuiKey_Z);assert(s.w.sameState(original));
        io.AddKeyEvent(ImGuiMod_Ctrl,false);frame(s);
        s.nodes.clear();s.edges={square};s.selectArrow(square);
        io.AddMousePosEvent(v.canvasMin.x+5,v.canvasMin.y+5);frame(s);
        io.AddMouseButtonEvent(0,true);frame(s);io.AddMouseButtonEvent(0,false);frame(s);
        assert(s.nodes.empty()&&s.edges.empty()&&!s.arrow);
        key(ImGuiKey_Delete);assert(s.w.sameState(original));
        s.selectNode(c);
        io.AddKeyEvent(ImGuiMod_Ctrl,false);frame(s);
        io.AddKeyEvent(ImGuiKey_Escape,true);frame(s);io.AddKeyEvent(ImGuiKey_Escape,false);frame(s);
        assert(s.nodes.empty()&&s.edges.empty()&&!s.arrow);
    }
    static void ribbonSelection(MathSandbox& s,auto& frame){
        using namespace Algebra;
        s.layout=0;auto& v=s.views[0];v={MathDocument::Ribbons};v.whole=true;
        const int third=s.w.add(Group{Kind::Cyclic,3,1});
        const int second=s.w.link(2,third,{0,1,2});
        for(int i:{1,2,third}){auto& g=s.w.objects.at(i);g.x=.5f;g.y=.2f+.3f*(i-1);}
        s.selectNode(1);frame(s);frame(s);
        auto& io=ImGui::GetIO();
        auto move=[&](float x,float y){io.AddMousePosEvent(x,y);frame(s);};
        auto press=[&](bool down){io.AddMouseButtonEvent(0,down);frame(s);};
        auto click=[&](float x,float y){move(x,y);press(true);press(false);};
        auto key=[&](ImGuiKey k,bool down){io.AddKeyEvent(k,down);frame(s);};
        float x=(v.canvasMin.x+v.canvasMax.x)/2,h=v.canvasMax.y-v.canvasMin.y;
        auto y=[&](float t){return v.canvasMin.y+h*t;};
        click(x,y(.2f)-46);key(ImGuiMod_Shift,true);click(x,y(.5f)-46);key(ImGuiMod_Shift,false);
        assert(s.nodes==std::set<int>({1,2})&&!s.arrow);
        key(ImGuiMod_Ctrl,true);click(x,y(.2f)-46);key(ImGuiMod_Ctrl,false);
        assert(s.nodes==std::set<int>({2}));
        click(x,y(.35f));assert(s.edges==std::set<int>({1})&&s.nodes.empty());
        // Add the second map via its rightmost band, away from the label.
        key(ImGuiMod_Shift,true);click(x+48,y(.57f));key(ImGuiMod_Shift,false);
        assert(s.edges==std::set<int>({1,second}));
        key(ImGuiMod_Ctrl,true);click(x,y(.35f));key(ImGuiMod_Ctrl,false);
        assert(s.edges==std::set<int>({second})&&s.arrow==second);
        key(ImGuiMod_Alt,true);click(x,y(.5f));assert(s.elementPins.size()==1);
        click(x+48,y(.5f));assert(s.elementPins.size()==2);
        click(v.canvasMin.x+14,y(.9f));assert(s.elementPins.empty()&&s.elementTraces.empty()&&s.arrow==second);
        key(ImGuiMod_Alt,false);
        move(x-180,y(.2f)-75);press(true);move(x+180,y(.5f)+25);press(false);
        assert(s.nodes==std::set<int>({1,2})&&s.edges==std::set<int>({1}));
        move(x,y(.2f)-46);press(true);move(x+40,y(.2f)-26);press(false);
        assert(v.ribbonPositions.at(1).x>.5f&&v.ribbonPositions.at(1).x==v.ribbonPositions.at(2).x);
        assert(s.w.objects.at(1).x==.5f&&s.w.objects.at(2).x==.5f);
        v.mode=MathDocument::Diagram;frame(s);
        s.toggleProbe(1,{{1},{}});s.toggleProbe(2,{{0},{}});
        key(ImGuiMod_Alt,true);click(v.canvasMin.x+12,y(.12f));key(ImGuiMod_Alt,false);
        assert(s.elementPins.empty()&&s.elementTraces.empty()&&s.nodes.size()==2);
        v.mode=MathDocument::Ribbons;frame(s);
        click(x,y(.8f)-46);click(x,y(.8f)-46);assert(v.source==third);
        click(x+40,y(.2f)-26);
        assert(!v.source&&s.object==third&&s.target==1&&GImGui->OpenPopupStack.Size==1);
        click(v.canvasMin.x+14,y(.94f));frame(s);assert(!GImGui->OpenPopupStack.Size);
    }
    static void independentRibbons(MathSandbox& s,auto& frame){
        using namespace Algebra;
        s.layout=0;s.views[0]={MathDocument::Ribbons};
        auto& v=s.views[0];v.whole=true;
        s.w.objects.at(1).x=.31f;s.w.objects.at(1).y=.42f;s.selectNode(1);
        frame(s);frame(s);
        auto& io=ImGui::GetIO();
        auto move=[&](float x,float y){io.AddMousePosEvent(x,y);frame(s);};
        auto press=[&](bool down){io.AddMouseButtonEvent(0,down);frame(s);};
        float width=v.canvasMax.x-v.canvasMin.x,height=v.canvasMax.y-v.canvasMin.y;
        float x=v.canvasMin.x+.31f*width,y=v.canvasMin.y+.42f*height-46;
        move(x,y);press(true);assert(v.ribbonDrag==1);
        move(x+66,y+71);press(false);
        assert(std::abs(v.ribbonPositions.at(1).x-.31f-66/width)<.002f);
        assert(std::abs(v.ribbonPositions.at(1).y-.42f-71/height)<.002f);
        assert(s.w.objects.at(1).x==.31f&&s.w.objects.at(1).y==.42f);
        s.w.objects.at(1).x=.16f;frame(s);
        assert(v.ribbonPositions.at(1).x>.31f);
        auto doc=s.decodeScene(s.sceneJson());
        assert(doc.doc.views[0].ribbonPositions.at(1).y==v.ribbonPositions.at(1).y);
        v.syncPositions(s.w);assert(v.ribbonPositions.at(1).x==.16f);
        move(v.canvasMax.x-22,v.canvasMax.y-24);press(true);press(false);
        assert(s.nodes.empty()&&s.edges.empty()&&!s.arrow);
        for(int mode:{MathDocument::Ribbons,MathDocument::Diagram}){
            v.mode=mode;frame(s);frame(s);
            move(v.canvasMax.x-34,v.canvasMax.y-40);
            auto before=s.diagramCursor(v);float zoom=v.zoom;
            io.AddMouseWheelEvent(0,1);frame(s);auto after=s.diagramCursor(v);
            assert(v.zoom>zoom&&std::hypot(before.x-after.x,before.y-after.y)<1e-5f);
        }
        v.mode=MathDocument::Ribbons;frame(s);
        io.AddKeyEvent(ImGuiMod_Shift,true);io.AddKeyEvent(ImGuiKey_A,true);frame(s);
        assert(GImGui->OpenPopupStack.Size==1);
        io.AddKeyEvent(ImGuiKey_A,false);io.AddKeyEvent(ImGuiMod_Shift,false);frame(s);
        move(v.canvasMin.x+14,v.canvasMin.y+14);press(true);press(false);frame(s);
        assert(!GImGui->OpenPopupStack.Size);
    }
    static void creationEditorFrame(MathSandbox& s){
        ImGui::NewFrame();
        ImGui::SetNextWindowSize({400,600});
        ImGui::Begin("Map creation fixture",nullptr,ImGuiWindowFlags_NoSavedSettings);
        s.links(s.w.objects.at(s.object),true);
        ImGui::End();ImGui::Render();
    }
    static void presentations(MathSandbox& s,auto& frame){
        using namespace Algebra;
        frame(s);s.w=Workspace{};s.nodes.clear();s.edges.clear();
        s.layout=0;s.views[0]={MathDocument::Diagram};
        Group basis{Kind::Cyclic,2,1};basis.structure=Structure::Set;basis.tex="S_2";
        int a=s.w.add(basis),d=s.w.add({Kind::Dihedral,3,2});
        s.generateFree(a);int free=s.object;
        int u=s.w.link(a,d,{1,3},false,Morph::Function);
        s.w.objects.at(a).x=.2f;s.w.objects.at(d).x=.8f;s.w.objects.at(free).x=.5f;
        s.w.objects.at(a).y=s.w.objects.at(d).y=.24f;s.w.objects.at(free).y=.78f;
        s.nodes={free};s.edges={u};s.selectArrow(u);
        frame(s);frame(s);
        auto& io=ImGui::GetIO();auto& v=s.views[0];
        auto click=[&](float x,float y,int button){
            io.AddMousePosEvent(x,y);frame(s);
            io.AddMouseButtonEvent(button,true);frame(s);io.AddMouseButtonEvent(button,false);frame(s);frame(s);
        };
        click((v.canvasMin.x+v.canvasMax.x)*.5f,v.canvasMin.y+.78f*(v.canvasMax.y-v.canvasMin.y),1);
        assert(GImGui->OpenPopupStack.Size==1&&s.edges.contains(u));
        auto popup=GImGui->OpenPopupStack[0].Window;
        click(popup->Pos.x+40,popup->Pos.y+14,0);
        assert(s.arrow&&s.w.arrows.at(s.arrow).from==free&&s.w.arrows.at(s.arrow).to==d);
        assert(s.w.evaluate(s.arrow,{1,2})==Map{4});
        int aut=s.createFamily(d,d,Morph::Group,GroupConstructions::Aut);
        assert(s.w.objects.at(aut).size()==6);
        int q=s.presentGroup(free,2,GroupConstructions::parseRelations("a^3,b^2,baba",2),{.5f,.5f});
        assert(s.w.objects.at(q).size()==6);
        s.target=d;creationEditorFrame(s);assert(s.values.size()==2);
        s.values={1,3};creationEditorFrame(s);s.values={3,1};creationEditorFrame(s);
        int proj=0;
        for(auto& [j,f]:s.w.arrows)if(f.to==q&&f.from==free)proj=j;
        assert(proj);s.toggleEnds(proj,true,false);
        int kernel=s.w.arrows.at(s.ends.at(proj).kernel).from;
        assert(!s.hidden(kernel)&&!s.ends.at(proj).cokernel);
        assert(s.notation(kernel)=="\\langle a^{3},b^{2},baba\\rangle^{"+s.symbol(free)+"}");
        s.names[free]="L";assert(s.notation(kernel)=="\\langle a^{3},b^{2},baba\\rangle^{L}");s.names.erase(free);
        // Persisted presentation scenes from before the notation revision still
        // display the closure in the unique ambient of its canonical inclusion.
        const std::string legacy="\\langle\\!\\langle R\\rangle\\!\\rangle";
        Group old{Kind::Abstract,1,1};old.structure=Structure::Group;old.form=Form::Group;old.tex=legacy;
        int saved=s.w.add(old);int inc=s.w.byRule(saved,free,Morph::Group,{});s.w.arrows.at(inc).relation=Relation::Inclusion;
        assert(s.symbol(saved)=="\\langle R\\rangle^{"+s.symbol(free)+"}");
        s.names[free]=legacy;int cycle=s.w.byRule(free,saved,Morph::Group,{});s.w.arrows.at(cycle).relation=Relation::Inclusion;
        assert(s.symbol(saved)=="\\langle R\\rangle^{"+legacy+"}");s.names.erase(free);
        s.w.remove(saved,0);
        s.toggleEnds(proj,false,true);
        int cokernel=s.w.arrows.at(s.ends.at(proj).cokernel).to;
        assert(!s.hidden(kernel)&&!s.hidden(cokernel));s.toggleEnds(proj,true,false);
        assert(s.hidden(kernel)&&!s.hidden(cokernel));
        auto loaded=s.decodeScene(s.sceneJson());
        assert(loaded.doc.hidden(kernel)&&!loaded.doc.hidden(cokernel));
        s.w.objects.at(a).fullDefinition=true;assert(s.notation(a).starts_with("\\{"));
        Group ring{Kind::Cyclic,5,1};ring.structure=Structure::Ring;ring.tex="\\mathbb{F}_5";ring.fullDefinition=true;
        assert(s.notation(s.w.add(ring))=="(\\mathbb{F}_5,+,\\cdot)");
        Group mod{Kind::Cyclic,4,1};mod.structure=Structure::Module;mod.scalars=8;mod.fullDefinition=true;
        assert(s.notation(s.w.add(mod)).find("\\mathbb{Z}/8")!=std::string::npos);
        Group z{Kind::Abstract,1,1};z.base="Z";z.rank=1;z.tex="(\\mathbb{Z},+)";
        int k=s.w.add(z),l=s.w.add(z);frame(s);
        assert(s.notation(k)=="\\mathbb{Z}"&&s.symbol(k)==s.symbol(l));
        s.w.objects.at(l).fullDefinition=true;assert(s.notation(l)=="(\\mathbb{Z},+)");
        assert(s.decodeScene(s.sceneJson()).doc.w.sameState(s.w));
    }
    static void countableDiagram(MathSandbox& s,auto& frame){
        using namespace Algebra;
        frame(s);s.w=Workspace{};s.nodes.clear();s.edges.clear();
        s.layout=0;s.views[0]={MathDocument::Diagram};
        Group g{Kind::Abstract,1,1};g.base="Z";g.rank=-1;g.structure=Structure::Module;
        g.tex="\\mathbb{Z}^{\\oplus\\mathbb{N}}";
        int a=s.w.add(g);
        s.addBasis(a);s.selectNode(a);s.duplicateDiagram();int b=s.object;
        assert(a!=b&&s.w.objects.at(a).freeBasis!=s.w.objects.at(b).freeBasis);
        assert(s.hidden(s.w.objects.at(b).freeBasis));
        auto sum=Categorical::construct(s.w,{a,b},Categorical::Coproduct);
        int p=sum.object;
        s.w.objects.at(a).x=.5f;s.w.objects.at(a).y=.17f;
        s.w.objects.at(p).x=.25f;s.w.objects.at(p).y=.5f;
        s.w.objects.at(b).x=.75f;s.w.objects.at(b).y=.5f;
        auto& io=ImGui::GetIO();
        auto click=[&](float x,float y){
            io.AddMousePosEvent(x,y);frame(s);io.AddMouseButtonEvent(0,true);frame(s);
            io.AddMouseButtonEvent(0,false);frame(s);
        };
        frame(s);frame(s);
        auto& v=s.views[0];
        auto point=[&](int i){
            auto& g=s.w.objects.at(i);
            click(v.canvasMin.x+g.x*(v.canvasMax.x-v.canvasMin.x),v.canvasMin.y+g.y*(v.canvasMax.y-v.canvasMin.y));
        };
        point(p);point(p);assert(v.source==p);point(b);frame(s);frame(s);
        assert(GImGui->OpenPopupStack.Size==1&&s.mapKind==int(Morph::Module)&&s.basisTerms.size()==2);
        s.basisTerms[1].coefficient=-1;
        auto* popup=GImGui->OpenPopupStack[0].Window;
        click(popup->Pos.x+35,popup->Pos.y+popup->Size.y-16);frame(s);
        int k=s.arrow;
        assert(k&&s.w.evaluate(k,{4,0,1,1})==Map({3,0}));
        int comp=s.w.combine(sum.arrows[1],k);assert(s.w.evaluate(comp,{2,7})==Map({-2,7}));
        s.nodes={p,a,b};s.edges.clear();s.copyDiagram();
        MathSandbox other;other.w=Workspace{};other.pasteDiagram();
        assert(other.w.arrows.size()==s.w.arrows.size()&&other.w.objects.size()==s.w.objects.size());
        assert(MathSceneIO::decode(MathSceneIO::document(other.w)).sameState(other.w));
        s.views[0]={MathDocument::Ribbons};s.nodes.clear();s.edges={k};s.selectArrow(k);
        frame(s);s.views[0].whole=true;frame(s);
    }
    static void ribbons(MathSandbox& s,auto& frame){
        using namespace Algebra;
        using namespace RibbonVisual;
        auto& io=ImGui::GetIO();
        auto mouse=[&](float x,float y){io.AddMousePosEvent(x,y);frame(s);};
        auto button=[&](bool down){io.AddMouseButtonEvent(0,down);frame(s);};
        s.layout=0;s.views[0]={MathDocument::Ribbons};
        frame(s);frame(s);
        mouse(754,339);button(true);button(false);button(true);
        assert(s.views[0].binding==1);
        mouse(934,554);button(false);frame(s);
        assert(s.views[0].binding==0&&s.w.arrows.at(1).image[1]==2);
        int k=s.w.add(Group{Kind::Cyclic,6,1});
        int g=s.w.link(2,k,{0,2,4}),h=s.w.combine(1,g);
        auto flows=[&](){
            std::vector<Flow> result;
            for(auto& [key,f]:s.w.arrows){
                Strip a,b;
                a.cells=elements(s.w.objects.at(f.from));b.cells=elements(s.w.objects.at(f.to));
                result.push_back(connect(s.w,key,a,b));
            }
            return result;
        };
        auto lit=trace(s.w,flows(),{1,1});
        assert(lit.intensity.at({2,2})==2&&lit.intensity.at({3,4})==1);
        assert(!lit.intensity.contains({1,4})&&lit.beams.at({h,1})==1);
        lit=trace(s.w,flows(),{3,4});
        assert(lit.intensity.at({1,1})==1&&lit.intensity.at({1,4})==1&&lit.intensity.at({2,2})==2);
        assert(!s.rebind(g,0,{1}));
        s.toggleEnds(1);
        s.updateMap(1,*s.rebind(1,0,{0}));
        assert(s.w.arrows.at(h).image==Map(6,0));
        assert(s.w.junction(s.ends.at(1).kernel,1).exact());
        assert(s.w.junction(1,s.ends.at(1).cokernel).exact());
        s.views[0].whole=true;
        frame(s);
        Group z{Kind::Abstract,1,1};z.rank=2;z.base="Z";z.structure=Structure::Module;
        int m=s.w.add(z);
        s.w.objects.at(m).x=.5f;s.w.objects.at(m).y=.5f;
        mouse(808,422);io.AddMouseWheelEvent(0,-2);frame(s);
        assert((s.views[0].scroll.at({m,0}).offset>0&&s.views[0].zoom==1));
        s.w.objects.at(m).rank=-1;
        io.AddKeyEvent(ImGuiMod_Ctrl,true);frame(s);
        io.AddMouseWheelEvent(0,-2);frame(s);
        assert((s.views[0].scroll.at({m,-1}).offset>0));
        io.AddKeyEvent(ImGuiMod_Ctrl,false);frame(s);
    }
    static void gestures(MathSandbox& s,auto& frame){
        using namespace Algebra;
        auto& io=ImGui::GetIO();
        auto click=[&](float x,float y,int button=0){
            io.AddMousePosEvent(x,y);frame(s);
            io.AddMouseButtonEvent(button,true);frame(s);
            io.AddMouseButtonEvent(button,false);frame(s);
        };
        s.layout=0;s.views[0]={MathDocument::Diagram};
        int k=s.w.add(Group{Kind::Cyclic,6,1});
        s.w.link(2,k,{0,2,4});
        for(auto& [i,g]:s.w.objects){g.x=.22f+.28f*(i-1);g.y=.5f;}
        frame(s);frame(s);
        click(660,449);
        io.AddKeyEvent(ImGuiMod_Shift,true);frame(s);click(958,449);
        io.AddKeyEvent(ImGuiMod_Shift,false);frame(s);
        assert(s.edges.size()==2);
        click(958,449,1);frame(s);
        assert(GImGui->OpenPopupStack.Size==1);
        auto popup=GImGui->OpenPopupStack[0].Window;
        click(popup->Pos.x+30,popup->Pos.y+14);frame(s);
        assert(s.w.arrows.size()==3&&s.w.arrows.at(3).first==1&&s.w.arrows.at(3).second==2);
        click(660,449);click(660,449,1);frame(s);
        assert(GImGui->OpenPopupStack.Size==1);
        popup=GImGui->OpenPopupStack[0].Window;
        click(popup->Pos.x+45,popup->Pos.y+46);frame(s);frame(s);
        assert(GImGui->OpenPopupStack.empty()&&s.propertiesPanel.key==1&&s.propertiesPanel.isArrow);
        assert(s.columns.size()==1&&s.columns[0][0]==1);
        s.columns[0][0]=2;frame(s);
        auto a=s.propertiesPanel.applyMin,b=s.propertiesPanel.applyMax;
        assert(a.x<b.x&&a.y<b.y);
        click((a.x+b.x)*.5f,(a.y+b.y)*.5f);frame(s);
        assert(s.w.arrows.size()==3&&s.w.arrows.at(1).image[1]==2&&s.w.arrows.at(3).image[1]==4);
        click(405,270,1);frame(s);
        assert(GImGui->OpenPopupStack.Size==1);
        popup=GImGui->OpenPopupStack[0].Window;
        click(popup->Pos.x+15,popup->Pos.y+14);frame(s);
        assert(!s.computed);
        s.w=Workspace{};s.nodes.clear();s.edges.clear();s.edgeTex.clear();
        Group z{Kind::Abstract,1,1};z.rank=1;z.base="Z";z.structure=Structure::Ring;z.tex="\\mathbb{Z}";
        s.w.add(z);z.rank=2;z.structure=Structure::Module;z.tex="\\mathbb{Z}^2";s.w.add(z);
        s.object=1;s.target=2;s.arrow=0;s.cachedPair={};s.names[1]="Source";s.names[2]="Target";
        s.w.objects.at(1).x=.25f;s.w.objects.at(2).x=.75f;
        s.w.objects.at(1).y=s.w.objects.at(2).y=.5f;
        frame(s);frame(s);
        click(541,449);click(541,449);
        assert(s.views[0].source==1);
        click(1075,449);frame(s);frame(s);
        assert(GImGui->OpenPopupStack.Size==1&&s.columns.size()==1&&s.columns[0].size()==2);
        s.columns[0]={2,3};
        popup=GImGui->OpenPopupStack[0].Window;
        click(popup->Pos.x+35,popup->Pos.y+popup->Size.y-16);frame(s);
        assert(s.views[0].mode==MathDocument::Diagram&&s.w.arrows.size()==1);
        assert((s.w.evaluate(1,{3})==Map{6,9}));
        auto saved=s.w.arrows.at(1);
        s.updateMap(1,*s.rebind(1,0,{5,3}));
        assert((s.w.evaluate(1,{3})==Map{15,9}));
        s.updateMap(1,saved);
        s.computed=true;s.toggleEnds(1);
        int ker=s.w.arrows.at(s.ends[1].kernel).from,coker=s.w.arrows.at(s.ends[1].cokernel).to;
        assert(s.notation(ker)=="0"&&s.notation(coker)=="\\mathbb{Z}");
        s.computed=false;
        assert(s.notation(ker).starts_with("\\ker")&&s.notation(coker).starts_with("\\coker"));
        s.views[0]={MathDocument::Ribbons};frame(s);
        io.AddMousePosEvent(850,480);frame(s);
        io.AddMouseWheelEvent(0,-4);for(int i=0;i<15;i++)frame(s);
        auto& scroll=s.views[0].scroll;
        assert((scroll[{-2,0}].offset>3.9f&&scroll[{-2,1}].offset==0));
        io.AddMousePosEvent(850,350);frame(s);
        assert((scroll[{-2,0}].offset>0));
        for(int i=0;i<22;i++)frame(s);
        assert((scroll[{-2,0}].offset==0&&s.views[0].zoom==1));
        s.w.objects.at(2).rank=-1;
        io.AddKeyEvent(ImGuiMod_Ctrl,true);frame(s);
        io.AddMouseWheelEvent(0,-2);frame(s);
        assert((scroll[{-2,-1}].offset>0));
        io.AddKeyEvent(ImGuiMod_Ctrl,false);frame(s);
        s.w.objects.at(2).rank=2;
        Group pt{Kind::Cyclic,1,1};pt.structure=Structure::Set;
        int p=s.w.add(pt);
        // Creation is now explicitly invoked, not drawn for every selected
        // object. Exercise the same editor in a small standalone UI fixture.
        auto creationEditor=[&](int from,int to){
            s.selectNode(from);s.target=to;
            creationEditorFrame(s);
        };
        creationEditor(p,1);
        assert(s.mapKind==int(Morph::Function)&&s.columns.size()==1);
        s.finishMap(s.w.byRule(p,1,Morph::Function,{{42}}),false);
        frame(s);
        assert(s.views[0].mode==MathDocument::Ribbons&&s.w.evaluate(s.arrow,{0})==Map{42});
        int c=s.w.add({Kind::Cyclic,6,1});
        int f=s.w.byRule(1,c,Morph::Group,{{2}});
        s.selectArrow(f);s.computed=true;s.toggleEnds(f);frame(s);
        assert(s.notation(s.w.arrows.at(s.ends[f].kernel).from)=="3\\mathbb{Z}");
        assert(s.notation(s.w.arrows.at(s.ends[f].cokernel).to)=="C_{2}");
        Group even=s.w.objects.at(1);even.integerStep=2;
        int twoZ=s.w.add(even);
        auto ends=s.latticeEnds(s.w.byRule(twoZ,1,Morph::Group,{{2}}));
        assert(ends&&ends->first=="0"&&ends->second=="C_{2}");
        ends=s.latticeEnds(s.w.byRule(1,twoZ,Morph::Group,{{2}}));
        assert(ends&&ends->first=="0"&&ends->second=="0");
        int t=s.w.add(permutations(4,false));
        creationEditor(t,t);
        assert(s.maps.size()&&s.columns.size()==2);
        Group real{Kind::Abstract,1,1};real.base="R";real.rank=1;real.structure=Structure::Set;
        int line=s.w.add(real),square=s.w.byRule(line,line,Morph::Function,{});
        s.w.arrows.at(square).polynomial={0,0,1,0};
        s.selectArrow(square);frame(s);frame(s);
        assert(s.w.evaluateReal(square,-3.)==9.);
        assert(s.w.evaluateReal(s.w.combine(square,square),-2.)==16.);
        s.w.arrows.at(square).formula=RealMath::Formula("sin(3x)");
        s.selectArrow(square);s.views[0]={MathDocument::Ribbons};
        io.AddMousePosEvent(850,599);frame(s);frame(s);
        auto& probe=s.views[0].probe;
        assert(probe.side==2&&probe.roots.size()>=5);
        io.AddMousePosEvent(850,238);frame(s);frame(s);
        assert(probe.side==1&&std::abs(std::sin(3*probe.x)-probe.y)<1e-8);
        s.views[0].plotMode=MapPlot::Plot;frame(s);
        assert(s.views[0].plottedArrows==1&&s.views[0].plottedPoints>=100);
        auto savedView=s.saveView(s.views[0]);auto loadedView=s.loadView(savedView);
        assert(loadedView.plotMode==MapPlot::Plot&&!loadedView.plotOptions.empty());
        s.views[0].whole=true;frame(s);
        assert(s.views[0].plottedArrows>0); // whole diagram cards are actual evaluable arrows
        s.views[0].plotMode=MapPlot::Hybrid;frame(s);
        assert(s.views[0].plottedArrows==1);
        s.views[0].plotMode=MapPlot::Bands;frame(s);
        auto all=s.ribbonSlice(s.views[0]);
        assert(all.objects.size()==s.w.objects.size()&&all.arrows.size()==s.w.arrows.size());
        s.views[0].whole=false;
        for(int rank:{1,2,3,4,7,12}){
            Group free{Kind::Abstract,1,1};free.freeWord=true;free.rank=rank;
            int k=s.w.add(free);
            s.selectArrow(s.w.byRule(k,c,Morph::Group,std::vector<Map>(rank,{2})));
            for(int mode:{MathDocument::Cayley,MathDocument::Ribbons}){
                s.views[0]={mode};frame(s);
                assert(s.views[0].prefixes.contains(k));
            }
        }
        Group free{Kind::Abstract,1,1};free.freeWord=true;free.rank=2;
        int source=s.w.add(free),dest=s.w.add(free);
        s.selectArrow(s.w.byRule(source,dest,Morph::Group,{{1,1},{1,2,-1}}));
        frame(s);frame(s);
        assert(s.views[0].prefixes.contains(-dest));
        s.views[0]={MathDocument::Diagram};
        s.nodes.clear();s.edges.clear();
        for(auto& [key,ob]:s.w.objects)s.nodes.insert(key);
        s.eraseSelection();
        assert(s.w.objects.empty()&&!s.arrow);
        frame(s);const auto insertPoint=ImVec2(s.views[0].canvasMin.x+.33f*(s.views[0].canvasMax.x-s.views[0].canvasMin.x),
            s.views[0].canvasMin.y+.33f*(s.views[0].canvasMax.y-s.views[0].canvasMin.y));io.AddMousePosEvent(insertPoint.x,insertPoint.y);frame(s);
        io.AddKeyEvent(ImGuiMod_Shift,true);io.AddKeyEvent(ImGuiKey_A,true);frame(s);
        io.AddKeyEvent(ImGuiKey_A,false);io.AddKeyEvent(ImGuiMod_Shift,false);frame(s);frame(s);
        assert(GImGui->OpenPopupStack.Size==1);
        popup=GImGui->OpenPopupStack[0].Window;
        click(popup->Pos.x+28,popup->Pos.y+33);
        frame(s);frame(s);
        assert(GImGui->OpenPopupStack.Size==2);
        popup=GImGui->OpenPopupStack[1].Window;
        // Position the pointer on the fifth real menu row (Free group), not
        // on a pixel offset tied to the old default font/spacing.
        click(popup->DC.CursorStartPos.x+20,popup->DC.CursorStartPos.y+ImGui::GetTextLineHeight()*.5f+4*ImGui::GetTextLineHeightWithSpacing());frame(s);frame(s);
        assert(GImGui->OpenPopupStack.Size==1&&s.family==12);
        popup=GImGui->OpenPopupStack[0].Window;
        click(popup->Pos.x+30,popup->Pos.y+popup->Size.y-17);frame(s);
        assert(s.w.objects.at(s.object).freeWord&&s.w.objects.at(s.object).rank==s.rank);
        assert(std::abs(s.w.objects.at(s.object).x-.33f)<.02f);
        assert(FreeCayley::build(1).size()==11&&FreeCayley::build(2).size()==485&&FreeCayley::build(3).size()==4687);
    }
    static void editing(MathSandbox& s,auto& frame){
        auto& io=ImGui::GetIO();
        s.layout=0;s.views[0]={MathDocument::Diagram};
        s.w.objects.at(1).x=.25f;s.w.objects.at(2).x=.75f;
        s.w.objects.at(1).y=s.w.objects.at(2).y=.5f;
        frame(s);frame(s);
        auto drag=[&](float x,float y,float a,float b){
            io.AddMousePosEvent(x,y);frame(s);
            io.AddMouseButtonEvent(0,true);frame(s);
            io.AddMousePosEvent(a,b);frame(s);
            io.AddMouseButtonEvent(0,false);frame(s);
        };
        drag(510,410,580,495);
        assert(s.nodes.size()==1&&s.edges.empty());
        drag(495,410,1120,495);
        assert(s.nodes.size()==2&&s.edges.size()==1);
        drag(890,472,760,425);
        assert(s.nodes.empty()&&s.edges.size()==1);
        io.AddKeyEvent(ImGuiKey_LeftCtrl,true);io.AddKeyEvent(ImGuiMod_Ctrl,true);frame(s);
        assert(std::abs(s.w.objects.at(2).x-.75f)<.001f);
        io.AddKeyEvent(ImGuiMod_Alt,true);io.AddKeyEvent(ImGuiKey_LeftAlt,true);frame(s);
        assert(std::abs((s.w.objects.at(2).x-s.w.objects.at(1).x)*(s.views[0].canvasMax.x-s.views[0].canvasMin.x)-160)<2);
        io.AddMouseWheelEvent(0,1);frame(s);
        assert(std::abs((s.w.objects.at(2).x-s.w.objects.at(1).x)*(s.views[0].canvasMax.x-s.views[0].canvasMin.x)-180)<2);
        io.AddMouseWheelEvent(0,-1);frame(s);
        io.AddKeyEvent(ImGuiKey_LeftCtrl,false);io.AddKeyEvent(ImGuiMod_Ctrl,false);frame(s);
        s.w.objects.at(2).x=.75f;
        drag(541,449,678,454);
        assert(std::abs(s.w.objects.at(1).y-s.w.objects.at(2).y)<.001f);
        drag(678,449,1072,550);
        assert(std::abs(s.w.objects.at(1).x-s.w.objects.at(2).x)<.001f);
        s.w.objects.at(1).x=.25f;s.w.objects.at(1).y=.5f;frame(s);
        io.AddKeyEvent(ImGuiMod_Shift,true);io.AddKeyEvent(ImGuiMod_Ctrl,true);
        drag(541,449,681,515);
        io.AddKeyEvent(ImGuiMod_Shift,false);io.AddKeyEvent(ImGuiMod_Ctrl,false);
        frame(s);
        io.AddKeyEvent(ImGuiMod_Alt,false);io.AddKeyEvent(ImGuiKey_LeftAlt,false);frame(s);
        auto& a=s.w.objects.at(1);auto& b=s.w.objects.at(2);
        assert(std::abs(a.y-b.y)<.001f&&std::abs((b.x-a.x)*(s.views[0].canvasMax.x-s.views[0].canvasMin.x)-160)<2);
        io.AddKeyEvent(ImGuiKey_Delete,true);frame(s);
        io.AddKeyEvent(ImGuiKey_Delete,false);frame(s);
        assert(s.w.objects.size()==1&&s.w.arrows.empty());
        for(int i=0;i<19;i++){
            s.family=i;frame(s);
        }
        s.family=0;
        using namespace Algebra;
        Group g{Kind::Cyclic,6,1};
        for(auto kind:{Structure::Set,Structure::Ring,Structure::Module}){
            g.structure=kind;g.scalars=6;
            int k=s.w.add(g);
            int i=s.w.link(k,k,{},true);
            s.selectArrow(i);
            s.layout=3;
            for(int j=0;j<4;j++)s.views[j]={j};
            frame(s);
            if(kind!=Structure::Set){
                s.toggleEnds(i);frame(s);
                s.toggleEnds(i);frame(s);
            }
        }
        s.layout=0;
        s.views[0]={MathDocument::Proof};s.statement="Claim $x$";
        s.draft[0].tex="x=y";frame(s);
        s.views[0].reading=StudyAtlas::Formulae;frame(s);
        for(int mode=0;mode<4;mode++){
            s.views[0]={mode};frame(s);
        }
    }
    static void run(MathSandbox& s,auto& frame) {
        auto& atlas=s.atlas;
        assert(atlas.open && s.layout==3 && !s.active.empty());
        assert(s.views[1].mode==MathDocument::Proof && s.views[3].mode==MathDocument::Animation&&s.views[1].reading==StudyAtlas::Proof&&s.views[0].mode==MathDocument::Ribbons&&s.views[2].mode==MathDocument::Diagram);
        const int legacyCards=int(std::count_if(atlas.cards.begin(),atlas.cards.end(),[](const auto& c){return !c.supplemental;}));
        assert(legacyCards==122);
        std::set<std::string> ids;
        for(auto& c:atlas.cards){assert(ids.insert(c.id).second);if(c.supplemental)assert(c.code.empty());}
        for(auto id:{"VIII.1.1","VIII.1.2a","VIII.1.2b","VIII.1.3","VIII.1.4a","VIII.1.4b","VIII.1.5a","VIII.1.5b"})assert(ids.contains(id));
        for(auto id:{"VIII.2.1","VIII.2.2a","VIII.2.2b","VIII.2.2c","VIII.2.2d","VIII.2.3a","VIII.2.3b","VIII.2.4",
                     "VIII.3.1","VIII.3.2","VIII.3.3a","VIII.3.3b","VIII.4.1","VIII.4.2a","VIII.4.2b","VIII.4.2c","VIII.4.3","VIII.4.4"})assert(ids.contains(id));
        const auto chapterIVIds=ChapterIVAtlas::ids();
        assert(chapterIVIds.size()>=22);
        for(auto id:{"II.5.5","II.7.5","II.7.6","II.7.7"})assert(ids.contains(id));
        std::set<std::string> chapterIVSections;
        for(auto& id:chapterIVIds){
            assert(ids.contains(id));
            auto subsection=id;
            if(!subsection.empty()&&subsection.back()>='a'&&subsection.back()<='z')subsection.pop_back();
            chapterIVSections.insert(subsection);
        }
        for(int section=1;section<=6;section++){
            constexpr int counts[]={4,5,3,4,3,3};
            for(int subsection=1;subsection<=counts[section-1];subsection++)
                assert(chapterIVSections.contains("IV."+std::to_string(section)+"."+std::to_string(subsection)));
        }
        assert(chapterIVSections.size()==22);
        constexpr size_t exercises=60;
        std::set<std::string> exerciseSections;
        int exerciseCount=0;
        for(auto& c:atlas.cards){
            if(c.exercise){
                exerciseSections.insert(c.section);++exerciseCount;
                assert(c.type=="T"&&c.exercise->valid(c.steps.size()));
            }else assert(!exerciseSections.contains(c.section));
        }
        assert(exerciseCount==exercises&&exerciseSections.size()==32);
        assert(atlas.cards.size()==size_t(legacyCards+30)+chapterIVIds.size()+exercises);
        auto chapter=[&](const std::string& id){auto it=std::find_if(atlas.cards.begin(),atlas.cards.end(),[&](auto& c){return c.id==id;});assert(it!=atlas.cards.end());return atlas.chapterOf(*it);};
        assert(chapter("I.1.1")==chapter("VIII.1.1")&&chapter("VIII.1.1")!=chapter("VIII.2.1"));
        assert(chapter("VIII.2.1")==chapter("VIII.3.1")&&chapter("VIII.3.1")==chapter("VIII.4.1"));
        assert(chapter(chapterIVIds.front())==3&&chapter(chapterIVIds.back())==3&&chapter("VIII.2.1")==4&&chapter("A.1.1")==5);
        assert(atlas.dictionary.size()>=97);
        for(auto& d:atlas.dictionary){
            assert(!d.name.empty()&&!d.body.empty()&&!d.first.empty());
            size_t i=0;
            while((i=d.body.find('$',i))!=std::string::npos){
                size_t end=d.body.find('$',++i);
                assert(end!=std::string::npos);
                assert(MathNotation::formulae.contains(d.body.substr(i,end-i)));
                i=end+1;
            }
        }
        s.views[1].reading=StudyAtlas::Lean;frame(s);s.views[1].reading=StudyAtlas::Proof;
        s.views[0].whole=true;s.views[2].decorated=false;s.views[2].length=200;
        atlas.current=1;frame(s);
        assert(s.views[0].whole&&!s.views[2].decorated&&s.views[2].length==200);
        s.views[0].whole=false;s.views[2].decorated=true;
        atlas.current=0;frame(s);
        assert(!s.views[0].whole&&s.views[2].decorated);
        assert(s.playback.index==0&&s.playback.preview);
        s.playback.toggle(2);s.playback.seek(0,.99999f);frame(s);
        assert(atlas.frame()==1&&s.lastStep==1&&s.playback.playing);
        s.playback.seek(1,.99999f);frame(s);
        assert(!s.playback.playing&&s.playback.phase==1&&atlas.frame()==1);
        s.playback.toggle(2);assert(s.playback.index==0);
        s.playback.loop=true;s.playback.seek(1,.99999f);frame(s);
        assert(s.playback.playing&&s.playback.index==0&&atlas.frame()==0);
        s.playback.loop=false;s.playback.playing=false;
        s.nodeTex[1]="S_1";
        int generalSteps=0,exampleCards=0,exampleSteps=0;
        int legacyGeneralSteps=0,legacyExampleCards=0,legacyExampleSteps=0;
        for(int i=0;i<int(atlas.cards.size());i++) {
            atlas.current=i;
            auto& card=atlas.cards[i];
            assert(card.steps.size()==card.frames.size());
            assert(!card.definitions.empty());
            if(card.id=="III.7.3")assert(atlas.matchesDefinition(card,atlas.fold("нормальное замыкание")));
            assert(card.details.size()==card.steps.size());
            atlas.expanded=true;
            for(auto& detail:card.details){
                assert(!detail.lines.empty());
                for(auto& line:detail.lines)assert(MathNotation::formulae.contains(line));
            }
            for(auto& text:card.labels)assert(MathNotation::formulae.contains(text));
            for(int j=0;j<int(card.steps.size());++j) {
                card.step=j;
                frame(s);
                assert(s.views[3].mode==MathDocument::Animation&&s.playback.index==j);
                assert(MathNotation::ink.contains(MathNotation::formulae.at(card.frames[j])));
                s.playback.preview=false;s.playback.phase=.43f;frame(s);
                s.playback.phase=1.f;frame(s);
                ++generalSteps;if(!card.supplemental)++legacyGeneralSteps;
                if(card.supplemental)assert(s.bindings.size()==card.steps.size());
                if(!s.bindings.empty()){assert(s.bindings.size()==card.steps.size()); for(int k:s.bindings[j].arrows)assert(s.edges.contains(k));}
                assert(MathNotation::formulae.contains(card.frames[j]));
                assert(s.lastStep==j && s.active==card.id);
                assert(s.w.objects.contains(s.object));
                if(s.arrow)assert(s.w.arrows.contains(s.arrow));
            }
            try{auto restored=s.decodeScene(s.sceneJson());assert(restored.doc.views[3].mode==MathDocument::Animation);assert(restored.doc.w.sameState(s.w));assert(restored.doc.categories==s.categories);if(card.supplemental)assert(restored.lean.empty());}
            catch(const std::exception& e){std::fprintf(stderr,"Save roundtrip %s: %s\n",card.id.c_str(),e.what());throw;}
            auto& view=s.views[0];
            view.whole=true;frame(s);
            auto scope=s.ribbonSlice(view);
            for(auto& [key,ob]:s.w.objects)assert(s.hidden(key)||scope.objects.contains(key));
            for(auto& [key,map]:s.w.arrows)assert(s.hidden(map.from)||s.hidden(map.to)||scope.arrows.contains(key));
            view.whole=false;
            if(card.id=="A.2.6")assert(card.steps.size()==6&&card.code.find("cauchyWithCluster")!=std::string::npos);
            if(card.section=="I.3"||card.section=="I.4")
                for(auto& [key,ob]:s.w.objects)assert(RibbonVisual::elements(ob).empty());
            if(card.id=="A.1.5"){
                auto stack=s.ribbonSlice(view);
                assert(stack.chain&&stack.objects.size()==5&&stack.arrows.size()==4);
                view.expandInclusions=false;assert(s.ribbonSlice(view).objects.size()==2);view.expandInclusions=true;
                s.w.remove(0,2);frame(s);assert(s.ribbonSlice(view).objects.size()==3);
            }
            if(card.id=="II.8.2"){
                auto& q=s.w.arrows.at(2);
                assert(q.relation==Algebra::Relation::Projection&&s.w.objects.at(q.to).form==Algebra::Form::Cosets);
                s.nodes={q.to};s.edges.clear();s.select(q.to);frame(s);
                auto only=s.ribbonSlice(view);
                assert(!s.arrow&&only.arrows.empty()&&only.objects.size()==1);
                assert(RibbonVisual::elements(s.w.objects.at(q.to)).front()=="H");
            }
            if(card.id=="II.6.4")assert(!s.w.arrows.at(1).representatives.empty());
            if(card.id=="II.4.2")assert(s.w.objects.at(2).form==Algebra::Form::Cyclic);
            atlas.expanded=false;
            if(card.id=="I.4.4"){
                assert(s.morphism(1)==MathDocument::Iso);
                s.toggleEnds(1);
                auto e=s.ends.at(1);
                assert(s.notation(s.w.arrows.at(e.kernel).from)=="0");
                assert(s.notation(s.w.arrows.at(e.cokernel).to)=="0");
                frame(s);
            }
            if(card.preset=="snake")assert(s.snakeLink && s.w.objects.size()==18 && s.ends.size()==3);
            if(card.preset=="snake"){
                s.toggleEnds(6);assert(s.hidden(9)&&s.hidden(10));
                s.toggleEnds(6);assert(!s.hidden(9)&&!s.hidden(10));
            }
            if(card.supplemental&&!card.exercise)assert(StudyAtlas::hasExample(card));
            if(!StudyAtlas::hasExample(card))continue;
            card.example=true;++exampleCards;if(!card.supplemental)++legacyExampleCards;
            for(int j=0;j<int(card.steps.size());++j){
                card.step=j;frame(s);++exampleSteps;if(!card.supplemental)++legacyExampleSteps;
                if(card.supplemental)assert(s.bindings.size()==card.steps.size());
                if(!s.bindings.empty()){
                    assert(s.bindings.size()==card.steps.size());
                    for(int k:s.bindings[j].arrows)assert(s.edges.contains(k));
                    if(!card.supplemental)assert(s.bindings[j].status(s.w)!=AtlasSemantics::Evidence::Unchecked);
                }
            }
            try{auto restored=s.decodeScene(s.sceneJson());assert(restored.doc.w.sameState(s.w));assert(restored.doc.categories==s.categories);if(card.supplemental)assert(restored.lean.empty());}
            catch(const std::exception& e){std::fprintf(stderr,"Save roundtrip example %s: %s\n",card.id.c_str(),e.what());throw;}
            s.views[0].whole=true;frame(s);s.views[0].whole=false;
            assert(s.views[2].mode==MathDocument::Diagram);
            if(card.id=="II.7.4"){
                auto original=s.w.arrows.at(2),edit=original;edit.image[0]=1;s.updateMap(2,edit);
                assert(s.bindings.back().status(s.w)==AtlasSemantics::Evidence::Mismatch);
                assert(s.stepTables(false)&&s.w.arrows.at(2).image==original.image);
                assert(s.bindings.back().status(s.w)==AtlasSemantics::Evidence::Exact);
                assert(s.stepTables(true)&&s.w.arrows.at(2).image==edit.image);
                assert(s.stepTables(false)&&s.w.arrows.at(2).image==original.image);
            }
            if(card.id=="A.3.4"){
                assert(s.w.evaluateReal(3,-2.)==5.);
                auto inputs=s.analysisInputs;inputs.center=1;inputs.radius=2;inputs.other=3;
                s.applyAnalysisInputs(inputs);frame(s);
                assert(s.analysisInputs==inputs&&s.w.evaluateReal(3,3.)==11.);
                assert(s.historyStep(false));frame(s);assert(s.w.evaluateReal(3,-2.)==5.);
                assert(s.historyStep(true));frame(s);assert(s.w.evaluateReal(3,3.)==11.);
                assert(s.historyStep(false));frame(s);
            }
            if(card.id=="II.5.1")assert(s.w.objects.at(1).freeWord);
            if(card.model=="action"){
                auto& action=s.w.arrows.at(1);
                assert(action.relation==Algebra::Relation::Action&&!action.image.empty());
                int k=s.curry(1);
                auto& rho=s.w.arrows.at(k);
                assert(s.curry(1)==k&&Algebra::preserves(s.w.objects.at(rho.from),s.w.objects.at(rho.to),rho.image));
                auto initial=rho;
                auto table=action.image;
                s.updateMap(k,*s.rebind(k,0,{0}));
                for(int j=0;j<int(action.image.size());j++)assert(action.image[j]==j%3);
                s.updateMap(k,initial);
                assert(action.image==table);
                frame(s);
            }
            if(card.preset=="map"&&s.bindings.empty()){
                card.multiplier=2;s.applyParameter();
                assert(s.w.arrows.at(s.arrow).image[1]==2);
                if(s.adjustableFiniteExample()){
                    s.rebuildExample(s.analysisInputs,12,4);frame(s);
                    assert(s.w.objects.at(1).size()==12&&s.w.objects.at(2).size()==4);
                    assert(s.w.arrows.at(1).image[11]==3);
                    assert(s.historyStep(false));frame(s);assert(s.w.objects.at(1).size()==6);
                }
            }
            card.example=false;frame(s);
        }
        atlas.current=0;frame(s);
        assert(legacyCards==122&&legacyGeneralSteps==340&&legacyExampleCards==91&&legacyExampleSteps==259);
        assert(atlas.cards.size()==152+chapterIVIds.size()+exercises&&generalSteps>=418+int(chapterIVIds.size())&&exampleCards==121+int(chapterIVIds.size())&&exampleSteps>=337+int(chapterIVIds.size()));
        std::printf("Atlas: %zu cards, %d general steps, %d examples, %d example steps; legacy 122/340/91/259 intact\n",atlas.cards.size(),generalSteps,exampleCards,exampleSteps);
        assert(s.nodeTex.at(1)=="S_1");
        atlas.open=false;frame(s);
        assert(s.active.empty() && s.w.objects.size()==2 && s.windows.size()==1);
        s.toggleEnds(1);
        auto ends=s.ends.at(1);
        assert(s.morphism(1)==MathDocument::Epi);
        assert(s.morphism(ends.kernel)==MathDocument::Mono);
        assert(s.notation(s.w.arrows.at(ends.cokernel).to)=="0");
        assert(s.notation(s.w.arrows.at(ends.kernel).from)!="0");
        assert(s.w.junction(ends.kernel,1).exact());
        assert(s.w.junction(1,ends.cokernel).exact());
        s.toggleEnds(1);s.toggleEnds(1);
        assert(s.w.objects.size()==4);
        frame(s);
        atlas.open=true;frame(s);
        assert(legacyCards==122&&legacyGeneralSteps==340&&legacyExampleCards==91&&legacyExampleSteps==259);
        assert(atlas.cards.size()==152+chapterIVIds.size()+exercises&&generalSteps>=418+int(chapterIVIds.size())&&exampleCards==121+int(chapterIVIds.size())&&exampleSteps>=337+int(chapterIVIds.size()));
        std::printf("Atlas: %zu cards, %d general steps, %d examples, %d example steps; legacy 122/340/91/259 intact\n",atlas.cards.size(),generalSteps,exampleCards,exampleSteps);
        assert(s.nodeTex.at(1)=="S_1");
    }
};

int main() {
    ImGui::CreateContext();UiTheme::apply(false);
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;
    io.DisplaySize={1350,800};
    MathNotation::fonts();
    assert(MathNotation::formulae.size()>=600);
    for(auto& [key,index]:MathNotation::formulae)assert(io.Fonts->GetCustomRectByIndex(index)->IsPacked());
    for(auto catalog:{"FoundationNotation.tsv","TensorNotation.tsv"}){
        std::ifstream in(MathNotation::data()/catalog);
        assert(in);
        std::string key;size_t keys=0;
        while(std::getline(in,key)){
            if(!key.empty()&&key.back()=='\r')key.pop_back();
            if(key.empty())continue;
            assert(MathNotation::formulae.contains(key));++keys;
        }
        assert(keys>0);
    }
    testTabs();
    MathSandbox first, second;
    SandboxTest::notationRows(first);
    auto frame=[&](MathSandbox& s){
        ImGui::NewFrame();
        s.Draw(28);
        ImGui::Render();
        SandboxTest::checkDraw(s);
        return ImGui::GetDrawData()->TotalVtxCount;
    };
    SandboxTest::initialChrome(first,frame);
    SandboxTest::run(first,frame);
    frame(second);SandboxTest::editing(second,frame);
    MathSandbox third;ImGui::NewFrame();third.Draw(28);ImGui::Render();SandboxTest::gestures(third,frame);
    MathSandbox fourth;SandboxTest::ribbons(fourth,frame);
    MathSandbox fifth;SandboxTest::ribbonEditor(fifth,frame);
    MathSandbox independent;SandboxTest::independentRibbons(independent,frame);
    SandboxTest::ribbonSelection(*std::make_unique<MathSandbox>(),frame);
    MathSandbox presentations;SandboxTest::presentations(presentations,frame);
    MathSandbox countable;SandboxTest::countableDiagram(countable,frame);
    MathSandbox plots;SandboxTest::plotNavigation(plots,frame);
    MathSandbox spatial;SandboxTest::spatialNavigation(spatial,frame);
    MathSandbox sixth;SandboxTest::sceneDocuments(sixth,frame);
    MathSandbox categorical;SandboxTest::categoricalUI(categorical,frame);
    MathSandbox categoryDiagram;SandboxTest::categoryDiagramUI(categoryDiagram,frame);
    MathSandbox finiteDiagrams;SandboxTest::finiteDiagramUI(finiteDiagrams,frame);
    MathSandbox seventh;SandboxTest::freeGraphOverview(seventh,frame);
    MathSandbox integrated;SandboxTest::mathToolsTogether(integrated,frame);
    io.DisplaySize={800,500};
    frame(first);
    ImGui::DestroyContext();
}
