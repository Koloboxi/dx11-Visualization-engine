#include "../source/graphics/AnalysisAtlas.h"
#include <cassert>
#include <fstream>
#include <iostream>

int main(){
    using namespace AnalysisAtlas;
    Inputs defaults;
    int cards=0;
    std::ifstream in("Data/Math/Atlas.lean");
    for(std::string line;std::getline(in,line);){
        if(!line.starts_with("--@ A."))continue;
        auto id=line.substr(4,line.find('|')-4);
        std::vector<std::string> fields;
        std::istringstream meta(line.substr(4));
        for(std::string field;std::getline(meta,field,'|');)fields.push_back(field);
        int steps=int(std::count(fields[4].begin(),fields[4].end(),'~'))+1;
        for(int family=0;family<3;family++){
            Inputs p=defaults;p.center=1.5;p.radius=2.5;p.epsilon=.13;p.other=-2;p.family=family;p.stride=3;p.offset=1;
            auto scene=build(id,p);assert(scene);
            assert(int(scene->steps.size())==steps);
            assert(!scene->w.objects.empty());
            for(auto& step:scene->steps){
                assert(!step.arrows.empty()&&step.status(scene->w)==Evidence::Numerical);
                for(auto k:step.arrows)assert(scene->w.arrows.contains(k));
            }
            for(auto& [k,f]:scene->w.arrows){
                assert(scene->w.objects.contains(f.from)&&scene->w.objects.contains(f.to));
                if(f.formula.valid())assert(std::isfinite(f.formula(1.0)));
            }
        }
        ++cards;
    }
    assert(cards==27);
    Inputs p=defaults;p.center=2;p.radius=3;p.other=4;p.family=0;p.stride=3;p.offset=2;
    auto s=build("A.2.5",p);assert(s);
    assert(*s->w.evaluateReal(1,4)==14);
    assert(std::abs(*s->w.evaluateReal(3,4)-*s->w.evaluateReal(2,14))<1e-12);
    auto a=build("A.2.9",p);assert(a);
    for(double n:{0.,1.,4.,32.}){
        double x=*a->w.evaluateReal(1,n),y=*a->w.evaluateReal(2,n);
        assert(std::abs(*a->w.evaluateReal(3,n)-x-y)<1e-9);
        assert(std::abs(*a->w.evaluateReal(4,n)-x*y)<1e-9);
    }
    auto b=build("A.1.2",p);assert(b);
    assert(b->w.objects.at(1).lo==-1&&b->w.objects.at(1).hi==5);
    assert(*b->w.evaluateReal(2,0)==5);
    auto c=build("A.2.7",p);assert(c);
    assert(std::abs(*c->w.evaluateReal(3,100000)-5)<1e-4);
    auto d=build("A.3.4",p);assert(d);
    assert(*d->w.evaluateReal(3,4)==16);
    auto e=build("A.4.4",p);assert(e);
    assert(e->w.objects.at(4).tex=="(2,5]");
    p.radius=0;assert(!build("A.2.1",p));
    std::cout<<"Analysis atlas: 27 cards x 3 input families, exact formula/composition checks, validated input bounds OK\n";
}
