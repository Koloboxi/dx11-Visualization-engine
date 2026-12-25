#include "scene.h"
#include "..\..\loaders\STLLoader.h"
#include "..\..\loaders\OBJLoader.h"
#include "..\..\loaders\CSVMeshLoader.h"
#include "..\..\loaders\CSV3DLoader.h"
#include <fstream>
#include <algorithm>
#include <numeric>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <set>
#include <tuple>
#include <cmath>
#include <utility>

namespace {
	std::string ResolveScenesDir()
	{
		char* appdata = nullptr;
		size_t len = 0;
		_dupenv_s(&appdata, &len, "APPDATA");
		std::filesystem::path base = appdata ? std::filesystem::path(appdata) : std::filesystem::current_path();
		if (appdata) free(appdata);
		std::filesystem::path dir = base / "VEngineDX11" / "Scenes";
		std::error_code ec;
		std::filesystem::create_directories(dir, ec);
		return dir.string() + "\\";
	}
}

bool Scene::Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext, std::wstring shadersPath, ID3D11DepthStencilView* dsView, ID3D11DepthStencilView* dsViewNoMSAA, ID3D11RenderTargetView* mainRTV, VertexShader* vs, int windowWidth, int windowHeight)
{
	this->device = device;
	this->deviceContext = deviceContext;

	this->dsView = dsView;
	this->dsViewNoMSAA = dsViewNoMSAA;
	this->mainRTV = mainRTV;

	this->vsMain = vs;
	this->shadersPath = shadersPath;

	this->width = windowWidth;
	this->height = windowHeight;

	PrimitiveConstructor::device = device;
	PrimitiveConstructor::deviceContext = deviceContext;

	if (!InitializeDirectX()) return false;

	camera.SetProjectionValues(this->width, this->height, -1000000, 1000000);
	this->camera.SetRotation(Projections::DIM);
	this->camera.SetPosition(BaseVectors::ORIGIN);

	this->orientationTransformer.Initialize(device, deviceContext);
	this->navGizmo.Initialize(device, deviceContext);
	this->navGizmo.UpdateLighting(this->ambient, this->intensity, this->shininess, this->smoothShade);

	this->UpdateLight();
	this->scenesPath = ResolveScenesDir();
	this->UpdateSavedScenes();
	this->tpsTimer.Start();

	this->root.name = "";

	// Seed the line-thickness presets, ordered thickest to thinnest after the
	// default. Style 0 keeps the historical width so the grid and trajectories look
	// unchanged; the SEM overlays map onto styles 1..4 (see LineStyleId).
	this->lineStyles = {
		{ "Default",  0.0010f },
		{ "Thick",    0.0030f },
		{ "Medium",   0.0016f },
		{ "Thin",     0.0009f },
		{ "Hairline", 0.0005f },
	};

	return true;
}

float Scene::LineStyleThickness(int idx) const
{
	if (idx < 0 || idx >= (int)this->lineStyles.size())
		return this->lineStyles.empty() ? 0.001f : this->lineStyles[0].thickness;
	return this->lineStyles[idx].thickness;
}

void Scene::ApplyLineThickness(float t)
{
	if (!this->gsThicknessCB) return;
	this->gsThicknessCB->data.Thickness = t;
	this->gsThicknessCB->ApplyChanges();
}

// Full-resolution MSAA and picking buffers are needed only by the visible tab.
// OnResize rebuilds the borrowed view arrays when the tab becomes visible.
void Scene::SuspendViewport()
{
    maskSRV.Reset(); outlinesSRV.Reset(); sceneSRV.Reset();
    maskRTV.Reset(); outlinesRTV.Reset(); primitivesIDsRTV.Reset();
    geometryPresenceMask.Reset(); geometryPresenceMaskResolved.Reset();
    outlinesTexture.Reset(); outlinesTextureResolved.Reset();
    mainRTVTexture.Reset(); mainRTVTextureResolved.Reset();
    primitivesIDsTexture.Reset(); primitivesIDsTextureStaging.Reset();
}

void Scene::OnResize(ID3D11DepthStencilView* dsView, ID3D11DepthStencilView* dsViewNoMSAA, ID3D11RenderTargetView* mainRTV, int newWidth, int newHeight)
{
	this->dsView = dsView;
	this->dsViewNoMSAA = dsViewNoMSAA;
	this->mainRTV = mainRTV;
	this->width = newWidth;
	this->height = newHeight;
	this->camera.SetProjectionValues(this->width, this->height, -1000000, 1000000);

	try {
		HRESULT hr = CreateResources();
		COM_ERROR_IF_FAILED(hr, "Failed to create resources.");
	}
	catch (COMException& exception) {
		ErrorLogger::Log(exception);
	}
}

ID3D11RenderTargetView* Scene::GetMaskRTV() const
{
	return this->maskRTV.Get();
}

