#pragma once
#include "../imgui/imgui.h"
#include "UiTheme.h"
#include <cmath>

namespace GuiIcons {

inline void SolidCube(ImDrawList* dl, ImVec2 c, float r) {
    float rx = r * 0.87f, ry = r * 0.5f;
    ImVec2 T={c.x,c.y-r}, TR={c.x+rx,c.y-ry}, BR={c.x+rx,c.y+ry};
    ImVec2 B={c.x,c.y+r}, BL={c.x-rx,c.y+ry}, TL={c.x-rx,c.y-ry}, M=c;
    dl->AddQuadFilled(T,TR,M,TL, IM_COL32(195,215,248,230));
    dl->AddQuadFilled(TR,BR,B,M, IM_COL32(105,135,200,230));
    dl->AddQuadFilled(TL,M,B,BL, IM_COL32(145,170,220,230));
    ImU32 e=IM_COL32(215,230,255,180); float t=.8f;
    dl->AddLine(T,TR,e,t); dl->AddLine(T,TL,e,t);
    dl->AddLine(TR,BR,e,t); dl->AddLine(TL,BL,e,t);
    dl->AddLine(BR,B,e,t); dl->AddLine(BL,B,e,t);
    dl->AddLine(T,M,e,t); dl->AddLine(TR,M,e,t);
    dl->AddLine(TL,M,e,t); dl->AddLine(M,B,e,t);
}

inline void WireframeCube(ImDrawList* dl, ImVec2 c, float r) {
    float rx = r * 0.87f, ry = r * 0.5f;
    ImVec2 T={c.x,c.y-r}, TR={c.x+rx,c.y-ry}, BR={c.x+rx,c.y+ry};
    ImVec2 B={c.x,c.y+r}, BL={c.x-rx,c.y+ry}, TL={c.x-rx,c.y-ry}, M=c;
    ImU32 v=UiTheme::u32(UiTheme::current().text), h=UiTheme::u32(UiTheme::current().border);
    dl->AddLine(T,TR,v); dl->AddLine(T,TL,v);
    dl->AddLine(TR,BR,v); dl->AddLine(TL,BL,v);
    dl->AddLine(BR,B,v); dl->AddLine(BL,B,v);
    dl->AddLine(T,M,v); dl->AddLine(TR,M,v);
    dl->AddLine(TL,M,v); dl->AddLine(M,B,v);
    dl->AddLine(BR,BL,h,.8f);
}

inline void GridIcon(ImDrawList* dl, ImVec2 c, float r) {
    ImU32 g = UiTheme::u32(UiTheme::current().muted);
    float s = r * .67f;
    for (int i = -1; i <= 1; ++i) {
        dl->AddLine({c.x+i*s,c.y-r},{c.x+i*s,c.y+r},g,.8f);
        dl->AddLine({c.x-r,c.y+i*s},{c.x+r,c.y+i*s},g,.8f);
    }
}

inline void AxesIcon(ImDrawList* dl, ImVec2 c, float r) {
    float len = r * .88f;
    dl->AddLine(c,{c.x+len,c.y},           IM_COL32(225,80,80,225),  1.2f);
    dl->AddLine(c,{c.x,c.y-len},           IM_COL32(80,215,80,225),  1.2f);
    dl->AddLine(c,{c.x-len*.55f,c.y+len*.55f}, IM_COL32(80,130,235,225),1.2f);
    dl->AddTriangleFilled({c.x+len,c.y},   {c.x+len-3,c.y-2},{c.x+len-3,c.y+2}, IM_COL32(225,80,80,225));
    dl->AddTriangleFilled({c.x,c.y-len},   {c.x-2,c.y-len+3},{c.x+2,c.y-len+3}, IM_COL32(80,215,80,225));
}

inline void OutlineIcon(ImDrawList* dl, ImVec2 c, float r) {
    float rx = r * .87f, ry = r * .5f;
    ImVec2 T={c.x,c.y-r}, TR={c.x+rx,c.y-ry}, BR={c.x+rx,c.y+ry};
    ImVec2 B={c.x,c.y+r}, BL={c.x-rx,c.y+ry}, TL={c.x-rx,c.y-ry}, M=c;
    dl->AddQuadFilled(T,TR,M,TL, IM_COL32(120,150,200,70));
    dl->AddQuadFilled(TR,BR,B,M, IM_COL32(65,95,165,70));
    dl->AddQuadFilled(TL,M,B,BL, IM_COL32(90,120,185,70));
    ImU32 e = IM_COL32(255,225,90,225);
    dl->AddLine(T,TR,e); dl->AddLine(T,TL,e);
    dl->AddLine(TR,BR,e); dl->AddLine(TL,BL,e);
    dl->AddLine(BR,B,e); dl->AddLine(BL,B,e);
    dl->AddLine(T,M,e); dl->AddLine(TR,M,e);
    dl->AddLine(TL,M,e); dl->AddLine(M,B,e);
    dl->AddLine(BR,BL,e,.8f);
}

inline void SmoothSphereIcon(ImDrawList* dl, ImVec2 c, float r) {
    dl->AddCircleFilled(c, r, IM_COL32(82,108,190,218));
    dl->AddCircleFilled({c.x+r*.28f,c.y-r*.28f}, r*.38f, IM_COL32(205,222,255,145));
    dl->AddCircle(c, r, IM_COL32(180,200,238,155), 0, .8f);
}

inline void LightbulbIcon(ImDrawList* dl, ImVec2 c, float r) {
    float br = r * .60f;
    ImVec2 bc = {c.x, c.y - r*.18f};
    dl->AddCircleFilled(bc, br, IM_COL32(252,232,100,232));
    dl->AddCircle(bc, br, IM_COL32(232,202,68,185), 0, .8f);
    float bTop = bc.y+br, bwt = br*.45f, bwb = br*.52f, bh = r*.30f;
    dl->AddQuadFilled({c.x-bwt,bTop},{c.x+bwt,bTop},{c.x+bwb,bTop+bh},{c.x-bwb,bTop+bh}, IM_COL32(202,182,72,215));
    ImU32 lc = IM_COL32(202,182,72,185);
    dl->AddLine({c.x-bwb,bTop+bh},{c.x+bwb,bTop+bh},lc,.8f);
    float ry2 = bTop+bh+r*.13f;
    if (ry2 < c.y+r) dl->AddLine({c.x-bwb*.7f,ry2},{c.x+bwb*.7f,ry2},lc,.8f);
}

// Cube sliced by a cutting plane: a faint cube with a bright quad slicing
// through it diagonally. Used for the section / clip-plane toggle.
inline void SectionIcon(ImDrawList* dl, ImVec2 c, float r) {
    float rx = r * .87f, ry = r * .5f;
    ImVec2 T={c.x,c.y-r}, TR={c.x+rx,c.y-ry}, BR={c.x+rx,c.y+ry};
    ImVec2 B={c.x,c.y+r}, BL={c.x-rx,c.y+ry}, TL={c.x-rx,c.y-ry};
    ImU32 e = IM_COL32(150,165,205,140);
    dl->AddLine(T,TR,e,.8f); dl->AddLine(T,TL,e,.8f);
    dl->AddLine(TR,BR,e,.8f); dl->AddLine(TL,BL,e,.8f);
    dl->AddLine(BR,B,e,.8f); dl->AddLine(BL,B,e,.8f);
    // Cutting plane: a tilted quad crossing the cube.
    ImVec2 P0={c.x-r,c.y-ry*.55f}, P1={c.x+r,c.y-ry*1.15f};
    ImVec2 P2={c.x+r,c.y+ry*.55f}, P3={c.x-r,c.y+ry*1.15f};
    dl->AddQuadFilled(P0,P1,P2,P3, IM_COL32(255,205,90,150));
    dl->AddQuad(P0,P1,P2,P3, IM_COL32(255,225,120,225), 1.0f);
}

// Eye glyph used in the primitive tree to toggle visibility. When `open` is
// false a diagonal slash is drawn across it (hidden state).
inline void EyeIcon(ImDrawList* dl, ImVec2 c, float r, bool open, ImU32 col) {
    float w = r, h = r * 0.7f;
    ImVec2 L = {c.x - w, c.y}, R = {c.x + w, c.y};
    // Upper and lower lids: quadratic beziers bulging out from the corners.
    dl->AddBezierQuadratic(L, {c.x, c.y - h}, R, col, 1.0f, 12);
    dl->AddBezierQuadratic(L, {c.x, c.y + h}, R, col, 1.0f, 12);
    if (open) {
        dl->AddCircleFilled(c, r * 0.34f, col);
    } else {
        dl->AddLine({c.x - w, c.y - h}, {c.x + w, c.y + h}, col, 1.3f);
    }
}

// Double-sided / no-cull toggle: a face seen edge-on (vertical slab) with
// arrows pointing out both sides, meaning front and back faces are both drawn.
inline void NoCullIcon(ImDrawList* dl, ImVec2 c, float r) {
    ImU32 face = IM_COL32(200,218,250,225);
    float h = r * .82f, w = r * .22f;
    // The slab (face viewed edge-on).
    dl->AddQuadFilled({c.x-w,c.y-h},{c.x+w,c.y-h},{c.x+w,c.y+h},{c.x-w,c.y+h}, face);
    ImU32 a = IM_COL32(245,210,95,235);
    float t = 1.2f, ax = r * .92f, ah = r * .26f;
    // Right arrow.
    dl->AddLine({c.x+w,c.y},{c.x+ax,c.y}, a, t);
    dl->AddLine({c.x+ax,c.y},{c.x+ax-ah,c.y-ah}, a, t);
    dl->AddLine({c.x+ax,c.y},{c.x+ax-ah,c.y+ah}, a, t);
    // Left arrow.
    dl->AddLine({c.x-w,c.y},{c.x-ax,c.y}, a, t);
    dl->AddLine({c.x-ax,c.y},{c.x-ax+ah,c.y-ah}, a, t);
    dl->AddLine({c.x-ax,c.y},{c.x-ax+ah,c.y+ah}, a, t);
}

// Three stacked horizontal bars of increasing weight — the line-thickness control.
inline void LineWeightIcon(ImDrawList* dl, ImVec2 c, float r) {
    ImU32 col = UiTheme::u32(UiTheme::current().text);
    float w = r * .92f;
    dl->AddLine({c.x-w,c.y-r*.55f},{c.x+w,c.y-r*.55f}, col, 1.0f);
    dl->AddLine({c.x-w,c.y},       {c.x+w,c.y},        col, 2.2f);
    dl->AddLine({c.x-w,c.y+r*.62f},{c.x+w,c.y+r*.62f}, col, 4.0f);
}

// A small isometric cube with a green "up" arrow — the standard-projection params.
inline void ProjectionIcon(ImDrawList* dl, ImVec2 c, float r) {
    float rx = r * .80f, ry = r * .46f;
    ImVec2 T={c.x,c.y-r*.55f}, TR={c.x+rx,c.y-ry+r*.1f}, BR={c.x+rx,c.y+ry*.65f};
    ImVec2 B={c.x,c.y+r*.78f}, BL={c.x-rx,c.y+ry*.65f}, TL={c.x-rx,c.y-ry+r*.1f}, M={c.x,c.y+r*.12f};
    ImU32 e=IM_COL32(200,214,246,215); float t=.9f;
    dl->AddLine(T,TR,e,t); dl->AddLine(T,TL,e,t);
    dl->AddLine(TR,BR,e,t); dl->AddLine(TL,BL,e,t);
    dl->AddLine(BR,B,e,t); dl->AddLine(BL,B,e,t);
    dl->AddLine(T,M,e,t); dl->AddLine(M,BR,e,t); dl->AddLine(M,BL,e,t);
    ImU32 g=IM_COL32(95,225,110,235);
    dl->AddLine({c.x+r*.62f,c.y+r*.55f},{c.x+r*.62f,c.y-r*.7f}, g, 1.3f);
    dl->AddTriangleFilled({c.x+r*.62f,c.y-r*.86f},{c.x+r*.45f,c.y-r*.56f},{c.x+r*.79f,c.y-r*.56f}, g);
}

// Sun glyph — the light / dark UI theme toggle.
inline void ThemeIcon(ImDrawList* dl, ImVec2 c, float r) {
    ImU32 col = UiTheme::light()?IM_COL32(145,100,14,235):IM_COL32(250,214,96,235);
    dl->AddCircleFilled(c, r*.5f, col);
    for (int i = 0; i < 8; ++i) {
        float a = i * 3.14159265f / 4.f;
        ImVec2 d = { cosf(a), sinf(a) };
        dl->AddLine({c.x+d.x*r*.68f, c.y+d.y*r*.68f}, {c.x+d.x*r, c.y+d.y*r}, col, 1.1f);
    }
}

template<typename DrawFn>
inline bool ToggleIconButton(const char* id, bool* toggled, float sz, DrawFn drawFn) {
    ImVec2 p = ImGui::GetCursorScreenPos();
    bool clicked = ImGui::InvisibleButton(id, {sz, sz});
    if (clicked) *toggled = !*toggled;
    bool hov = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const auto theme=UiTheme::current();
    ImU32 bg=UiTheme::u32(*toggled?(hov?theme.tintHover:theme.tint):(hov?theme.hover:ImVec4(0,0,0,0)));
    dl->AddRectFilled(p,{p.x+sz,p.y+sz},bg,6.f);
    if(*toggled)dl->AddRectFilled({p.x+sz*.32f,p.y+sz-3.f},{p.x+sz*.68f,p.y+sz-1.f},UiTheme::u32(theme.accent),1.f);
    float pad = sz * .18f;
    drawFn(dl, {p.x+sz*.5f, p.y+sz*.5f}, sz*.5f - pad);
    return clicked;
}

}
