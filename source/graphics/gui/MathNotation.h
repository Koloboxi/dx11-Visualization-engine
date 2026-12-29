#pragma once
#include "../imgui/imgui.h"
#include "../imgui/imgui_internal.h"
#include <filesystem>
#include <string>
#include <string_view>
#include <algorithm>
#include <vector>
#include <fstream>
#include <map>
#include <sstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace MathNotation {
inline std::filesystem::path data() {
#ifdef _WIN32
    wchar_t file[MAX_PATH]{};
    GetModuleFileNameW(nullptr,file,MAX_PATH);
    auto dir=std::filesystem::path(file).parent_path()/"Data"/"Math";
    if(std::filesystem::exists(dir)) return dir;
#endif
    return "Data/Math";
}
inline ImFont *italic=nullptr,*roman=nullptr,*blackboard=nullptr,*reader=nullptr;
// Offline pdfLaTeX masks share the ImGui texture with the editor fonts.
inline std::map<std::string,int,std::less<>> formulae;
// Separate ink runs while the CPU masks are available. Equal glyph shapes
// can then travel between lines without retaining a second texture.
struct InkRun {int x,y,w,h;unsigned shape;};
inline std::map<int,std::vector<InkRun>> ink;
inline void indexInk(int idx,const unsigned char* pixels,int w,int h){
    auto& runs=ink[idx];
    int start=-1,top=h,bottom=-1;
    for(int x=0;x<=w;++x){
        bool occupied=false;
        if(x<w)for(int y=0;y<h;++y)if(pixels[y*w+x]){
            occupied=true;top=std::min(top,y);bottom=std::max(bottom,y);
        }
        if(occupied&&start<0)start=x;
        if(!occupied&&start>=0){
            unsigned shape=0;
            for(int y=top;y<=bottom;++y)for(int j=start;j<x;++j)shape=shape*31u+pixels[y*w+j];
            runs.push_back({start,top,x-start,bottom-top+1,shape});
            start=-1;top=h;bottom=-1;
        }
    }
}
inline void typeset(ImFontAtlas* atlas){
    ink.clear();
    formulae.clear();
    std::map<int,std::vector<unsigned char>> masks;
    uint16_t hdr[3];
    size_t area=0;
    for(auto cache:{"Formulae.bin","FoundationFormulae.bin","TensorFormulae.bin","TensorFormulae2.bin","TensorFormulae3.bin",
                   "Group12Formulae.bin","Group12Formulae2.bin","Group12Formulae3.bin",
                   "Group34Formulae.bin","Group34Formulae2.bin","Group34Formulae3.bin",
                   "Group56Formulae.bin","Group56Formulae2.bin","Group56Formulae3.bin","PresentationFormulae.bin","ExerciseFormulae.bin"}){
        std::ifstream in(data()/cache,std::ios::binary);
        while(in.read(reinterpret_cast<char*>(hdr),sizeof hdr)){
            auto [n,w,h]=hdr;
            if(!n || !w || !h || w>1800 || h>200)break;
            std::string key(n,' ');
            std::vector<unsigned char> mask(w*h);
            if(!in.read(key.data(),n).read(reinterpret_cast<char*>(mask.data()),w*h))break;
            if(formulae.contains(key))continue;
            if(area+size_t(w)*h>20000000)break;
            area+=size_t(w)*h;
            int idx=atlas->AddCustomRectRegular(w,h);
            formulae[key]=idx;
            masks.emplace(idx,std::move(mask));
        }
    }
    if(masks.empty())return;
    atlas->TexDesiredWidth=4096;
    if(!atlas->Build()){formulae.clear();return;}
    for(auto& [idx,mask]:masks){
        auto r=atlas->GetCustomRectByIndex(idx);
        if(!r->IsPacked())continue;
        indexInk(idx,mask.data(),r->Width,r->Height);
        for(int y=0;y<r->Height;y++)
            memcpy(atlas->TexPixelsAlpha8+(y+r->Y)*atlas->TexWidth+r->X,mask.data()+y*r->Width,r->Width);
    }
}
inline void fonts() {
    auto atlas=ImGui::GetIO().Fonts;
    if(atlas->Fonts.empty()) atlas->AddFontDefault();
    static const ImWchar math[]={32,255,0x370,0x3ff,0x2000,0x22ff,0x27e8,0x27ef,0};
    static const ImWchar letters[]={32,255,0x370,0x52f,0x1e00,0x1eff,0x2000,0x22ff,0x27e8,0x27ef,0};
    auto load=[&](std::filesystem::path path,float size,const ImWchar* glyphs,ImFontConfig* config=nullptr)->ImFont* {
        std::ifstream in(path,std::ios::binary|std::ios::ate);
        if(!in) return nullptr;
        int n=int(in.tellg());
        auto bytes=IM_ALLOC(n);
        if(!in.seekg(0).read((char*)bytes,n)){IM_FREE(bytes);return nullptr;}
        return atlas->AddFontFromMemoryTTF(bytes,n,size,config,glyphs);
    };
    italic=load(data()/"KaTeX_Math-Italic.ttf",36,math);
    roman=load(data()/"KaTeX_Main-Regular.ttf",36,math);
    blackboard=load(data()/"KaTeX_AMS-Regular.ttf",36,math);
    // Use the system UI font for the editor; keep the larger, separate reader
    // and mathematical fonts for proof text and typeset notation.
    auto ui=load("C:/Windows/Fonts/segoeui.ttf",15.5f,letters);
    reader=load("C:/Windows/Fonts/segoeui.ttf",18,letters);
#ifndef _WIN32
    if(!ui)ui=load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",15.5f,letters);
    if(!reader)reader=load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",18,letters);
#endif
    if(ui)ImGui::GetIO().FontDefault=ui;
    if(reader) {
        ImFontConfig cfg;cfg.MergeMode=true;
        load("C:/Windows/Fonts/seguisym.ttf",18,letters,&cfg);
        load("C:/Windows/Fonts/cambria.ttc",18,letters,&cfg);
    }
    typeset(atlas);
}
// A small inline TeX vocabulary for interactive labels. The exported tikz-cd
// source keeps the user's original LaTeX even for commands outside this set.
inline float label(ImDrawList* dl,ImVec2 center,float size,ImU32 color,const std::string& tex) {
    if(auto it=formulae.find(tex);it!=formulae.end()){
        auto atlas=ImGui::GetIO().Fonts;
        auto rect=atlas->GetCustomRectByIndex(it->second);
        float w=rect->Width*size/30.f,h=rect->Height*size/30.f;
        if(dl){
            ImVec2 a,b;
            atlas->CalcCustomRectUV(rect,&a,&b);
            dl->AddImage(atlas->TexID,{center.x-w/2,center.y-h/2},{center.x+w/2,center.y+h/2},a,b,color);
        }
        return w;
    }
    struct Run {ImFont* font;float size,x,y,width;std::string value;bool nested,bar,hat;float sumRadius;char script;float inkOffset=0;};
    std::vector<Run> runs;
    float x=0;
    for(size_t i=0;i<tex.size();) {
        char script=0;
        if(tex[i]=='_'||tex[i]=='^') script=tex[i++];
        if(i==tex.size()) break;
        ImFont* font=italic;
        std::string word;bool nested=false,bar=false,hat=false;
        if(tex[i]=='\\') {
            size_t a=++i;
            while(i<tex.size() && isalpha((unsigned char)tex[i])) ++i;
            auto cmd=tex.substr(a,i-a);
            if(cmd=="mathbb" || cmd=="mathrm" || cmd=="operatorname" || cmd=="mathcal") font=cmd=="mathbb"?blackboard:cmd=="mathcal"?italic:roman;
            else if(cmd.empty() && i<tex.size() && (tex[i]=='{'||tex[i]=='}')){word+=tex[i++];font=roman;}
            else if(cmd.empty()&&i<tex.size()&&(tex[i]==','||tex[i]==':'||tex[i]==';'||tex[i]==' ')){
                char space=tex[i++];x+=size*(space==','?3.f:space==':'?4.f:space==';'?5.f:6.f)/18.f;continue;
            }
            else if(cmd.empty()&&i<tex.size()&&tex[i]=='!'){++i;x-=size*.1f;continue;}
            else if(cmd=="bar"||cmd=="overline"){bar=true;}
            else if(cmd=="hat"||cmd=="widehat"){hat=true;}
            else if(cmd=="to"||cmd=="rightarrow"){word="\xe2\x86\x92";font=roman;}
            else if(cmd=="mapsto"){word="\xe2\x86\xa6";font=roman;}
            else if(cmd=="sim"){word="\xe2\x88\xbc";font=roman;}
            else if(cmd=="circ"){word="\xe2\x88\x98";font=roman;}
            else if(cmd=="times") {word="\xc3\x97";font=roman;}
            else if(cmd=="varphi") word="\xcf\x86";
            else if(cmd=="phi") word="\xcf\x95";
            else if(cmd=="pi") word="\xcf\x80";
            else if(cmd=="iota") word="\xce\xb9";
            else if(cmd=="alpha") word="\xce\xb1";
            else if(cmd=="beta") word="\xce\xb2";
            else if(cmd=="eta") word="\xce\xb7";
            else if(cmd=="ker" || cmd=="coker" || cmd=="im") {word=cmd+" ";font=roman;}
            else if(!cmd.empty()){
                static const std::map<std::string,std::string> symbols={
                    {"trianglelefteq","⊴"},{"lhd","⊲"},{"unlhd","⊴"},{"rhd","⊳"},{"unrhd","⊵"},{"rtimes","⋊"},{"ltimes","⋉"},{"mid","|"},{"nmid","∤"},{"vert","|"},{"forall","∀"},{"exists","∃"},{"in","∈"},{"notin","∉"},{"subset","⊂"},{"subseteq","⊆"},
                    {"cong","≅"},{"simeq","≃"},{"equiv","≡"},{"Rightarrow","⇒"},{"implies","⇒"},{"iff","⇔"},
                    {"langle","⟨"},{"rangle","⟩"},{"ast","∗"},{"star","⋆"},{"oplus","⊕"},{"leftarrow","←"},{"sqcup","⊔"},{"coprod","∐"},{"bigoplus","⨁"},{"otimes","⊗"},{"cap","∩"},{"cup","∪"},{"ne","≠"},
                    {"le","≤"},{"ge","≥"},{"cdot","⋅"},{"infty","∞"},{"ldots","…"},{"cdots","⋯"},
                    {"delta","δ"},{"epsilon","ε"},{"lambda","λ"},{"psi","ψ"},{"gamma","γ"},{"Gamma","Γ"},{"sigma","σ"},
                    {"theta","θ"},{"rho","ρ"},{"mu","μ"},{"tau","τ"},{"Lambda","Λ"},{"odot","⊙"},{"wedge","∧"},{"bigwedge","⋀"},{"land","∧"},{"lor","∨"},{"neg","¬"},{"emptyset","∅"},{"varnothing","∅"}
                };
                if(auto it=symbols.find(cmd);it!=symbols.end()){word=it->second;font=reader;}
                else word=cmd;
            }
        }
        if(word.empty() && i<tex.size()) {
            if(tex[i]=='{') {
                // Keep grouped scripts such as M^{\otimes 2} intact.
                size_t end=i+1;int depth=1;
                for(;end<tex.size();++end){
                    if(tex[end]=='{')++depth;
                    if(tex[end]=='}'&&!--depth)break;
                }
                word=tex.substr(i+1,end-i-1);
                nested=((script||bar||hat)&&word.size()>1)||word.find('\\')!=std::string::npos;
                i=end<tex.size()?end+1:end;
            } else {
                word+=tex[i++];
                while(i<tex.size() && (tex[i]&0xc0)==0x80) word+=tex[i++];
            }
            if(!word.empty() && !isalpha((unsigned char)word.front())) font=roman;
        }
        if(!font) font=ImGui::GetFont();
        float px=size*(script?.7f:1);
        // KaTeX AMS has a much taller em box than Main and Math-Italic.
        float shift=script=='_'?.37f*size:script=='^'?-.33f*size:0;
        if(font==blackboard){
            auto cap=font->FindGlyph('X');
            px*=.72f*font->FontSize/std::max(1.f,cap->Y1-cap->Y0);
            shift+=px*(.5f-(cap->Y0+cap->Y1)/2/font->FontSize);
        }
        if(word=="*")word="∗";
        if(word=="-")word="−";
        // Center the visible ink of operators on the math axis. The UI
        // fallback and KaTeX fonts have different ascenders and em boxes.
        static const std::string operators="∗⋆×⊗⊙∪∩∧∨⋀∐⊔→←↦⇒⇔∈∉⊂⊆⊇⊃≅≃∼≈≡≠≤≥⊴⊲⊳⊵⋊⋉∞∣∤∘⋅+−=<>|⟨⟩()[]";
        if(!nested&&!word.empty()&&operators.find(word)!=std::string::npos){
            unsigned cp=0;
            if(ImTextCharFromUtf8(&cp,word.data(),word.data()+word.size())==int(word.size())){
                for(auto candidate:{roman,reader,font})if(candidate&&candidate->FindGlyphNoFallback(ImWchar(cp))){
                    font=candidate;auto glyph=font->FindGlyphNoFallback(ImWchar(cp));
                    if(word=="∗"||word=="⋆"||word=="×"||word=="⊗")
                        px*= (word=="⊗"?.69f:.53f)*font->FontSize/std::max(1.f,glyph->Y1-glyph->Y0);
                    shift+=px*(.5f-(glyph->Y0+glyph->Y1)*.5f/font->FontSize);break;
                }
            }
        }
        // A font fallback can make the circled plus too small or clip its
        // cross. Draw the same operator at text and script sizes.
        float radius=word=="⊕"?.35f*px:word=="⨁"?.49f*px:0;
        float width=word=="|"?px*.22f:radius?2*radius+px*.26f:nested?label(nullptr,{},px,color,word):font->CalcTextSizeA(px,FLT_MAX,0,word.c_str()).x;
        runs.push_back({font,px,x,shift,width,word,nested,bar,hat,radius,script});
        x+=width;
    }
    // Inline dynamic labels do not go through TeX's math atom spacing. A raw
    // separator space after a control word (e.g. "\\times C") is not a
    // typographic space. Lay out infix operators with the same gap left and
    // right, even when the source has differently placed delimiter spaces.
    // Do not pad unary signs, exponent stars, or an operator standing alone.
    if(runs.size()>2){
        std::vector<float> gaps(runs.size());
        for(size_t i=0;i<runs.size();++i)
            gaps[i]=runs[i].x-(i?runs[i-1].x+runs[i-1].width:0.f);
        float ending=x-(runs.empty()?0.f:runs.back().x+runs.back().width);
        auto blank=[](const Run& r){return !r.nested&&!r.value.empty()&&r.value.find_first_not_of(" \t\n\r")==std::string::npos;};
        auto in=[](std::string_view value,std::string_view list){
            if(value.empty())return false;
            auto at=list.find(value);
            while(at!=std::string_view::npos){
                if(at>0&&at+value.size()<list.size()&&list[at-1]=='|'&&list[at+value.size()]=='|')return true;
                at=list.find(value,at+1);
            }
            return false;
        };
        const char* binary="|∗|⋆|×|⊗|⊙|⊕|∪|∩|∧|∨|⊔|∐|⋊|⋉|⋅|+|−|/|";
        const char* relation="|→|←|↦|⇒|⇔|∈|∉|⊂|⊆|⊇|⊃|≅|≃|∼|≈|≡|≠|≤|≥|=|<|>|";
        auto infix=[&](const Run& r){return !r.nested&&!r.script&&(in(r.value,binary)||in(r.value,relation));};
        for(size_t i=0;i<runs.size();++i){
            auto& op=runs[i];if(!infix(op)||i==0)continue;
            size_t a=i,b=i+1;
            while(a>0&&blank(runs[a-1]))--a;
            while(b<runs.size()&&(blank(runs[b])||runs[b].script))++b;
            if(!a||b==runs.size()||infix(runs[a-1])||in(runs[a-1].value,"|(|[|{|⟨|,|:|;|")||in(runs[b].value,"|)|]|}|⟩|,|:|;|"))continue;
            const float gap=size*(in(op.value,relation)?.24f:.19f);
            for(size_t j=a;j<=i;++j){gaps[j]=0;if(j<i)runs[j].width=0;}
            gaps[i]=gap;
            for(size_t j=i+1;j<=b;++j){gaps[j]=0;if(j<b&&blank(runs[j]))runs[j].width=0;}
            gaps[b]=gap;
            // Match the gap to the glyph's ink, not an asymmetric font bearing.
            unsigned cp=0;
            if(!op.sumRadius&&ImTextCharFromUtf8(&cp,op.value.data(),op.value.data()+op.value.size())==int(op.value.size())){
                if(auto glyph=op.font->FindGlyphNoFallback(ImWchar(cp))){
                    float scale=op.size/op.font->FontSize;
                    op.inkOffset=-glyph->X0*scale;
                    op.width=(glyph->X1-glyph->X0)*scale;
                }
            }else if(op.sumRadius){
                // Its ink is explicitly drawn below; the same gap surrounds it.
                op.width=2*op.sumRadius;
            }
        }
        x=0;
        for(size_t i=0;i<runs.size();++i){x+=gaps[i];runs[i].x=x;x+=runs[i].width;}
        x+=ending;
    }
    if(dl) for(auto& run:runs){
        float left=center.x-x*.5f+run.x,y=center.y+run.y;
        if(run.value=="|"){
            float mid=left+run.width*.5f;
            dl->AddLine({mid,y-run.size*.44f},{mid,y+run.size*.44f},color,std::max(.9f,run.size*.048f));
        }else if(run.sumRadius){
            float r=run.sumRadius,mid=left+run.width*.5f;
            float pen=std::max(.85f,r*.135f);
            dl->AddCircle({mid,y},r,color,0,pen);
            dl->AddLine({mid-r,y},{mid+r,y},color,pen);
            dl->AddLine({mid,y-r},{mid,y+r},color,pen);
        }else if(run.nested)label(dl,{left+run.width*.5f,y},run.size,color,run.value);
        else dl->AddText(run.font,run.size,{left+run.inkOffset,y-run.size*.5f},color,run.value.c_str());
        if(run.hat&&run.width>0){
            float top=y-run.size*.35f;
            dl->AddLine({left,top},{left+.5f*run.width,top-.12f*run.size},color);
            dl->AddLine({left+.5f*run.width,top-.12f*run.size},{left+run.width,top},color);
        }
        if(run.bar && run.width>0)dl->AddLine({left,y-run.size*.43f},{left+run.width,y-run.size*.43f},color);
    }
    return x;
}

