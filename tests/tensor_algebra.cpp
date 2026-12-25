#include "../source/graphics/TensorAlgebra.h"
#include "../source/graphics/MathSceneIO.h"
#include <cassert>
#include <cstdio>
namespace T=TensorAlgebra;
using namespace Algebra;
static void roundtrip(const Workspace& w){auto doc=MathSceneIO::graph(w);auto back=MathSceneIO::graph(MathSceneIO::Json::parse(doc.dump()));assert(back.sameState(w));}
static int sourceIndex(const Workspace& w,const T::Result& r,const std::vector<Map>& vectors){Map ids;for(auto& v:vectors)ids.push_back(T::encode(v,r.basis.modulus));return Categorical::encodeTuple(ids,Categorical::sizes(w,r.factors));}
static Map actual(const Workspace& w,const T::Result& r,const std::vector<Map>& vectors){auto x=sourceIndex(w,r,vectors);auto y=w.evaluate(r.arrow,{x});assert(y&&y->size()==1);return T::decode(y->front(),r.basis.modulus,r.basis.rank());}
static void finite(int modulus){
    Workspace w;int m=w.add(T::freeModule(modulus,2));
    auto tensor=T::power(w,m,2,T::Tensor);assert(tensor.basis.rank()==4&&tensor.basis.words==std::vector<Map>({{0,0},{0,1},{1,0},{1,1}}));
    assert(tensor.exact==(modulus<=3));if(tensor.exact){assert(T::canonicalFinite(w,tensor));assert(actual(w,tensor,{{1,1},{1,0}})==Map({1,0,1,0}));}
    auto sym=T::power(w,m,2,T::Symmetric);assert(sym.exact&&sym.basis.rank()==3&&sym.projection&&T::canonicalFinite(w,sym));
    assert(actual(w,sym,{{1,0},{0,1}})==Map({0,1,0})&&actual(w,sym,{{0,1},{1,0}})==Map({0,1,0}));
    auto ext=T::power(w,m,2,T::Exterior);assert(ext.exact&&ext.basis.rank()==1&&T::canonicalFinite(w,ext));
    for(int i=0;i<w.objects.at(m).size();i++){
        auto a=T::decode(i,modulus,2);assert(actual(w,ext,{a,a})==Map{0});
        for(int j=0;j<w.objects.at(m).size();j++){
            auto b=T::decode(j,modulus,2);int det=T::residue(a[0]*b[1]-a[1]*b[0],modulus);
            assert(actual(w,ext,{a,b})==Map{det});
        }
    }
    // The effect of swapping and repeating tensor factors is the actual
    // quotient on basis words, including alternating characteristic two.
    auto cols=T::projectionColumns(T::basis(modulus,{2,2}),ext.basis);
    assert(cols==std::vector<Map>({{0},{1},{modulus-1},{0}}));
    if(modulus<=3){auto raw=w.evaluate(ext.tensorArrow,{sourceIndex(w,ext,{{0,1},{1,0}})});assert(raw);auto q=w.evaluate(ext.projection,*raw);assert(q&&T::decode(q->front(),modulus,1)==Map{modulus-1});}
    else{assert(w.objects.at(ext.tensor).abstract()&&w.arrows.at(ext.projection).image.empty());}
    roundtrip(w);
}
static void universal(){
    Workspace w;int a=w.add(T::freeModule(6,1)),b=w.add(T::freeModule(6,1));auto t=T::product(w,{a,b});assert(t.exact&&t.basis.rank()==1);
    assert(actual(w,t,{{2},{3}})==Map{0});
    Group target{Kind::Cyclic,3,1};target.structure=Structure::Module;target.form=Form::Module;target.scalars=6;int p=w.add(target);
    Map f;for(int i=0;i<36;i++){auto tuple=Categorical::decodeTuple(i,{6,6});f.push_back(tuple[0]*tuple[1]%3);}
    int bilinear=w.link(t.source,p,f,false,Morph::Function);auto factor=T::factor(w,t,bilinear,p);assert(factor&&w.arrows.at(*factor).type==Morph::Module);
    auto composition=w.combine(t.arrow,*factor);assert(w.arrows.at(composition).image==f);
    f[0]=1;int bad=w.link(t.source,p,f,false,Morph::Function);assert(!T::factor(w,t,bad,p));
    auto n=w.add(T::freeModule(2,2));auto sym=T::power(w,n,2,T::Symmetric),ext=T::power(w,n,2,T::Exterior);int k=w.add(T::freeModule(2,1));
    auto map=[&](const T::Result& r,auto eval){Map values;for(int i=0;i<w.objects.at(r.source).size();i++){auto tuple=Categorical::decodeTuple(i,{4,4});values.push_back(eval(T::decode(tuple[0],2,2),T::decode(tuple[1],2,2)));}return w.link(r.source,k,values,false,Morph::Function);};
    int nonSymmetric=map(sym,[](auto x,auto y){return x[0]*y[1];});assert(!T::factor(w,sym,nonSymmetric,k));
    int symmetricMap=map(sym,[](auto x,auto y){return (x[0]*y[1]+x[1]*y[0])%2;});assert(T::factor(w,sym,symmetricMap,k));
    int repeat=map(ext,[](auto x,auto y){return x[0]*y[0];});assert(!T::factor(w,ext,repeat,k));
    int alternating=map(ext,[](auto x,auto y){return (x[0]*y[1]+x[1]*y[0])%2;});assert(T::factor(w,ext,alternating,k));
    auto changed=w.arrows.at(t.sourceProjections.front());std::fill(changed.image.begin(),changed.image.end(),0);w.replace(t.sourceProjections.front(),changed);assert(!T::canonicalFinite(w,t)&&!T::factor(w,t,bilinear,p));
    roundtrip(w);
}
static void integer(){
    Workspace w;int m=w.add(T::freeModule(0,2));auto ext=T::power(w,m,2,T::Exterior);assert(!ext.exact&&ext.basis.rank()==1);
    auto raw=T::basis(0,{2,2});auto a=T::pure(raw,{{2,-1},{3,4}}),b=T::pure(ext.basis,{{2,-1},{3,4}});
    assert(a&&*a==Map({6,8,-3,-4})&&b&&*b==Map{11});
    auto y=w.evaluate(ext.projection,*a);assert(y&&*y==*b);
    auto p=w.evaluate(ext.sourceProjections[0],{2,-1,3,4});assert(p&&*p==Map({2,-1}));
    int target=w.add(T::freeModule(0,1));int linear=T::linearFromBasis(w,ext.object,target,{{-2}});assert(w.evaluate(linear,*b)==Map{-22});
    // Integer-coordinate basis rule should not silently overflow.
    assert(!T::pure(raw,{{INT_MAX,0},{2,0}}));
    auto zero=T::power(w,m,3,T::Exterior);assert(zero.basis.supported&&zero.basis.rank()==0&&T::pure(zero.basis,{{1,0},{0,1},{1,1}})==Map{});
    assert(w.evaluate(zero.projection,Map(8,1))==Map{0});
    roundtrip(w);
}
static void boundary(){
    Workspace w;int m=w.add(T::freeModule(2,2));auto degree0=T::power(w,m,0,T::Exterior);assert(degree0.exact&&degree0.basis.words==std::vector<Map>{{}}&&actual(w,degree0,{})==Map{1});
    auto vanishing=T::power(w,m,3,T::Exterior);assert(vanishing.exact&&vanishing.basis.rank()==0&&actual(w,vanishing,{{1,0},{0,1},{1,1}})==Map{});
    auto sym3=T::power(w,m,3,T::Symmetric);assert(sym3.exact&&sym3.basis.rank()==4&&w.objects.at(sym3.tensor).abstract());
    Group nonfree{Kind::Cyclic,2,1};nonfree.structure=Structure::Module;nonfree.scalars=4;int nf=w.add(nonfree),free4=w.add(T::freeModule(4,1));
    auto symbolic=T::product(w,{nf,free4});assert(!symbolic.exact&&!symbolic.basis.supported&&w.objects.at(symbolic.object).abstract()&&w.arrows.at(symbolic.arrow).image.empty());
    auto nonfreeZero=T::power(w,nf,0,T::Tensor);assert(nonfreeZero.exact&&nonfreeZero.basis.modulus==4&&actual(w,nonfreeZero,{})==Map{1});
    roundtrip(w);
}
int main(){finite(2);finite(3);finite(4);universal();integer();boundary();std::puts("Tensor algebra: finite free modules over Z/2, Z/3, Z/4, Z/6; actual tensor maps, symmetric/alternating quotients in characteristic two, checked factors, integer coordinates, degree zero, symbolic fallback, scene roundtrip");}
