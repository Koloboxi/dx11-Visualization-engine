#pragma once
#include "../imgui/imgui.h"
#include "../scene/scene.h"
#include "../../scripting/LuaUpdaterEditor.h"
#include "../../SEM/SemSession.h"
#include "SEMWindow.h"
#include "PrimitivesWindow.h"
#include <filesystem>
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <shellapi.h>

namespace MainMenuWindow {

// A unique source stem and the session folders saved under it, and whether each
// still holds a session (Windows' temp cleanup empties the old ones under %TEMP%).
struct StemGroup { std::string stem; std::vector<std::string> dirs; std::vector<char> usable; };

inline bool AllDigits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    return true;
}

inline std::string BaseName(const std::string& p) {
    auto s = p.find_last_of("\\/");
    return s != std::string::npos ? p.substr(s + 1) : p;
}

// Group every "<stem>_<N>" session folder under the session roots by its source stem.
inline std::vector<StemGroup> EnumerateSessions() {
    namespace fs = std::filesystem;
    std::vector<StemGroup> groups;

    std::map<std::string, std::vector<std::pair<int, std::string>>> byStem;
    for (const std::string& root : SemSessionNS::SemSession::SessionRoots()) {
        std::error_code ec;
        for (const auto& e : fs::directory_iterator(root, ec)) {
            if (ec) break;
            if (!e.is_directory()) continue;
            const std::string name = e.path().filename().string();
            auto us = name.find_last_of('_');
            if (us == std::string::npos || us == 0) continue;
            const std::string stem = name.substr(0, us);
            const std::string num  = name.substr(us + 1);
            if (!AllDigits(num)) continue;
            byStem[stem].emplace_back(std::stoi(num), e.path().string());
        }
    }
    for (auto& kv : byStem) {
        std::sort(kv.second.begin(), kv.second.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        StemGroup g;
        g.stem = kv.first;
        for (auto& p : kv.second) {
            g.dirs.push_back(p.second);
            g.usable.push_back(SemSessionNS::SemSession::SessionFolderUsable(p.second) ? 1 : 0);
        }
        groups.push_back(std::move(g));
    }
    return groups;
}

// Legacy fallback: recover the source CSV3D by name from the exe-relative Data
// tree. New sessions keep their own copy of the source in the session folder (see
// OpenSemSession), so this is only used for sessions saved before that. Empty if
// not found.
inline std::string ResolveSourcePath(const std::string& stem) {
    namespace fs = std::filesystem;
    const std::string dataDir = PrimitivesWindow::GetExeDir() + "\\Data";
    const std::string target  = stem + ".csv3d";
    std::error_code ec;
    for (const auto& e : fs::recursive_directory_iterator(dataDir, ec)) {
        if (ec) break;
        if (e.is_regular_file() && e.path().filename().string() == target)
            return e.path().string();
    }
    return {};
}

// Send a folder to the Recycle Bin (FOF_ALLOWUNDO). Narrow paths match the rest
// of the SEM path handling. pFrom must be double-null terminated.
inline void RecycleToBin(const std::string& path) {
    if (SemSessionNS::OwnerOf(path)) return;
    std::string buf = path;
    buf.push_back('\0');
    buf.push_back('\0');
    SHFILEOPSTRUCTA op{};
    op.wFunc  = FO_DELETE;
    op.pFrom  = buf.c_str();
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationA(&op);
}

// Tree-style multi-select click: shift = range from last, ctrl = toggle, plain =
// replace. Updates sel / last in place.
inline void SelectClick(std::set<int>& sel, int& last, int i) {
    const bool ctrl  = ImGui::GetIO().KeyCtrl;
    const bool shift = ImGui::GetIO().KeyShift;
    if (shift && last >= 0) {
        sel.clear();
        int lo = std::min(i, last), hi = std::max(i, last);
        for (int j = lo; j <= hi; ++j) sel.insert(j);
    } else if (ctrl) {
        if (sel.count(i)) sel.erase(i); else sel.insert(i);
        last = i;
    } else {
        sel.clear(); sel.insert(i); last = i;
    }
}

inline Launch Draw(const std::vector<Scenario>& catalog, bool& light, float topInset) {
    Launch launch;
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos ({ vp->WorkPos.x, vp->WorkPos.y + topInset });
    ImGui::SetNextWindowSize({ vp->WorkSize.x, vp->WorkSize.y - topInset });
    ImGui::SetNextWindowViewport(vp->ID);

    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar        | ImGuiWindowFlags_NoResize   |
        ImGuiWindowFlags_NoMove            | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
        ImGuiWindowFlags_NoSavedSettings   | ImGuiWindowFlags_NoDocking;

    const ImU32 bg = light ? IM_COL32(232, 234, 238, 255)
                                      : IM_COL32(28, 30, 34, 255);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,   0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::Begin("##mainmenu", nullptr, flags);
    ImGui::PopStyleVar(2);

    static const Scenario* browser = nullptr;
    if (ImGui::IsWindowAppearing()) browser = nullptr;
    static int selStem = -1;                 // source whose sessions are shown
    static std::vector<StemGroup> groups;
    static std::set<int> stemSel, sessSel;   // multi-select highlight per list
    static int stemLast = -1, sessLast = -1; // shift-anchor per list
    static int focusedList = -1;             // 0 = stems, 1 = sessions (for Delete)
    auto refresh = [&](const std::string& keepStem) {
        groups = EnumerateSessions();
        stemSel.clear(); sessSel.clear();
        stemLast = sessLast = -1;
        selStem = -1;
        if (!keepStem.empty())
            for (int i = 0; i < (int)groups.size(); ++i)
                if (groups[i].stem == keepStem) { selStem = i; break; }
    };

    const float btnSz = 170.f;
    const float listW = 260.f;
    const float listH = 360.f;
    const float gap   = 28.f;

    // Center a horizontal row of columns (given widths) in the window; returns
    // each column's top-left, all sharing the vertical band of height rowH.
    auto layoutRow = [&](const std::vector<float>& widths, float rowH) {
        float total = 0.f;
        for (float w : widths) total += w;
        if (!widths.empty()) total += gap * (widths.size() - 1);
        const ImVec2 win = ImGui::GetWindowSize();
        float x = (win.x - total) * 0.5f;
        const float yTop = (win.y - rowH) * 0.5f;
        std::vector<ImVec2> pos;
        for (float w : widths) { pos.push_back({x, yTop}); x += w + gap; }
        return pos;
    };
    auto squareBtn = [&](const char* id, ImVec2 topLeft, float rowH) {
        ImGui::SetCursorPos({topLeft.x, topLeft.y + (rowH - btnSz) * 0.5f});
        return ImGui::Button(id, {btnSz, btnSz});
    };

    if (!browser) {
        float width = std::min(640.f, ImGui::GetContentRegionAvail().x);
        float left = (ImGui::GetWindowWidth() - width) / 2;
        ImGui::SetCursorPos({left, std::max(16.f, (ImGui::GetWindowHeight() - 440.f) * .4f)});
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("VIZ    /    NEW WORKSPACE");
        ImGui::SameLine(left+width-115);
        bool dark=!light;
        if(ImGui::Checkbox("Dark theme",&dark))light=!dark;
        ImGui::Spacing();
        for (const auto& mode : catalog) {
            ImGui::SetCursorPosX(left);
            auto pos = ImGui::GetCursorScreenPos();
            if (ImGui::Button((std::string("##") + mode.title).c_str(), {width, 50})) {
                if (mode.sem) { browser = &mode; refresh(""); }
                else launch.mode = &mode;
            }
            auto dl = ImGui::GetWindowDrawList();
            dl->AddRectFilled(pos, {pos.x+4,pos.y+50}, IM_COL32(48,142,220,255));
            dl->AddText({pos.x+16,pos.y+8}, ImGui::GetColorU32(ImGuiCol_Text), mode.title);
            dl->AddText({pos.x+16,pos.y+27}, ImGui::GetColorU32(ImGuiCol_Text), mode.description);
        }
    } else {
        if (ImGui::Button("< All workspaces")) browser = nullptr;
        ImGui::SameLine();
        if (ImGui::Button("Empty SEM workspace")) launch.mode = browser;
        const bool showSessions = (selStem >= 0 && selStem < (int)groups.size());
        std::vector<float> widths = { btnSz, listW };
        if (showSessions) widths.push_back(listW);
        auto pos = layoutRow(widths, listH);

        // "Import CSV3D..." — same behaviour as the SEM window button; the SEM
        // window (shown once the workspace tab opens) drives any existing-session
        // choice modal.
        if (squareBtn("Import\nCSV3D...", pos[0], listH)) {
            std::string p = SEMWindow::BrowseCsv3dFile();
            if (!p.empty()) {
                launch = {browser, p};
            }
        }

        // Saved sources (unique CSV3D stems). Click selects; double-click opens
        // the session list; Delete recycles every session of the selected sources.
        ImGui::SetCursorPos(pos[1]);
        ImGui::BeginChild("##stems", {listW, listH}, true);
        if (ImGui::IsWindowFocused()) focusedList = 0;
        ImGui::TextDisabled("Saved sources");
        ImGui::Separator();
        for (int i = 0; i < (int)groups.size(); ++i) {
            if (ImGui::Selectable(groups[i].stem.c_str(), stemSel.count(i) > 0,
                                  ImGuiSelectableFlags_AllowDoubleClick)) {
                if (ImGui::IsMouseDoubleClicked(0)) {
                    selStem = i; sessSel.clear(); sessLast = -1;
                    stemSel = { i }; stemLast = i;
                } else {
                    SelectClick(stemSel, stemLast, i);
                }
            }
        }
        if (groups.empty()) ImGui::TextDisabled("(none)");
        ImGui::EndChild();

        // Concrete sessions of the selected source. Click selects; double-click
        // opens one; Delete recycles the selected sessions.
        if (showSessions) {
            ImGui::SetCursorPos(pos[2]);
            ImGui::BeginChild("##sessions", {listW, listH}, true);
            if (ImGui::IsWindowFocused()) focusedList = 1;
            ImGui::TextDisabled("Sessions");
            ImGui::Separator();
            const auto& dirs = groups[selStem].dirs;
            const std::string legacy = SemSessionNS::SemSession::LegacySessionRoot();
            for (int i = 0; i < (int)dirs.size(); ++i) {
                const bool usable = i < (int)groups[selStem].usable.size() && groups[selStem].usable[i];
                const bool old = !legacy.empty() && dirs[i].rfind(legacy, 0) == 0;
                std::string label = BaseName(dirs[i]);
                if (SemSessionNS::OwnerOf(dirs[i])) label += "  (open)";
                if (!usable) label += "  (files deleted)";
                else if (old) label += "  (in %TEMP%)";
                if (!usable) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                if (ImGui::Selectable((label + "##" + std::to_string(i)).c_str(), sessSel.count(i) > 0,
                                      ImGuiSelectableFlags_AllowDoubleClick)) {
                    if (ImGui::IsMouseDoubleClicked(0)) {
                        if (usable) {
                            auto stem = groups[selStem].stem;
                            auto src = (std::filesystem::path(dirs[i]) / (stem + ".csv3d")).string();
                            if (!std::filesystem::exists(src)) src = ResolveSourcePath(stem);
                            if (!src.empty()) launch = {browser, src, dirs[i]};
                        }
                    } else {
                        SelectClick(sessSel, sessLast, i);
                    }
                }
                if (!usable) ImGui::PopStyleColor();
                if (!usable)
                    ImGui::SetItemTooltip("Its files are gone - Windows' temporary-file cleanup empties\n"
                                          "%%TEMP%%, where older builds kept their sessions. Only the empty\n"
                                          "folders are left; Delete removes them.");
                else if (old)
                    ImGui::SetItemTooltip("Kept under %%TEMP%%\\sem by an older build: Windows' temporary-file\n"
                                          "cleanup may delete it. New sessions are kept under\n"
                                          "%%LOCALAPPDATA%%\\SEM\\sessions.");
            }
            ImGui::EndChild();
        }

        // Delete acts on whichever list is focused.
        if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) && !ImGui::GetIO().WantTextInput) {
            if (focusedList == 0 && !stemSel.empty()) {
                std::string keep;  // whole source removed => forget the open column
                for (int i : stemSel)
                    if (i >= 0 && i < (int)groups.size())
                        for (const std::string& d : groups[i].dirs) RecycleToBin(d);
                refresh(keep);
            } else if (focusedList == 1 && showSessions && !sessSel.empty()) {
                const std::string keep = groups[selStem].stem;
                const auto& dirs = groups[selStem].dirs;
                for (int i : sessSel)
                    if (i >= 0 && i < (int)dirs.size()) RecycleToBin(dirs[i]);
                refresh(keep);
            }
        }
    }
    if (launch.mode) browser = nullptr;
    ImGui::End();
    ImGui::PopStyleColor();
    return launch;
}
}
