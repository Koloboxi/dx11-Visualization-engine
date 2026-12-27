#include "../graphics.h"

#include "DockHost.h"
#include "UiTheme.h"
#include "TabStripWindow.h"
#include "SceneWindow.h"
#include "MainMenuWindow.h"
#include "SEMWindow.h"
#include "TransformWindow.h"
#include "ConsoleWindow.h"
#include "VectorPick.h"

#include "MathSandbox.h"
#include "../solar/SolarPanel.h"
#include <format>
#include <string>

const std::vector<Scenario>& Scenarios() {
    static const std::vector<Scenario> catalog = {
        {"Solar system", "Live ephemerides, planetary orbits and an Earth observer", nullptr, false, MakeSolarPanel},
        {"Math sandbox", "Finite groups, homomorphisms and diagrams", nullptr, false,
            [](ID3D11Device*) -> std::unique_ptr<Panel> { return std::make_unique<MathSandbox>(); }},
        {"SEM", "Import CSV3D or resume a saved pipeline", nullptr, true},
        {"3D scene", "Start empty or load a saved scene"},
        {"Newton", "Mechanics", &Scene::LoadNewtonDemo},
        {"Persistent homology", "Explore a filtration", &Scene::LoadPersistentHomologyScene},
        {"General relativity", "Spacetime", &Scene::LoadGRScene},
        {"Ideal gas", "Particle simulation", &Scene::LoadIdealGasScene}
    };
    return catalog;
}

void Graphics::Gui()
{
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    static int fpsCounter = 0;
    static std::string fpsStr;
    ++fpsCounter;
    if (fpsTimer.GetMillisecondsElapsed() >= 1000) {
        fpsTimer.Restart();
        fpsStr = std::format("{}", fpsCounter);
        fpsCounter = 0;
    }

    const auto& catalog = Scenarios();
    for (auto& t : tabs) {
        if (t.get() == active || !t->view || !t->view->sem.Busy()) continue;
        SemSessionNS::BindWorkspace(&t->view->sem);
        t->view->sem.Sync(t->view->scene);
    }
    auto v = ActiveView();
    SemSessionNS::BindWorkspace(v ? &v->sem : nullptr);
    const float h = TabStripWindow::Height();
    WindowChrome::maximized=IsZoomed(hwnd)!=FALSE;
    auto action = TabStripWindow::Draw(tabs, active, focusTab);
    focusTab = false;
    Launch launch;
    if (!v) {
        // Preserve the docking tree while a full-screen panel covers the viewport.
        auto host = ImGui::FindWindowByName("##dockhost");
        if (host) ImGui::DockSpace(host->GetID("##dockspace"), {}, ImGuiDockNodeFlags_KeepAliveOnly);
    }
    if (!active) {
        bool previous=light;
        launch=MainMenuWindow::Draw(catalog,light,h);
        if(previous!=light){
            UiTheme::apply(light);
        }
    }
    else if (active->panel) active->panel->Draw(h);
    else DrawViewport(h, fpsStr.c_str());

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    // Commit after rendering. Draw lists and input still refer to the outgoing tab.
    if(action.caption!=WindowChrome::None){
        WPARAM cmd=action.caption==WindowChrome::Close?SC_CLOSE:action.caption==WindowChrome::Minimize?SC_MINIMIZE:
                    WindowChrome::maximized?SC_RESTORE:SC_MAXIMIZE;
        PostMessageW(hwnd,WM_SYSCOMMAND,cmd,0);
    }
    if (launch.mode) Open(launch);
    else if (action.select != active) Switch(action.select);
    if (action.close && !action.close->Busy()) {
        if (action.close == active) {
            auto it = std::find_if(tabs.begin(), tabs.end(), [&](auto& t){ return t.get() == active; });
            Switch(it != tabs.begin() ? std::prev(it)->get() :
                (tabs.size() > 1 ? tabs[1].get() : nullptr));
        }
        std::erase_if(tabs, [&](auto& t){ return t.get() == action.close; });
        if (auto cur = ActiveView()) SemSessionNS::BindWorkspace(&cur->sem);
        focusTab = true;
    }
}

