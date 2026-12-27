#pragma once
#include <cmath>

// Durable investigation parameters, independent of plot rendering.
namespace AnalysisLab {
enum Mode { EpsilonDelta, Tail, Tangent, Riemann, Cover };
enum Evidence { Unavailable, Numerical, Counterexample, CheckedCover, FailedCover };
struct State {
    int arrow=0,mode=EpsilonDelta;
    double x=0,limit=0,epsilon=.25,delta=.5,h=.35,left=-1,right=1,coverRadius=.5;
    int tail=8,count=8,rule=1,coverCount=5;
    bool operator==(const State&)const=default;
    bool valid()const {
        auto bounded=[](double z){return std::isfinite(z)&&std::abs(z)<=10000;};
        auto positive=[](double z){return std::isfinite(z)&&z>=.000001&&z<=10000;};
        return arrow>=0&&mode>=EpsilonDelta&&mode<=Cover&&bounded(x)&&bounded(limit)&&positive(epsilon)&&
            positive(delta)&&positive(h)&&bounded(left)&&bounded(right)&&positive(coverRadius)&&
            tail>=0&&tail<=100000&&count>=1&&count<=128&&rule>=0&&rule<=2&&coverCount>=1&&coverCount<=24;
    }
};
}
