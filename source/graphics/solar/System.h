#pragma once
#include "../camera/Camera.h"
#include "../../external/astronomy/astronomy.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace Solar {
constexpr double pi = std::numbers::pi, deg = pi/180, AU = KM_PER_AU, R = EARTH_EQUATORIAL_RADIUS_KM;
constexpr int Sun=0, Earth=3, Jupiter=5, Saturn=6, Moon=9;
using V=WorldVector;
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
// Screen offset in focal lengths is transverse position / divisor(depth).
// The focus plane has the same scale throughout a change of projection.
struct Projection {
    double parallel=0,range=0;
    double divisor(double depth) const {return (1-parallel)*depth+parallel*range;}
    V rayStart(V point,V forward) const {
        double depth=point.dot(forward);
        double d=divisor(depth);
        return d>0 ? (point-forward*depth)*(parallel*range/d) : V{};
    }
};
inline V apply(const astro_rotation_t& r,V v) {
    auto col=[&](int i){return V{r.rot[i][0],r.rot[i][1],r.rot[i][2]};};
    return col(0)*v.x+col(1)*v.y+col(2)*v.z;
}
inline V ecliptic(V eqj) {
    static const auto rotation=Astronomy_Rotation_EQJ_ECL();
    return apply(rotation,eqj);
}
template<class T> V position(const T& v) {
    return ecliptic({v.x,v.y,v.z})*AU;
}
inline V equatorial(double ra,double dec) {
    return ecliptic({cos(dec*deg)*cos(ra*deg),cos(dec*deg)*sin(ra*deg),sin(dec*deg)});
}
// The orbit view rotates the eye around the focus. A drag should move
// the near side of the globe (or the panned image) with the pointer.
inline void drag(Camera& camera,float dx,float dy,bool orbit,bool pan,double depthRatio=1){
    if(orbit)camera.RotatePixels(dx,-dy);
    if(pan)camera.PanPixels(-dx,dy,float(depthRatio));
}

struct Site {
    V east,north,up,offset,pole;
    V localY() const { return pole.cross(east).unit(); }
};
inline Site site(astro_time_t time,double lat,double lon,double meters=0) {
    auto observer=Astronomy_MakeObserver(lat,lon,meters);
    auto rot=Astronomy_Rotation_HOR_EQJ(&time,observer); // HOR is north, west, zenith.
    V up=ecliptic(apply(rot,Z)),north=ecliptic(apply(rot,X));
    V pole=(north*cos(lat*deg)+up*sin(lat*deg)).unit();
    return {ecliptic(apply(rot,Y*(-1))),north,up,
            position(Astronomy_ObserverVector(&time,observer,EQUATOR_J2000)),pole};
}

// UTC days from noon on 2000-01-01.
inline double localMidnight(double ut,int offsetMinutes) {
    double offset=offsetMinutes/1440.;
    return std::floor(ut+.5+offset)-.5-offset;
}
struct LatitudeDial {
    V center; // relative to Earth
    double radius;
    std::array<V,24> radial;
};
inline LatitudeDial latitudeDial(double ut,double lat,double lon,int offsetMinutes,const Site& observer) {
    V surface=observer.offset-observer.up*.0018;
    V center=observer.pole*observer.pole.dot(surface);
    LatitudeDial dial{center,(surface-center).norm()};
    double start=localMidnight(ut,offsetMinutes);
    for(int h=0;h<24;++h) {
        // Use the meridian at each civil hour, retaining the current pole
        // and parallel. A solar day is slightly longer than a sidereal turn.
        auto past=site(Astronomy_TimeFromDays(start+h/24.),lat,lon);
        dial.radial[h]=past.east.cross(observer.pole).unit();
    }
    return dial;
}

struct Body {
    std::string name;
    double radius, polar;
    V color;
    int parent=0;
    V pos{}, pole=Z, prime=X;
};
struct Satellite {
    int code;
    std::string frame;
    double epoch,a,e,peri,M,inc,node,period,ra,dec;

    V relative(double tt,V planetPole,V& pole) const {
        V normal=frame=="Laplace"?equatorial(ra,dec):frame=="equatorial"?planetPole:Z;
        V ref=frame=="ecliptic"?X:ecliptic(Z).cross(normal).unit();
        V line=ref.turn(normal,node*deg);
        pole=normal.turn(line,inc*deg);
        V p=line.turn(pole,peri*deg);
        double mean=std::remainder(M*deg+2*pi*(tt-epoch)/period,2*pi);
        double E=mean;
        for(int i=0;i<12;++i) {
            double step=(E-e*sin(E)-mean)/(1-e*cos(E));
            E-=step;
            if(std::abs(step)<1.e-13) break;
        }
        return p*(a*(cos(E)-e))+pole.cross(p)*(a*sqrt(1-e*e)*sin(E));
    }
};
struct Star { V dir; double mag,bv; int hip; };

