#pragma once
#include "Algebra.h"

// Model values, not mouse positions or draw-list geometry.
namespace ElementProbes {
using namespace Algebra;
struct Value {
    Map coordinates;
    std::optional<double> scalar;
    std::vector<double> tuple;
    bool operator==(const Value&) const=default;
};
struct Pin {
    int object=0,slot=0;
    Value value;
    bool operator==(const Pin&) const=default;
};
constexpr int maxPins=6,maxHits=384,maxDepth=12,maxInverseEvaluations=24000;
}
