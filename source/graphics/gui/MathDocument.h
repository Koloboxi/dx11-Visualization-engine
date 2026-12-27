#pragma once
#include "../MathDocumentModel.h"
#include "MathViewState.h"

// Editor forms and gestures belong to the controller, not history snapshots.
struct MathEditorState {
    using Map=Algebra::Map;
    using Str=std::string;
    int principal=2;
    int scalarChoice=0, rank=2,degree=3,prime=2;
    bool countable=false;
    std::vector<Map> columns;
    std::vector<Str> rules;
    Str inputWord;
    Str realInput="sin(x)";
    std::vector<Str> coordinateInput;
    int numericalRank=1;
    float intervalBounds[2]={-1,1};
    int intervalCount=1,abstractForm=0;
    Map argument;
    int lastEditor=-1;
    int firstPick=0;
    int mapKind=0,baseKind=0,action=0,modulus=6,subIndex=0,subBase=0;
    Map values;
    std::vector<Map> options;
    std::set<int> subsetChoice;
    int family=0,n=6,m=2;
    std::pair<int,int> cachedPair{};
    std::vector<Map> maps;
    int nodeMenu=0,edgeMenu=0,testedProjection=0;
    double start=0;
    Str tableMessage;
};

// Compatibility facade for the existing pane controller. A document has
// one model, one shared editor and multiple independent pane states.
struct MathDocument : MathDocumentModel, MathEditorState, MathViewState {
    using Point=ImVec2;
    using Color=ImU32;
    using Str=MathDocumentModel::Str;
    using Map=MathDocumentModel::Map;
};