struct System {
    std::vector<Body> bodies{
        {"Sun",SUN_RADIUS_KM,SUN_RADIUS_KM,{1,.84,.48}},
        {"Mercury",2440.5,2438.3,{.70,.65,.59}},
        {"Venus",6051.8,6051.8,{.99,.84,.58}},
        {"Earth",R,EARTH_POLAR_RADIUS_KM,{.27,.64,1}},
        {"Mars",3396.2,3376.2,{.94,.45,.26}},
        {"Jupiter",71492,66854,{.91,.73,.60}},
        {"Saturn",60268,54364,{.96,.84,.61}},
        {"Uranus",25559,24973,{.56,.90,.93}},
        {"Neptune",24764,24341,{.33,.52,.96}}
    };
    std::vector<Satellite> satellites;
    std::vector<Star> stars;
    explicit System(const std::filesystem::path& data) {
        std::ifstream moons(data/"moons.tsv"), sky(data/"stars.tsv");
        Satellite s{};
        std::string host,name;
        double radius;
        while(moons>>host>>name>>s.code>>radius>>s.frame>>s.epoch>>s.a>>s.e>>s.peri
                   >>s.M>>s.inc>>s.node>>s.period>>s.ra>>s.dec) {
            int parent=1;
            while(parent<9 && host!=bodies[parent].name) ++parent;
            if(parent>=9 || s.period<=0 || s.e>=1) throw std::runtime_error("Invalid satellite elements");
            satellites.push_back(s);
            bodies.push_back({name,radius,radius,{.78,.78,.76},parent});
        }
        int hip;
        double ra,dec,mag,bv;
        while(sky>>hip>>ra>>dec>>mag>>bv) stars.push_back({equatorial(ra,dec),mag,bv,hip});
        if(satellites.size()!=456 || stars.size()!=5044 || satellites.front().code!=301)
            throw std::runtime_error("Missing or incomplete Data/Solar catalogues");
    }
    void update(astro_time_t time) {
        for(int i=0;i<=Moon;++i) {
            auto id=i==Sun?BODY_SUN:i==Moon?BODY_MOON:astro_body_t(i-1);
            Body& b=bodies[i];
            b.pos=position(Astronomy_HelioVector(id,time));
            auto axis=Astronomy_RotationAxis(id,&time);
            b.pole=ecliptic({axis.north.x,axis.north.y,axis.north.z}).unit();
            b.prime=ecliptic(Z).cross(b.pole).unit().turn(b.pole,axis.spin*deg);
        }
        auto greenwich=site(time,0,0);
        bodies[Earth].prime=greenwich.up;
        bodies[Earth].pole=greenwich.north;
        auto j=Astronomy_JupiterMoons(time);
        astro_state_vector_t galilean[]={j.io,j.europa,j.ganymede,j.callisto};
        for(size_t i=1;i<satellites.size();++i) {
            auto& s=satellites[i];
            auto& b=bodies[Moon+i];
            auto& parent=bodies[b.parent];
            V ref=parent.pole;
            if(b.parent==7) ref=ref*(-1); // Uranian moons orbit the retrograde equator.
            auto offset=s.relative(time.tt,ref,b.pole);
            if(s.code>=501 && s.code<=504) {
                auto& state=galilean[s.code-501];
                offset=position(state);
                b.pole=offset.cross(ecliptic({state.vx,state.vy,state.vz})).unit();
            }
            b.pos=parent.pos+offset;
            b.prime=offset.unit()*(-1);
        }
    }
};

inline double smooth(double t) {
    t=std::clamp(t,0.,1.);
    return t*t*(3-2*t);
}
// Zoom logarithmically across six orders of magnitude. The last leg follows
// the geodetic normal and aligns with the local +Y axis.
inline Camera::Frame flight(V earth,const Site& place,const Camera::Frame& overview,double t,double roll,double startDistance=0) {
    if(t<=0) return overview;
    if(t>=1) return {earth+place.offset,place.east,place.pole,place.localY()};
    V back=overview.forward*(-1);
    V axis=back.cross(place.up);
    double angle=atan2(axis.norm(),back.dot(place.up));
    axis=axis.norm()>1e-10?axis.unit():overview.right;
    double arc=smooth(t/.69);
    V normal=back.turn(axis,angle*arc);
    V right=overview.right.turn(axis,angle*arc).turn(normal,roll*arc);
    V tangent=normal.cross(right);
    double pitch=atan2(place.up.dot(place.pole),place.north.dot(place.pole))*smooth((t-.48)/.50);
    double distance=std::max(R*1.1,startDistance>0?startDistance:overview.eye.norm());
    double height=std::expm1(std::log1p(distance)* (1-smooth(t)));
    V anchor=earth+normal*R+(place.offset-place.up*R)*arc;
    V start=overview.eye-back*distance;
    double blend=smooth(t/.33);
    V eye=start*(1-blend)+anchor*blend+normal*height;
    return {eye,right,tangent*cos(pitch)+normal*sin(pitch),tangent*sin(pitch)-normal*cos(pitch)};
}
inline double landingRoll(const Camera::Frame& overview,const Site& place) {
    V back=overview.forward*(-1);
    V axis=back.cross(place.up);
    V r=overview.right.turn(axis.norm()>1e-10?axis.unit():overview.right,atan2(axis.norm(),back.dot(place.up)));
    return atan2(place.up.dot(r.cross(place.east)),r.dot(place.east));
}
} // namespace Solar
