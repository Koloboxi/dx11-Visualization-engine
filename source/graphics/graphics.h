#pragma once
#include "..\utils\adapterReader.h"
#include "shaders\shaders.h"
#include "imgui\imgui.h"
#include "imgui\implot.h"
#include "imgui\imgui_impl_win32.h"
#include "imgui\imgui_impl_dx11.h"
#include "imgui\imgui_stdlib.h"
#include "scene\scene.h"
#include "navcube\NavCube.h"
#include "..\scripting\LuaUpdaterEditor.h"

#include "../SEM/SemWorkspace.h"
#include "gui/Panel.h"

struct Viewport {
    Scene scene;
    LuaUpdaterEditor lua;
    SemSessionNS::SemWorkspace sem;
    ~Viewport() {
        for (int i = 0; i < sem.Count(); ++i) {
            auto s = sem.At(i);
            s->Validate(scene);
            s->Release();
        }
        scene.ClearScene();
    }
};

struct Scenario {
    const char* title;
    const char* description;
    void (Scene::*load)() = nullptr;
    bool sem = false;
    std::unique_ptr<Panel> (*create)(ID3D11Device*) = nullptr;
};

const std::vector<Scenario>& Scenarios();

struct Launch {
    const Scenario* mode = nullptr;
    std::string source, directory;
};

struct Document {
    int id;
    std::string title;
    std::unique_ptr<Viewport> view;
    std::unique_ptr<Panel> panel;
    bool Busy() const { return view && view->sem.Busy(); }
};

class Graphics
{
public:
	bool Initialize(HWND hwnd, int width, int height);
	void OnResize(int newWidth, int newHeight);
	void RenderFrame();

	int GetClientWindowWidth();
	int GetClientWindowHeight();
	XMFLOAT2 ScreenCoords2NDC(int x, int y);

    Viewport* ActiveView() { return active ? active->view.get() : nullptr; }

private:
    std::vector<std::unique_ptr<Document>> tabs;
    Document* active = nullptr;
    int nextId = 1;
    bool focusTab = true;
    bool light = false;
    void Switch(Document* doc);
    void Open(const Launch& launch);
    void DrawViewport(float inset, const char* fps);

	bool InitializeDirectX(HWND hwnd);
	void ResetResources();
	void InitializeResources();
	bool InitializeShaders();

	void Gui();

	HWND hwnd = nullptr;
	int windowWidth = 0;
	int windowHeight = 0;

	Microsoft::WRL::ComPtr<ID3D11Device> device;
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;
	Microsoft::WRL::ComPtr<IDXGISwapChain> swapchain;
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;

	std::wstring shadersPath;
	VertexShader vertexshader;

	ConstantBuffer<CB_GS_geometryshader> cb_gs_geometryshader{};

	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;

	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilViewNoMSAA;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBufferNoMSAA;

	Microsoft::WRL::ComPtr<ID3D11BlendState> blendState;

	Timer fpsTimer;
};