void Scene::Draw()
{
	DrawGrid();
	const std::vector<Primitive*>& primitivesOrdered = GetPrimitivesSorted();

	// Bind the section clip-plane once; it persists on VS slot 1 across the
	// per-primitive draws (Primitive::Draw only rebinds slot 0).
	this->ApplySectionCB();

	const bool doIDPass = !this->blockMousePick && this->idPassNeeded;
	if (doIDPass)
		this->deviceContext->ClearRenderTargetView(this->primitivesIDsRTV.Get(), Colors::clearColor);

	for (Primitive* p : primitivesOrdered) {
        if (!p->visible || !p->GetVertexCount()) continue;
		UCHAR dim = p->GetDimension();
		switch (dim) {
		case 0:
			this->deviceContext->GSSetShader(p->pointStyle == Primitive::POINTSTYLE_DOT
				? this->geometryshaderdots.GetShader() : this->geometryshaderpoints.GetShader(), NULL, 0);
			break;
		case 1:
			this->deviceContext->GSSetShader(this->geometryshaderthickness.GetShader(), NULL, 0);
			// Push this line's own style width; the GS reads Thickness per draw.
			this->ApplyLineThickness(this->LineStyleThickness(p->lineStyle));
			break;
		case 2: this->deviceContext->GSSetShader(nullptr, NULL, 0); break;
		}

		XMMATRIX projectionMatrix = this->camera.GetProjectionMatrix();

		// Render solids without backface culling when the global no-cull toggle
		// is on, or while sectioning so the interior revealed by the cut is
		// filled in rather than see-through.
		const bool noCull = this->rsNoCull || this->section.enabled;
		this->deviceContext->RSSetState(
			noCull ? this->rasterizerSolidNoCull.Get() : this->rasterizerSolid.Get());

		if (doIDPass) {
			this->deviceContext->OMSetRenderTargets(1, this->rtvIDs, this->dsViewNoMSAA);
			this->deviceContext->PSSetShader(this->pixelShaderWriteIDs.GetShader(), NULL, 0);
			this->deviceContext->PSSetConstantBuffers(1, 1, this->cb_ps_id.GetAddressOf());
			this->SetIDToWrite(p->id);
			p->Draw(this->camera.GetViewMatrix(), projectionMatrix);
		}

		this->deviceContext->OMSetRenderTargets(1, this->rtvsMain, this->dsView);
		this->deviceContext->PSSetShader(this->pixelShaderMain.GetShader(), NULL, 0);

		if (dim < 2) {
			XMFLOAT4 col = p->GetColor();
			if (p->selected) {
				p->SetColor(Colors::SelectedColor);
				this->deviceContext->OMSetDepthStencilState(this->dsStateNoDepth.Get(), 0);
			}
			// A see-through dot cloud is depth-tested but writes no depth, so its
			// dots blend over one another instead of blocking the ones behind.
			else if (dim == 0 && p->pointStyle == Primitive::POINTSTYLE_DOT && p->GetTransparent()) {
				this->deviceContext->OMSetDepthStencilState(this->dsStateDepthNoWrite.Get(), 0);
			}
			p->Draw(this->camera.GetViewMatrix(), projectionMatrix);

			p->SetColor(col);
			this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);
			continue;
		}

		if (this->rsSolid) {
			this->deviceContext->ClearRenderTargetView(this->maskRTV.Get(), Colors::clearColor);

			bool transparent = p->GetTransparent();
			if (transparent) this->deviceContext->OMSetDepthStencilState(this->dsStateDepthNoWrite.Get(), 0);

			if (this->outlineThroughObjets && p->selected){
				this->deviceContext->OMSetRenderTargets(3, this->rtvsMask, this->dsView);
				this->deviceContext->OMSetDepthStencilState(this->dsStateNoDepth.Get(), 0);
				p->Draw(this->camera.GetViewMatrix(), projectionMatrix);

				this->deviceContext->OMSetRenderTargets(1, this->rtvsMain, this->dsView);

				if(transparent) this->deviceContext->OMSetDepthStencilState(this->dsStateDepthNoWrite.Get(), 0);
				else this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);
			}
			else {
				this->deviceContext->OMSetRenderTargets(3, this->rtvsMainMask, this->dsView);
			}

			p->Draw(this->camera.GetViewMatrix(), projectionMatrix);

			this->deviceContext->ResolveSubresource(
				this->geometryPresenceMaskResolved.Get(), 0,
				this->geometryPresenceMask.Get(), 0,
				DXGI_FORMAT_R8_UNORM
			);

			SetOutline(p->selected ? Colors::SelectedColor : Colors::BLACK, p->selected ? 0.3f : 0.1f);
			this->RenderOutlineToTexture(this->outlineThroughObjets && p->selected);
		}
		// Wireframe-only mode: the solid block above is skipped, so a selected
		// object would show no outline. Fill the mask with the primitive's
		// silhouette (no solid fill on the main RTV) and produce the green
		// selection outline from it.
		else if (this->rsWireframe && p->selected) {
			this->deviceContext->ClearRenderTargetView(this->maskRTV.Get(), Colors::clearColor);

			this->deviceContext->OMSetRenderTargets(3, this->rtvsMask, this->dsView);
			this->deviceContext->OMSetDepthStencilState(
				this->outlineThroughObjets ? this->dsStateNoDepth.Get() : this->dsStateDepth.Get(), 0);
			p->Draw(this->camera.GetViewMatrix(), projectionMatrix);

			this->deviceContext->OMSetRenderTargets(1, this->rtvsMain, this->dsView);
			this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);

			this->deviceContext->ResolveSubresource(
				this->geometryPresenceMaskResolved.Get(), 0,
				this->geometryPresenceMask.Get(), 0,
				DXGI_FORMAT_R8_UNORM
			);

			SetOutline(Colors::SelectedColor, 0.3f);
			this->RenderOutlineToTexture(this->outlineThroughObjets);
		}
		if (this->rsWireframe) {
			this->deviceContext->RSSetState(this->rasterizerWireframe.Get());

			XMFLOAT4 col = p->GetColor();
			bool illumination = p->GetIlluminationCapability();

			p->SetColor(XMFLOAT4(1 - col.x, 1 - col.y, 1 - col.z, 1));
			p->SetIlluminationCapability(false);

			p->Draw(this->camera.GetViewMatrix(), projectionMatrix);

			p->SetColor(col);
			p->SetIlluminationCapability(illumination);
		}
	}

	// Auxiliary geometry (trajectories, velocity arrows, gizmo) must stay whole.
	this->ApplySectionCB(true);

	// The per-primitive loop left the GS thickness at the last line's style; restore
	// the default so the trajectories (and any later thick lines) use style 0.
	this->ApplyLineThickness(this->LineStyleThickness(LINESTYLE_DEFAULT));

	DrawTrajectories();

	{
		for (Primitive* sel : this->primitives) {
			if (!sel->selected) continue;
			XMFLOAT3 v = sel->velocity;
			float len2 = v.x*v.x + v.y*v.y + v.z*v.z;
			if (len2 <= 0.01f) continue;
			float len = sqrtf(len2);
			float headLen  = (len * 0.15f < 40.0f) ? len * 0.15f : 40.0f;
			float headRad  = headLen * 0.4f;
			float shaftRad = (headRad * 0.3f > 1.0f) ? headRad * 0.3f : 1.0f;
			XMFLOAT3 pos = sel->GetPosition();
			XMFLOAT3 tip = { pos.x + v.x, pos.y + v.y, pos.z + v.z };
			Primitive* arrow = PrimitiveConstructor::Arrow3d(shaftRad, headRad, headLen, pos, tip, 8,
				XMFLOAT4(1.0f, 0.95f, 0.1f, 1.0f), 0);
			if (arrow) {
				arrow->SetLighting(this->ambient, this->intensity, this->shininess);
				this->deviceContext->IASetInputLayout(this->vsMain->GetInputLayout());
				this->deviceContext->VSSetShader(this->vsMain->GetShader(), NULL, 0);
				this->deviceContext->PSSetShader(this->pixelShaderMain.GetShader(), NULL, 0);
				this->deviceContext->GSSetShader(nullptr, NULL, 0);
				this->deviceContext->RSSetState(this->rasterizerSolid.Get());
				this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);
				this->deviceContext->OMSetRenderTargets(1, this->rtvsMain, this->dsView);
				arrow->Draw(this->camera.GetViewMatrix(), this->camera.GetProjectionMatrix());
				delete arrow;
			}
		}
	}

	this->mainRTV->GetResource(this->mainRTVTexture.GetAddressOf());

	this->deviceContext->ResolveSubresource(
		this->mainRTVTextureResolved.Get(), 0,
		this->mainRTVTexture.Get(), 0,
		DXGI_FORMAT_R8G8B8A8_UNORM
	);
	this->mainRTVTexture = nullptr;
	this->deviceContext->ResolveSubresource(
		this->outlinesTextureResolved.Get(), 0,
		this->outlinesTexture.Get(), 0,
		DXGI_FORMAT_R8G8B8A8_UNORM
	);

	this->deviceContext->ClearRenderTargetView(this->outlinesRTV.Get(), Colors::clearColor);
	this->RenderOutline();

	this->deviceContext->OMSetDepthStencilState(this->dsStateNoDepth.Get(), 0);
	this->deviceContext->GSSetShader(nullptr, NULL, 0);
	this->orientationTransformer.Draw(this->camera.GetViewMatrix(), this->camera.GetProjectionMatrix(), this->camera.GetScale());

	// ---- Nav gizmo: a 3D orientation widget pinned in the top-right corner ----
	// It is drawn with its own fixed orthographic view (camera rotation only) into
	// a small corner viewport, so it stays constant size while reflecting the live
	// orientation. Depth is cleared first so the gizmo self-occludes correctly;
	// nothing after this uses dsView for colour.
	const XMMATRIX gizmoView = NavGizmo::GizmoView(this->camera.GetViewMatrix());
	const XMMATRIX gizmoProj = NavGizmo::GizmoProj();

	D3D11_VIEWPORT fullVp{};
	fullVp.TopLeftX = 0.f; fullVp.TopLeftY = 0.f;
	fullVp.Width = (float)this->width; fullVp.Height = (float)this->height;
	fullVp.MinDepth = 0.f; fullVp.MaxDepth = 1.f;

	D3D11_VIEWPORT cornerVp = fullVp;
	cornerVp.TopLeftX = (float)this->width - NavGizmo::RIGHT_MARGIN - NavGizmo::VIEW_PX;
	cornerVp.TopLeftY = NavGizmo::TOP_MARGIN;
	cornerVp.Width = NavGizmo::VIEW_PX; cornerVp.Height = NavGizmo::VIEW_PX;

	this->deviceContext->IASetInputLayout(this->vsMain->GetInputLayout());
	this->deviceContext->VSSetShader(this->vsMain->GetShader(), NULL, 0);
	this->deviceContext->GSSetShader(nullptr, NULL, 0);
	this->deviceContext->PSSetShader(this->pixelShaderMain.GetShader(), NULL, 0);
	this->deviceContext->RSSetState(this->rasterizerSolidNoCull.Get());
	this->deviceContext->OMSetRenderTargets(1, this->rtvsMain, this->dsView);
	this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);
	this->deviceContext->ClearDepthStencilView(this->dsView, D3D11_CLEAR_DEPTH, 1.0f, 0);
	this->deviceContext->RSSetViewports(1, &cornerVp);
	this->navGizmo.Draw(gizmoView, gizmoProj);
	this->deviceContext->RSSetViewports(1, &fullVp);

	if (doIDPass) {
		this->deviceContext->OMSetRenderTargets(1, this->rtvIDs, this->dsViewNoMSAA);
		this->deviceContext->PSSetShader(this->pixelShaderWriteIDs.GetShader(), NULL, 0);
		this->deviceContext->PSSetConstantBuffers(1, 1, this->cb_ps_id.GetAddressOf());
		// Transformer IDs are written depth-test-off so the gizmo stays pickable
		// regardless of scene depth (as before this gizmo was added).
		this->deviceContext->OMSetDepthStencilState(this->dsStateNoDepth.Get(), 0);
		std::vector<UINT> idsAux = this->orientationTransformer.GetAuxiliaryObjectsIDs();
		for (UINT id : idsAux) {
			this->SetIDToWrite(id);
			this->orientationTransformer.DrawID(this->camera.GetViewMatrix(), this->camera.GetProjectionMatrix(), this->camera.GetScale(), id);
		}

		// Gizmo IDs into the corner region, with its own depth (cleared first) so
		// overlapping arcs/ball/faces resolve to the nearest one.
		this->deviceContext->IASetInputLayout(this->vsMain->GetInputLayout());
		this->deviceContext->VSSetShader(this->vsMain->GetShader(), NULL, 0);
		this->deviceContext->GSSetShader(nullptr, NULL, 0);
		this->deviceContext->RSSetState(this->rasterizerSolidNoCull.Get());
		this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);
		this->deviceContext->ClearDepthStencilView(this->dsViewNoMSAA, D3D11_CLEAR_DEPTH, 1.0f, 0);
		this->deviceContext->RSSetViewports(1, &cornerVp);
		for (UINT id : this->navGizmo.GetIDs()) {
			this->SetIDToWrite(id);
			this->navGizmo.DrawID(gizmoView, gizmoProj, id);
		}
		this->deviceContext->RSSetViewports(1, &fullVp);

		this->idPassNeeded = false;
	}

	this->SetMainResources();
	this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);

	UpdateTime();
}

void Scene::HandleSelection(Primitive* primitiveClicked)
{
	bool shiftHeld = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
	bool ctrlHeld  = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;

	this->controllerSelected = false;

	if (!primitiveClicked) {
		for (Primitive* p : this->primitives) p->selected = false;
		this->orientationTransformer.SetTargetObjects({});
		return;
	}

	if (ctrlHeld) {
		primitiveClicked->selected = !primitiveClicked->selected;
	} else if (shiftHeld) {
		primitiveClicked->selected = true;
	} else {
		for (Primitive* p : this->primitives) p->selected = false;
		primitiveClicked->selected = true;
	}

	std::vector<Primitive*> sel;
	for (Primitive* p : this->primitives) if (p->selected) sel.push_back(p);
	this->orientationTransformer.SetTargetObjects(sel);
}