// Break a formula only at top-level punctuation/delimiters or infix control
// words, never inside a grouped exponent, a control word, or a TeX glyph.
// A genuinely indivisible oversized atom is left to the caller's fit policy.
inline std::vector<std::string> wrapLabel(const std::string& tex,float size,float width){
    if(label(nullptr,{},size,0,tex)<=width)return {tex};
    struct Break {size_t end;bool primary;};
    std::vector<Break> breaks;
    auto offer=[&](size_t end,bool primary){
        while(end<tex.size()&&tex[end]==' ')++end;
        if(end>=tex.size())return;
        // Never leave a lone closing delimiter, punctuation or a script on
        // the next row. Keep those with the operand they belong to.
        if(std::string_view(")]},;^_").find(tex[end])!=std::string_view::npos||
           tex.compare(end,7,"\\rangle")==0||tex.compare(end,6,"\\right")==0)return;
        if(!breaks.empty()&&breaks.back().end==end)breaks.back().primary|=primary;
        else breaks.push_back({end,primary});
    };
    int braces=0;
    for(size_t i=0;i<tex.size();++i){
        char c=tex[i];
        if(c=='\\'){
            auto begin=i+1;while(i+1<tex.size()&&std::isalpha((unsigned char)tex[i+1]))++i;
            if(i+1==begin&&i+1<tex.size()){++i;continue;}
            if(!braces){auto cmd=tex.substr(begin,i+1-begin);if(cmd=="times"||cmd=="ast"||cmd=="oplus"||cmd=="otimes"||cmd=="circ"||cmd=="to"||cmd=="mapsto"||cmd=="sqcup")offer(i+1,true);}
        }else if(c=='{')++braces;
        else if(c=='}')--braces;
        else if(!braces&&(c==','||c=='='||c=='*'||c=='+'||c==';'))offer(i+1,true);
        else if(!braces&&(c=='('||c==')'))offer(i+1,false);
    }
    breaks.push_back({tex.size(),true});
    std::vector<std::string> lines;
    auto trim=[](std::string value){auto a=value.find_first_not_of(' ');if(a==std::string::npos)return std::string{};return value.substr(a,value.find_last_not_of(' ')-a+1);};
    for(size_t start=0;start<tex.size();){
        size_t best=start,strong=start;
        for(auto [end,primary]:breaks)if(end>start){
            auto candidate=trim(tex.substr(start,end-start));
            float w=label(nullptr,{},size,0,candidate);
            if(w<=width){best=end;if(primary&&w>=width*.55f)strong=end;}
            else {if(best==start)best=end;break;}
        }
        // Prefer a natural argument or operation boundary over splitting a
        // parenthesized name, unless the natural break would waste the row.
        if(best!=tex.size()&&strong>start)best=strong;
        if(best==start)best=tex.size();
        lines.push_back(trim(tex.substr(start,best-start)));start=best;
    }
    return lines;
}

