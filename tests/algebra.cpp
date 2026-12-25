#include "../source/graphics/Algebra.h"
#include <cassert>
#include <set>
using namespace Algebra;

void realFunctions(){
    using namespace RealMath;
    Formula a("sin(pi/2)+2x^2-3x+1"),b("if(x<0,sqrt(-x),ln(1+x))");
    assert(a.valid()&&a(2)==4&&b.valid()&&b(-4)==2&&b(0)==0);
    assert(Formula("-x^2+2^3^2")(3)==503);
    assert(std::abs(Formula("sin^2(x)+cos^2(x)")(1.123)-1)<1e-10);
    assert(Formula("log(16,2)")(0)==4);
    assert(Formula("2(x+1) + |x|")(-3)==-1);
    assert(Formula("\\frac{1}{1+x^2}")(1)==.5);
    assert(!Formula("x+").valid()&&!Formula("foo(x)").valid()&&!Formula("x,").valid());
    assert(!std::isfinite(Formula("1/x")(0))&&!std::isfinite(Formula("sqrt(x)")(-1)));
    assert(!Formula(std::string(200,'-')+"x").valid());
    auto roots=[](std::string rule,double y){
        Formula f(rule);assert(f.valid());
        return Samples(f,-3,3).inverse(f,y);
    };
    auto r=roots("x^2",1);assert(r.size()==2&&std::abs(r.front().lo+1)<1e-8&&std::abs(r.back().lo-1)<1e-8);
    assert(roots("x^2",-1).empty());
    assert(roots("1/(x-0.1234)",0).empty());
    assert(roots("sin(3x)",0).size()==5);
    r=roots("(x-0.1234)^2",0);assert(r.size()==1&&std::abs(r[0].lo-.1234)<1e-7);
    r=roots("max(0,abs(x)-1)",0);
    assert(r.size()==1&&std::abs(r.front().lo+1)<1e-8&&std::abs(r.front().hi-1)<1e-8);
    r=roots("floor(x)",0);assert(r.size()==1&&!r[0].openLeft&&r[0].openRight);
    r=roots("4",4);assert(r.size()==1&&r.front().lo==-3&&r.front().hi==3);
    Workspace w;Group line{Kind::Abstract,1,1};line.rank=1;line.base="R";
    int i=w.add(line);int f=w.byRule(i,i,Morph::Function,{}),g=w.byRule(i,i,Morph::Function,{});
    w.arrows.at(f).formula=Formula("x^2");w.arrows.at(g).formula=Formula("sqrt(x)");
    assert(!w.evaluateReal(g,-4)&&w.evaluateReal(w.combine(f,g),-4)==4);
}
int main() {
    realFunctions();
    Group c6{Kind::Cyclic,6,1}, c3{Kind::Cyclic,3,1}, v{Kind::Product,2,2}, s{Kind::Dihedral,3,2};
    for (auto g : {c6,c3,v,s,Group{Kind::Product,6,6},Group{Kind::Dihedral,12,2}}) {
        for (int i=0;i<g.size();++i) {
            assert(g.mul(i,0)==i && g.mul(0,i)==i);
            assert(g.size()%g.order(i)==0);
            for (int j=0;j<g.size();++j)
                for (int k=0;k<g.size();++k)
                    assert(g.mul(i,g.mul(j,k))==g.mul(g.mul(i,j),k));
        }
    }
    for(auto g:{permutations(3,false),permutations(4,false),permutations(4,true),quaternion()}){
        auto gen=generators(g);
        Map all(g.size());std::iota(all.begin(),all.end(),0);
        assert(extend(g,g,gen,gen)==all);
        for(int i:all)for(int j:all)for(int k:all)
            assert(g.mul(g.mul(i,j),k)==g.mul(i,g.mul(j,k)));
        Workspace u;int a=u.add(g);
        for(auto& sub:subgroups(g)){
            int id=u.subobject(a,sub);
            assert(image(u.arrows.at(id))==sub);
            u.cokernel(id);
        }
    }
    assert(permutations(4,true).size()==12&&permutations(4,false).size()==24);
    assert((smith({{2,0},{0,3}})==Map{1,6}));
    assert((smith({{4,6,8},{2,3,4}})==Map{1}));
    assert((smith({{0,0}})==Map{}));
    assert((smith({{2,4,0},{2,6,0},{0,0,9}})==Map{1,2,18}));
    assert(word("abBA",2)->empty()&&!word("z",3));
    WordSubgroup generated;
    generated.add(*word("aa",2));generated.add(*word("abA",2));
    assert(generated.contains({})&&generated.contains(*word("aabBAA",2)));
    assert(generated.contains(*word("abbbA",2))&&generated.contains(*word("ABa",2)));
    assert(!generated.contains({1})&&!generated.contains({2}));
    generated.add({1});
    assert(generated.contains({2})&&generated.contains(*word("baBA",2)));
    {
        Workspace u;
        Group z{Kind::Abstract,1,1};z.base="Z";z.rank=1;
        int a=u.add(z);z.rank=2;int b=u.add(z);
        int f=u.byRule(a,b,Morph::Group,{{-2,3}});
        int g=u.byRule(b,a,Morph::Group,{{2},{1}});
        assert((u.evaluate(f,{3})==Map{-6,9}));
        assert((u.evaluate(u.combine(f,g),{3})==Map{-3}));
        Group evens=u.objects.at(a);evens.integerStep=2;
        int even=u.add(evens);
        int twice=u.byRule(a,even,Morph::Group,{{2}});
        int include=u.byRule(even,a,Morph::Group,{{2}});
        assert(!u.evaluate(include,{3}));
        assert((u.evaluate(u.combine(twice,include),{-3})==Map{-6}));
        auto c=u.add(c3);
        auto h=u.byRule(c,a,Morph::Function,{{1},{3},{7}});
        int k=u.byRule(a,c,Morph::Group,{{1}});
        assert((u.arrows.at(u.combine(h,k)).image==Map{1,0,1}));
        Group free{Kind::Abstract,1,1};free.freeWord=true;free.rank=2;
        int r=u.add(free),t=u.add(s);
        int j=u.byRule(r,t,Morph::Group,{{1},{3}});
        assert((u.evaluate(j,*word("abBA",2))==Map{0}));
    }
    assert(s.mul(1,3)!=s.mul(3,1));
    assert(hom(c6,c3).size()==3 && hom(v,v).size()==16 && hom(s,s).size()==10);
    int aut=0;
    for (auto f:hom(v,v)) if (std::set<int>(f.begin(),f.end()).size()==4) ++aut;
    assert(aut==6);
    assert(!preserves(c3,c3,{0,1,1}));
    assert(subgroups(c6).size()==4 && subgroups(s).size()==6 && subgroups(v).size()==5);
    for(auto g:{s,v,c6,Group{Kind::Product,6,6},Group{Kind::Dihedral,12,2}}){
        Workspace test;
        int base=test.add(g);
        for(auto& h:subgroups(g)){
            auto& inc=test.arrows.at(test.subobject(base,h));
            assert(image(inc)==h && kernel(inc).size()==1);
        }
    }
    Group r=c6,t=c3;
    r.structure=t.structure=Structure::Ring;
    assert(validMap(r,t,{0,1,2,0,1,2},Morph::Ring));
    assert(!validMap(r,t,{0,0,0,0,0,0},Morph::Ring));
    assert(validMap(r,t,{1,0,0,2,1,1},Morph::Function));
    assert(!validMap(r,t,{1,0,0,2,1,1},Morph::Group));
    r.structure=t.structure=Structure::Module;
    r.scalars=t.scalars=6;r.action=t.action=1;
    assert(validMap(r,t,{0,1,2,0,1,2},Morph::Module));
    t.action=2;
    assert(!validMap(r,t,{0,1,2,0,1,2},Morph::Module));
    Workspace w;
    int x=w.add(c6),y=w.add(c3);
    int f=w.link(x,y,{0,1,2,0,1,2}), g=w.link(y,x,{0,2,4});
    int h=w.combine(f,g);
    assert((w.arrows.at(h).image==Map{0,2,4,0,2,4}));
    Workspace exact=w;
    auto chain=exact.shortExact(f);
    for(int k=1;k<4;++k) assert(exact.junction(chain[k-1],chain[k]).exact());
    assert((exact.section(f)==Map{0,4,2}));
    int four=exact.add({Kind::Cyclic,4,1}),two=exact.add({Kind::Cyclic,2,1});
    int red=exact.link(four,two,{0,1,0,1});
    assert(exact.section(red).empty());
    int zero=exact.link(two,four,{0,0});
    auto projection=exact.homology(zero,red);
    assert(exact.objects.at(exact.arrows.at(projection).to).size()==2);
    assert(!w.junction(f,g).complex());
    int z2=exact.add({Kind::Cyclic,2,1}), d=exact.add(s);
    int reflection=exact.link(z2,d,{0,3});
    assert(normalClosure(s,image(exact.arrows.at(reflection))).size()==6);
    int cok=exact.cokernel(reflection);
    assert(exact.objects.at(exact.arrows.at(cok).to).size()==1);
    for(auto a:{v,c6,s,c3}) for(auto b:{v,c6,s,c3}) for(auto m:hom(a,b)) {
        Workspace sample;
        int u=sample.add(a), t=sample.add(b);
        int k=sample.link(u,t,m);
        int inc=sample.inclusion(k,true);
        assert(sample.junction(inc,k).exact());
        int out=sample.cokernel(k);
        assert(sample.junction(k,out).complex());
        assert(sample.junction(k,out).exact()==(image(sample.arrows.at(k))==normalClosure(b,image(sample.arrows.at(k)))));
    }
    w.remove(y,0);
    assert(w.arrows.empty());
    int z=w.add({Kind::Abstract,2,1});
    int a=w.link(z,z,{}), b=w.link(z,z,{}), e=w.link(z,z,{},true);
    assert(w.arrows.at(w.combine(a,e))==w.arrows.at(a));
    assert(!(w.arrows.at(w.combine(a,b))==w.arrows.at(w.combine(b,a))));
}