void Scene::SetStaged(Primitive* p)
{
	for (Primitive* q : this->primitives) q->staging = false;
	this->stagedPrimitive = p;
	if (p) p->staging = true;
}

void Scene::ClearStaged()
{
	for (Primitive* q : this->primitives) q->staging = false;
	this->stagedPrimitive = nullptr;
}

void Scene::DeleteSelected()
{
	if (this->orientationTransformer.HasActiveObject())
		this->orientationTransformer.HandleObjRelease();
	this->orientationTransformer.SetTargetObjects({});

	// Deleting a parent deletes its whole subtree. Snapshot the selection first;
	// a selected child may already be gone after its parent's subtree was
	// destroyed, so re-check membership before touching each one.
	std::vector<Primitive*> sel;
	for (Primitive* p : this->primitives) if (p->selected) sel.push_back(p);
	for (Primitive* p : sel) {
		if (std::find(this->primitives.begin(), this->primitives.end(), p) == this->primitives.end())
			continue;
		if (p->parent) p->parent->RemoveChild(p);
		DestroyNodeRecursive(p);
	}
	m_sortedDirty = true;
}

bool Scene::ScreenToPlane(float px, float py, const XMFLOAT4& plane, XMFLOAT3& out) const
{
	if (this->width <= 0 || this->height <= 0) return false;
	const float nx = 2.0f * px / (float)this->width - 1.0f;
	const float ny = 1.0f - 2.0f * py / (float)this->height;
	const XMMATRIX inv = this->camera.GetInverseMatrix();
	const XMVECTOR a = XMVector3TransformCoord(XMVectorSet(nx, ny, 0.0f, 1.0f), inv);
	const XMVECTOR b = XMVector3TransformCoord(XMVectorSet(nx, ny, 1.0f, 1.0f), inv);
	const XMVECTOR n = XMVectorSet(plane.x, plane.y, plane.z, 0.0f);
	const float da = XMVectorGetX(XMVector3Dot(n, a)) + plane.w;
	const float db = XMVectorGetX(XMVector3Dot(n, b)) + plane.w;
	if (std::fabs(da - db) <= 1e-9f * (std::fabs(da) + std::fabs(db))) return false;
	XMStoreFloat3(&out, XMVectorLerp(a, b, da / (da - db)));
	return true;
}

XMFLOAT2 Scene::WorldToScreen(const XMFLOAT3& p) const
{
	const XMMATRIX vp = this->camera.GetViewMatrix() * this->camera.GetProjectionMatrix();
	const XMVECTOR c = XMVector3TransformCoord(XMLoadFloat3(&p), vp);
	return XMFLOAT2((XMVectorGetX(c) + 1.0f) * 0.5f * (float)this->width,
	                (1.0f - XMVectorGetY(c)) * 0.5f * (float)this->height);
}

void Scene::HandleLMouse(int px, int py, bool tPressfRelease)
{
	static bool blockNextLMouseRelease = false;

	try {
		if (px < 0 || py < 0 || px >= this->width || py >= this->height || this->blockMousePick ||
		    this->sceneToolActive) return;

		UINT id = this->GetIdByPixel(px, py);

		if (!tPressfRelease && this->pickModeActive) {
			this->pickModeActive = false;
			this->pickedPrimId = id;
			return;
		}

		if (tPressfRelease) {
			// Nav gizmo (corner): arcs rotate the camera (drag), faces snap views,
			// the ball toggles iso/dim. Keep the projection preset in sync first.
			this->navGizmo.SetProjection(this->projUpAxis, this->projUpSign);
			for (UINT gid : this->navGizmo.GetIDs()) {
				if (id == gid) {
					this->navGizmo.HandleObjPress(id, this->camera);
					blockNextLMouseRelease = true;
					return;
				}
			}

			std::vector<UINT> auxIDs = this->orientationTransformer.GetAuxiliaryObjectsIDs();
			for (UINT auxID : auxIDs) {
				if (id == auxID) {
					this->orientationTransformer.HandleObjPress(id);
					blockNextLMouseRelease = true;
					break;
				}
			}
			return;
		}
		this->orientationTransformer.HandleObjRelease();
		this->navGizmo.HandleObjRelease();

		if (blockNextLMouseRelease) { blockNextLMouseRelease = false; return; }

		Primitive* primitiveClicked = this->GetPrimitiveByID(id);
		HandleSelection(primitiveClicked);
	}
	catch (COMException& exception) {
		ErrorLogger::Log(exception);
	}
}

void Scene::SetController(SceneController* ctrl)
{
	if (controller) {
		root.RemoveChild(controller);
		delete controller;
	}
	controller = ctrl;
	if (controller) {
		root.AddChild(controller);
		if (luaCompileControllerCallback) luaCompileControllerCallback(*controller);
		if (controller->compiledTick)  sceneTick  = controller->compiledTick;
		if (controller->compiledReset) sceneReset = controller->compiledReset;
		sceneSliders.clear();
		for (auto& sd : controller->sliderDefs) {
			auto it = sceneFloats.find(sd.luaGlobal);
			if (it == sceneFloats.end()) {
				sceneFloats[sd.luaGlobal] = std::make_shared<float>(0.f);
				it = sceneFloats.find(sd.luaGlobal);
			}
			GlobalSlider sl;
			sl.label         = sd.label;
			sl.luaGlobalName = sd.luaGlobal;
			sl.valuePtr      = it->second.get();
			sl.min           = sd.min;
			sl.max           = sd.max;
			sceneSliders.push_back(sl);
		}
	}
}

void Scene::AddPoint(const XMFLOAT3& pos, const XMFLOAT4& col)
{
	auto* p = PrimitiveConstructor::Point(pos, col, NextId());
	this->primitives.push_back(p);
	root.AddChild(p);
	m_sortedDirty = true;
}

Primitive* Scene::AddPointCloud(const std::vector<XMFLOAT3>& poses, const XMFLOAT4& col,
	const std::string& name, SceneNode* parent)
{
	if (poses.empty()) return nullptr;
	Primitive* p = PrimitiveConstructor::PointCloud(poses, col, NextId());
	if (!p) return nullptr;
	if (!name.empty()) p->name = name;
	this->primitives.push_back(p);
	(parent ? parent : &root)->AddChild(p);
	m_sortedDirty = true;
	return p;
}

void Scene::AddLine(const std::vector<XMFLOAT3>& poses, const XMFLOAT4& col)
{
	auto* p = PrimitiveConstructor::Line(poses, col, NextId());
	this->primitives.push_back(p);
	root.AddChild(p);
	m_sortedDirty = true;
}

void Scene::AddPolygon(const std::vector<XMFLOAT3>& poses, const XMFLOAT4& col)
{
	auto* p = PrimitiveConstructor::Polygon(poses, col, NextId());
	this->primitives.push_back(p);
	root.AddChild(p);
	m_sortedDirty = true;
}

void Scene::AddSphere(float radius, const XMFLOAT3& pos, const UINT numSubdivides, const XMFLOAT4& col)
{
	auto* p = PrimitiveConstructor::Sphere(radius, pos, numSubdivides, col, NextId());
	this->primitives.push_back(p);
	root.AddChild(p);
	m_sortedDirty = true;
}

void Scene::AddLine3d(float radius, std::vector<XMFLOAT3>& poses, const UINT numSubdivides, const XMFLOAT4& col)
{
	auto* p = PrimitiveConstructor::Line3d(radius, poses, numSubdivides, col, NextId());
	this->primitives.push_back(p);
	root.AddChild(p);
	m_sortedDirty = true;
}

void Scene::AddArc3d(float arcRadius, float lineRadius, float angleDeg, const XMFLOAT3& center, const UINT numSubdivides, const XMFLOAT4& col)
{
	auto* p = PrimitiveConstructor::Arc3d(arcRadius, lineRadius, angleDeg, center, numSubdivides, col, NextId());
	this->primitives.push_back(p);
	root.AddChild(p);
	m_sortedDirty = true;
}

void Scene::AddArrow3d(float shaftRadius, float headRadius, float headLength, const XMFLOAT3& from, const XMFLOAT3& to, UINT sides, const XMFLOAT4& col)
{
	Primitive* p = PrimitiveConstructor::Arrow3d(shaftRadius, headRadius, headLength, from, to, sides, col, NextId());
	if (p) { this->primitives.push_back(p); root.AddChild(p); m_sortedDirty = true; }
}

void Scene::AddFromSTL(const std::string& path, const XMFLOAT4& col, const std::string& name)
{
	Primitive* p = STLLoader::Load(path, col, NextId());
	if (!p) { ErrorLogger::Log("Failed to load STL file: " + path); return; }
	if (!name.empty()) p->name = name;
	this->primitives.push_back(p);
	root.AddChild(p);
	m_sortedDirty = true;
	this->UpdateLight();
}

