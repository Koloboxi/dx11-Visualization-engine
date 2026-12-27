#pragma once
#include "System.h"
#include "../imgui/imgui.h"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wincodec.h>
#include <wrl/client.h>
#pragma comment(lib,"windowscodecs.lib")
#pragma comment(lib,"d3dcompiler.lib")

namespace Solar {
using Microsoft::WRL::ComPtr;
struct Renderer {
    struct F4 {
        float x,y,z,w;
        F4(V v,double a):x(float(v.x)),y(float(v.y)),z(float(v.z)),w(float(a)) {}
    };
    struct Draw {
        F4 right,up,front,center,light,color,zenith,projection;
    };
    Projection projection;
    std::vector<Draw> batch;
    D3D11_RECT rect{};
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11Buffer> constants;
    ComPtr<ID3D11ShaderResourceView> map;
    ComPtr<ID3D11SamplerState> sampler;

    static void check(HRESULT hr) {
        if(FAILED(hr)) throw std::runtime_error("Solar system: could not initialize DX11 or decode earth.jpg");
    }
    void initialize(ID3D11Device* device,const std::filesystem::path& data) {
        device->GetImmediateContext(&ctx);
        auto compile=[&](const char* entry,const char* profile) {
            ComPtr<ID3DBlob> code,errors;
            HRESULT hr=D3DCompileFromFile((data/"Globe.hlsl").c_str(),nullptr,nullptr,entry,profile,
                D3DCOMPILE_ENABLE_STRICTNESS,0,&code,&errors);
            if(FAILED(hr)) throw std::runtime_error(errors?static_cast<char*>(errors->GetBufferPointer()):"Missing Data/Solar/Globe.hlsl");
            return code;
        };
        auto vert=compile("VS","vs_5_0"), pixel=compile("PS","ps_5_0");
        check(device->CreateVertexShader(vert->GetBufferPointer(),vert->GetBufferSize(),nullptr,&vs));
        check(device->CreatePixelShader(pixel->GetBufferPointer(),pixel->GetBufferSize(),nullptr,&ps));
        D3D11_BUFFER_DESC cb{};
        cb.ByteWidth=sizeof(Draw); cb.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        check(device->CreateBuffer(&cb,nullptr,&constants));
        ComPtr<IWICImagingFactory> factory;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> convert;
        check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
        check(factory->CreateDecoderFromFilename((data/"earth.jpg").c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder));
        check(decoder->GetFrame(0,&frame));
        check(factory->CreateFormatConverter(&convert));
        check(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        UINT width,height;
        check(convert->GetSize(&width,&height));
        if(!width || !height || width>8192 || height>8192) throw std::runtime_error("Invalid Earth texture size");
        std::vector<BYTE> rgba(width*height*4);
        check(convert->CopyPixels(nullptr,4*width,UINT(rgba.size()),rgba.data()));
        CD3D11_TEXTURE2D_DESC desc(DXGI_FORMAT_R8G8B8A8_UNORM,width,height,1,1);
        D3D11_SUBRESOURCE_DATA init{rgba.data(),width*4,0};
        ComPtr<ID3D11Texture2D> texture;
        check(device->CreateTexture2D(&desc,&init,&texture));
        check(device->CreateShaderResourceView(texture.Get(),nullptr,&map));
        CD3D11_SAMPLER_DESC sd(D3D11_DEFAULT);
        sd.AddressU=D3D11_TEXTURE_ADDRESS_WRAP;
        sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        check(device->CreateSamplerState(&sd,&sampler));
    }

    void queue(const Camera::Frame& cam,const Body& b,int index,double cx,double cy,double f,double extent=0) {
        V e=b.pole.cross(b.prime).unit();
        auto local=[&](V v){ return V{v.dot(b.prime),v.dot(e),v.dot(b.pole)}; };
        V relative=b.pos-cam.eye;
        // Move the parallel ray origin close to the object in double precision.
        // Otherwise subtracting astronomical distances obscures small moons.
        if(projection.parallel==1){
            double gap=std::max(4*b.radius,2*extent);
            relative=relative-cam.forward*std::max(0.,relative.dot(cam.forward)-gap);
        }
        V p=local(relative)*(1/b.radius);
        double k=b.radius/b.polar;
        double c=p.x*p.x+p.y*p.y+p.z*p.z*k*k-1;
        V zenith=V{-p.x,-p.y,-p.z*k*k}.unit();
        double atmosphere=index==Earth&&projection.parallel==0?1-smooth(c*R/160):0;
        batch.push_back({{local(cam.right),cx},{local(cam.up),cy},{local(cam.forward),f},
                         {p,k},{local(b.pos.unit()*(-1)),double(index)},{b.color,std::max(0.,c)},{zenith,atmosphere},
                         {V{projection.parallel,projection.parallel*projection.range/b.radius,0},0}});
    }
    void plane(const Camera::Frame& cam,const Body& earth,V normal,V axis,double half,double cx,double cy,double f,int index) {
        queue(cam,earth,index,cx,cy,f,half);
        auto local=[&](V v){return V{v.dot(earth.prime),v.dot(earth.pole.cross(earth.prime)),v.dot(earth.pole)};};
        batch.back().light={local(normal),double(index)};
        batch.back().zenith={local(axis),half/earth.radius};
    }
    void dial(const Camera::Frame& cam,const Body& earth,const LatitudeDial& face,double cx,double cy,double f) {
        queue(cam,earth,102,cx,cy,f);
        batch.back().light={V{0,0,face.center.dot(earth.pole)/R},102};
        batch.back().zenith={V{},face.radius/R};
    }
    void submit(ImDrawList* dl) {
        if(batch.empty()) return;
        dl->AddCallback([](const ImDrawList*,const ImDrawCmd* cmd) {
            static_cast<Renderer*>(cmd->UserCallbackData)->draw();
        },this);
        dl->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
    }
    void draw() {
        // ImGui restores VS, PS, sampler and scissor. It does not own PS b0.
        ComPtr<ID3D11Buffer> previous;
        ctx->PSGetConstantBuffers(0,1,&previous);
        ctx->RSSetScissorRects(1,&rect);
        ctx->IASetInputLayout(nullptr);
        ctx->VSSetShader(vs.Get(),nullptr,0);
        ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->PSSetShaderResources(0,1,map.GetAddressOf());
        ctx->PSSetSamplers(0,1,sampler.GetAddressOf());
        ctx->PSSetConstantBuffers(0,1,constants.GetAddressOf());
        for(auto& d:batch) {
            ctx->UpdateSubresource(constants.Get(),0,nullptr,&d,0,0);
            ctx->Draw(3,0);
        }
        ctx->PSSetConstantBuffers(0,1,previous.GetAddressOf());
    }
};
}
