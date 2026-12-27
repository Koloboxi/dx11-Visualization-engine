#include "../gui/UiTheme.h"
#include "SolarPanel.h"
#include "Renderer.h"
#include <chrono>
#include <format>

namespace Solar {
namespace {
constexpr ImU32 white=IM_COL32(232,239,250,255), cyan=IM_COL32(75,210,239,255),
    gold=IM_COL32(255,198,103,255), green=IM_COL32(100,232,169,255), red=IM_COL32(255,116,94,255);
constexpr int firstSatellite=Moon;
double utcNow() {
    return std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count()/86400.-10957.5;
}
std::filesystem::path dataPath() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr,exe,MAX_PATH);
    return std::filesystem::path(exe).parent_path()/"Data"/"Solar";
}
struct Screen {
    ImDrawList* dl;
    Camera::Frame cam;
    double cx,cy,f;
    float w,h,top;
    Projection projection;
    V rayEye(V point) const {
        return cam.eye+projection.rayStart(point-cam.eye,cam.forward);
    }
    double scaleDistance(V point) const {
        return projection.divisor((cam.eye-point).norm());
    }
    bool project(V v,ImVec2& p,float margin=0) const {
        double z=cam.forward.dot(v);
        if(z<=1e-12) return false;
        z=projection.divisor(z);
        p={float(cx+f*cam.right.dot(v)/z),float(cy-f*cam.up.dot(v)/z)};
        return p.x>=-margin && p.y>=top-margin && p.x<w+margin && p.y<h+margin;
    }
    void path(V a,V b,ImU32 col,float thick=1) const {
        a=a-cam.eye; b=b-cam.eye;
        double da=cam.forward.dot(a),db=cam.forward.dot(b);
        constexpr double nearZ=.00001;
        if(da<nearZ && db<nearZ) return;
        if(da<nearZ) a=a+(b-a)*((nearZ-da)/(db-da));
        if(db<nearZ) b=b+(a-b)*((nearZ-db)/(da-db));
        // Clip in the camera frustum before projecting very long segments.
        auto clip=[&](V axis,double half){
            auto margin=[&](V p){return half*projection.divisor(cam.forward.dot(p))+f*axis.dot(p);};
            double u=margin(a),v=margin(b);
            if(u<0 && v<0) return false;
            if(u<0) a=a+(b-a)*(u/(u-v));
            if(v<0) b=b+(a-b)*(v/(v-u));
            return true;
        };
        if(!clip(cam.right,cx)||!clip(cam.right*(-1),cx)||
           !clip(cam.up,cy-top)||!clip(cam.up*(-1),cy-top))return;
        ImVec2 p,q;
        if(project(a,p,2)&&project(b,q,2)) dl->AddLine(p,q,col,thick);
    }
    void label(ImVec2 p,ImU32 col,const std::string& s) const {
        dl->AddText({p.x+1,p.y+1},IM_COL32(0,0,0,205),s.c_str());
        dl->AddText(p,col,s.c_str());
    }
    void arrow(V a,V b,ImU32 col,const char* text) const {
        path(a,b,col,2);
        ImVec2 p,q;
        if(!project(b-cam.eye,q)) return;
        if(project(a-cam.eye,p,1e6f)) {
            float dx=q.x-p.x,dy=q.y-p.y,len=std::hypot(dx,dy);
            if(len<5) return;
            dx/=len;dy/=len;
            dl->AddTriangleFilled(q,{q.x-9*dx+4*dy,q.y-9*dy-4*dx},{q.x-9*dx-4*dy,q.y-9*dy+4*dx},col);
        }
        label({q.x+5,q.y-7},col,text);
    }
};

class SolarPanel final : public Panel {
    std::unique_ptr<System> sys;
    Renderer gpu;
    std::string error;
    double ut=utcNow(),lastFrame=ImGui::GetTime();
    int speed=1,focus=Sun;
    double lat=55.75,lon=37+37./60;
    double offsetHours=3,panDepth=1;
    LatitudeDial dial{};
    int offsetMinutes()const {return int(std::round(offsetHours*60));}
    bool markers=true, minor=false,planetPaths=true,bodyAxis=false;
    Camera camera;
    Camera::Frame departure{};
    bool ground=false,trackSite=false,enlarge=false,showAngle=false,orthographic=false;
    double exaggeration=0;
    double moonScale() const { return 1+54*exaggeration; }
    double range=71*AU,progress=0,roll=0,fitRange=0;
    bool resetScale=true;
    void orient(double yaw,double tilt) {
        V r=X.turn(Z,yaw), back=Z.turn(r,tilt);
        camera.Orient(r,back.cross(r),back*(-1));
    }
    void reset() {
        camera.SetPosition({0,0,0});
        orient(0,0);
        resetScale=true;
    }
    double cachedYear=1e9;
    std::array<std::vector<V>,9> orbits;
    float top=0;
    bool compact=false,wrapOptions=false;
    char search[48]{};
    double overview=71*AU;
    int hovered=-1;
    int ymd[3]{},hms[3]{};