void Scene::AddFromOBJ(const std::string& path, const XMFLOAT4& lineCol, const XMFLOAT4& pointCol)
{
	OBJLoader::OBJData obj;
	if (!OBJLoader::Load(path, obj)) { ErrorLogger::Log("Failed to load OBJ file: " + path); return; }

	const auto& V = obj.vertices;

	// l-elements → line strip primitives
	for (const auto& strip : obj.lines) {
		std::vector<XMFLOAT3> pts;
		pts.reserve(strip.size());
		for (int idx : strip)
			if (idx >= 0 && idx < (int)V.size())
				pts.push_back(V[idx]);
		if (pts.size() >= 2) {
			auto* p = PrimitiveConstructor::Line(pts, lineCol, NextId());
			this->primitives.push_back(p);
			root.AddChild(p);
		}
	}

	// f-elements → closed line loop per face (wireframe)
	for (const auto& face : obj.faces) {
		std::vector<XMFLOAT3> pts;
		pts.reserve(face.size() + 1);
		for (int idx : face)
			if (idx >= 0 && idx < (int)V.size())
				pts.push_back(V[idx]);
		if (pts.size() >= 2) {
			pts.push_back(pts.front()); // close the loop
			auto* p = PrimitiveConstructor::Line(pts, lineCol, NextId());
			this->primitives.push_back(p);
			root.AddChild(p);
		}
	}

	// Points at every vertex
	/*for (const auto& v : V) {
		auto* p = PrimitiveConstructor::Point(v, pointCol, NextId());
		this->primitives.push_back(p);
		root.AddChild(p);
	}*/

	m_sortedDirty = true;
}

void Scene::AddFromCSVMesh(const std::string& path, const XMFLOAT4& lineCol, const XMFLOAT4& pointCol)
{
	CSVMeshLoader::CSVMeshData csv;
	if (!CSVMeshLoader::Load(path, csv)) { ErrorLogger::Log("Failed to load CSV mesh file: " + path); return; }

	const auto& V = csv.vertices;

	for (const auto& strip : csv.lines) {
		std::vector<XMFLOAT3> pts;
		pts.reserve(strip.size());
		for (int idx : strip)
			if (idx >= 0 && idx < (int)V.size())
				pts.push_back(V[idx]);
		if (pts.size() >= 2) {
			auto* p = PrimitiveConstructor::Line(pts, lineCol, NextId());
			this->primitives.push_back(p); root.AddChild(p);
		}
	}

	for (const auto& face : csv.faces) {
		std::vector<XMFLOAT3> pts;
		pts.reserve(face.size() + 1);
		for (int idx : face)
			if (idx >= 0 && idx < (int)V.size())
				pts.push_back(V[idx]);
		if (pts.size() >= 2) {
			pts.push_back(pts.front());
			auto* p = PrimitiveConstructor::Line(pts, lineCol, NextId());
			this->primitives.push_back(p); root.AddChild(p);
		}
	}

	for (const auto& v : V) {
		auto* p = PrimitiveConstructor::Point(v, pointCol, NextId());
		this->primitives.push_back(p); root.AddChild(p);
	}

	m_sortedDirty = true;
}

Primitive* Scene::AddFromCSV3D(const std::string& path, const std::string& name, SceneNode* parent, const XMFLOAT4* overrideColor,
	const XMFLOAT4& gradLow, const XMFLOAT4& gradHigh, bool bcView, bool registerColorSets)
{
	CSV3DLoader::CSV3DData data;
	if (!CSV3DLoader::Load(path, data)) {
		ErrorLogger::Log("Failed to load CSV3D file: " + path);
		return nullptr;
	}

	std::string primName = name;
	if (primName.empty()) {
		auto slash = path.find_last_of("\\/");
		std::string file = (slash != std::string::npos) ? path.substr(slash + 1) : path;
		auto dot = file.find_last_of('.');
		primName = (dot != std::string::npos) ? file.substr(0, dot) : file;
	}

	Primitive* p = AddFromCSV3DData(data, primName, parent, overrideColor, gradLow, gradHigh, bcView, registerColorSets);
	if (!p) ErrorLogger::Log("CSV3D file contains no drawable geometry: " + path);
	return p;
}

Primitive* Scene::AddFromCSV3DData(const CSV3DLoader::CSV3DData& data, const std::string& name, SceneNode* parent, const XMFLOAT4* overrideColor,
	const XMFLOAT4& gradLow, const XMFLOAT4& gradHigh, bool bcView, bool registerColorSets)
{
	std::string primName = name.empty() ? std::string("csv3d") : name;

	const auto& N = data.nodes;
	const size_t numNodes = N.size();

	// Two per-node colour schemes over the temperature field:
	//   "T field" — the gradLow..gradHigh gradient over T;
	//   "BC"      — only Dirichlet nodes tinted (T==0 -> gradLow, T==1 -> gradHigh),
	//               every interior node light grey.
	// nodeColor() picks the one selected by bcView for the initial buffer; when
	// registerColorSets is set both are also stored on the primitive (in GPU
	// vertex order) so the caller can switch between them without a rebuild.
	const XMFLOAT4 bcInterior(0.80f, 0.80f, 0.80f, 0.0f);
	const float bcEps = 1e-4f;
	auto fieldColor = [&](unsigned i) -> XMFLOAT4 {
		return overrideColor ? *overrideColor : Colors::Lerp(gradLow, gradHigh, N[i].T);
	};
	auto bcColor = [&](unsigned i) -> XMFLOAT4 {
		if (overrideColor) return *overrideColor;
		const float T = N[i].T;
		if (T <= bcEps)        return gradLow;    // T=0 Dirichlet BC
		if (T >= 1.0f - bcEps) return gradHigh;   // T=1 Dirichlet BC
		return bcInterior;                        // interior node
	};
	auto nodeColor = [&](unsigned i) -> XMFLOAT4 { return bcView ? bcColor(i) : fieldColor(i); };

	// Build both colour sets (GPU vertex order) from the GPU->source-vertex map
	// the constructor produced and the source-vertex->node-id map we recorded,
	// then register them and activate the one matching bcView.
	auto registerSets = [&](Primitive* prim, const std::vector<UINT>& gpuToSrc,
	                        const std::vector<unsigned>& srcNode) {
		if (!prim || gpuToSrc.empty()) return;
		std::vector<XMFLOAT4> field(gpuToSrc.size()), bc(gpuToSrc.size());
		for (size_t g = 0; g < gpuToSrc.size(); ++g) {
			const unsigned node = srcNode[gpuToSrc[g]];
			field[g] = fieldColor(node);
			bc[g]    = bcColor(node);
		}
		prim->AddColorSet("tfield", field);
		prim->AddColorSet("bc", bc);
		prim->ActivateColorSet(bcView ? "bc" : "tfield");
	};

	Primitive* surface = nullptr;
	std::vector<UINT>     triGpuToSrc;   // filled by the constructor when registering
	std::vector<unsigned> triNode;       // source vertex -> node id
	if (!data.triangles.empty()) {
		std::vector<XMFLOAT3> tposes;
		std::vector<XMFLOAT4> tcols;
		tposes.reserve(data.triangles.size() * 3);
		tcols.reserve(data.triangles.size() * 3);
		if (registerColorSets) triNode.reserve(data.triangles.size() * 3);
		auto emit = [&](unsigned node) {
			tposes.push_back(N[node].pos); tcols.push_back(nodeColor(node));
			if (registerColorSets) triNode.push_back(node);
		};
		for (const auto& t : data.triangles) {
			if (t.x >= numNodes || t.y >= numNodes || t.z >= numNodes) continue;
			emit(t.x); emit(t.y); emit(t.z);
		}
		if (!tposes.empty())
			surface = PrimitiveConstructor::ColoredTriangles(tposes, tcols, NextId(),
				registerColorSets ? &triGpuToSrc : nullptr);
	}

	std::set<std::pair<unsigned, unsigned>> edges;
	auto addEdge = [&](unsigned a, unsigned b) {
		if (a == b) return;
		if (a < numNodes && b < numNodes)
			edges.insert(a < b ? std::make_pair(a, b) : std::make_pair(b, a));
	};

	for (const auto& f : data.faces) {
		const size_t m = f.size();
		for (size_t i = 0; i < m; ++i)
			addEdge(f[i], f[(i + 1) % m]);
	}
	for (const auto& e : data.edges)
		addEdge(e.first, e.second);
	// The 3D band mesh stores tetrahedra (#tets). Render each tet as its 6
	// edges; the std::set dedupes shared edges so interior faces are not drawn
	// repeatedly.
	for (const auto& t : data.tets) {
		addEdge(t.x, t.y); addEdge(t.x, t.z); addEdge(t.x, t.w);
		addEdge(t.y, t.z); addEdge(t.y, t.w); addEdge(t.z, t.w);
	}

	Primitive* lines = nullptr;
	std::vector<UINT>     lineGpuToSrc;
	std::vector<unsigned> lineNode;      // source vertex -> node id
	if (!edges.empty()) {
		std::vector<XMFLOAT3> poses;
		std::vector<XMFLOAT4> cols;
		poses.reserve(edges.size() * 2);
		cols.reserve(edges.size() * 2);
		if (registerColorSets) lineNode.reserve(edges.size() * 2);
		auto emit = [&](unsigned node) {
			poses.push_back(N[node].pos); cols.push_back(nodeColor(node));
			if (registerColorSets) lineNode.push_back(node);
		};
		for (const auto& e : edges) { emit(e.first); emit(e.second); }
		lines = PrimitiveConstructor::ColoredLine(poses, cols, /*asLineList*/ true, NextId(),
			registerColorSets ? &lineGpuToSrc : nullptr);
	}

	if (!surface && !lines) {
		m_sortedDirty = true;
		return nullptr;
	}

	Primitive* p = surface ? surface : lines;
	p->name = primName;
	this->primitives.push_back(p);
	(parent ? parent : &root)->AddChild(p);

	if (surface && lines) {
		lines->name = primName + " (edges)";
		this->primitives.push_back(lines);
		surface->AddChild(lines);
	}

	// Store both colour sets on whichever primitives were built, so the caller can
	// flip between "T field" and "BC" cheaply later (see Primitive::ActivateColorSet).
	if (registerColorSets) {
		registerSets(surface, triGpuToSrc, triNode);
		registerSets(lines,  lineGpuToSrc, lineNode);
	}

	// Light the new primitive(s) immediately so they don't flash up unlit (black
	// with a harsh specular) before the next UpdateLight().
	ApplyCurrentLighting(surface);
	ApplyCurrentLighting(lines);

	m_sortedDirty = true;
	return p;
}

