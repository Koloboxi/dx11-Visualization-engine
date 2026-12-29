#pragma once
#include "StudyVisual.h"
#include "../ExerciseAtlas.h"
#include "UiTheme.h"
#include "../imgui/imgui_stdlib.h"
#include <array>
#include <numeric>
#include <cmath>
#include <sstream>

class StudyAtlas {
    friend struct SandboxTest;
    using S=std::string;
    using P=ImVec2;
    struct Detail {
        std::vector<S> lines;
        S note;
    };
    bool expanded=false;
    struct Definition { S name,body,first,search; };
    std::vector<Definition> dictionary;
    S termQuery;
    struct Card {
        std::vector<size_t> definitions;
        std::vector<Detail> details;
        S id,type,title,statement,section,code,preset;
        std::vector<S> frames,labels;
        S model;
        std::optional<ExerciseAtlas::Model> exercise;
        S reference()const{
            return exercise?section+"."+id.substr(id.rfind(".ex")+3):id;
        }
        bool example=false,supplemental=false;
        int step=0,element=2,multiplier=1;
        std::vector<S> steps;
        std::array<S,3> symbols;
    };
    S source,query;
    std::vector<Card> cards;
    int chapter=0,kind=0,current=0;
    static ImColor accent(){
        return ImColor(UiTheme::current().accent);
    }
    bool showIndex=true;
    static constexpr auto blue=IM_COL32(92,184,255,255),green=IM_COL32(103,230,182,255),
        gold=IM_COL32(255,195,102,255),white=IM_COL32(231,239,254,255);
    static constexpr const char* types[]={"Все","Определение","Лемма","Теорема"};
    static constexpr const char* chapters[]={"Множества и категории","II   Группы","III  Кольца и модули","IV  Группы, продолжение","VIII  Тензоры","A   Анализ и топология"};
    static constexpr const char* sections[][10]={
        {"Множества","Функции","Категории","Морфизмы","Универсальные свойства","Функторы, пределы и сравнение функторов"},
        {"Группы","Примеры","Категория Grp","Гомоморфизмы","Свободные группы","Подгруппы","Факторгруппы","Изоморфизмы","Действия","Групповые объекты"},
        {"Кольца","Морфизмы","Идеалы","Простые и максимальные идеалы","Модули","Суммы и произведения","Комплексы"},
        {"Сопряжение и классы","Теоремы Силова","Композиционные ряды и разрешимость","Симметрические группы","Произведения и расширения","Конечные абелевы группы"},
        {nullptr,"Тензорное произведение","Бимодули и смена скаляров","Многолинейность и степени"},
        {"Вещественные числа","Последовательности","Функции","Топология"}};
    static int chapterOf(const Card& c){
        if(c.id.starts_with("I.")||c.id.starts_with("VIII.1."))return 0;
        if(c.id.starts_with("II."))return 1;
        if(c.id.starts_with("III."))return 2;
        if(c.id.starts_with("IV."))return 3;
        if(c.id.starts_with("VIII."))return 4;
        if(c.id.starts_with("A."))return 5;
        return -1;
    }
    static int number(const Card& c){
        if(c.section=="VIII.1")return 6;
        auto at=c.section.find('.');
        return at==S::npos?0:atoi(c.section.c_str()+at+1);
    }
    static int typeOf(const Card& c){return c.type=="D"?1:c.type=="L"?2:3;}
    static S fold(S s){
        for(size_t i=0;i<s.size();++i){
            unsigned char b=s[i];
            if(b==0xd0 && i+1<s.size()){
                unsigned char t=s[++i];
                if(t>=0x90 && t<=0x9f) s[i]=char(t+32);
                else if(t>=0xa0 && t<=0xaf){s[i-1]=char(0xd1);s[i]=char(t-32);}
                else if(t==0x81){s[i-1]=char(0xd1);s[i]=char(0x91);}
            } else if(b>='A'&&b<='Z')s[i]+=32;
        }
        return s;
    }
    void loadSupplement(const char* file){
        std::ifstream in(MathNotation::data()/file);
        for(S row;getline(in,row);){
            if(row.ends_with('\r'))row.pop_back();
            std::istringstream input(row);
            Card c;S steps,frames;
            if(!getline(input,c.id,'\t')||!getline(input,c.type,'\t')||
                !getline(input,c.title,'\t')||!getline(input,c.statement,'\t')||
                !getline(input,steps,'\t')||!getline(input,frames)||c.id.empty()||
                c.title.empty()||c.statement.empty()||(c.type!="D"&&c.type!="L"&&c.type!="T"))continue;
            if(std::any_of(cards.begin(),cards.end(),[&](const Card& old){return old.id==c.id;}))continue;
            auto split=[](const S& text,char separator){
                std::vector<S> result;std::istringstream in(text);
                for(S field;getline(in,field,separator);)if(!field.empty())result.push_back(std::move(field));else return std::vector<S>{};
                return result;
            };
            c.steps=split(steps,'~');c.frames=split(frames,';');
            if(c.steps.empty()||c.frames.size()!=c.steps.size())continue;
            c.section=c.id.substr(0,c.id.rfind('.'));c.supplemental=true;
            c.labels=c.frames;c.model=c.preset="supplement";
            for(auto& line:c.frames)c.details.push_back({{line},{}});
            cards.push_back(std::move(c));
        }
    }
    void load(){
        std::ifstream in(MathNotation::data()/"Atlas.lean");
        for(S l;getline(in,l);){
            if(l.ends_with('\r'))l.pop_back();
            source+=l+"\n";
            if(!l.starts_with("--@ ")){if(!cards.empty())cards.back().code+=l+"\n";continue;}
            std::istringstream row(l.substr(4));
            Card c; S steps;
            for(auto field:{&c.id,&c.type,&c.title,&c.statement,&steps,&c.symbols[0],&c.symbols[1],&c.symbols[2]})
                getline(row,*field,'|');
            c.section=c.id.substr(0,c.id.rfind('.'));
            std::istringstream seq(steps);
            for(S s;getline(seq,s,'~');)c.steps.push_back(s);
            if(!c.steps.empty() && !c.id.empty())cards.push_back(c);
        }
        loadSupplement("PresentationSupplement.tsv");
        loadSupplement("FoundationSupplement.tsv");
        loadSupplement("TensorSupplement.tsv");
        for(auto file:{"Group12Supplement.tsv","Group34Supplement.tsv","Group56Supplement.tsv"})loadSupplement(file);
        loadSupplement("ExerciseSupplement.tsv");
        std::ifstream modelsFile(MathNotation::data()/"ExerciseModels.tsv");
        for(S row;getline(modelsFile,row);){
            if(row.ends_with('\r'))row.pop_back();
            std::istringstream input(row);S id;getline(input,id,'\t');
            for(auto& card:cards)if(card.id==id&&id.find(".ex")!=S::npos){
                auto model=ExerciseAtlas::Model::read(input);
                if(model.valid(card.steps.size()))card.exercise=std::move(model);
            }
        }
        std::erase_if(cards,[](const Card& c){return c.id.find(".ex")!=S::npos&&!c.exercise;});
        auto loadDefinitions=[&](const char* file){
        std::ifstream definitions(MathNotation::data()/file);
        for(S row;getline(definitions,row);){
            if(row.ends_with('\r'))row.pop_back();
            std::istringstream input(row);
            S ids,name,body;
            if(!getline(input,ids,'\t')||!getline(input,name,'\t')||!getline(input,body))continue;
            std::istringstream refs(ids);
            Definition entry{name,body,"",fold(name+" "+body)};
            for(S id;refs>>id;){
                if(entry.first.empty())entry.first=id;
                for(auto& c:cards)if(c.id==id)c.definitions.push_back(dictionary.size());
            }
            dictionary.push_back(std::move(entry));
        }
        };
        for(auto file:{"Definitions.tsv","PresentationDefinitions.tsv","FoundationDefinitions.tsv","TensorDefinitions.tsv","Group12Definitions.tsv","Group34Definitions.tsv","Group56Definitions.tsv","ExerciseDefinitions.tsv"})loadDefinitions(file);
        std::ifstream presets(MathNotation::data()/"Scenes.tsv");
        for(S row;getline(presets,row);){
            if(row.ends_with('\r'))row.pop_back();
            std::istringstream input(row);
            S key,preset;
            getline(input,key,'\t');getline(input,preset,'\t');
            for(auto& c:cards)if(c.id==key){
                c.preset=preset;
                for(S tex;getline(input,tex,';');)c.frames.push_back(tex);
            }
        }
        std::ifstream models(MathNotation::data()/"Models.tsv");
        for(S row;getline(models,row);){
            if(row.ends_with('\r'))row.pop_back();
            std::istringstream input(row);
            S key,model;
            getline(input,key,'\t');getline(input,model,'\t');
            for(auto& c:cards)if(c.id==key){
                c.model=model;
                for(S tex;getline(input,tex,';');)c.labels.push_back(tex);
            }
        }
        std::ifstream details(MathNotation::data()/"Details.tsv");
        for(S row;getline(details,row);){
            if(row.ends_with('\r'))row.pop_back();
            std::istringstream input(row);
            S key;
            getline(input,key,'\t');
            for(auto& c:cards)if(c.id==key){
                for(S field;getline(input,field,'\t');){
                    auto& d=c.details.emplace_back();
                    std::istringstream block(field);
                    S formulas;
                    getline(block,formulas,'#');getline(block,d.note);
                    std::istringstream lines(formulas);
                    for(S tex;getline(lines,tex,';');){
                        auto start=tex.find_first_not_of(' ');
                        if(start!=S::npos)d.lines.push_back(tex.substr(start,tex.find_last_not_of(' ')-start+1));
                    }
                }
            }
        }
        std::erase_if(cards,[](const Card& c){
            return c.model.empty() || c.labels.empty() || c.preset.empty() || c.frames.size()!=c.steps.size() ||
                chapterOf(c)<0 || chapterOf(c)>=int(std::size(chapters)) || number(c)<1 || number(c)>10 ||
                !sections[chapterOf(c)][number(c)-1];
        });
        std::stable_sort(cards.begin(),cards.end(),[](auto& a,auto& b){
            return std::pair(chapterOf(a),number(a))<std::pair(chapterOf(b),number(b));
        });
    }
    static S plain(S title){
        for(const auto& token:{S("\\mathrm{"),S("}"),S("$")})
            for(size_t p;(p=title.find(token))!=S::npos;)title.erase(p,token.size());
        return title;
    }
    bool matchesDefinition(const Card& c,const S& key)const{
        for(auto id:c.definitions)if(dictionary[id].search.find(key)!=S::npos)return true;
        return false;
    }
    void glossary(){
        if(ImGui::Button("Словарь"))ImGui::OpenPopup("##terms");
        auto extent=ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowSize({std::min(550.f,extent.x*.9f),std::min(530.f,extent.y*.8f)});
        if(!ImGui::BeginPopup("##terms"))return;
        if(ImGui::IsWindowAppearing())ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##term","Поиск по всем главам",&termQuery);
        S key=fold(termQuery);
        ImGui::BeginChild("terms");
        bool found=false;
        for(auto& item:dictionary){
            if(item.search.find(key)==S::npos)continue;
            found=true;
            ImGui::TextColored(accent(),"%s",item.first.c_str());
            ImGui::SameLine();
            ImGui::TextWrapped("%s",item.name.c_str());
            MathNotation::paragraph(item.body);
            ImGui::Separator();
        }
        if(!found)ImGui::TextDisabled("Нет совпадений");
        ImGui::EndChild();
        ImGui::EndPopup();
    }
    void prerequisites(const Card& c){
        if(c.definitions.empty())return;
        ImGui::SeparatorText("Определения");
        auto key=fold(query);
        for(auto id:c.definitions){
            auto& item=dictionary[id];
            bool match=!key.empty()&&item.search.find(key)!=S::npos;
            ImGui::SetNextItemOpen(match||item.first==c.id,match?ImGuiCond_Always:ImGuiCond_Once);
            if(ImGui::CollapsingHeader(item.name.c_str())){
                MathNotation::paragraph(item.body);
                if(c.id!=item.first)ImGui::TextDisabled("Впервые в %s",item.first.c_str());
                ImGui::Spacing();
            }
        }
        ImGui::SeparatorText(c.type=="D"?"Разбор":"Доказательство");
    }
    void index(){
        auto combo=[](const char* id,int& v,const char*const* list,int count){
            ImGui::SetNextItemWidth(-1);
            return UiTheme::combo(id,&v,list,count);
        };
        combo("##chapter",chapter,chapters,int(std::size(chapters)));
        combo("##type",kind,types,int(std::size(types)));
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##find","Поиск по главе",&query);
        ImGui::BeginChild("entries");
        S prev,key=fold(query);
        for(int i=0;i<int(cards.size());++i){
            auto& c=cards[i];
            if(chapterOf(c)!=chapter || (kind && typeOf(c)!=kind) ||
                (!key.empty() && fold(c.id+" "+c.reference()+" "+c.title+" "+c.statement).find(key)==S::npos && !matchesDefinition(c,key))) continue;
            if(prev!=c.section){
                prev=c.section;
                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(accent()));
                ImGui::TextWrapped("%s   %s",prev.c_str(),sections[chapter][number(c)-1]);
                ImGui::PopStyleColor();
            }
            ImGui::PushID(i);
            float row=ImGui::GetFontSize()*1.55f;
            float lines=ceilf(ImGui::CalcTextSize(plain(c.title).c_str(),nullptr,false,ImGui::GetContentRegionAvail().x-6).y/ImGui::GetFontSize());
            if(UiTheme::navRow("##scene",current==i,{0,row*lines})){
                current=i;
            }
            ImGui::SameLine(10);
            MathNotation::paragraph(c.title);
            if(ImGui::IsItemHovered()){ImGui::BeginTooltip();ImGui::Text("%s",c.id.c_str());ImGui::TextUnformatted(plain(c.title).c_str());ImGui::EndTooltip();}
            ImGui::PopID();
        }
        if(prev.empty())ImGui::TextDisabled("Нет совпадений");
        ImGui::EndChild();
    }
    static bool hasExample(const Card& c){
        if(c.exercise)return false;
        return c.supplemental || c.id=="II.10.1" || c.id=="II.5.1" || c.id=="II.5.4" || c.id[0]=='A' || c.model=="action" || c.preset=="cyclic" ||
            c.preset=="dihedral" || c.preset=="field" || c.preset=="ring" ||
            c.preset=="polynomial" || c.preset=="map" || c.preset=="subgroup" ||
            c.preset=="exact" || c.preset=="iso" || c.preset=="split" ||
            c.preset=="cokernel" || c.preset=="homology";
    }
    void heading(){
        auto& c=card();
        if(c.exercise)ImGui::TextColored(accent(),"Теорема   ·   Aluffi, упр. %s",c.reference().c_str());
        else ImGui::TextColored(accent(),"%s    %s",c.id.c_str(),types[typeOf(c)]);
        MathNotation::paragraph(c.title);
        if(c.supplemental&&!c.exercise)ImGui::TextColored(ImColor(gold),"Дополнение: Lean не формализовано");
        ImGui::Separator();
    }