    void tracks() {
        if(std::abs(ut-cachedYear)<180) return;
        cachedYear=ut;
        constexpr double periods[]={0,87.969,224.7,365.256,686.98,4332.59,10759,30687,60190};
        for(int i=1;i<=8;++i) {
            auto& points=orbits[i];
            points.clear();
            for(int j=-128;j<=128;++j) {
                auto t=Astronomy_TimeFromDays(ut+periods[i]*j/256);
                points.push_back(position(Astronomy_HelioVector(astro_body_t(i-1),t)));
            }
        }
    }
    void choose(int i) {
        focus=i;
        trackSite=false;
        auto& b=sys->bodies[i];
        range=i==Sun?overview:std::max(100.,5.8*b.radius);
        enlarge=false;
        reset();
        if(i>Sun && b.pos.norm()>0) {
            // Start the close-up over the illuminated hemisphere, off the Sun line.
            auto back=b.pos.unit()*(-1);
            orient(std::atan2(back.x,-back.y)+25*deg,std::acos(back.z)-14*deg);
            if(i!=Saturn) range=std::max(100.,3.45*b.radius);
        }
    }
    void toggle() {
        ground=!ground;
        if(!ground && progress>=1) {
            trackSite=false;
            focus=Sun;
            range=fitRange*(enlarge?1.11:1.);
            reset();
        }
    }
    Camera::Frame view(const Site& obs,double dt) {
        auto& bodies=sys->bodies;
        if(progress==0 || (!ground && progress==1)) {
            if(trackSite) {
                V back=obs.up.turn((obs.east+obs.north*.4).unit(),.52);
                orient(std::atan2(back.x,-back.y),acos(std::clamp(back.z,-1.,1.)));
            }
            auto offset=camera.GetPositionFloat3();
            V center=bodies[focus].pos+V{offset.x,offset.y,offset.z};
            departure=camera.Snapshot(center-camera.Snapshot({}).forward*range);
        }
        double angle=landingRoll(departure,obs);
        if(!progress || progress==1) roll=angle;
        else roll+=std::remainder(angle-roll,2*pi);
        progress=std::clamp(progress+(ground?1:-1)*dt/3.6,0.,1.);
        if(!progress) {
            camera.Orient(departure.right,departure.up,departure.forward);
            return departure;
        }
        auto pose=flight(bodies[Earth].pos,obs,departure,progress,roll,range);
        camera.Orient(pose.right,pose.up,pose.forward);
        return camera.Snapshot(pose.eye);
    }
    void compass(const Screen& s,ImVec2 origin) const {
        auto draw=[&](V v,ImU32 col,const char* label) {
            float x=float(v.dot(s.cam.right)*49), y=float(-v.dot(s.cam.up)*49);
            ImVec2 end{origin.x+x,origin.y+y};
            s.dl->AddLine(origin,end,IM_COL32(0,0,0,180),4);
            s.dl->AddLine(origin,end,col,2);
            s.dl->AddCircleFilled(end,3,col);
            s.label({end.x+(x<-5?-12.f:5.f),end.y+(y<-5?-14.f:y>5?1.f:-7.f)},col,label);
        };
        draw(X,red,"X"); draw(Y,green,"Y"); draw(Z,cyan,"Z");
    }
    void stars(Screen s) {
        // Catalogue entries are sky directions rather than world positions.
        s.projection={};
        for(auto& star:sys->stars) {
            ImVec2 p;
            if(!s.project(star.dir,p)) continue;
            double m=star.mag;
            int a=int(std::clamp(63.+(6-m)*41,55.,255.));
            double color=std::clamp((star.bv+.25)/1.9,0.,1.);
            ImU32 c=IM_COL32(int(176+79*color),int(206-26*color),int(255-116*color),a);
            float r=float(std::clamp(1.76-.23*m,.56,2.4));
            if(m<2) s.dl->AddCircleFilled(p,r*2.7f,IM_COL32(153,196,255,36),12);
            if(r<.91f) s.dl->AddRectFilled({p.x-r,p.y-r},{p.x+r,p.y+r},c);
            else s.dl->AddCircleFilled(p,r,c,8);
        }
    }
    Body display(int i) const {
        auto b=sys->bodies[i];
        if(enlarge) {
            b.radius=std::lerp(b.radius,AU*(i==Earth?.047:i==Sun?.09:.013),exaggeration);
            b.polar=b.radius*(i==Earth?EARTH_FLATTENING:1);
        }
        return b;
    }
    void tracksBehind(const Screen& s) {
        for(int i=1;i<=8;++i) {
            if(i==Earth || !planetPaths || enlarge) continue;
            auto& points=orbits[i];
            for(size_t j=1;j<points.size();++j)
                s.path(points[j-1],points[j],IM_COL32(125,155,192,109));
        }
    }