void Scene::AddCubeWireframe(float halfSize, const XMFLOAT3& center, const XMFLOAT4& col)
{
	Primitive* p = PrimitiveConstructor::CubeWireframe(halfSize, center, col, NextId());
	if (p) { this->primitives.push_back(p); root.AddChild(p); m_sortedDirty = true; }
}

void Scene::AddCubeSolid(float halfSize, const XMFLOAT3& center, const XMFLOAT4& col)
{
	Primitive* p = PrimitiveConstructor::CubeSolid(halfSize, center, col, NextId());
	if (p) { this->primitives.push_back(p); root.AddChild(p); m_sortedDirty = true; }
}

Primitive* Scene::AddRevolutionSurface(const std::vector<XMFLOAT3>& profile, UINT segments, const XMFLOAT4& col, const std::string& name, SceneNode* parent)
{
	Primitive* p = PrimitiveConstructor::RevolutionSurface(profile, segments, col, NextId());
	if (!p) return nullptr;
	p->name = name;
	this->primitives.push_back(p);
	(parent ? parent : &root)->AddChild(p);
	ApplyCurrentLighting(p);
	m_sortedDirty = true;
	return p;
}

Primitive* Scene::AddColoredLines(const std::vector<XMFLOAT3>& poses, const std::vector<XMFLOAT4>& cols,
	const std::string& name, SceneNode* parent)
{
	if (poses.size() < 2 || poses.size() % 2 != 0 || cols.size() != poses.size()) return nullptr;
	Primitive* p = PrimitiveConstructor::ColoredLine(poses, cols, /*asLineList*/ true, NextId());
	if (!p) return nullptr;
	p->name = name;
	this->primitives.push_back(p);
	(parent ? parent : &root)->AddChild(p);
	ApplyCurrentLighting(p);
	m_sortedDirty = true;
	return p;
}

Primitive* Scene::AddLineListNode(const std::string& name, SceneNode* parent)
{
    auto* p = new Primitive(device, deviceContext);
    p->SetIndexedLines({}, {});
    p->SetIlluminationCapability(false);
    p->SetUseVertexColor(true);
    p->SetColor({1, 1, 1, 1});
    p->name = name;
    p->id = NextId();
    primitives.push_back(p);
    (parent ? parent : &root)->AddChild(p);
    m_sortedDirty = true;
    return p;
}

Primitive* Scene::AddColoredTriangles(const std::vector<XMFLOAT3>& poses, const std::vector<XMFLOAT4>& cols,
	const std::string& name, SceneNode* parent)
{
	if (poses.empty() || poses.size() % 3 != 0) return nullptr;
	Primitive* p = PrimitiveConstructor::ColoredTriangles(poses, cols, NextId());
	if (!p) return nullptr;
	p->name = name;
	this->primitives.push_back(p);
	(parent ? parent : &root)->AddChild(p);
	ApplyCurrentLighting(p);
	m_sortedDirty = true;
	return p;
}

Primitive* Scene::AddMirroredCopy(Primitive* src, const XMFLOAT4& plane, const std::string& name,
	SceneNode* parent, bool mirrorEdgeChildren)
{
	if (!src) return nullptr;
	Primitive* clone = src->CloneMirrored(plane);
	if (!clone) return nullptr;
	clone->id = NextId();
	clone->name = name;
	this->primitives.push_back(clone);
	(parent ? parent : &root)->AddChild(clone);
	ApplyCurrentLighting(clone);

	if (mirrorEdgeChildren) {
		for (SceneNode* ch : src->children) {
			if (!ch->IsPrimitive()) continue;
			Primitive* cp = static_cast<Primitive*>(ch);
			if (cp->name.find("(edges)") == std::string::npos) continue;
			AddMirroredCopy(cp, plane, name + " (edges)", clone, false);
		}
	}
	m_sortedDirty = true;
	return clone;
}

void Scene::RemovePrimitivesByPrefix(const std::string& prefix)
{
	if (orientationTransformer.HasActiveObject()) orientationTransformer.HandleObjRelease();
	orientationTransformer.SetTargetObjects({});

	std::vector<Primitive*> matched;
	for (Primitive* p : this->primitives)
		if (p->name.rfind(prefix, 0) == 0) matched.push_back(p);
	for (Primitive* p : matched) {
		if (std::find(this->primitives.begin(), this->primitives.end(), p) == this->primitives.end())
			continue;
		if (p->parent) p->parent->RemoveChild(p);
		DestroyNodeRecursive(p);
	}
	m_sortedDirty = true;
}

void Scene::RemovePrimitive(Primitive* p)
{
	if (!p) return;
	auto it = std::find(this->primitives.begin(), this->primitives.end(), p);
	if (it == this->primitives.end()) return;

	if (this->orientationTransformer.HasActiveObject())
		this->orientationTransformer.HandleObjRelease();

	this->orientationTransformer.SetTargetObjects({});
	if (p->parent) p->parent->RemoveChild(p);
	DestroyNodeRecursive(p);
	m_sortedDirty = true;
}

// Remove an arbitrary node (e.g. an empty grouping node) and its whole subtree.
// Descendant primitives are erased from `primitives` by DestroyNodeRecursive.
void Scene::RemoveNode(SceneNode* n)
{
	if (!n) return;
	if (this->orientationTransformer.HasActiveObject())
		this->orientationTransformer.HandleObjRelease();
	this->orientationTransformer.SetTargetObjects({});
	if (n->parent) n->parent->RemoveChild(n);
	DestroyNodeRecursive(n);
	m_sortedDirty = true;
}

// Recursively destroys a node and everything below it: child subtrees first,
// then the node itself (erasing it from `primitives` if it is a Primitive).
void Scene::DestroyNodeRecursive(SceneNode* n)
{
	if (!n) return;
	std::vector<SceneNode*> kids = n->children;
	n->children.clear();
	for (SceneNode* ch : kids) DestroyNodeRecursive(ch);

	if (n->IsPrimitive()) {
		Primitive* p = static_cast<Primitive*>(n);
		if (p == this->stagedPrimitive) this->stagedPrimitive = nullptr;
		auto it = std::find(this->primitives.begin(), this->primitives.end(), p);
		if (it != this->primitives.end()) this->primitives.erase(it);
	}
	delete n;
}

SceneNode* Scene::AddGroupNode(const std::string& name, SceneNode* parent)
{
	auto* g = new SceneNode();
	g->name = name;
	(parent ? parent : &root)->AddChild(g);
	m_sortedDirty = true;
	return g;
}

// Hiding a node hides its whole subtree; showing it shows the node alone, so
// children keep whatever visibility they had (a child hidden on its own stays
// hidden, and the ones a hide cascaded to are shown again one by one).
void Scene::SetNodeVisibleCascade(SceneNode* n, bool show)
{
	if (!n) return;
	n->visible = show;
	if (show) {
		m_sortedDirty = true;
		return;
	}

	std::function<void(SceneNode*)> rec = [&](SceneNode* m) {
		for (SceneNode* ch : m->children) {
			ch->visible = false;
			rec(ch);
		}
	};
	rec(n);
	m_sortedDirty = true;
}

void Scene::ApplyCurrentLighting(Primitive* p)
{
	if (!p || !p->GetIlluminationCapability()) return;
	p->SetLighting(this->ambient, this->intensity, this->shininess);
	p->SetSmoothShading(this->smoothShade);
}

void Scene::UpdateLight()
{
	for (Primitive* p : this->primitives) ApplyCurrentLighting(p);
	this->orientationTransformer.UpdateLighting(this->ambient, this->intensity, this->shininess, this->smoothShade);
	this->navGizmo.UpdateLighting(this->ambient, this->intensity, this->shininess, this->smoothShade);
}

void Scene::ApplySectionCB(bool forceDisabled)
{
	CB_VS_section& d = this->cb_vs_section.data;

	const bool on = this->section.enabled && !forceDisabled;
	d.enabled = on ? 1 : 0;

	// Axis -> plane normal. 0: YZ (X), 1: XZ (Y), 2: XY (Z).
	float n[3] = { 0, 0, 0 };
	int axis = (this->section.axis >= 0 && this->section.axis <= 2) ? this->section.axis : 0;
	n[axis] = this->section.flip ? -1.0f : 1.0f;

	d.planeNormal[0] = n[0];
	d.planeNormal[1] = n[1];
	d.planeNormal[2] = n[2];
	d.planeNormal[3] = 0.0f;
	// Keep the half-space dot(p,n) - planeD >= 0. offset is along +axis, so the
	// plane constant flips sign together with the normal when flipped.
	d.planeD = this->section.flip ? -this->section.offset : this->section.offset;

	this->cb_vs_section.ApplyChanges();
	this->deviceContext->VSSetConstantBuffers(1, 1, this->cb_vs_section.GetAddressOf());
}

const std::vector<std::string>& Scene::GetSavedScenes() const
{
	return this->savedScenes;
}

