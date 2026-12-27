#pragma once
// Updated by the tab strip on the same thread that receives WM_NCHITTEST.
// The system owns caption dragging, snapping and double-click maximize.
namespace WindowChrome {
inline float dragLeft=0,dragRight=0,height=0;
inline bool maximized=false;
enum Command {None,Minimize,ToggleSize,Close};
}