inline void expression(const std::string& tex,float size=20) {
    auto col=ImGui::GetColorU32(ImGuiCol_Text);
    float width=label(nullptr,{},size,col,tex);
    float avail=std::max(1.f,ImGui::GetContentRegionAvail().x);
    auto p=ImGui::GetCursorScreenPos();
    label(ImGui::GetWindowDrawList(),{p.x+avail*.5f,p.y+size*.8f},size*std::min(1.f,avail/std::max(1.f,width)),col,tex);
    ImGui::Dummy({avail,size*1.6f});
}
inline void paragraph(const std::string& str){
    auto d=ImGui::GetWindowDrawList();
    auto origin=ImGui::GetCursorScreenPos();
    float avail=std::max(1.f,ImGui::GetContentRegionAvail().x),x=0,y=0;
    auto col=ImGui::GetColorU32(ImGuiCol_Text);
    float font=ImGui::GetFontSize(),line=font*1.55f;
    for(size_t i=0;i<str.size();){
        if(str[i]==' '){x+=font*.24f;++i;continue;}
        bool math=str[i]=='$';
        if(math)++i;
        size_t end=math?str.find('$',i):str.find_first_of(" $",i);
        if(end==std::string::npos)end=str.size();
        auto word=str.substr(i,end-i);
        i=end+size_t(math);
        float width=math?label(nullptr,{},font,col,word):ImGui::CalcTextSize(word.c_str()).x;
        if(x>0 && x+width>avail && word!="." && word!=","){x=0;y+=line;}
        if(math)label(d,{origin.x+x+std::min(width,avail)/2,origin.y+y+line*.5f},font*std::min(1.f,avail/std::max(1.f,width)),col,word);
        else d->AddText({origin.x+x,origin.y+y+(line-font)*.5f},col,word.c_str());
        x+=width;
    }
    ImGui::Dummy({avail,y+line});
}
}