void Scene::SaveScene(std::string name)
{
	json scene{};
	for (size_t i = 0; i < this->primitives.size(); ++i) {
		Primitive* p = this->primitives[i];
		jsonSaver::to_json(scene["primitives"][i], *p);
		if (p->parent && p->parent->IsPrimitive())
			scene["primitives"][i]["parentId"] = static_cast<Primitive*>(p->parent)->id;
	}

	XMFLOAT3 camPos = this->camera.GetPositionFloat3();
	XMMATRIX camRot = this->camera.GetRotMatrix();
	float camScale	= this->camera.GetScale();

	scene["camera"]["camPos"] = { camPos.x, camPos.y, camPos.z };
	scene["camera"]["camRot"] = {
		camRot.r[0].m128_f32[0], camRot.r[0].m128_f32[1], camRot.r[0].m128_f32[2], camRot.r[0].m128_f32[3],
		camRot.r[1].m128_f32[0], camRot.r[1].m128_f32[1], camRot.r[1].m128_f32[2], camRot.r[1].m128_f32[3],
		camRot.r[2].m128_f32[0], camRot.r[2].m128_f32[1], camRot.r[2].m128_f32[2], camRot.r[2].m128_f32[3],
		camRot.r[3].m128_f32[0], camRot.r[3].m128_f32[1], camRot.r[3].m128_f32[2], camRot.r[3].m128_f32[3]
	};
	scene["camera"]["camScale"] = camScale;

	scene["sceneName"]   = this->sceneName;
	scene["sceneData"]   = this->sceneData;
	scene["currentTime"] = this->currentTime;
	{
		json obj = json::object();
		for (const auto& [k, v] : this->sceneFloats)
			if (v) obj[k] = *v;
		scene["sceneFloats"] = obj;
	}
	if (controller)
		scene["controller"] = controller->ToJson();
	if (luaSaveStateCallback)
		scene["luaState"] = luaSaveStateCallback();

	std::ofstream file(this->scenesPath + name);

	if (file.is_open()) {
		file << scene.dump(4);
		file.close();
	}
	else {
		ErrorLogger::Log("Failed to save scene.");
		return;
	}

	this->UpdateSavedScenes();
}

void Scene::ClearScene()
{
	if (this->orientationTransformer.HasActiveObject())
		this->orientationTransformer.HandleObjRelease();
	this->orientationTransformer.SetTargetObjects({});

	for (Primitive* p : this->primitives) delete p;
	this->primitives.clear();
	this->stagedPrimitive = nullptr;
	this->stagingEnabled  = false;
	root.children.clear();
	m_sortedDirty = true;
	this->ClearTrajectories();
	this->ClearSceneCustomState();
}

void Scene::ClearSceneCustomState()
{
	this->sceneData    = nlohmann::json::object();
	this->sceneFloats.clear();
	this->sceneSliders.clear();
	this->sceneTick    = nullptr;
	this->sceneReset   = nullptr;
	this->sceneName.clear();
	this->controllerSelected = false;
	if (controller) {
		root.RemoveChild(controller);
		delete controller;
		controller = nullptr;
	}
}

void Scene::LoadScene(std::string name)
{
	std::ifstream file(this->scenesPath + name);

	if (!file.is_open()) {
		ErrorLogger::Log("Failed to open scene.");
		return;
	}

	if(this->primitives.size()){
		ClearScene();
	}

	json data;
	try {
		data = json::parse(file);
	}
	catch (const json::parse_error& e) {
		ErrorLogger::Log("Failed to parse scene JSON: " + std::string(e.what()));
		return;
	}

	for (json j : data["primitives"]) {
		Primitive* p = new Primitive(this->device, this->deviceContext);
		if (!jsonSaver::from_json(j, *p)) { delete p; continue; }
		if (p->id == 0) p->id = NextId();
		this->primitives.push_back(p);
		root.AddChild(p);
	}
	m_sortedDirty = true;

	for (Primitive* p : this->primitives)
		if (p->id >= this->nextId) this->nextId = p->id + 1;

	XMFLOAT3 camPos = XMFLOAT3(data["camera"]["camPos"][0], data["camera"]["camPos"][1], data["camera"]["camPos"][2]);
	XMMATRIX camRot = XMMATRIX(data["camera"]["camRot"].get<std::vector<float>>().data());
	float camScale = data["camera"]["camScale"];

	this->camera.SetScale(camScale);
	this->camera.SetRotation(camRot);
	this->camera.SetPosition(camPos);
	this->UpdateLight();

	this->ClearSceneCustomState();
	this->currentTime = data.value("currentTime", 0.0f);

	if (data.contains("sceneData")) this->sceneData = data["sceneData"];
	if (data.contains("sceneName")) this->sceneName  = data["sceneName"].get<std::string>();

	if (data.contains("sceneFloats") && data["sceneFloats"].is_object()) {
		for (auto it = data["sceneFloats"].begin(); it != data["sceneFloats"].end(); ++it)
			this->sceneFloats[it.key()] = std::make_shared<float>(it.value().get<float>());
	}

	{
		const auto& primJson = data["primitives"];
		for (size_t i = 0; i < this->primitives.size() && i < primJson.size(); ++i) {
			if (!primJson[i].contains("parentId")) continue;
			UINT pid = primJson[i]["parentId"].get<UINT>();
			for (Primitive* pp : this->primitives) {
				if (pp->id == pid) {
					root.RemoveChild(this->primitives[i]);
					pp->AddChild(this->primitives[i]);
					break;
				}
			}
		}
	}

	root.name = this->sceneName;

	if (data.contains("controller") && data["controller"].is_object()) {
		SceneController* ctrl = SceneController::FromJson(data["controller"]);
		for (auto& sd : ctrl->sliderDefs) {
			auto it = this->sceneFloats.find(sd.luaGlobal);
			if (it == this->sceneFloats.end())
				this->sceneFloats[sd.luaGlobal] = std::make_shared<float>(0.f);
		}
		SetController(ctrl);
	}

	if (data.contains("luaState") && luaRestoreStateCallback)
		luaRestoreStateCallback(data["luaState"]);

	if (luaReApplyCallback) luaReApplyCallback(this->primitives);

	if (this->sceneTick)
		this->sceneTick(*this, this->currentTime, 0.f, true);
	for (auto& p : this->primitives)
		p->Update(this->currentTime, 0.f);

	this->tpsTimer.Stop();
	this->deltaTime  = 0.0f;
	this->timePaused = true;
	this->tpsTimer.Start();
}

void Scene::UpdateTime()
{
	float dtSec = this->tpsTimer.GetMillisecondsElapsed() * 0.001f;
	this->tpsTimer.Restart();

	if (!this->timePaused) {
		this->deltaTime = dtSec * this->timeSpeed;
		this->currentTime += this->deltaTime;

		if (this->timeMax > 0.0f && this->currentTime >= this->timeMax) {
			if (this->timeLoop)
				this->currentTime = fmodf(this->currentTime, this->timeMax);
			else {
				this->currentTime = this->timeMax;
				this->timePaused = true;
			}
		}
	} else {
		this->deltaTime = 0.0f;
	}

	if (this->sceneTick)
		this->sceneTick(*this, this->currentTime, this->deltaTime, this->timePaused);

	if (!this->timePaused) {
		for (auto& prim : this->primitives)
			prim->Update(this->currentTime, this->deltaTime);

		if (this->showTrajectories) {
			for (Primitive* p : this->primitives) {
				XMFLOAT3 v = p->velocity;
				bool moving = (v.x*v.x + v.y*v.y + v.z*v.z) > 1e-4f;
				if (!p->HasUpdater() && !moving) continue;
				auto& traj = this->trajectoryData[p->id];
				traj.push_back(p->GetPosition());
				if (this->trajectoryMaxLen > 0 && (int)traj.size() > this->trajectoryMaxLen)
					traj.pop_front();
			}
		}
	}

	this->orientationTransformer.Update();
}

void Scene::ResetTime()
{
	this->currentTime = 0.0f;
	this->timePaused  = true;
	this->tpsTimer.Restart();
	this->ClearTrajectories();

	if (this->sceneReset) this->sceneReset(*this);
}

void Scene::ClearTrajectories()
{
	this->trajectoryData.clear();
}

void Scene::DrawTrajectories()
{
	if (!showTrajectories || trajectoryData.empty()) return;

	this->deviceContext->GSSetShader(this->geometryshaderthickness.GetShader(), NULL, 0);
	this->deviceContext->RSSetState(this->rasterizerSolid.Get());
	this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);
	this->deviceContext->OMSetRenderTargets(1, this->rtvsMain, this->dsView);
	this->deviceContext->PSSetShader(this->pixelShaderMain.GetShader(), NULL, 0);

	const int NUM_SEGS = 6;

	for (auto& [id, dq] : this->trajectoryData) {
		if (dq.size() < 2) continue;

		XMFLOAT4 col = { 1.f, 1.f, 1.f, 1.f };
		for (Primitive* p : this->primitives)
			if (p->id == id) { col = p->GetColor(); break; }

		const int N = (int)dq.size();
		const int segPts = (N + NUM_SEGS - 1) / NUM_SEGS;

		for (int seg = 0; seg < NUM_SEGS; seg++) {
			int start = seg * segPts;
			if (start >= N) break;
			int end = (start + segPts + 1 < N) ? start + segPts + 1 : N;

			float alpha = (float)(seg + 1) / NUM_SEGS * 0.9f;
			XMFLOAT4 sc = { col.x, col.y, col.z, alpha };

			std::vector<XMFLOAT3> pts;
			pts.reserve(end - start);
			auto it = dq.begin();
			std::advance(it, start);
			for (int k = start; k < end; k++, ++it)
				pts.push_back(*it);

			Primitive* line = PrimitiveConstructor::Line(pts, sc, 0);
			if (line) {
				line->Draw(this->camera.GetViewMatrix(), this->camera.GetProjectionMatrix());
				delete line;
			}
		}
	}
}

