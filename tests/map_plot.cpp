#include "../source/graphics/gui/MapPlot.h"
#include <cassert>
#include <iostream>

using namespace Algebra;
int main(){
    Workspace w;auto number=[&](const char* base,int rank=1){
        Group g{Algebra::Kind::Abstract,1,1};g.structure=Structure::Set;g.base=base;g.rank=rank;g.form=Form::Set;
        return w.add(g);
    };
    int r=number("R"),q=number("R"),n=number("N"),z=number("Z"),l=number("Q");
    auto fun=[&](int a,int b,const char* expression){
        int k=w.byRule(a,b,Morph::Function,{});
        w.arrows.at(k).formula=RealMath::Formula(expression);assert(w.arrows.at(k).formula.valid());return k;
    };
    int f=fun(r,q,"1/x");auto d=MapPlot::build(w,f,MapPlot::defaults(w,f));
    assert(d.kind==MapPlot::Kind::Continuous&&d.points.size()==321&&!d.segments.empty());
    assert(std::any_of(d.points.begin(),d.points.end(),[](auto p){return !p.valid&&std::abs(p.x)<1e-12;}));
    for(auto [i,j]:d.segments)assert(d.points[i].x*d.points[j].x>0);
    int jump=fun(r,q,"if(x<0.13,0,1)");
    auto a=MapPlot::build(w,jump,MapPlot::defaults(w,jump));
    for(auto [i,j]:a.segments)assert(a.points[i].y==a.points[j].y);
    int seq=fun(n,r,"1/(x+1)");
    auto b=MapPlot::build(w,seq,MapPlot::defaults(w,seq));
    assert(b.kind==MapPlot::Kind::Natural&&b.segments.empty()&&b.points.size()==33);
    for(auto p:b.points)assert(p.x>=0&&std::floor(p.x)==p.x&&p.valid&&std::abs(p.y-1/(p.x+1))<1e-12);
    int fz=fun(z,r,"x^2");auto c=MapPlot::build(w,fz,MapPlot::defaults(w,fz));
    assert(c.kind==MapPlot::Kind::Integer&&c.segments.empty());
    for(auto p:c.points)assert(std::floor(p.x)==p.x);
    int fq=fun(l,r,"x");auto e=MapPlot::build(w,fq,MapPlot::defaults(w,fq));
    assert(e.kind==MapPlot::Kind::Rational&&e.segments.empty()&&e.points.size()>20);
    assert(std::any_of(e.points.begin(),e.points.end(),[](auto p){return p.x!=std::floor(p.x);}));
    int v=number("Z",2),u=number("Z",3);int k=w.byRule(v,u,Morph::Module,{{2,1,-1},{3,0,4}});
    auto opts=MapPlot::defaults(w,k);opts.space.enabled=false;opts.xCoordinate=1;opts.yCoordinate=2;opts.slice=2;
    auto multi=MapPlot::build(w,k,opts);assert(multi.kind==MapPlot::Kind::Coordinate&&multi.segments.empty());
    for(auto& p:multi.points)assert(p.valid&&p.input.size()==2&&p.output.size()==3&&p.input[0]==2&&p.y==4*p.x-2);
    opts.scatter=true;auto cloud=MapPlot::build(w,k,opts);
    assert(cloud.points.size()==multi.points.size()*7&&cloud.segments.empty());
    int ca=w.add({Algebra::Kind::Cyclic,6,1}),cb=w.add({Algebra::Kind::Cyclic,3,1});
    int h=w.link(ca,cb,{0,1,2,0,1,2});
    auto finite=MapPlot::build(w,h,MapPlot::defaults(w,h));
    assert(finite.kind==MapPlot::Kind::Finite&&finite.points.size()==6&&finite.segments.empty());
    for(auto& p:finite.points)assert(p.valid&&p.y==int(p.x)%3);
    auto narrowed=MapPlot::defaults(w,h);narrowed.center=3;narrowed.radius=1;
    auto zoomed=MapPlot::build(w,h,narrowed);
    assert(zoomed.lo==2&&zoomed.hi==4&&zoomed.points.size()==3&&zoomed.points.front().x==2);
    narrowed.center=-100;narrowed.radius=1;zoomed=MapPlot::build(w,h,narrowed);
    assert(zoomed.lo==0&&zoomed.hi<=5);
    auto nat=MapPlot::defaults(w,seq);nat.center=-10;nat.radius=2;
    auto naturalWindow=MapPlot::build(w,seq,nat);
    assert(naturalWindow.lo==0&&naturalWindow.points.front().x>=0);
    // A nonlinear real surface, a parametric curve and a genuine discrete cloud.
    int r2=number("R",2),r3=number("R",3);
    auto coord=[&](int a,int b,std::vector<std::string> expressions){
        int id=w.byRule(a,b,Morph::Function,{});
        for(auto& text:expressions)w.arrows.at(id).coordinateFormulas.emplace_back(text,w.objects.at(a).rank);
        return id;
    };
    int surface=coord(r2,r,{"x1^2+x2^2"});
    assert(w.evaluateCoordinates(surface,{1.5,2.5})==std::optional<std::vector<double>>{{8.5}});
    assert(!RealMath::Formula("x3",2).valid());
    auto surfaceOpt=MapPlot::defaults(w,surface);assert(surfaceOpt.space.enabled);
    auto surf=MapPlot::build(w,surface,surfaceOpt);
    assert(surf.spatial&&surf.space.faces.size()>500&&surf.space.edges.size()>500);
    for(auto& p:surf.points)if(p.valid){assert(p.realInput.size()==2&&p.realOutput.size()==1);
        assert(std::abs(p.xyz[2]-(p.xyz[0]*p.xyz[0]+p.xyz[1]*p.xyz[1]))<1e-10);}
    int curve=coord(r,r2,{"cos(x1)","sin(x1)"});
    auto cp=MapPlot::build(w,curve,MapPlot::defaults(w,curve));
    assert(cp.spatial&&cp.space.faces.empty()&&cp.space.edges.size()>120);
    for(auto& p:cp.points)if(p.valid)assert(std::abs(p.xyz[1]*p.xyz[1]+p.xyz[2]*p.xyz[2]-1)<1e-12);
    int pole=coord(r2,r,{"1/x1"});
    auto pp=MapPlot::build(w,pole,MapPlot::defaults(w,pole));
    for(auto tri:pp.space.faces){
        bool positive=pp.points[tri[0]].xyz[0]>0;
        for(auto j:tri)assert(pp.points[j].valid&&(pp.points[j].xyz[0]>0)==positive);
    }
    int z2=number("Z",2),discrete=coord(z2,r,{"x1*x2"});
    auto dp=MapPlot::build(w,discrete,MapPlot::defaults(w,discrete));
    assert(dp.spatial&&dp.space.faces.empty()&&dp.space.edges.empty()&&!dp.points.empty());
    for(auto& p:dp.points)assert(p.valid&&std::floor(p.xyz[0])==p.xyz[0]&&std::floor(p.xyz[1])==p.xyz[1]&&p.xyz[2]==p.xyz[0]*p.xyz[1]);
    int projection=coord(r3,r2,{"x1+x2+x3","x1-x2"});
    auto projOpt=MapPlot::defaults(w,projection);projOpt.space.axes={0,2,3};projOpt.space.fixed[1]=7;
    auto projected=MapPlot::build(w,projection,projOpt);
    assert(projected.spatial&&projected.space.caption.find("5D")!=std::string::npos);
    for(auto& p:projected.points)if(p.valid){assert(p.realInput[1]==7);assert(std::abs(p.xyz[2]-(p.xyz[0]+p.xyz[1]+7))<1e-10);}
    MapPlot::Box chart{0,0,500,500};const auto& testPoint=projected.points[200];auto screen=MapPlot::screenPoint(projected,chart,testPoint);
    assert(MapPlot::nearest(projected,chart,screen.x,screen.y));
    auto rotated=projOpt;rotated.space.yaw+=1;auto rotatedData=MapPlot::build(w,projection,rotated);
    auto otherScreen=MapPlot::screenPoint(rotatedData,chart,rotatedData.points[200]);assert(std::hypot(otherScreen.x-screen.x,otherScreen.y-screen.y)>10);
    auto sliceOpt=surfaceOpt;sliceOpt.space.enabled=false;sliceOpt.slice=2;
    auto flatSlice=MapPlot::build(w,surface,sliceOpt);
    assert(!flatSlice.spatial&&flatSlice.points.size()>100);
    for(auto& p:flatSlice.points)if(p.valid)assert(std::abs(p.y-(p.x*p.x+4))<1e-10);
    int unchecked=w.byRule(r,q,Morph::Function,{});
    assert(MapPlot::kind(w,unchecked)==MapPlot::Kind::None);
    int symbolic=w.byRule(r,q,Morph::Formal,{},{"f(x)"});
    assert(MapPlot::kind(w,symbolic)==MapPlot::Kind::None);
    auto c2=w.combine(seq,jump);assert(MapPlot::kind(w,c2)==MapPlot::Kind::Natural);
    auto comp=MapPlot::build(w,c2,MapPlot::defaults(w,c2));
    for(auto p:comp.points)assert(p.valid&&p.y==(*w.evaluateReal(c2,p.x)));
    Group g{Algebra::Kind::Abstract,1,1};g.form=Form::Interval;g.structure=Structure::Set;g.base="R";g.rank=1;g.lo=-1;g.hi=1;g.tex="(-1,1]";
    int i=w.add(g),inc=fun(i,q,"x");auto part=MapPlot::build(w,inc,MapPlot::defaults(w,inc));
    assert(part.points.front().x==-1&&!part.points.front().valid&&part.points.back().valid);
    Group punctured=g;punctured.form=Form::Set;punctured.tex="\\mathbb{R}^{*}";
    int pr=w.add(punctured),fi=fun(pr,q,"x");
    auto hole=MapPlot::build(w,fi,MapPlot::defaults(w,fi));
    assert(!MapPlot::evaluateScalar(w,fi,0));
    for(auto [i,j]:hole.segments)assert(hole.points[i].x*hole.points[j].x>0);
    std::vector<MapPlot::Box> blocked={{-250,120,130,45},{0,-150,130,45},{250,120,130,45}};
    auto cards=MapPlot::place(800,420,{{f,-250,120,0,-150},{seq,0,-150,250,120},{jump,-250,120,250,120}},blocked,f);
    assert(!cards.empty()&&cards.front().id==f);
    for(auto card:cards){
        for(auto obstacle:blocked)assert(!MapPlot::overlaps(card.box,obstacle));
        blocked.push_back(card.box);
    }
    std::cout<<"Map plot: undefined endpoints, discontinuous curves, natural/integer/rational/finite/coordinate samples, composition and card collision checks OK\n";
}
