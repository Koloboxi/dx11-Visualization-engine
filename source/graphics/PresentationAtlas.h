#pragma once
#include "AtlasSemantics.h"
#include "GroupConstructions.h"

namespace PresentationAtlas {
using namespace Algebra;
using S=std::string;
inline bool supported(const S& id){
    return id=="II.5.5"||id=="II.7.5"||id=="II.7.6"||id=="II.7.7";
}
inline AtlasSemantics::Scene build(const S& id,bool example){
    AtlasSemantics::Scene s;
    bool hom=id=="II.5.5",definition=id=="II.7.5",dihedral=id=="II.7.7";
    auto abstractGroup=[&](S name,float x,float y){return s.symbol(name,Form::Group,x,y,Structure::Group);};
    auto rule=[&](int a,int b,S name,Morph category=Morph::Group,Relation relation=Relation::Map){
        int k=s.w.byRule(a,b,category,{});s.edges[k]=name;s.w.arrows.at(k).relation=relation;return k;
    };
    int basis=example?s.carrier("S",{"a","b"},.14f,.22f):s.symbol(dihedral?"\\{a,b\\}":"S",Form::Set,.14f,.22f);
    int inc=s.w.freeGroup(basis),free=s.w.arrows.at(inc).to;
    s.nodes[free]="F(S)";s.edges[inc]="j";
    auto& F=s.w.objects.at(free);F.x=.5f;F.y=.22f;
    if(hom){
        int target=example?s.object({Kind::Dihedral,3,2},"D_3",.84f,.22f):abstractGroup("H",.84f,.22f);
        int u=example?s.map(basis,target,"u",{1,3}):rule(basis,target,"u",Morph::Function);
        int ext=rule(free,target,"\\widehat{u}");
        if(example)s.w.arrows.at(ext).columns=GroupConstructions::extension(s.w,free,u)->columns;
        S lhs="\\mathrm{Hom}_{Grp}(F(S),H)",rhs="\\mathrm{Hom}_{Set}(S,UH)";
        if(example){lhs="\\mathrm{Hom}_{Grp}(F(S),D_3)";rhs="\\mathrm{Hom}_{Set}(S,UD_3)";}
        int l,r,restrictMap,extendMap;
        if(!example){
            l=s.symbol(lhs,Form::Set,.25f,.76f);r=s.symbol(rhs,Form::Set,.75f,.76f);
            restrictMap=rule(l,r,"j^*",Morph::Function);extendMap=rule(r,l,"E",Morph::Function);
        }else{
            std::vector<S> labels;Map index;
            for(int i=0;i<6;i++)for(int j=0;j<6;j++){
                labels.push_back("("+s.w.objects.at(target).label(i)+","+s.w.objects.at(target).label(j)+")");
                index.push_back(int(index.size()));
            }
            l=s.carrier(lhs,labels,.25f,.76f);r=s.carrier(rhs,labels,.75f,.76f);
            restrictMap=s.map(l,r,"j^*",index);extendMap=s.map(r,l,"E",index);
        }
        s.step({inc,ext,restrictMap},"Ограничение запоминает значения на буквах.");
        s.step({u,ext,extendMap},"Продолжение вычисляет произведение образов букв.");
        s.step({restrictMap,extendMap},example?"Обе стороны индексируются 36 парами образов.":"Ограничение и продолжение взаимно обратны.");
        return s;
    }
    int quotient;
    if(example){
        auto g=GroupConstructions::presented(2,GroupConstructions::parseRelations("a^3,b^2,baba",2));
        quotient=s.object(g,"\\langle a,b\\mid a^3,b^2,baba\\rangle",.77f,.64f);
    }else quotient=abstractGroup(dihedral?"P_n":"F(S)/N",.77f,.64f);
    int q=rule(free,quotient,"q",Morph::Group,Relation::Projection);
    auto& p=s.w.objects.at(quotient);
    if(example)for(int x:p.presentedGenerators)s.w.arrows.at(q).columns.push_back({x});
    if(definition){
        int n=abstractGroup(GroupConstructions::normalClosureLabel("R","F(S)"),.23f,.65f);
        int inclusion=rule(n,free,"i",Morph::Group,Relation::Inclusion);
        auto& f=s.w.arrows.at(inclusion);
        f.representatives=example?std::vector<std::pair<S,S>>{{"r_1","a^3"},{"r_2","b^2"},{"r_3","baba"}}:
            std::vector<std::pair<S,S>>{{"r","r"},{"wrw^{-1}","wrw^{-1}"}};
        s.step({inc},"Буквы порождают свободную группу.");
        s.step({inclusion},"В ядро входят реляторы и все их сопряжённые.");
        s.step({inclusion,q},example?"В факторе остаётся шесть элементов.":"Каждый релятор переходит в единицу.");
        return s;
    }
    int h=example?s.object(dihedral?Group{Kind::Dihedral,3,2}:Group{Kind::Cyclic,2,1},
        dihedral?"D_3":"C_2",.22f,.81f):abstractGroup(dihedral?"D_n":"H",.22f,.81f);
    Map images=dihedral?Map{1,3}:Map{0,1};
    int u=example?s.map(basis,h,"u",images):rule(basis,h,"u",Morph::Function);
    int lifted=rule(free,h,"\\widehat{u}");
    if(example)s.w.arrows.at(lifted).columns=GroupConstructions::extension(s.w,free,u)->columns;
    int factor=example?s.map(quotient,h,"h",extend(p,s.w.objects.at(h),p.presentedGenerators,images),
                        Relation::Map,Morph::Group):rule(quotient,h,"h");
    if(dihedral){
        s.step({u,lifted,factor},"Поворот и отражение удовлетворяют соотношениям.");
        s.step({q},example?"Шесть нормальных форм: 1, a, b, aa, ab, aab.":"Переносим отражения вправо.");
        s.step({factor},example?"Проверьте биекцию по таблице гомоморфизма.":"У каждой симметрии единственная нормальная форма.");
    }else{
        s.step({u,inc,lifted},"Продолжение по свободе фиксирует все значения на словах.");
        s.step({q,lifted},"Реляторы должны перейти в единицу.");
        s.step({q,lifted,factor},example?"Образ отражения порождает C₂, а все повороты лежат в ядре.":"Спуск на фактор единственен.");
    }
    return s;
}
}