bool Scene::InitializeDirectX()
{
	if (!this->geometryshaderpoints.Initialize(this->device, this->shadersPath + L"geometryshaderpoints.cso"))
		return false;

	if (!this->geometryshaderdots.Initialize(this->device, this->shadersPath + L"geometryshaderdots.cso"))
		return false;

	if (!this->geometryshaderthickness.Initialize(this->device, this->shadersPath + L"geometryshaderthickness.cso"))
		return false;

	try {
		HRESULT hr{};
		{
			CD3D11_RASTERIZER_DESC rasterizerDesc(D3D11_DEFAULT);
			rasterizerDesc.CullMode = D3D11_CULL_BACK;
			rasterizerDesc.FillMode = D3D11_FILL_SOLID;
			rasterizerDesc.AntialiasedLineEnable = TRUE;
			rasterizerDesc.MultisampleEnable = TRUE;
			rasterizerDesc.FrontCounterClockwise = TRUE;
			hr = this->device->CreateRasterizerState(&rasterizerDesc, this->rasterizerSolid.GetAddressOf());
			// Wireframe: draw edges from both sides of two-sided surfaces, so
			// disable back-face culling for it (the solid state keeps culling).
			rasterizerDesc.FillMode = D3D11_FILL_WIREFRAME;
			rasterizerDesc.CullMode = D3D11_CULL_NONE;
			hr = this->device->CreateRasterizerState(&rasterizerDesc, this->rasterizerWireframe.GetAddressOf());
			COM_ERROR_IF_FAILED(hr, "Failed to create rasterizer state.");
			rasterizerDesc.CullMode = D3D11_CULL_BACK;

			rasterizerDesc.CullMode = D3D11_CULL_NONE;
			rasterizerDesc.FillMode = D3D11_FILL_SOLID;
			hr = this->device->CreateRasterizerState(&rasterizerDesc, this->rasterizerSolidNoCull.GetAddressOf());
			COM_ERROR_IF_FAILED(hr, "Failed to create no-cull rasterizer state.");
		}

		{
			CD3D11_DEPTH_STENCIL_DESC depthStencilStateDesc(D3D11_DEFAULT);
			depthStencilStateDesc.DepthFunc = D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS_EQUAL;
			hr = this->device->CreateDepthStencilState(&depthStencilStateDesc, this->dsStateDepth.GetAddressOf());
			COM_ERROR_IF_FAILED(hr, "Failed to create depth stencil state.");

			depthStencilStateDesc.DepthEnable = FALSE;
			hr = this->device->CreateDepthStencilState(&depthStencilStateDesc, this->dsStateNoDepth.GetAddressOf());
			COM_ERROR_IF_FAILED(hr, "Failed to create depth stencil state.");

			depthStencilStateDesc.DepthEnable = TRUE;
			depthStencilStateDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
			hr = this->device->CreateDepthStencilState(&depthStencilStateDesc, this->dsStateDepthNoWrite.GetAddressOf());
		}

		{
			D3D11_SAMPLER_DESC sampDesc = {};
			sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
			sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
			sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
			sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
			device->CreateSamplerState(&sampDesc, this->samplerState.GetAddressOf());
			this->deviceContext->PSSetSamplers(0, 1, this->samplerState.GetAddressOf());
		}

		hr = CreateResources();
		COM_ERROR_IF_FAILED(hr, "Failed to create resources.");

		{
			if (!this->vsFSQuad.Initialize(this->device, this->shadersPath + L"vertexshaderFSQuad.cso", nullptr, NULL))
				return false;
			if (!this->pixelShaderMain.Initialize(this->device, this->shadersPath + L"pixelshader.cso"))
				return false;
			if (!this->pixelShaderOutlineToTexture.Initialize(this->device, this->shadersPath + L"pixelshaderoutline.cso"))
				return false;
			if (!this->pixelShaderOutlineToScreen.Initialize(this->device, this->shadersPath + L"pixelshaderoutlinemerge.cso"))
				return false;
			if (!this->pixelShaderWriteIDs.Initialize(this->device, this->shadersPath + L"pixelshaderwriteids.cso"))
				return false;

			hr = this->cb_ps_outline.Initialize(this->device, this->deviceContext);
			COM_ERROR_IF_FAILED(hr, "Failed to create cb ps outline.");
			hr = this->cb_ps_id.Initialize(this->device, this->deviceContext);
			COM_ERROR_IF_FAILED(hr, "Failed to create cb ps id.");
			hr = this->cb_vs_section.Initialize(this->device, this->deviceContext);
			COM_ERROR_IF_FAILED(hr, "Failed to create cb vs section.");

			SetOutline(Colors::BLACK, 0.1f);
		}
	}
	catch (COMException& exception) {
		ErrorLogger::Log(exception);
		return false;
	}

	this->SetMainResources();
	return true;
}