void Graphics::Switch(Document* doc) {
    if (active == doc) return;
    if (auto old = ActiveView()) old->scene.SuspendViewport();
    active = doc;
    focusTab = true;
    auto v = ActiveView();
    SemSessionNS::BindWorkspace(v ? &v->sem : nullptr);
    if (!v) return;
    auto& scene = v->scene;
    scene.lightTheme = light;
    scene.blockMousePick = scene.blockMouseWheel = true;
    if (!scene.GetMaskRTV())
        scene.OnResize(depthStencilView.Get(), depthStencilViewNoMSAA.Get(), renderTargetView.Get(), windowWidth, windowHeight);
    scene.ResumeViewport();
    v->sem.shownActive = -1;
}

void Graphics::Open(const Launch& launch) {
    if (auto owner = SemSessionNS::OwnerOf(launch.directory)) {
        for (auto& t : tabs) if (t->view && &t->view->sem == owner) {
            Switch(t.get());
            owner->SetActive(t->view->scene, owner->IndexOfWorkDir(launch.directory));
            return;
        }
    }
    auto& mode = *launch.mode;
    auto doc = std::make_unique<Document>();
    doc->id = nextId++;
    doc->title = mode.title;
    if (mode.create) doc->panel = mode.create(device.Get());
    else {
        doc->view = std::make_unique<Viewport>();
        auto& scene = doc->view->scene;
        auto& lua = doc->view->lua;
        if (!scene.Initialize(device.Get(), deviceContext.Get(), shadersPath, depthStencilView.Get(),
            depthStencilViewNoMSAA.Get(), renderTargetView.Get(), &vertexshader, windowWidth, windowHeight)) return;
        scene.gsThicknessCB = &cb_gs_geometryshader;
        scene.sceneTreeOnly = mode.sem;
        scene.workspaceLabel = mode.title;
        lua.sceneFloatMap = &scene.sceneFloats;
        lua.sceneSliders = &scene.sceneSliders;
        lua.BindToScene(scene);
        SemSessionNS::BindWorkspace(&doc->view->sem);
        if (mode.load) {
            (scene.*mode.load)();
            lua.ReApplyAll(scene.primitives);
        }
        if (!launch.directory.empty()) {
            if (SEMWindow::AddImport(scene, launch.source, launch.directory, true))
                doc->view->sem.Active().LoadSessionStages(scene);
        } else if (!launch.source.empty()) SEMWindow::BeginSourceImport(scene, launch.source);
    }
    tabs.push_back(std::move(doc));
    Switch(tabs.back().get());
}

void Graphics::DrawViewport(float tabH, const char* fps) {
    auto& scene = ActiveView()->scene;
    auto& luaEditor = ActiveView()->lua;
    bool blockMousePick = false, blockMouseWheel = false;
    DockHost::Begin(scene, blockMousePick, fps, tabH, scene.sceneTreeOnly ? &SEMWindow::DrawTopStripProgress : nullptr);
    if (scene.sceneTreeOnly) SEMWindow::Draw(scene, blockMousePick);
    active->title = scene.workspaceLabel;
    light = scene.lightTheme;
    SceneWindow::Draw(scene, luaEditor, blockMousePick, blockMouseWheel);
    TransformWindow::Draw(scene, blockMousePick);
    ConsoleWindow::Draw(scene, luaEditor, blockMousePick, blockMouseWheel);

    if (scene.stagingEnabled && ImGui::IsMouseDoubleClicked(0) && !ImGui::GetIO().WantCaptureMouse &&
        !scene.sceneToolActive)
        scene.ClearStaged();

    VectorPick::Process(scene, luaEditor);

    bool navCubeHover = NavCube::Draw(
        ImVec2((float)windowWidth, (float)windowHeight), scene.camera);
    if (navCubeHover) blockMousePick = true;

    // Block camera zoom whenever the wheel is over any ImGui window/popup, the
    // same way blockMousePick guards clicks. The dock host's central node is a
    // pass-through, so WantCaptureMouse stays false over the bare 3D viewport.
    if (ImGui::GetIO().WantCaptureMouse) blockMouseWheel = blockMousePick = true;

    scene.blockMousePick  = blockMousePick;
    scene.blockMouseWheel = blockMouseWheel;

    DockHost::End();
}