    // Test the whole sight segment, including the case where the endpoint
    // lies beyond the far limb. Scale the ellipsoid into a unit sphere.
    static bool obscured(V eye,V point,const Body& earth) {
        auto local=[&](V v) {
            v=v-earth.pos;
            return v*(1/earth.radius)+earth.pole*(v.dot(earth.pole)*(1/earth.polar-1/earth.radius));
        };
        V a=local(eye),d=local(point)-a;
        V nearPoint=a+d*std::clamp(-a.dot(d)/std::max(1e-25,d.dot(d)),0.,1.);
        return nearPoint.dot(nearPoint)<1;
    }
    void overlays(const Screen& s,astro_time_t t) {
        Body earth=display(Earth);
        auto o=earth.pos;
        auto stroke=[&](V a,V b,ImU32 color) {
            auto hidden=[&](V p){return obscured(s.rayEye(p),p,earth);};
            bool ha=hidden(a),hb=hidden(b);
            ImU32 dim=(color&~IM_COL32_A_MASK)|IM_COL32(0,0,0,75);
            if(ha==hb) {s.path(a,b,ha?dim:color,1.65f);return;}
            V left=a,right=b;
            for(int i=0;i<27;++i) {
                V mid=(left+right)*.5;
                if(hidden(mid)==ha) left=mid; else right=mid;
            }
            s.path(a,left,ha?dim:color,1.65f);
            s.path(left,b,hb?dim:color,1.65f);
        };
        {
            V arm=earth.pole*std::max(1.6*earth.radius,s.scaleDistance(o)*65/s.f);
            stroke(o-arm,o,gold);stroke(o,o+arm,gold);
            ImVec2 p;
            if(s.project(o+arm-s.cam.eye,p)) s.label(p,gold,"Earth N");
        }
        {
            // Anchor both branches to the current ephemeris, not a chord of
            // last season's cached ellipse. Refine near the surface crossing.
            for(double sign:{-1.,1.}) {
                V last=o;
                for(int j=1;j<=160;++j) {
                    double u=j/160.;
                    double dt=sign*182.628*u*u;
                    V p=position(Astronomy_HelioVector(BODY_EARTH,Astronomy_TimeFromDays(t.ut+dt)));
                    stroke(last,p,cyan);last=p;
                }
            }
        }
        if(enlarge || s.scaleDistance(o)<AU*.08) {
            V last=sys->bodies[Moon].pos;
            for(int j=1;j<=192;++j) {
                auto p=o+position(Astronomy_GeoMoon(Astronomy_TimeFromDays(t.ut+27.32166*j/192)))*moonScale();
                stroke(last,p,IM_COL32(174,184,220,220));last=p;
            }
        }
        if(showAngle) {
            double angle=atan2(o.y,o.x);
            if(angle<0) angle+=2*pi;
            s.path({},X*(1.08*AU),white);
            s.path({},o,gold,2);
            V a=X*(.29*AU);
            for(int j=1;j<=120;++j) {
                V b=X.turn(Z,angle*j/120)*(.29*AU);
                s.path(a,b,gold,2);a=b;
            }
            ImVec2 p;
            if(s.project(X.turn(Z,angle*.5)*(.35*AU)-s.cam.eye,p))
                s.label(p,gold,std::format("{:.2f} deg",angle/deg));
        }
    }
    void clockFace(const Screen& s) {
        auto earth=display(Earth);
        auto center=earth.pos+dial.center*(earth.radius/R);
        double radius=dial.radius*(earth.radius/R);
        double px=radius*s.f/std::max(.00001,s.scaleDistance(center));
        if(px<.6)return;
        auto at=[&](V u,double factor=1.){return center+u*(radius*factor);};
        auto behind=[&](V u){
            V n=u*radius+earth.pole*(dial.center.dot(earth.pole)*earth.radius/R*
                std::pow(earth.radius/earth.polar,2));
            return n.dot(s.rayEye(at(u))-at(u))<0;
        };
        auto mint=IM_COL32(92,250,195,245);
        V last=at(dial.radial[0]);
        for(int i=1;i<=288;i++){
            V u=dial.radial[0].turn(earth.pole,2*pi*i/288);
            V next=at(u);
            s.path(last,next,behind(u)?IM_COL32(92,250,195,108):mint,1.9f);
            last=next;
        }
        for(int h=0;h<24;h++){
            V u=dial.radial[h];
            bool hidden=behind(u);
            double length=h%6==0?.155:h%3==0?.112:h%2==0?.079:.052;
            s.path(at(u),at(u,1-2*length),hidden?IM_COL32(182,251,228,105):white,h%6?1.4f:2.4f);
            if(h%6==0){
                s.path(center,at(u),IM_COL32(136,246,211,85));
                ImVec2 p;
                if(px>52 && s.project(at(u,1.28)-s.cam.eye,p))
                    s.label({p.x-7,p.y-6},h==12?gold:white,std::format("{:02}",h));
            }
        }
        for(int h:{0,12}){
            ImVec2 p;
            V u=dial.radial[h];
            if(!s.project(at(u)-s.cam.eye,p))continue;
            float size=std::clamp(float(px*.068),2.6f,10.f);
            int alpha=behind(u)?158:255;
            marker(s,p,size,h==12?gold:IM_COL32(189,194,204,255),alpha);
        }
    }
    static void marker(const Screen& s,ImVec2 p,float size,ImU32 color,int alpha) {
        s.dl->AddCircleFilled(p,size+1,IM_COL32(7,15,28,alpha));
        auto base=ImGui::ColorConvertU32ToFloat4(color);
        for(int j=0;j<12;j++){
            float t=j/12.f;
            auto shade=[&](float v){return int(255*std::min(1.f,v*(.54f+.62f*t)+(1-v)*t*t*.46f));};
            s.dl->AddCircleFilled({p.x-size*.28f*t,p.y-size*.33f*t},size*(1-t),
                IM_COL32(shade(base.x),shade(base.y),shade(base.z),alpha));
        }
        s.dl->AddCircleFilled({p.x-size*.27f,p.y-size*.31f},size*.18f,IM_COL32(255,255,255,alpha));
    }
    auto localDate() const {
        return Astronomy_UtcFromTime(Astronomy_TimeFromDays(ut+offsetMinutes()/1440.));
    }
    void guides(const Screen& s,const Site& place) {
        const auto& earth=sys->bodies[Earth];
        V o=earth.pos;

        if(progress==1) {
            auto greatCircle=[&](V normal,ImU32 color) {
                V ref=Y.cross(normal).unit();
                V prev=ref;
                for(int j=1;j<=360;++j) {
                    V dir=ref.turn(normal,j*deg);
                    if(dir.dot(s.cam.forward)>0 || prev.dot(s.cam.forward)>0)
                        s.path(s.cam.eye+prev*1000,s.cam.eye+dir*1000,color,1.5f);
                    prev=dir;
                }
            };
            greatCircle(Z,cyan);
            greatCircle(earth.pole,gold);
            {
                ImVec2 p;
                if(s.project(earth.pole,p)) {
                    s.dl->AddCircle(p,6,gold);
                    s.label({p.x+8,p.y-7},gold,"North celestial pole");
                }
            }
            for(int i=0;i<4;++i) {
                ImVec2 p;
                if(s.project(place.north.turn(place.up,-i*pi/2),p))
                    s.label({p.x-3,p.y-22},cyan,std::array{"N","E","S","W"}[i]);
            }
            {
                V anchor=s.cam.eye+s.cam.forward*.01-s.cam.up*.0025-s.cam.right*.004;
                s.arrow(anchor,anchor+place.east*.0015,red,"X East");
                s.arrow(anchor,anchor+earth.pole*.0015,cyan,"Z Earth");
                s.arrow(anchor,anchor+place.localY()*.0015,green,"Y");
            }
            return;
        }
        auto pole=[&](const Body& b,ImU32 color,const char* label) {
            double len=std::max(1.42*b.radius,s.scaleDistance(b.pos)*55/s.f);
            s.path(b.pos-b.pole*len,b.pos+b.pole*len,color);
            s.arrow(b.pos,b.pos+b.pole*len,color,label);
        };

        if(bodyAxis && focus!=Earth && !enlarge) pole(sys->bodies[focus],white,"Pole");
        {
            V p=o+(place.offset-place.up*.0018)*(display(Earth).radius/R); // site on the rendered ellipsoid
            double pixels=65;
            ImVec2 origin;
            if(s.project(p-s.cam.eye,origin)) pixels=std::clamp(std::min({double(origin.y-s.top),double(s.h-origin.y),double(origin.x),double(s.w-origin.x)})-15.,14.,65.);
            double scale=std::max(.001,s.scaleDistance(p)*pixels/s.f);
            ImVec2 v;
            if(s.project(p-s.cam.eye,v)) {
                s.arrow(p,p+place.east*scale,red,"X East");
                s.arrow(p,p+place.localY()*scale,green,"Y");
                s.arrow(p,p+place.pole*scale,cyan,"Z Earth N");
                auto date=localDate();
                auto time=std::format("{:02}:{:02}",date.hour,date.minute);
                auto size=ImGui::CalcTextSize(time.c_str());
                float x=std::clamp(v.x-size.x/2,4.f,std::max(4.f,s.w-size.x-4));
                float y=v.y+size.y+17<s.h?v.y+12:v.y-size.y-12;
                s.dl->AddRectFilled({x-4,y-2},{x+size.x+4,y+size.y+2},IM_COL32(22,10,46,222),4);
                s.label({x,y},IM_COL32(224,195,255,255),time);
                float radiusPx=float(display(Earth).radius*s.f/s.scaleDistance(p));
                marker(s,v,std::clamp(radiusPx*.12f,2.f,6.5f),IM_COL32(164,74,255,255),255);
            }
        }
    }
    void bodies(const Screen& s,bool interactive) {
        struct Target { int id; double depth; float r; ImVec2 p; bool visible; };
        std::vector<Target> targets;
        auto& bodies=sys->bodies;
        for(int i=0;i<int(bodies.size());++i) {
            if(enlarge && i!=Earth && i!=Sun && i!=Moon) continue;
            auto b=display(i);
            V v=b.pos-s.cam.eye;
            double distance=v.norm(),z=v.dot(s.cam.forward);
            float r=float(b.radius*s.f/std::max(.00001,s.projection.divisor(z)));
            ImVec2 p{};
            bool visible=s.project(v,p,4);
            bool nearby=distance<b.radius*3;
            if(!visible && !nearby && !s.project(v,p,(i==Saturn?3:2)*r+2)) continue;
            if(i>=firstSatellite && i!=focus && !minor && b.radius==0) continue;

            if(i>=firstSatellite && i!=focus && r<.4f &&
                (b.pos-bodies[b.parent].pos).norm()*s.f/s.scaleDistance(b.pos)<6) continue;
            targets.push_back({i,std::lerp(distance,z,s.projection.parallel),r,p,visible});
        }
        std::sort(targets.begin(),targets.end(),[](auto& a,auto& b){return a.depth>b.depth;});
        gpu.batch.clear();
        gpu.projection=s.projection;
        gpu.rect={0,LONG(top),LONG(s.w),LONG(s.h)};
        for(auto& t:targets) {
            auto b=display(t.id);
            if(b.radius>0 && t.r>.35f) gpu.queue(s.cam,b,t.id,s.cx,s.cy,s.f);
        }
        if(progress<1) {
            auto b=display(Earth);
            double half=std::max(1.65*b.radius,s.scaleDistance(b.pos)*.34);
            gpu.plane(s.cam,b,Z,X,half,s.cx,s.cy,s.f,100);
            gpu.plane(s.cam,b,b.pole,Z.cross(b.pole).unit(),half,s.cx,s.cy,s.f,101);
        }
        if(dial.radius>1e-5)gpu.dial(s.cam,display(Earth),dial,s.cx,s.cy,s.f);
        gpu.submit(s.dl);

        hovered=-1;
        ImVec2 mouse=ImGui::GetMousePos();
        std::vector<ImVec2> occupied;
        for(auto it=targets.rbegin();it!=targets.rend();++it) {
            auto [i,dist,r,p,visible]=*it;
            auto& b=bodies[i];
            if(!visible || (i==Earth && progress==1)) continue;
            V origin=s.rayEye(b.pos);
            V ray=(b.pos-origin).unit();
            bool blocked=false;
            for(auto& closer:targets) {
                if(progress==1 && closer.id==Earth) continue;
                if(closer.depth>=dist || closer.r<.35f) continue;
                auto other=display(closer.id);
                V v=other.pos-origin;
                if(v.dot(ray)>0 && v.cross(ray).norm()<other.polar) {blocked=true; break;}
            }
            if(blocked) continue;
            bool hot=interactive && hovered<0 && std::hypot(p.x-mouse.x,p.y-mouse.y)<=std::max(6.f,r);
            if(hot) hovered=i;
            if(!markers && !hot) continue;
            ImU32 c=i==Earth?cyan:i==Sun?gold:i>=Moon?IM_COL32(178,195,220,220):white;
            if(r<2.8f) {
                if(i==Sun) s.dl->AddCircleFilled(p,9,IM_COL32(255,194,81,66));
                s.dl->AddCircleFilled(p,i>=Moon?1.7f:3.f,c);
            }
            if(hot) s.dl->AddCircle(p,std::max(r+3,7.f),cyan,40,1.4f);
            if(i>=Moon && i!=focus && !hot && b.radius<50 && r<1) continue;
            ImVec2 pos={p.x+std::min(20.f,std::max(7.f,r+3)),p.y-17};
            if(r>26) pos={p.x-ImGui::CalcTextSize(b.name.c_str()).x/2,p.y-r-19};
            auto overlaps=[&] {
                return std::any_of(occupied.begin(),occupied.end(),[&](ImVec2 q) {
                    return std::abs(pos.x-q.x)<70 && std::abs(pos.y-q.y)<16;
                });
            };
            if(!hot && overlaps()) {
                if(i>8 && focus!=i) continue;
                pos={p.x+30,p.y-28};
                for(int n=0;n<10 && overlaps();++n) pos.y-=17;
                if(overlaps()) continue;
                s.dl->AddLine(p,{pos.x-3,pos.y+6},IM_COL32(147,171,199,139));
            }
            occupied.push_back(pos);
            s.label(pos,c,b.name);
        }
        if(hovered>=0) {
            auto& b=bodies[hovered];
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(b.name.c_str());
            if(b.radius) ImGui::Text("Radius   %.2f km",b.radius);
            else ImGui::TextDisabled("Marker only / radius unavailable");
            ImGui::Text("Distance %.0f km",(b.pos-s.cam.eye).norm());
            if(hovered>Moon) {
                int code=sys->satellites[hovered-Moon].code;
                if(code<501 || code>504) ImGui::TextDisabled("Mean orbit / approximate position");
            }
            if(!progress) ImGui::TextDisabled("Double-click to focus");
            ImGui::EndTooltip();
        }
    }