HRESULT Scene::CreateResources()
{
	HRESULT hr{};
	try {
		SuspendViewport();

		CD3D11_TEXTURE2D_DESC maskDesc(
			DXGI_FORMAT_R8_UNORM,
			this->width,
			this->height
		);
		maskDesc.MipLevels = 1;
		maskDesc.BindFlags = D3D11_BIND_RENDER_TARGET;
		maskDesc.SampleDesc.Count = 8;
		maskDesc.SampleDesc.Quality = 0;

		hr = this->device->CreateTexture2D(&maskDesc, nullptr, this->geometryPresenceMask.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create texture for mask.");

		maskDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		maskDesc.SampleDesc.Count = 1;
		hr = this->device->CreateTexture2D(&maskDesc, nullptr, this->geometryPresenceMaskResolved.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create texture for mask.");

		maskDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		maskDesc.BindFlags = D3D11_BIND_RENDER_TARGET;
		maskDesc.SampleDesc.Count = 8;
		hr = this->device->CreateTexture2D(&maskDesc, nullptr, this->outlinesTexture.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create texture for outlines.");

		maskDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		maskDesc.SampleDesc.Count = 1;
		hr = this->device->CreateTexture2D(&maskDesc, nullptr, this->outlinesTextureResolved.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create texture for outlines.");
		hr = this->device->CreateTexture2D(&maskDesc, nullptr, this->mainRTVTextureResolved.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create texture for main RTV.");

		maskDesc.Format = DXGI_FORMAT_R32_UINT;
		maskDesc.BindFlags = D3D11_BIND_RENDER_TARGET;
		maskDesc.SampleDesc.Count = 1;
		hr = this->device->CreateTexture2D(&maskDesc, nullptr, this->primitivesIDsTexture.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create texture for ids RTV.");

		maskDesc.BindFlags = 0;
		maskDesc.SampleDesc.Count = 1;
		maskDesc.Usage = D3D11_USAGE_STAGING;
		maskDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
		hr = this->device->CreateTexture2D(&maskDesc, nullptr, this->primitivesIDsTextureStaging.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create texture for staging ids RTV.");

		hr = this->device->CreateRenderTargetView(this->geometryPresenceMask.Get(), nullptr, this->maskRTV.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create mask RTV.");
		hr = this->device->CreateRenderTargetView(this->outlinesTexture.Get(), nullptr, this->outlinesRTV.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create outlines RTV.");
		hr = this->device->CreateRenderTargetView(this->primitivesIDsTexture.Get(), nullptr, this->primitivesIDsRTV.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create ids RTV.");
		this->UpdateRTVs();

		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = 1;
		hr = this->device->CreateShaderResourceView(this->geometryPresenceMaskResolved.Get(), nullptr, this->maskSRV.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create mask SRV.");
		hr = this->device->CreateShaderResourceView(this->outlinesTextureResolved.Get(), nullptr, this->outlinesSRV.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create outlines SRV.");
		hr = this->device->CreateShaderResourceView(this->mainRTVTextureResolved.Get(), nullptr, this->sceneSRV.GetAddressOf());
		COM_ERROR_IF_FAILED(hr, "Failed to create scene SRV.");

		this->SRVs[0] = this->maskSRV.Get();
		this->SRVs[1] = this->outlinesSRV.Get();
		this->SRVs[2] = this->sceneSRV.Get();
		this->deviceContext->PSSetShaderResources(0, 3, this->SRVs);
	}
	catch (COMException& exception) {
		ErrorLogger::Log(exception);
	}

	return hr;
}

void Scene::UpdateRTVs()
{
	this->rtvsMainMask[0] = this->mainRTV;
	this->rtvsMainMask[1] = this->maskRTV.Get();
	this->rtvsMainMask[2] = nullptr;

	this->rtvsMain[0] = this->mainRTV;
	this->rtvsMain[1] = nullptr;
	this->rtvsMain[2] = nullptr;

	this->rtvsMain3[0] = nullptr;
	this->rtvsMain3[1] = nullptr;
	this->rtvsMain3[2] = this->mainRTV;

	this->rtvsMask[0] = nullptr;
	this->rtvsMask[1] = this->maskRTV.Get();
	this->rtvsMask[2] = nullptr;

	this->rtvsOutlines[0] = nullptr;
	this->rtvsOutlines[1] = nullptr;
	this->rtvsOutlines[2] = this->outlinesRTV.Get();

	this->rtvIDs[0] = this->primitivesIDsRTV.Get();
}

void Scene::SetMainResources()
{
	this->deviceContext->IASetInputLayout(this->vsMain->GetInputLayout());
	this->deviceContext->VSSetShader(this->vsMain->GetShader(), NULL, 0);

	this->deviceContext->PSSetShader(this->pixelShaderMain.GetShader(), NULL, 0);

	this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);
	this->deviceContext->OMSetRenderTargets(3, this->rtvsMain, this->dsView);
}

void Scene::SetOutlineResources()
{
	this->deviceContext->IASetInputLayout(nullptr);
	this->deviceContext->IASetVertexBuffers(0, 0, nullptr, nullptr, nullptr);
	this->deviceContext->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	this->deviceContext->VSSetShader(this->vsFSQuad.GetShader(), NULL, 0);
	this->deviceContext->GSSetShader(nullptr, NULL, 0);
	this->deviceContext->OMSetDepthStencilState(this->dsStateNoDepth.Get(), 0);
}

void Scene::DrawGrid()
{
	this->deviceContext->OMSetRenderTargets(1, this->rtvsMain, this->dsView);
	this->deviceContext->IASetInputLayout(this->vsMain->GetInputLayout());
	this->deviceContext->VSSetShader(this->vsMain->GetShader(), NULL, 0);
	this->deviceContext->PSSetShader(this->pixelShaderMain.GetShader(), NULL, 0);
	this->deviceContext->RSSetState(this->rasterizerSolid.Get());
	this->deviceContext->OMSetDepthStencilState(this->dsStateDepth.Get(), 0);
	if (!showGrid && !showAxes) return;

	this->deviceContext->GSSetShader(this->geometryshaderthickness.GetShader(), NULL, 0);

    constexpr float baseGridSize = 128.f;
    constexpr int extent = 40;
    const float level = std::log2(this->camera.GetScale());
    const float levelFloor = std::floor(level);
    const float step = baseGridSize * std::exp2(levelFloor);
    const float fraction = level - levelFloor;
    const auto& view = camera.GetViewMatrix();
    const auto& projection = camera.GetProjectionMatrix();

    if (showGrid) {
        const float alpha[2] = {1.0f - fraction, fraction};
        for (int i = 0; i < 2; ++i) {
            if (alpha[i] <= 0.01f) continue;
            auto& grid = m_gridLines[i];
            if (!grid) {
                std::vector<XMFLOAT3> positions;
                const int stride = i + 1;
                for (int k = -extent; k <= extent; k += stride) {
                    positions.emplace_back((float)k, (float)extent, 0.0f);
                    positions.emplace_back((float)k, -(float)extent, 0.0f);
                    positions.emplace_back((float)extent, (float)k, 0.0f);
                    positions.emplace_back(-(float)extent, (float)k, 0.0f);
                }
                grid.reset(PrimitiveConstructor::ColoredLine(positions, {}, true, 0));
                grid->SetUseVertexColor(false);
            }
            grid->SetScale(step);
            grid->SetColor({Colors::GRAY.x, Colors::GRAY.y, Colors::GRAY.z, Colors::GRAY.w * alpha[i]});
            grid->Draw(view, projection);
        }
    }
    if (showAxes) {
        if (!m_axisLines) {
            const std::vector<XMFLOAT3> positions{{0,0,0}, {1,0,0}, {0,0,0}, {0,1,0}, {0,0,0}, {0,0,1}};
            const std::vector<XMFLOAT4> colors{Colors::RED, Colors::RED, Colors::GREEN, Colors::GREEN, Colors::BLUE, Colors::BLUE};
            m_axisLines.reset(PrimitiveConstructor::ColoredLine(positions, colors, true, 0));
        }
        m_axisLines->SetScale(2.0f * step);
        m_axisLines->Draw(view, projection);
    }
}

const std::vector<Primitive*>& Scene::GetPrimitivesSorted() const
{
	XMFLOAT3 cp = this->camera.GetPositionFloat3();
	bool cameraMoved = (cp.x != m_sortedCamPos.x || cp.y != m_sortedCamPos.y || cp.z != m_sortedCamPos.z);

	if (!m_sortedDirty && !cameraMoved)
		return m_sortedCache;

	m_sortedDirty  = false;
	m_sortedCamPos = cp;
	m_sortedCache.clear();
	m_sortedCache.reserve(this->primitives.size());

	std::vector<Primitive*> nonSelOpaque;
	std::vector<Primitive*> selOpaque;
	std::vector<std::pair<Primitive*, float>> nonSelTransparent;
	std::vector<std::pair<Primitive*, float>> selTransparent;

	XMVECTOR camPosV    = this->camera.GetPositionVector();
	XMVECTOR camForward = const_cast<Camera&>(this->camera).GetForwardVector();

	for (Primitive* p : this->primitives) {
		bool transparent = p->GetTransparent();
		bool sel = p->selected;

		if (!transparent) {
			if (sel) selOpaque.push_back(p);
			else nonSelOpaque.push_back(p);
		} else {
			XMFLOAT3 posF = p->GetPosition();
			XMVECTOR posV = XMLoadFloat3(&posF);
			XMVECTOR rel  = XMVectorSubtract(posV, camPosV);
			float proj    = XMVectorGetX(XMVector3Dot(rel, camForward));
			if (sel) selTransparent.emplace_back(p, proj);
			else nonSelTransparent.emplace_back(p, proj);
		}
	}

	auto cmp = [](const std::pair<Primitive*, float>& a, const std::pair<Primitive*, float>& b) {
		return a.second > b.second;
	};
	std::sort(nonSelTransparent.begin(), nonSelTransparent.end(), cmp);
	std::sort(selTransparent.begin(), selTransparent.end(), cmp);

	m_sortedCache.insert(m_sortedCache.end(), nonSelOpaque.begin(), nonSelOpaque.end());
	m_sortedCache.insert(m_sortedCache.end(), selOpaque.begin(), selOpaque.end());
	for (auto& pr : nonSelTransparent) m_sortedCache.push_back(pr.first);
	for (auto& pr : selTransparent)    m_sortedCache.push_back(pr.first);

	return m_sortedCache;
}

void Scene::SetOutline(const XMFLOAT4& col, const float outlineScale)
{
	this->cb_ps_outline.data.screenSize[0] = this->width;
	this->cb_ps_outline.data.screenSize[1] = this->height;

	this->cb_ps_outline.data.outlineColor[0] = col.x;
	this->cb_ps_outline.data.outlineColor[1] = col.y;
	this->cb_ps_outline.data.outlineColor[2] = col.z;
	this->cb_ps_outline.data.outlineColor[3] = col.w;

	this->cb_ps_outline.data.outlineScale = outlineScale;

	this->cb_ps_outline.ApplyChanges();
}

void Scene::RenderOutlineToTexture(bool toTexture)
{
	this->SetOutlineResources();

	this->deviceContext->PSSetShader(this->pixelShaderOutlineToTexture.GetShader(), NULL, 0);
	this->deviceContext->PSSetConstantBuffers(0, 1, this->cb_ps_outline.GetAddressOf());
	this->deviceContext->OMSetRenderTargets(3, toTexture ? this->rtvsOutlines : this->rtvsMain3, this->dsView);

	this->deviceContext->Draw(6, 0);
	this->SetMainResources();
}

void Scene::RenderOutline()
{
	this->SetOutlineResources();

	this->deviceContext->PSSetShader(this->pixelShaderOutlineToScreen.GetShader(), NULL, 0);
	this->deviceContext->OMSetRenderTargets(3, this->rtvsMain, this->dsView);

	this->deviceContext->Draw(6, 0);
	this->SetMainResources();
}

void Scene::SetIDToWrite(UINT id)
{
	this->cb_ps_id.data.id = id;
	this->cb_ps_id.ApplyChanges();
}

Primitive* Scene::GetPrimitiveByID(UINT id)
{
	for (Primitive* p : this->primitives) {
		if (p->id == id) return p;
	}
	return nullptr;
}

UINT Scene::GetIdByPixel(int px, int py)
{
	this->deviceContext->Flush();

	this->deviceContext->CopyResource(
		this->primitivesIDsTextureStaging.Get(),
		this->primitivesIDsTexture.Get()
	);

	D3D11_MAPPED_SUBRESOURCE mapped = {};
	HRESULT hr = this->deviceContext->Map(this->primitivesIDsTextureStaging.Get(),
		0, D3D11_MAP_READ, 0, &mapped);
	COM_ERROR_IF_FAILED(hr, "Failed to map primitives IDs texture staging resource.");

	uint8_t* basePtr = (uint8_t*)mapped.pData;
	uint8_t* rowPtr = basePtr + py * mapped.RowPitch;
	UINT* pixel = (UINT*)(rowPtr + px * sizeof(uint32_t));
	UINT id = *pixel;

	this->deviceContext->Unmap(this->primitivesIDsTextureStaging.Get(), 0);

	return id;
}

void Scene::UpdateSavedScenes()
{
	std::vector<std::string> files;
	WIN32_FIND_DATAA file_data;
	HANDLE h_find = INVALID_HANDLE_VALUE;

	std::string search_path = this->scenesPath + "/*.json";
	h_find = FindFirstFileA(search_path.c_str(), &file_data);
	if (h_find == INVALID_HANDLE_VALUE) {
		return;
	}

	do {
		const std::string file_name = file_data.cFileName;
		files.push_back(file_name);
	} while (FindNextFileA(h_find, &file_data) != 0);

	FindClose(h_find);

	this->savedScenes = files;
}
