#pragma once
#include "StudyAtlas.h"
#include "ElementProbes.h"
#include "MapPlot.h"
#include "RibbonDiagram.h"

// Pane-local presentation state; no mathematical graph ownership.
struct MathViewState {
    using Point=ImVec2;
    using Str=std::string;
    using Map=Algebra::Map;
    enum Mode { Cayley, Table, Ribbons, Diagram, Proof, Animation };
    struct View {
        int mode;
        float zoom = 1;
        Point pan{};
        int dragging = 0,pressedNode=0;
        Point pressPosition{};
        bool boxing=false;
        int source=0;
        float length=160;
        std::set<int> previousNodes,previousEdges;
        struct Scroll {float offset=0,goal=0;};
        std::map<std::pair<int,int>,Scroll> scroll;
        Point anchor{},offset{};
        bool decorated = true, product=false, whole=false;
        StudyAtlas::Reading reading=StudyAtlas::Proof;
        int binding=0, generator=0,editing=0;
        bool editPending=false,configurePresentation=false;
        std::optional<Algebra::Arrow> pending;
        Point wire{};
        Str error;
        double errorUntil=0;
        bool expandInclusions=true;
        float domainCenter=0;
        Point insertion{};
        float domainRadius=3.14159265f;
        float yaw=.58f, tilt=.42f;
        std::map<int,std::map<int,Map>> prefixes; // actual block identity, no four-block cap
        std::map<std::pair<int,int>,std::pair<int,int>> railFrames;
        bool rowHover=false;
        // Positions in normalized canvas coordinates, local to this pane.
        std::map<int,Point> ribbonPositions,focusPositions;
        std::set<int> focusObjects;
        int ribbonDrag=0;
        Point ribbonOffset{};
        bool ribbonClaimed=false;
        std::map<int,Point> detailOffsets;
        Point detailShift(auto& c,int slot,float x,float y,float width){
            Point& delta=detailOffsets[slot];
            if(ribbonDrag==slot&&ImGui::IsMouseDragging(0,2.f))
                delta={c.mouse.x-ribbonOffset.x,c.mouse.y-ribbonOffset.y};
            if(c.hit(x+delta.x,y+delta.y,width*.5f,12)){
                ribbonClaimed=true;ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
                if(ImGui::IsMouseClicked(0)&&!ElementProbes::pinGesture()){
                    ribbonDrag=slot;ribbonOffset={c.mouse.x-delta.x,c.mouse.y-delta.y};
                }
            }
            return delta;
        }
        void syncPositions(const Algebra::Workspace& w){
            ribbonPositions.clear();focusPositions.clear();detailOffsets.clear();ribbonDrag=0;
            for(auto& [i,g]:w.objects)ribbonPositions[i]={g.x,g.y};
        }
        void zoomAt(Point cursor,float wheel){
            float next=std::clamp(zoom*std::pow(1.13f,wheel),.25f,5.f);
            float scale=next/zoom;
            auto panTo=[&](float a,float b,float p,float m){
                float x=m-(a+b)*.5f;
                return x+(p-x)*scale;
            };
            pan={panTo(canvasMin.x,canvasMax.x,pan.x,cursor.x),panTo(canvasMin.y,canvasMax.y,pan.y,cursor.y)};
            zoom=next;
        }
        float rangeRadius=0,rangeCenter=0,epsilon=.24f;
        RibbonVisual::Probe probe;
        int plotMode=MapPlot::Bands;
        bool stackedProducts=true;
        std::map<int,MapPlot::Options> plotOptions;
        int plottedArrows=0;
        int plottedPoints=0;
        int realAxesDrawn=0;
        int plotDrag=0,plotRotate=0;
        bool plotCaptured=false;
        std::map<int,std::array<float,4>> plotRects;
        Point canvasMin{},canvasMax{}; // actual canvas geometry, not persisted
    };
    int layout=1;
    float ratio=.5f;
    bool computed=true;
    View views[4]={{Diagram},{Ribbons},{Cayley},{Table}};
};
