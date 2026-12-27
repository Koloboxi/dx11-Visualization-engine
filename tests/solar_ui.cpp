// Run from the repository root with this test executable next to Data/.
#include "../source/graphics/solar/SolarPanel.h"
#include "../source/graphics/imgui/imgui_internal.h"
#include "../source/graphics/imgui/imgui_impl_dx11.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <wincodec.h>
#include <cassert>
#include <stdexcept>
using Microsoft::WRL::ComPtr;
static void check(HRESULT hr) { if(FAILED(hr)) throw std::runtime_error("WARP test failed"); }

int main() {
    check(CoInitialize(nullptr));
    constexpr UINT w=1120,h=680;
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    check(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev,nullptr,&ctx));
    CD3D11_TEXTURE2D_DESC desc(DXGI_FORMAT_B8G8R8A8_UNORM,w,h,1,1,D3D11_BIND_RENDER_TARGET);
    ComPtr<ID3D11Texture2D> texture,copy;
    ComPtr<ID3D11RenderTargetView> target;
    check(dev->CreateTexture2D(&desc,nullptr,&texture));
    check(dev->CreateRenderTargetView(texture.Get(),nullptr,&target));
    desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    check(dev->CreateTexture2D(&desc,nullptr,&copy));
    ImGui::CreateContext();
    ImGui_ImplDX11_Init(dev.Get(),ctx.Get());
    auto& io=ImGui::GetIO();
    io.DisplaySize={w,h};io.IniFilename=nullptr;io.DeltaTime=.05f;
    ImGui::StyleColorsLight();
    auto panel=MakeSolarPanel(dev.Get());
    auto frame=[&](const wchar_t* file=nullptr) {
        ImGui_ImplDX11_NewFrame();
        ImGui::NewFrame();
        panel->Draw(28);
        ImGui::Render();
        assert(!ImGui::FindWindowByName("Solar system error"));
        if(!file) return;
        ctx->OMSetRenderTargets(1,target.GetAddressOf(),nullptr);
        float clear[4]={.1,.1,.1,1};
        ctx->ClearRenderTargetView(target.Get(),clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        ctx->CopyResource(copy.Get(),texture.Get());
        D3D11_MAPPED_SUBRESOURCE read{};
        check(ctx->Map(copy.Get(),0,D3D11_MAP_READ,0,&read));
        ComPtr<IWICImagingFactory> factory;
        ComPtr<IWICStream> stream;
        ComPtr<IWICBitmapEncoder> encoder;
        ComPtr<IWICBitmapFrameEncode> png;
        check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
        check(factory->CreateStream(&stream));
        check(stream->InitializeFromFilename(file,GENERIC_WRITE));
        check(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder));
        check(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache));
        check(encoder->CreateNewFrame(&png,nullptr));
        check(png->Initialize(nullptr));
        check(png->SetSize(w,h));
        WICPixelFormatGUID fmt=GUID_WICPixelFormat32bppBGRA;
        check(png->SetPixelFormat(&fmt));
        check(png->WritePixels(h,read.RowPitch,h*read.RowPitch,static_cast<BYTE*>(read.pData)));
        check(png->Commit());check(encoder->Commit());
        ctx->Unmap(copy.Get(),0);
    };
    auto click=[&](float x,float y) {
        io.AddMousePosEvent(x,y);frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();
    };
    frame();frame();frame(L"intermediate/overview.png");
    click(668,45);
    frame(L"intermediate/earth-view.png");
    auto projection=[&](){
        auto* bar=ImGui::FindWindowByName("##solar-time");
        assert(bar);
        click(18,68);
        assert(GImGui->LastActiveId==bar->GetID("Orthographic"));
    };
    projection();
    frame(L"intermediate/earth-orthographic.png");
    projection();
    click(714,45);
    frame(L"intermediate/site.png");
    auto obs=ImGui::FindWindowByName("Earth observer");
    assert(obs);
    frame(L"intermediate/dial.png");
    float height=obs->Size.y;
    auto fly=[&](){
        click(obs->Pos.x+90,obs->Pos.y+height-22);
        for(int i=0;i<76;++i) frame();
        assert(obs->Size.y>height);
        frame(L"intermediate/horizon.png");
        click(obs->Pos.x+90,obs->Pos.y+obs->Size.y-45);
        for(int i=0;i<76;++i) frame();
        assert(obs->Size.y==height);
    };
    fly();
    frame(L"intermediate/return.png");
    click(213,68);
    frame(L"intermediate/radius.png");
    click(133,68);
    frame(L"intermediate/angle.png");
    projection();
    frame(L"intermediate/enlarged-orthographic.png");
    fly();
    frame(L"intermediate/enlarged-return.png");
    ImGui_ImplDX11_Shutdown();
    ImGui::DestroyContext();
}