    void clockBar(float inset) {
        ImGui::SetNextWindowPos({0,inset});
        ImGui::SetNextWindowSize({ImGui::GetIO().DisplaySize.x,top-inset});
        ImGui::Begin("##solar-time",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|
            ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove|
            ImGuiWindowFlags_HorizontalScrollbar);
        auto date=Astronomy_UtcFromTime(Astronomy_TimeFromDays(ut));
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%04d-%02d-%02d  %02d:%02d:%02d UTC",date.year,date.month,date.day,date.hour,date.minute,int(date.second));
        ImGui::SameLine();
        if(ImGui::Button(speed==1?"LIVE":"Now")) {speed=1;ut=utcNow();}
        ImGui::SameLine(); ImGui::SetNextItemWidth(116);
        UiTheme::combo("##rate",&speed,"Paused\0Real time\0+1 min / s\0+1 hour / s\0+1 day / s\0+30 days / s\0-1 day / s\0");
        ImGui::SameLine();
        if(ImGui::Button("Set UTC")) ImGui::OpenPopup("Edit UTC");
        if(ImGui::BeginPopup("Edit UTC")) {
            if(ImGui::IsWindowAppearing()) {
                ymd[0]=date.year;ymd[1]=date.month;ymd[2]=date.day;
                hms[0]=date.hour;hms[1]=date.minute;hms[2]=int(date.second);
            }
            ImGui::SetNextItemWidth(225);ImGui::InputInt3("Y M D",ymd);
            ImGui::SetNextItemWidth(225);ImGui::InputInt3("h m s",hms);
            auto valid=ymd[0]>=1800 && ymd[0]<=2200 && ymd[1]>=1 && ymd[1]<=12 &&
                ymd[2]>=1 && ymd[2]<=31 && hms[0]>=0 && hms[0]<24 && hms[1]>=0 && hms[1]<60 && hms[2]>=0 && hms[2]<60;
            if(valid) {
                auto day=Astronomy_MakeTime(ymd[0],ymd[1],ymd[2],0,0,0);
                valid=Astronomy_UtcFromTime(day).day==ymd[2];
            }
            if(!valid) ImGui::TextDisabled("Enter a valid date from 1800 to 2200.");
            ImGui::BeginDisabled(!valid);
            if(ImGui::Button("Apply and pause")) {
                ut=Astronomy_MakeTime(ymd[0],ymd[1],ymd[2],hms[0],hms[1],hms[2]).ut;
                speed=0;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndDisabled();
            ImGui::EndPopup();
        }
        if(!compact) ImGui::SameLine();
        ImGui::BeginDisabled(progress>0);
        ImGui::SetNextItemWidth(165);
        if(UiTheme::beginCombo("##focus",sys->bodies[focus].name.c_str())) {
            ImGui::SetNextItemWidth(-1);
            ImGui::InputTextWithHint("##find","Find a body",search,sizeof(search));
            for(int i=0;i<int(sys->bodies.size());++i) {
                auto& b=sys->bodies[i];
                auto text=b.parent?b.name+"  /  "+sys->bodies[b.parent].name:b.name;
                if(*search && std::search(text.begin(),text.end(),search,search+strlen(search),
                        [](unsigned char a,unsigned char b){return tolower(a)==tolower(b);})==text.end()) continue;
                if(ImGui::Selectable(text.c_str(),i==focus)) {
                    choose(i);search[0]=0;
                    if(!b.radius) minor=markers=true;
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        if(ImGui::Button("System")) choose(Sun);
        ImGui::SameLine();
        if(ImGui::Button("Earth")) choose(Earth);
        ImGui::SameLine();
        if(ImGui::Button("Site")) {choose(Earth);trackSite=true;}
        ImGui::SetItemTooltip("Track the selected site above Earth. Drag to release.");
        ImGui::EndDisabled();
        ImGui::SameLine();
        if(ImGui::Button("Layers")) ImGui::OpenPopup("Layers");
        if(ImGui::BeginPopup("Layers")) {
            ImGui::Checkbox("Labels and point markers",&markers);
            ImGui::Checkbox("Other planetary orbits",&planetPaths);
            ImGui::Checkbox("Small moon markers",&minor);
            ImGui::Checkbox("Focused body pole",&bodyAxis);
            ImGui::TextDisabled("Moon markers without a radius are symbolic.");
            ImGui::EndPopup();
        }
        if(!wrapOptions)ImGui::SameLine();
        ImGui::Checkbox("Orthographic",&orthographic);
        ImGui::SetItemTooltip("Parallel projection in space. The surface view uses perspective.");
        ImGui::SameLine();
        if(ImGui::Checkbox("Enlarge",&enlarge)){
            if(!progress){
                trackSite=false;focus=Sun;reset();
                range=fitRange*(enlarge?1.11:1.);
            }else if(progress==1 && ground)toggle();
        }
        ImGui::SetItemTooltip("Sun, Earth and Moon. Lunar distance x55, radii exaggerated.");
        ImGui::SameLine();
        ImGui::Checkbox("Earth radius vector",&showAngle);
        ImGui::End();
    }
    void observer() {
        auto size=ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos({size.x-18,size.y-42},ImGuiCond_FirstUseEver,{1,1});
        ImGui::SetNextWindowBgAlpha(.94f);
        ImGui::SetNextWindowSize({305,0},ImGuiCond_Always);
        if(ImGui::Begin("Earth observer",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoDocking|
                        ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoResize)) {
            ImGui::TextDisabled("Geodetic degrees   /   N and E positive");
            ImGui::SetNextItemWidth(165);
            ImGui::InputDouble("Latitude",&lat,.01,1,"%.6f");
            ImGui::SetNextItemWidth(165);
            ImGui::InputDouble("Longitude",&lon,.01,1,"%.6f");
            lat=std::clamp(std::isfinite(lat)?lat:0.,-90.,90.);
            lon=std::clamp(std::isfinite(lon)?lon:0.,-180.,180.);
            ImGui::Text("%d deg %05.2f' %c   %d deg %05.2f' %c",int(abs(lat)),std::fmod(abs(lat)*60,60.),lat<0?'S':'N',
                int(abs(lon)),std::fmod(abs(lon)*60,60.),lon<0?'W':'E');
            ImGui::Separator();
            ImGui::SetNextItemWidth(165);
            ImGui::InputDouble("UTC offset (h)",&offsetHours,.25,1,"%+.2f");
            offsetHours=std::clamp(std::isfinite(offsetHours)?offsetHours:3.,-12.,14.);
            auto date=localDate();
            ImGui::Text("Local   %04d-%02d-%02d   %02d:%02d:%02d",date.year,date.month,date.day,date.hour,date.minute,int(date.second));
            ImGui::TextColored(ImColor(189,194,204),"o 00:00");ImGui::SameLine();
            ImGui::TextColored(ImColor(gold),"o 12:00");ImGui::SameLine();
            ImGui::TextDisabled("24 h parallel");
            ImGui::BeginDisabled(progress>0 && progress<1);
            if(ImGui::Button(ground?"Return to ecliptic north":"Fly to surface / face +Y",{-1,29})) toggle();
            ImGui::EndDisabled();
            if(progress==1) ImGui::TextDisabled("Look +Y   /   transparent ground");
        }
        ImGui::End();
    }
    void frame() {
        auto& io=ImGui::GetIO();
        float w=io.DisplaySize.x,h=io.DisplaySize.y;
        if(w<40 || h<top+40) return;
        auto dl=ImGui::GetBackgroundDrawList();
        dl->PushClipRect({0,top},{w,h},true);
        dl->AddRectFilledMultiColor({0,top},{w,h},IM_COL32(4,8,18,255),IM_COL32(7,12,25,255),
            IM_COL32(3,6,14,255),IM_COL32(3,6,14,255));
        double previousOverview=overview;
        overview=33*AU*(h-top)*.5/tan(55*deg*.5)/std::min(w*.5,(h-top)*.5);
        if(focus==Sun && range==previousOverview) range=overview;
        bool interact=io.MousePos.y>=top && io.MousePos.y<h && !ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow)
            && !ImGui::IsAnyItemActive() && !ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup);
        double f=(h-top)*.5/tan(55*deg*.5);
        fitRange=1.105*AU*f/std::min(w*.5,(h-top)*.5);
        camera.SetProjectionValues(w,h-top,0,0);
        if(resetScale || (!progress && !ground)) {
            camera.SetScale(float(range/f));
            resetScale=false;
        }
        if(interact && !ground && !progress) {
            auto d=io.MouseDelta;
            bool rotating=ImGui::IsMouseDragging(1);
            if(rotating)trackSite=false;
            if(ImGui::IsMouseClicked(2)) {
                // Pick the depth once so a drag stays linear even off the limb.
                auto basis=camera.Snapshot({});
                auto off=camera.GetPositionFloat3();
                V center=basis.forward*range-V{off.x,off.y,off.z};
                V ray=basis.forward+basis.right*((io.MousePos.x-w*.5)/f)
                    +basis.up*((.5*(h+top)-io.MousePos.y)/f);
                double nearRadius=display(focus).radius;
                double disc=nearRadius*nearRadius*ray.dot(ray)-center.cross(ray).dot(center.cross(ray));
                double depth=(center.dot(ray)-sqrt(std::max(0.,disc)))/ray.dot(ray);
                panDepth=!orthographic && disc>=0 && depth>0 ? depth/range : 1;
            }
            drag(camera,d.x,d.y,rotating,ImGui::IsMouseDragging(2),panDepth);
            if(io.MouseWheel) {
                double target=std::clamp(range*std::pow(1.1,-io.MouseWheel),std::max(1.,1.02*display(focus).radius),250*AU);
                // AdjustScale uses the camera's left basis vector.
                camera.AdjustScale(float(target/range),{1-2*io.MousePos.x/w,1-2*(io.MousePos.y-top)/(h-top)});
                range=f*camera.GetScale();
            }
        }
        auto t=Astronomy_TimeFromDays(ut);
        sys->update(t);
        auto obs=site(t,lat,lon,1.8);
        dial=latitudeDial(ut,lat,lon,offsetMinutes(),obs);
        auto cam=view(obs,std::min(.06f,io.DeltaTime));
        // Return to physical distances before the eye reaches the globe.
        // Keep the user's enlarged overview and longitude settings across flights.
        exaggeration=enlarge ? 1-smooth(progress/.29) : 0;
        if(enlarge) {
            auto& b=sys->bodies;
            b[Moon].pos=b[Earth].pos+(b[Moon].pos-b[Earth].pos)*moonScale();
        }
        // Transition to angular vision before reaching the observer.
        Projection projection{orthographic?1-smooth(progress/.22):0,range};
        Screen s{dl,cam,w*.5,(h+top)*.5,f,w,h,top,projection};
        stars(s);
        tracks();
        if(progress<1) tracksBehind(s);
        bodies(s,interact);
        overlays(s,t);
        clockFace(s);
        guides(s,obs);
        compass(s,{74,h-116});
        if(progress>0 || ground)compass(s,{float(s.cx),float(s.cy)});
        if(interact && !ground && !progress && hovered>=0 && ImGui::IsMouseDoubleClicked(0)) choose(hovered);
        if(progress==1) {
            const double elevation=asin(std::clamp(-sys->bodies[Earth].pos.unit().dot(obs.up),-1.,1.))/deg;
            s.label({20,h-42},white,std::format("Local +Y    /    Sun altitude  {:+.1f} deg",elevation));
        }
        if(!progress) {
            double km=range*100/f;
            double unit=km>AU*.01?AU:1;
            double length=std::pow(10.,floor(log10(km/unit)));
            if(km/unit/length>5) length*=5;
            else if(km/unit/length>2) length*=2;
            float x=20+float(length*unit*f/range);
            dl->AddLine({20,h-31},{x,h-31},white,1.5f);
            for(float q:{20.f,x}) dl->AddLine({q,h-35},{q,h-27},white);
            s.label({20,h-51},white,std::format("{:g} {}  at {}",length,unit==AU?"AU":"km",sys->bodies[focus].name));
        }
        dl->PopClipRect();
    }
public:
    explicit SolarPanel(ID3D11Device* device) {
        reset();
        try {
            auto path=dataPath();
            sys=std::make_unique<System>(path);
            gpu.initialize(device,path);
        } catch(const std::exception& e) {error=e.what();}
    }
    void Draw(float inset) override {
        if(!error.empty()) {
            ImGui::Begin("Solar system error");
            ImGui::TextWrapped("%s",error.c_str());
            ImGui::End();
            return;
        }
        compact=ImGui::GetIO().DisplaySize.x<980;
        float width=ImGui::GetIO().DisplaySize.x;
        const auto& style=ImGui::GetStyle();
        const float row=ImGui::GetFrameHeight()+style.ItemSpacing.y;
        wrapOptions=width<=(compact?950:1470);
        int lines=1+int(compact)+int(wrapOptions);
        top=inset+lines*row+2*style.WindowPadding.y;
        double now=ImGui::GetTime();
        constexpr double rates[]={0,1,60,3600,86400,2592000,-86400};
        if(speed==1) ut=utcNow();
        else ut+=(now-lastFrame)*rates[speed]/86400;
        lastFrame=now;
        static const double minimum=Astronomy_MakeTime(1800,1,1,0,0,0).ut;
        static const double maximum=Astronomy_MakeTime(2200,12,31,23,59,59).ut;
        if(ut>maximum || ut<minimum) {ut=std::clamp(ut,minimum,maximum);speed=0;}
        // Keep the astronomy canvas dark, but use the shared graphite controls.
        const auto theme=UiTheme::palette(false);
        ImGui::PushStyleColor(ImGuiCol_WindowBg,theme.base);
        ImGui::PushStyleColor(ImGuiCol_ChildBg,theme.surface);
        ImGui::PushStyleColor(ImGuiCol_Text,theme.text);
        ImGui::PushStyleColor(ImGuiCol_TextDisabled,theme.muted);
        ImGui::PushStyleColor(ImGuiCol_PopupBg,theme.raised);
        ImGui::PushStyleColor(ImGuiCol_FrameBg,theme.field);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,theme.hover);
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive,theme.pressed);
        ImGui::PushStyleColor(ImGuiCol_Button,theme.field);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,theme.hover);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,theme.pressed);
        ImGui::PushStyleColor(ImGuiCol_TitleBg,theme.surface);
        ImGui::PushStyleColor(ImGuiCol_TitleBgActive,theme.raised);
        ImGui::PushStyleColor(ImGuiCol_CheckMark,theme.accent);
        ImGui::PushStyleColor(ImGuiCol_Header,theme.field);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered,theme.hover);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive,theme.tintHover);
        clockBar(inset);
        observer();
        frame();
        ImGui::PopStyleColor(17);
    }
};
}
}
std::unique_ptr<Panel> MakeSolarPanel(ID3D11Device* device) {
    return std::make_unique<Solar::SolarPanel>(device);
}
