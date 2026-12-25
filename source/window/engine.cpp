#include "engine.h"

bool Engine::Initialize(HINSTANCE hInstance, std::string window_title, std::string window_class, int width, int height){

	timer.Start();

	if (!this->render_window.Initialize(this, hInstance, window_title, window_class, width, height)) {
		return false;
	}
	if (!this->gfx.Initialize(this->render_window.GetHWND(), width, height)) {
		return false;
	}
	// The window is shown maximized before the graphics device exists, so the
	// WM_SIZE from maximizing was dropped (OnResize bails without a device) and
	// the swap chain kept the pre-maximize size. Reconcile it to the real client
	// size now — otherwise the backbuffer/viewport mismatch offsets mouse picks
	// by the caption height until the window is manually resized.
	RECT rc{};
	GetClientRect(this->render_window.GetHWND(), &rc);
	this->gfx.OnResize(rc.right - rc.left, rc.bottom - rc.top);
	return true;
}

bool Engine::ProcessMessages() {
	return this->render_window.ProcessMessages();
}

void Engine::RenderFrame()
{
	this->gfx.RenderFrame();
}

void Engine::Update()
{
	float dt = static_cast<float>(timer.GetMillisecondsElapsed());
	timer.Restart();
	auto view = gfx.ActiveView();
	while (!keyboard.CharBufferIsEmpty()) {
		unsigned char ch = keyboard.ReadChar();
	}
	while (!keyboard.KeyBufferIsEmpty()) {
		KeyboardEvent eve = keyboard.ReadKey();
		unsigned char keycode = eve.GetKeyCode();
		if (keycode == VK_DELETE && eve.IsPress() && !ImGui::GetIO().WantTextInput &&
			view) {
			for (Primitive* p : view->scene.primitives)
				if (p->selected) view->lua.OnPrimitiveRemoved(p);
			view->scene.DeleteSelected();
		}
	}

	while (!mouse.EventBufferIsEmpty()) {
		MouseEvent me = mouse.ReadEvent();
		if (!view) continue;
		if (me.GetType() == MouseEvent::EventType::RAW_MOVE)
			view->scene.idPassNeeded = true;

		if (me.GetType() == MouseEvent::LPress)
			view->scene.idPassNeeded = true;

		if (me.GetType() == MouseEvent::EventType::RAW_MOVE && this->mouse.IsRightDown() &&
			!view->scene.sceneToolActive) {
			view->scene.camera.RotatePixels(float(me.GetPosX()),float(me.GetPosY()));
		}
		if (me.GetType() == MouseEvent::EventType::WheelUp && !view->scene.blockMouseWheel) {
			POINT point = { me.GetPosX(), me.GetPosY() };
			ScreenToClient(this->render_window.GetHWND(), &point);
			XMFLOAT2 scaleCenter = this->gfx.ScreenCoords2NDC(point.x, point.y);
			view->scene.camera.AdjustScale(1.0f / 1.1f, scaleCenter);
		}
		if (me.GetType() == MouseEvent::EventType::WheelDown && !view->scene.blockMouseWheel) {
			POINT point = { me.GetPosX(), me.GetPosY() };
			ScreenToClient(this->render_window.GetHWND(), &point);
			XMFLOAT2 scaleCenter = this->gfx.ScreenCoords2NDC(point.x, point.y);
			view->scene.camera.AdjustScale(1.1f, scaleCenter);
		}

		if (me.GetType() == MouseEvent::EventType::RAW_MOVE && this->mouse.IsMiddleDown()) {
			view->scene.camera.PanPixels(float(me.GetPosX()),float(me.GetPosY()));
		}

		if (me.GetType() == MouseEvent::LPress) {
			view->scene.HandleLMouse(me.GetPosX(), me.GetPosY(), true);
		}
		if (me.GetType() == MouseEvent::LRelease) {
			view->scene.HandleLMouse(me.GetPosX(), me.GetPosY(), false);
		}
		if (me.GetType() == MouseEvent::EventType::RAW_MOVE && this->mouse.IsLeftDown()) {
			if (view->scene.NavGizmoActive()) {
				POINT cp; GetCursorPos(&cp);
				ScreenToClient(this->render_window.GetHWND(), &cp);
				view->scene.HandleNavGizmoDrag(cp.x, cp.y);
			}
			else if (view->scene.orientationTransformer.HasActiveObject()) {
				XMFLOAT2 actionAxisScreen = { static_cast<float>(me.GetPosX()), -static_cast<float>(me.GetPosY()) };

				POINT actionPointPoint;
				GetCursorPos(&actionPointPoint);
				ScreenToClient(this->render_window.GetHWND(), &actionPointPoint);
				XMFLOAT2 actionPointNdc = this->gfx.ScreenCoords2NDC(actionPointPoint.x, actionPointPoint.y);

				view->scene.orientationTransformer.HandleObjMove(actionAxisScreen, actionPointNdc, view->scene.camera.GetViewMatrix(), view->scene.camera.GetProjectionMatrix(), view->scene.camera.GetScale());
			}
		}
	}
}
