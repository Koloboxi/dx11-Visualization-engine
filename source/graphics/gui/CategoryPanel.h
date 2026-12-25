#pragma once
#include "UiTheme.h"
#include "../CategoryDiagram.h"
#include "../imgui/imgui.h"
#include "../imgui/imgui_stdlib.h"

// Independent category editor. Only model records persist in the document;
// panel selection, status text and finite search result are transient.
namespace CategoryPanel {
using namespace CategoryDiagram;
struct State {bool open=false;int category=0,functor=0,shape=2,from=0,to=0;S message;ImVec2 exampleMin{},exampleMax{},limitMin{},limitMax{};};
inline const char* shapes[]={"Empty","Discrete (2 objects)","Cospan","Span","Parallel arrows","Chain","Idempotent e^2=e","Involution s^2=id"};
inline void setText(S& s){if(s.size()>256){size_t n=256;while(n&&(static_cast<unsigned char>(s[n])&0xc0)==0x80)n--;s.resize(n);}}
inline bool choose(const char* label,int& k,int count,auto name,bool unset=false,float width=-1){
    S current=k>=0&&k<count?name(k):"—";
    bool changed=false;ImGui::SetNextItemWidth(width);
    if(UiTheme::beginCombo(label,current.c_str())){
        if(unset&&ImGui::Selectable("—",k<0)){k=-1;changed=true;}
        for(int i=0;i<count;i++){ImGui::PushID(i);auto title=name(i);if(ImGui::Selectable(title.c_str(),k==i)){changed=k!=i;k=i;}ImGui::PopID();}
        ImGui::EndCombo();
    }
    return changed;
}
inline bool selectId(const char* label,int& id,const std::vector<std::pair<int,S>>& choices){
    int pos=-1;for(int i=0;i<int(choices.size());i++)if(choices[i].first==id)pos=i;
    if(choose(label,pos,int(choices.size()),[&](int i){return choices[i].second;},true)){
        id=pos<0?0:choices[pos].first;return true;
    }
    if(id&&pos<0){ImGui::SameLine();ImGui::TextDisabled("Invalid assignment");}
    return false;
}
inline void preview(const Category& c){
    // Draw the actual generating graph, not the complete closure of paths.
    // The full category, including identities and compositions, is listed below.
    float width=std::max(160.f,ImGui::GetContentRegionAvail().x),height=128;
    ImVec2 origin=ImGui::GetCursorScreenPos();auto* dl=ImGui::GetWindowDrawList();
    dl->AddRectFilled(origin,{origin.x+width,origin.y+height},ImGui::GetColorU32(ImGuiCol_FrameBg),4);
    int n=int(c.objects.size());Map level(n,0);
    if(c.presentation==FreeDAG)for(int i=0;i<n;i++)for(auto& e:c.generators)level[e.to]=std::max(level[e.to],level[e.from]+1);
    int maxLevel=level.empty()?0:*std::max_element(level.begin(),level.end());
    Map count(maxLevel+1,0),slot(maxLevel+1,0);for(int l:level)count[l]++;
    std::vector<ImVec2> positions;
    for(int i=0;i<n;i++){
        int l=level[i],k=slot[l]++;
        positions.push_back({origin.x+(maxLevel?width*(.12f+.76f*l/maxLevel):width*(k+1)/(count[l]+1)),
            origin.y+(maxLevel?height*(k+1)/(count[l]+1):height*.5f)});
    }
    ImU32 edge=ImGui::GetColorU32(ImGuiCol_TextDisabled),label=ImGui::GetColorU32(ImGuiCol_Text);
    auto tip=[&](ImVec2 b,float dx,float dy){
        float len=std::max(1.f,std::hypot(dx,dy));dx/=len;dy/=len;
        dl->AddTriangleFilled(b,{b.x-8*dx+4*dy,b.y-8*dy-4*dx},{b.x-8*dx-4*dy,b.y-8*dy+4*dx},edge);
    };
    std::map<std::pair<int,int>,int> counts;
    for(auto& e:c.generators){
        auto a=positions[e.from],b=positions[e.to];
        int lane=counts[{e.from,e.to}]++;
        if(e.from==e.to){
            ImVec2 start{a.x-8,a.y-15},end{a.x+8,a.y-15};
            dl->AddBezierCubic(start,{a.x-46,a.y-65},{a.x+46,a.y-65},end,edge,1.5f);
            tip(end,-38,50);dl->AddText({a.x-6,a.y-58},label,e.name.c_str());
        }else{
            float dx=b.x-a.x,dy=b.y-a.y,len=std::max(1.f,std::hypot(dx,dy));dx/=len;dy/=len;
            ImVec2 start{a.x+17*dx,a.y+17*dy},end{b.x-17*dx,b.y-17*dy};
            float bend=lane*24.f;ImVec2 p{start.x+(end.x-start.x)/3+dy*bend,start.y+(end.y-start.y)/3-dx*bend};
            ImVec2 q{end.x-(end.x-start.x)/3+dy*bend,end.y-(end.y-start.y)/3-dx*bend};
            dl->AddBezierCubic(start,p,q,end,edge,1.5f);tip(end,end.x-q.x,end.y-q.y);
            auto textSize=ImGui::CalcTextSize(e.name.c_str());
            dl->AddText({(start.x+end.x)*.5f+dy*bend*.75f-textSize.x*.5f,(start.y+end.y)*.5f-dx*bend*.75f-15},label,e.name.c_str());
        }
    }
    for(int i=0;i<n;i++){
        auto a=positions[i];auto size=ImGui::CalcTextSize(c.objects[i].c_str());
        dl->AddCircleFilled(a,17,ImGui::GetColorU32(ImGuiCol_Button));
        dl->AddCircle(a,17,ImGui::GetColorU32(ImGuiCol_Border),24,1.4f);
        dl->AddText({a.x-size.x*.5f,a.y-size.y*.5f},label,c.objects[i].c_str());
    }
    ImGui::Dummy({width,height});
}
inline void draw(State& state,Records& records,Workspace& w,auto nodeName,auto arrowName,auto construct,auto example,const S& suffix){
    if(!state.open)return;
    ImGui::SetNextWindowSize({740,650},ImGuiCond_FirstUseEver);
    S title="Categories and functors###categories"+(suffix.starts_with("###")?suffix.substr(3):suffix);
    if(!ImGui::Begin(title.c_str(),&state.open,ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoDocking)){ImGui::End();return;}
    records.prune(w);
    auto resetMessage=[&](){state.message.clear();};
    ImGui::SeparatorText("Finite index categories");
    ImGui::SetNextItemWidth(210);UiTheme::combo("Shape",&state.shape,shapes,IM_ARRAYSIZE(shapes));ImGui::SameLine();
    ImGui::BeginDisabled(records.categories.size()>=maxRecords);
    if(ImGui::Button("+ Category")){
        auto c=preset(state.shape);c.name="J_"+std::to_string(records.categories.size()+1);
        records.categories.push_back(std::move(c));state.category=int(records.categories.size())-1;resetMessage();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();ImGui::BeginDisabled(records.categories.size()>=maxRecords||records.functors.size()>=maxRecords);
    bool exampleClick=ImGui::Button("Example: finite cospan");state.exampleMin=ImGui::GetItemRectMin();state.exampleMax=ImGui::GetItemRectMax();
    if(exampleClick){
        try{example();state.category=int(records.categories.size())-1;state.functor=int(records.functors.size())-1;resetMessage();}
        catch(const std::exception& e){state.message=e.what();}
    }
    ImGui::EndDisabled();
    if(records.categories.empty()){ImGui::End();return;}
    state.category=std::clamp(state.category,0,int(records.categories.size())-1);
    choose("##category",state.category,int(records.categories.size()),[&](int i){return records.categories[i].name;});
    auto index=state.category;
    auto& c=records.categories[index];
    ImGui::SetNextItemWidth(std::max(75.f,ImGui::GetContentRegionAvail().x-260.f));
    ImGui::InputText("Category name",&c.name);setText(c.name);
    ImGui::SameLine();
    if(ImGui::Button("Remove category")){records.deleteCategory(index);resetMessage();ImGui::End();return;}
    auto change=[&](Category proposed){
        try{build(proposed);c=std::move(proposed);records.reset(index);resetMessage();state.message="Category shape changed; related functor assignments reset.";}
        catch(const std::exception& e){state.message=e.what();}
    };
    if(ImGui::CollapsingHeader("Objects and generating morphisms",ImGuiTreeNodeFlags_DefaultOpen)){
        for(int i=0;i<int(c.objects.size());i++){
            ImGui::PushID(i);ImGui::SetNextItemWidth(150);ImGui::InputText("##objectName",&c.objects[i]);setText(c.objects[i]);
            ImGui::SameLine();ImGui::Text("Object %d",i);
            if(c.presentation==FreeDAG){
                ImGui::SameLine();if(ImGui::SmallButton("Remove##object")){
                    auto next=c;next.objects.erase(next.objects.begin()+i);
                    std::erase_if(next.generators,[&](auto& e){return e.from==i||e.to==i;});
                    for(auto& e:next.generators){if(e.from>i)e.from--;if(e.to>i)e.to--;}
                    change(std::move(next));ImGui::PopID();break;
                }
            }
            ImGui::PopID();
        }
        if(c.presentation==FreeDAG){
            ImGui::BeginDisabled(c.objects.size()>=maxObjects);
            if(ImGui::SmallButton("+ Object")){auto next=c;next.objects.push_back(std::to_string(next.objects.size()));change(std::move(next));}
            ImGui::EndDisabled();
        }
        for(int j=0;j<int(c.generators.size());j++){
            auto& e=c.generators[j];ImGui::PushID(100+j);ImGui::SetNextItemWidth(100);ImGui::InputText("##generatorName",&e.name);setText(e.name);
            ImGui::SameLine();ImGui::Text("%s -> %s",c.objects[e.from].c_str(),c.objects[e.to].c_str());
            if(c.presentation==FreeDAG){ImGui::SameLine();if(ImGui::SmallButton("Remove##generator")){
                auto next=c;next.generators.erase(next.generators.begin()+j);change(std::move(next));ImGui::PopID();break;
            }}
            ImGui::PopID();
        }
        if(c.presentation==FreeDAG&&c.objects.size()>=2){
            state.from=std::clamp(state.from,0,int(c.objects.size())-1);state.to=std::clamp(state.to,0,int(c.objects.size())-1);
            float width=ImGui::GetContentRegionAvail().x;
            choose("##from",state.from,int(c.objects.size()),[&](int i){return "From "+c.objects[i];},false,width*.46f);ImGui::SameLine();
            choose("##to",state.to,int(c.objects.size()),[&](int i){return "To "+c.objects[i];},false,width*.46f);
            ImGui::BeginDisabled(c.generators.size()>=maxGenerators);
            if(ImGui::SmallButton("+ Generating morphism")){
                auto next=c;next.generators.push_back({"a_"+std::to_string(next.generators.size()+1),state.from,state.to});change(std::move(next));
            }
            ImGui::EndDisabled();
        }
    }
    if(ImGui::CollapsingHeader("Generating diagram"))preview(c);
    auto table=build(c);
    ImGui::TextDisabled("%zu objects, %zu morphisms (including identities and composites)",c.objects.size(),table.arrows.size());
    if(ImGui::CollapsingHeader("Morphism and composition table")){
        ImGui::BeginChild("categoryTable",{0,180},true);
        for(int i=0;i<int(table.arrows.size());i++){
            auto& a=table.arrows[i];ImGui::Text("%s : %s -> %s",a.name.c_str(),c.objects[a.from].c_str(),c.objects[a.to].c_str());
        }
        if(ImGui::TreeNode("Compositions")){
            for(int i=0;i<int(table.arrows.size());i++)for(int j=0;j<int(table.arrows.size());j++)if(table.composition[i][j]>=0)
                ImGui::Text("%s o %s = %s",table.arrows[j].name.c_str(),table.arrows[i].name.c_str(),table.arrows[table.composition[i][j]].name.c_str());
            ImGui::TreePop();
        }
        ImGui::EndChild();
    }
    ImGui::SeparatorText("Functors");
    ImGui::BeginDisabled(records.functors.size()>=maxRecords);
    if(ImGui::Button("+ Functor from this category")){
        auto f=createFunctor(c,index);f.name="F_"+std::to_string(records.functors.size()+1);
        records.functors.push_back(std::move(f));state.functor=int(records.functors.size())-1;resetMessage();
    }
    ImGui::EndDisabled();
    if(records.functors.empty()){if(!state.message.empty())ImGui::TextWrapped("%s",state.message.c_str());ImGui::End();return;}
    state.functor=std::clamp(state.functor,0,int(records.functors.size())-1);
    if(choose("##functor",state.functor,int(records.functors.size()),[&](int i){
        auto& f=records.functors[i];return f.name+" : "+records.categories[f.index].name+" -> "+(f.targetIndex<0?S(Categorical::categoryName(f.target)):records.categories[f.targetIndex].name);
    }))resetMessage();
    auto& f=records.functors[state.functor];auto& source=records.categories[f.index];
    ImGui::SetNextItemWidth(std::max(75.f,ImGui::GetContentRegionAvail().x-250.f));
    ImGui::InputText("Functor name",&f.name);setText(f.name);ImGui::SameLine();
    if(ImGui::Button("Remove functor")){records.functors.erase(records.functors.begin()+state.functor);resetMessage();ImGui::End();return;}
    ImGui::Text("Source: %s",source.name.c_str());
    int target=f.targetIndex<0?int(f.target):4+f.targetIndex;
    if(choose("##target",target,4+int(records.categories.size()),[&](int i){
        return i<4?S(Categorical::categoryName(Morph(i)))+" (workspace)":records.categories[i-4].name+" (finite category)";
    })){
        f.targetIndex=target<4?-1:target-4;if(target<4)f.target=Morph(target);
        f.objects.assign(source.objects.size(),0);f.arrows.assign(source.generators.size(),0);resetMessage();
    }
    if(f.targetIndex<0){
        for(int i=0;i<int(f.objects.size());i++){
            ImGui::PushID(200+i);ImGui::Text("F(%s)",source.objects[i].c_str());ImGui::SameLine(120);
            std::vector<std::pair<int,S>> choices;
            for(auto& [id,g]:w.objects)if(typedObject(w,f,id))choices.push_back({id,nodeName(id)});
            if(selectId("##image",f.objects[i],choices)){
                for(int j=0;j<int(f.arrows.size());j++)if(f.arrows[j]&&!typedArrow(w,source,f,j,f.arrows[j]))f.arrows[j]=0;
                resetMessage();
            }
            ImGui::PopID();
        }
        for(int j=0;j<int(f.arrows.size());j++){
            ImGui::PushID(300+j);ImGui::Text("F(%s)",source.generators[j].name.c_str());ImGui::SameLine(120);
            std::vector<std::pair<int,S>> choices;
            for(auto& [id,a]:w.arrows)if(typedArrow(w,source,f,j,id))choices.push_back({id,arrowName(id)});
            if(selectId("##image",f.arrows[j],choices))resetMessage();
            ImGui::PopID();
        }
    }else{
        auto& dst=records.categories[f.targetIndex];auto dt=build(dst);
        for(int i=0;i<int(f.objects.size());i++){
            ImGui::PushID(400+i);ImGui::Text("F(%s)",source.objects[i].c_str());ImGui::SameLine(120);std::vector<std::pair<int,S>> choices;
            for(int j=0;j<int(dst.objects.size());j++)choices.push_back({j+1,dst.objects[j]});
            if(selectId("##image",f.objects[i],choices)){std::fill(f.arrows.begin(),f.arrows.end(),0);resetMessage();}
            ImGui::PopID();
        }
        for(int j=0;j<int(f.arrows.size());j++){
            auto& a=source.generators[j];ImGui::PushID(500+j);ImGui::Text("F(%s)",a.name.c_str());ImGui::SameLine(120);
            std::vector<std::pair<int,S>> choices;
            for(int k=0;k<int(dt.arrows.size());k++)if(dt.arrows[k].from==f.objects[a.from]-1&&dt.arrows[k].to==f.objects[a.to]-1)
                choices.push_back({k+1,dt.arrows[k].name});
            if(selectId("##image",f.arrows[j],choices))resetMessage();
            ImGui::PopID();
        }
    }
    Status status;
    std::optional<Map> categoricalImages;
    if(f.targetIndex<0)status=validate(w,source,f);
    else categoricalImages=categoryImages(source,records.categories[f.targetIndex],f,status);
    ImGui::TextWrapped("%s: %s",evidenceName(status.evidence),status.message.c_str());
    if(status.evidence==Checked&&ImGui::TreeNode("Images of all morphisms")){
        auto st=build(source);auto dt=f.targetIndex<0?Table{}:build(records.categories[f.targetIndex]);
        for(int k=0;k<int(st.arrows.size());k++){
            S image;
            if(categoricalImages)image=dt.arrows[(*categoricalImages)[k]].name;
            else{
                auto p=st.arrows[k];if(p.word.empty())image="identity on "+nodeName(f.objects[p.from]);
                else for(auto i=p.word.rbegin();i!=p.word.rend();i++){if(!image.empty())image+=" o ";image+=arrowName(f.arrows[*i]);}
            }
            ImGui::TextWrapped("F(%s) = %s",st.arrows[k].name.c_str(),image.c_str());
        }
        ImGui::TreePop();
    }
    ImGui::BeginDisabled(status.evidence!=Checked&&status.evidence!=Symbolic);
    bool limit=ImGui::Button("Find limit");state.limitMin=ImGui::GetItemRectMin();state.limitMax=ImGui::GetItemRectMax();ImGui::SameLine();bool colimit=ImGui::Button("Find colimit");ImGui::EndDisabled();
    if(limit||colimit){
        try{
            if(f.targetIndex<0){state.message=construct(source,f,colimit);}
            else{
                auto& dst=records.categories[f.targetIndex];auto dt=build(dst);auto result=findCone(source,dst,f,colimit);
                state.message=result.message;
                if(result.universal){
                    state.message+=". "+S(colimit?"Colimit: ":"Limit: ")+dst.objects[result.universal->apex]+". Legs:";
                    for(int id:result.universal->legs)state.message+=" "+dt.arrows[id].name;
                }
            }
        }catch(const std::exception& e){state.message=e.what();}
    }
    if(!state.message.empty())ImGui::TextWrapped("%s",state.message.c_str());
    ImGui::End();
}
}