public:
    bool open=false;
    StudyAtlas(){load();}
    bool available()const{return !cards.empty();}
    const Card& card()const{return cards.at(current);}
    int frame()const{return card().step;}
    void seek(int step){cards[current].step=std::clamp(step,0,int(card().steps.size())-1);}
    void sidebar(){
        // Two tabs, rather than a single rectangular toggle with ambiguous text.
        float width=ImGui::GetContentRegionAvail().x;
        float half=std::max(40.f,(width-ImGui::GetStyle().ItemSpacing.x)*.5f);
        if(UiTheme::toolButton("Scene list",showIndex,{half,0}))showIndex=true;
        ImGui::SameLine();
        if(UiTheme::toolButton("Construction",!showIndex,{half,0}))showIndex=false;
        ImGui::Separator();
        if(showIndex){
            ImGui::PushFont(MathNotation::reader);
            index();
            ImGui::PopFont();
        }
    }
    bool browsing()const{return showIndex;}
    void showConstruction(){showIndex=false;}
    int parameter()const{
        auto& c=card();
        return c.preset=="map"?c.multiplier:c.element;
    }
    bool editParameter(){
        auto& c=cards[current];
        if(!c.example||c.model=="action")return false;
        int maximum=c.preset=="map"?2:c.preset=="field"?4:
            c.preset=="cyclic"||c.preset=="ring"||c.preset=="polynomial"?5:0;
        if(!maximum)return false;
        ImGui::SetNextItemWidth(-1);
        return ImGui::SliderInt("##parameter",c.preset=="map"?&c.multiplier:&c.element,
            0,maximum,c.preset=="map"?"k = %d":"a = %d",ImGuiSliderFlags_AlwaysClamp);
    }
    void navigate(){
        auto& c=cards[current];
        auto& step=c.step;
        ImGui::BeginDisabled(step==0);
        if(UiTheme::toolButton("<##prev"))--step;
        ImGui::EndDisabled();
        ImGui::SameLine();ImGui::Text("%s   %d/%d",card().reference().c_str(),step+1,int(card().steps.size()));
        ImGui::SameLine();ImGui::BeginDisabled(step+1>=int(card().steps.size()));
        if(UiTheme::toolButton(">##next"))++step;
        ImGui::EndDisabled();
        if(hasExample(c)){
            if(ImGui::GetContentRegionAvail().x>110)ImGui::SameLine();
            if(UiTheme::primaryButton(c.example?"General case":"Try example"))c.example=!c.example;
        }
    }
    enum Reading {Proof,Lean,Formulae};
    void panel(Reading mode){
        ImGui::PushID(int(mode));
        ImGui::PushFont(MathNotation::reader);
        auto& c=cards[current];
        bool available=c.details.size()==c.steps.size();
        if((mode==Proof||mode==Formulae)&&available)ImGui::Checkbox("Развёрнуто",&expanded);
        if(mode==Proof){
            if(available&&ImGui::GetContentRegionAvail().x>222)ImGui::SameLine();
            glossary();
        }
        bool full=expanded&&available;
        ImGui::BeginChild(full&&(mode==Proof||mode==Formulae)?"reader-full":"reader");
        auto& step=c.step;
        auto& seen=*ImGui::GetStateStorage()->GetIntRef(ImGui::GetID("lastStep"),0);
        const int before=step;
        bool follow=(mode==Proof||mode==Formulae)&&seen!=before;
        seen=before;
        auto focusStep=[&](int i){
            if(follow && before==i){
                if(!i&&!c.exercise)ImGui::SetScrollY(0);
                else ImGui::SetScrollHereY(.12f);
            }
        };
        heading();
        if(mode==Proof){
            MathNotation::paragraph(c.statement);
            prerequisites(c);
            for(int i=0;i<int(c.steps.size());++i){
                ImGui::PushID(i);
                if(UiTheme::textRow("##step",("Шаг "+std::to_string(i+1)).c_str(),i==step))step=i;
                focusStep(i);
                MathNotation::paragraph(c.steps[i]);
                if(full){
                    for(auto& line:c.details[i].lines)MathNotation::expression(line,20);
                    if(!c.details[i].note.empty())MathNotation::paragraph(c.details[i].note);
                    ImGui::Spacing();
                }else if(i==step)MathNotation::expression(c.frames[i],19);
                ImGui::PopID();
            }
        }else if(mode==Lean&&c.supplemental){
            ImGui::TextWrapped("Формализация Lean для этого дополнения ещё не добавлена. Приведённые в разделе «Шаги» пояснения и конечные проверки не являются машинным доказательством общего результата.");
        }else if(mode==Lean){
            if(ImGui::Button("Копировать"))ImGui::SetClipboardText(c.code.c_str());
            ImGui::SameLine();
            if(ImGui::Button("Весь Atlas.lean"))ImGui::SetClipboardText(source.c_str());
            ImGui::TextWrapped("Формализация определения, результата или ключевого шага.");
            ImGui::PushStyleColor(ImGuiCol_ChildBg,UiTheme::current().base);
            ImGui::BeginChild("code",{},true,ImGuiWindowFlags_HorizontalScrollbar);
            std::istringstream lines(c.code);
            for(S l;getline(lines,l);)ImGui::TextColored(ImColor(l.starts_with("theorem")?green:l.starts_with("def")||l.starts_with("structure")?blue:white),"%s",l.c_str());
            ImGui::EndChild();
            ImGui::PopStyleColor();
        }else{
            if(!full)MathNotation::paragraph(c.statement);
            for(int i=0;i<int(c.frames.size());i++){
                ImGui::PushID(i);
                int row=0;
                auto formula=[&](const S& line){
                    ImGui::PushID(row++);
                    auto p=ImGui::GetCursorScreenPos();
                    if(UiTheme::navRow("##formula",step==i,{0,40}))step=i;
                    if(row==1)focusStep(i);
                    ImGui::SetCursorScreenPos(p);
                    MathNotation::expression(line,23);
                    ImGui::PopID();
                };
                if(full){
                    for(auto& line:c.details[i].lines)formula(line);
                    ImGui::Separator();
                }else formula(c.frames[i]);
                ImGui::PopID();
            }
        }
        ImGui::EndChild();
        ImGui::PopID();
        ImGui::PopFont();
    }
};
