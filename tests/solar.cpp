#define NOMINMAX
#include "../source/graphics/solar/Renderer.h"
#include <cassert>
#include <cstdio>
using namespace Solar;
int main() {
    for(double blend:{0.,.25,.5,.75,1.}){
        Projection projection{blend,100};
        assert(projection.divisor(100)==100);
        V slope{.2,-.4,0};
        for(double depth:{1.,50.,500.}){
            V point=Z*depth+slope*projection.divisor(depth);
            V start=projection.rayStart(point,Z);
            V ray=Z+slope*(1-blend);
            assert((start+ray*depth-point).norm()<1e-10);
            if(blend==1)assert(projection.divisor(depth)==100&&ray.z==1&&ray.x==0);
            if(blend==0)assert(projection.divisor(depth)==depth&&start.norm()==0);
        }
    }
    for(float scale:{.01f,1.f,1e6f})for(float dx:{-8.f,8.f}) for(float dy:{-8.f,8.f}){
        Camera camera;
        camera.SetProjectionValues(1120,680,0,0);
        camera.SetScale(scale);
        camera.Orient(X,Y,Z*(-1));
        drag(camera,dx,dy,true,false);
        auto pose=camera.Snapshot({});
        assert(pose.right.dot(Z)*dx>0 && -pose.up.dot(Z)*dy>0);
        drag(camera,dx,dy,false,true);
        auto offset=camera.GetPositionFloat3();
        V delta{offset.x,offset.y,offset.z};
        assert(std::abs(-delta.dot(pose.right)/scale-dx)<.001);
        assert(std::abs(delta.dot(pose.up)/scale-dy)<.001);
    }
    System sys("Data/Solar");
    for(double dt:{0.,-5000.,9851.,13203.}) {
        auto time=Astronomy_TimeFromDays(dt);
        sys.update(time);
        auto earth=sys.bodies[Earth];
        assert(earth.pos.norm()/AU>.98 && earth.pos.norm()/AU<1.02);
        assert(std::abs(acos(earth.pole.z)/deg-23.44)<.04);
        assert(std::abs((earth.pos-sys.bodies[Moon].pos).norm()-384400)<32000);
        for(auto& b:sys.bodies) {
            assert(std::isfinite(b.pos.norm()) && std::abs(b.pole.norm()-1)<1e-6);
            assert(std::abs(b.prime.dot(b.pole))<1e-6);
        }
        for(double lat:{-90.,-55.,0.,55.75,90.}) {
            auto obs=site(time,lat,37+37./60,1.8);
            assert((obs.east.cross(obs.north)-obs.up).norm()<1e-7);
            assert(std::abs(obs.up.dot(earth.pole)-sin(lat*deg))<1e-7);
            for(int offset:{-720,0,180,345,840}){
                double midnight=localMidnight(dt,offset);
                assert(midnight<=dt && dt<midnight+1);
                auto dial=latitudeDial(dt,lat,37+37./60,offset,obs);
                for(int hour=0;hour<24;hour++){
                    V radial=dial.radial[hour];
                    assert(std::abs(radial.dot(earth.pole))<1e-7);
                    auto point=site(Astronomy_TimeFromDays(midnight+hour/24.),lat,37+37./60).offset;
                    assert((point-dial.center-radial*dial.radius).norm()<.1);
                }
            }
            Camera camera; camera.Orient(X,Y,Z*(-1));
            auto view=camera.Snapshot(Z*(72*AU));
            auto roll=landingRoll(view,obs);
            for(int i=0;i<=200;++i) {
                auto cam=flight(earth.pos,obs,view,i/200.,roll);
                assert((cam.right.cross(cam.up)+cam.forward).norm()<1e-6);
                if(i==0) assert(cam.right.x==1 && cam.forward.z==-1);
                if(i==200) {
                    assert((cam.forward-earth.pole.cross(obs.east)).norm()<1e-7);
                    assert((cam.up-earth.pole).norm()<1e-7);
                    assert((cam.right-obs.east).norm()<1e-8);
                    assert(std::abs(cam.forward.dot(obs.up)+cos(lat*deg))<1e-7);
                }
                V r=cam.eye-earth.pos;
                double z=r.dot(earth.pole);
                assert((r.dot(r)-z*z)/(R*R)+z*z/(earth.polar*earth.polar)>1.);
            }
        }
    }
    puts("Ephemerides, ENU and flight passed");
    Renderer::check(CoInitialize(nullptr));
    ComPtr<ID3D11Device> device;
    Renderer::check(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,nullptr));
    Renderer render;
    render.initialize(device.Get(),"Data/Solar");
    puts("WARP, WIC and shaders passed");
}
