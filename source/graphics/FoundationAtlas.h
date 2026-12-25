#pragma once
#include "AtlasSemantics.h"
#include "CategoryDiagram.h"

// Aluffi VIII.1 supplements: original editable examples. Arbitrary categories
// and symbolic arrows are schematic; validation uses actual finite records
// and equality of current finite map tables, never an inferred Lean proof.
namespace FoundationAtlas {
using namespace AtlasSemantics;
struct Built {
    AtlasSemantics::Scene scene;
    CategoryDiagram::Records categories;
};
inline void functor(Built& b,const CategoryDiagram::Category& c,const Map& objects,const Map& arrows,
                    S name="F",Morph target=Morph::Function,int categoryIndex=-1){
    if(categoryIndex<0){categoryIndex=int(b.categories.categories.size());b.categories.categories.push_back(c);}
    auto f=CategoryDiagram::createFunctor(b.categories.categories.at(categoryIndex),categoryIndex);
    f.name=std::move(name);f.target=target;f.objects=objects;f.arrows=arrows;
    b.categories.functors.push_back(std::move(f));
}
inline int set(AtlasSemantics::Scene& s,S name,int size,float x,float y,S letter="x"){
    std::vector<S> labels;for(int i=0;i<size;++i)labels.push_back(letter+"_{"+std::to_string(i)+"}");
    return s.carrier(std::move(name),std::move(labels),x,y);
}
inline int obj(AtlasSemantics::Scene& s,S name,float x,float y){return s.symbol(std::move(name),Form::Category,x,y,Structure::Group);}
inline int idArrow(AtlasSemantics::Scene& s,int a,S name,Morph category=Morph::Function){
    int k=s.w.link(a,a,{},true,category);s.edges[k]=std::move(name);return k;
}
inline int formal(AtlasSemantics::Scene& s,int a,int b,S name){return s.map(a,b,std::move(name),{},Relation::Map,Morph::Formal);}
inline int arrow(AtlasSemantics::Scene& s,bool finite,int a,int b,S name,Map values={},Morph category=Morph::Function){
    return finite?s.map(a,b,std::move(name),std::move(values),Relation::Map,category):formal(s,a,b,std::move(name));
}
inline Built functors(bool finite){
    Built b;auto& s=b.scene;
    int a=obj(s,"A",.10f,.20f),c=obj(s,"B",.50f,.20f),d=obj(s,"C",.90f,.20f);
    int f=formal(s,a,c,"f"),g=formal(s,c,d,"g");
    int h=s.composite(f,g,"g\\circ f");
    int A=finite?set(s,"F(A)",2,.10f,.75f,"a"):obj(s,"F(A)",.10f,.75f);
    int B=finite?set(s,"F(B)",3,.50f,.75f,"b"):obj(s,"F(B)",.50f,.75f);
    int C=finite?set(s,"F(C)",2,.90f,.75f,"c"):obj(s,"F(C)",.90f,.75f);
    int ff=arrow(s,finite,A,B,"F(f)",{0,2}),gg=arrow(s,finite,B,C,"F(g)",{1,1,0});
    int comp=s.composite(ff,gg,"F(g)\\circ F(f)");
    int direct=arrow(s,finite,A,C,"F(g\\circ f)",{1,0});
    int ia=idArrow(s,A,"1_{F(A)}",finite?Morph::Function:Morph::Formal),fi=s.composite(ia,ff,"F(f)\\circ 1");
    if(finite)functor(b,CategoryDiagram::preset(5),{A,B,C},{ff,gg});
    s.step({f,g,ff,gg},"Верхний ряд — формальные объекты и стрелки индексной категории, нижний — их образы. В конечном примере назначения доступны в Categories.");
    s.compare(fi,ff,finite?"Тождество на F(A) проверяется на всех элементах конечного носителя.":"Сохранение тождества и типов стрелок является условием функтора.",finite);
    s.compare(comp,direct,finite?"Две конечные таблицы совпадают. Категорийный редактор вычисляет образ составной стрелки из назначенных генераторов; независимую проверочную таблицу F(gf) можно редактировать.":"Композиция образов должна совпадать с образом композиции. Схема общего случая.",finite);
    return b;
}
inline Built forgetful(bool finite){
    Built b;auto& s=b.scene;
    int A,B,C;
    if(finite){
        A=s.object({Kind::Cyclic,6,1},"C_6",.10f,.46f);
        B=s.object({Kind::Cyclic,3,1},"C_3",.50f,.46f);
        C=s.object({Kind::Cyclic,3,1},"C_3'",.90f,.46f);
    }else{
        A=s.symbol("G",Form::Group,.10f,.46f,Structure::Group);
        B=s.symbol("H",Form::Group,.50f,.46f,Structure::Group);
        C=s.symbol("K",Form::Group,.90f,.46f,Structure::Group);
    }
    int f=arrow(s,finite,A,B,"f",{0,1,2,0,1,2},Morph::Group);
    int g=arrow(s,finite,B,C,"g",{0,2,1},Morph::Group);
    int h=s.composite(f,g,"g\\circ f");
    if(finite){
        functor(b,CategoryDiagram::preset(5),{A,B,C},{f,g},"F",Morph::Group);
        functor(b,b.categories.categories.front(),{A,B,C},{f,g},"UF",Morph::Function,0);
    }
    // Same objects and arrows in the actual graph; category F and UF are
    // both views of those IDs. No duplicate copy of the carrier to go stale.
    int direct=finite?s.map(A,C,"U(g)\\circ U(f)",{0,2,1,0,2,1}):formal(s,A,C,"U(g)\\circ U(f)");
    s.step({f},"Забывание не создаёт новый носитель: объект группы и его лежащее в основе множество используют одни и те же элементы.");
    s.step({f,g},finite?"В редакторе Categories сравните F:J→Grp и UF:J→Set. Обе записи ссылаются на те же реальные стрелки.":"Функцию гомоморфизма можно рассматривать без требования сохранять групповую операцию.");
    s.compare(h,direct,finite?"Проверочная функция имеет ту же таблицу; изменение исходных стрелок изменит композит и результат сравнения.":"Составная функция та же после забывания структуры.",finite);
    return b;
}
inline std::vector<S> homLabels(int n,int m){
    int count=1;for(int i=0;i<n;++i)count*=m;
    std::vector<S> labels;
    for(int k=0;k<count;++k){int a=k;S text="(";
        for(int i=0;i<n;++i){if(i)text+=",";text+=std::to_string(a%m);a/=m;}labels.push_back(text+")");}
    return labels;
}
inline Map precompose(const Map& f,int targetSize,int testSize){
    int count=1;for(int i=0;i<targetSize;++i)count*=testSize;
    Map image;
    for(int k=0;k<count;++k){
        int value=k;Map h(targetSize);for(int& y:h){y=value%testSize;value/=testSize;}
        int code=0,base=1;for(int x:f){code+=h[x]*base;base*=testSize;}image.push_back(code);
    }
    return image;
}
inline Built contravariant(bool finite){
    Built b;auto& s=b.scene;
    int a=finite?set(s,"A",2,.10f,.20f,"a"):obj(s,"A",.10f,.20f);
    int c=finite?set(s,"B",3,.50f,.20f,"b"):obj(s,"B",.50f,.20f);
    int d=finite?set(s,"C",2,.90f,.20f,"c"):obj(s,"C",.90f,.20f);
    int f=arrow(s,finite,a,c,"f",{0,2}),g=arrow(s,finite,c,d,"g",{1,1,0});
    int h=s.composite(f,g,"g\\circ f");
    auto homSet=[&](S label,int n,float x){
        return finite?s.carrier(std::move(label),homLabels(n,2),x,.76f):obj(s,std::move(label),x,.76f);
    };
    int A=homSet("\\mathrm{Hom}(A,T)",2,.10f),B=homSet("\\mathrm{Hom}(B,T)",3,.50f),C=homSet("\\mathrm{Hom}(C,T)",2,.90f);
    int p=arrow(s,finite,B,A,"f^*",precompose({0,2},3,2)),q=arrow(s,finite,C,B,"g^*",precompose({1,1,0},2,2));
    int comp=s.composite(q,p,"f^*\\circ g^*"),
        direct=arrow(s,finite,C,A,"(g\\circ f)^*",precompose({1,0},2,2));
    if(finite){
        auto op=CategoryDiagram::preset(5);op.name="J^{op}";op.objects={"C","B","A"};op.generators={{"g^*",0,1},{"f^*",1,2}};
        functor(b,op,{C,B,A},{q,p},"\\mathrm{Hom}(-,T)");
    }
    s.step({f,g,p,q},finite?"T — двухэлементное множество; элементы Hom представлены полными кортежами значений функций.":"Каждый элемент Hom(X,T) — морфизм X→T, а не произвольное число.");
    s.step({f,p,g,q},"Предкомпозиция h↦h∘f меняет направление. Конечные таблицы образов вычислены из исходных f,g при построении; последующее редактирование таблиц независимо.");
    s.compare(comp,direct,finite?"Равенство двух таблиц проверяется на всех функциях C→T. Здесь проверяется текущая диаграмма Hom, не автоматическое обновление её отредактированных исходных таблиц.":"Для любого h ассоциативность композиции даёт требуемую формулу.",finite);
    (void)h;return b;
}
inline Built equivalence(bool finite){
    Built b;auto& s=b.scene;
    if(!finite){
        int a=obj(s,"\\mathcal C",.20f,.30f),d=obj(s,"\\mathcal D",.80f,.30f);
        int f=formal(s,a,d,"F"),g=formal(s,d,a,"G");
        int x=obj(s,"\\mathrm{Hom}_{\\mathcal C}(A,B)",.18f,.76f),y=obj(s,"\\mathrm{Hom}_{\\mathcal D}(FA,FB)",.82f,.76f);
        int h=formal(s,x,y,"F_{A,B}");
        int gf=s.composite(f,g,"GF"),fg=s.composite(g,f,"FG");
        s.step({h},"Полнота и верность требуют биекции на каждом Hom-множестве.");
        s.step({f},"Существенная сюръективность требует не равенства, а изоморфизма любого объекта D с образом некоторого C.");
        s.step({gf,fg},"Квазиобратимость GF≅1 и FG≅1 задаётся естественными изоморфизмами, не обычным равенством. Здесь критерий показан схематически.");
    }else{
        auto j=CategoryDiagram::preset(5);j.name="J";j.objects={"0","1","2"};
        auto k=j;k.name="K";k.objects={"A","B","C"};k.generators[0].name="u";k.generators[1].name="v";
        b.categories.categories={j,k};
        auto jt=CategoryDiagram::build(j),kt=CategoryDiagram::build(k);
        auto forward=CategoryDiagram::createFunctor(j,0);forward.name="F";forward.targetIndex=1;forward.objects={1,2,3};
        forward.arrows={kt.generators[0]+1,kt.generators[1]+1};
        auto reverse=CategoryDiagram::createFunctor(k,1);reverse.name="G";reverse.targetIndex=0;reverse.objects={1,2,3};
        reverse.arrows={jt.generators[0]+1,jt.generators[1]+1};
        b.categories.functors={forward,reverse};
        std::vector<S> ja,ka;for(auto& path:jt.arrows)ja.push_back(path.name);for(auto& path:kt.arrows)ka.push_back(path.name);
        int o=s.carrier("\\mathrm{Ob}(J)",j.objects,.15f,.23f),p=s.carrier("\\mathrm{Ob}(K)",k.objects,.85f,.23f);
        int m=s.carrier("\\mathrm{Mor}(J)",ja,.15f,.73f),n=s.carrier("\\mathrm{Mor}(K)",ka,.85f,.73f);
        int f=s.map(o,p,"F_0",{0,1,2}),g=s.map(p,o,"G_0",{0,1,2});
        CategoryDiagram::Status sf,sg;auto F=CategoryDiagram::categoryImages(j,k,forward,sf),G=CategoryDiagram::categoryImages(k,j,reverse,sg);
        int ff=s.map(m,n,"F_1",*F),gg=s.map(n,m,"G_1",*G);
        int fg=s.composite(ff,gg,"G_1F_1"),im=idArrow(s,m,"1_{\\mathrm{Mor}(J)}");
        int go=s.composite(g,f,"F_0G_0"),io=idArrow(s,p,"1_{\\mathrm{Ob}(K)}");
        s.step({ff,gg},"Конкретный частный случай эквивалентности — изоморфизм двух конечных категорий-путей. В Categories доступны J,K,F,G и проверка таблиц композиций.");
        s.compare(go,io,"На множестве объектов F и G взаимно обратны; значит каждый объект K буквально имеет прообраз. Таблицы отображений соответствуют исходным назначениям; изменения назначения F/G проверяйте в Categories.",true);
        s.compare(fg,im,"На множестве морфизмов композиция отображений — тождество. Это сильнее общей эквивалентности; вычисления относятся к этим конечным категориям.",true);
    }
    return b;
}
inline Built limits(bool finite,bool colimit){
    Built b;auto& s=b.scene;
    auto cat=CategoryDiagram::preset(colimit?3:2);cat.name="J";
    Map os;
    if(colimit){
        os={finite?set(s,"F(0)",2,.50f,.14f,"a"):s.symbol("F(0)",Form::Set,.50f,.14f),
            finite?set(s,"F(1)",3,.14f,.38f,"b"):s.symbol("F(1)",Form::Set,.14f,.38f),
            finite?set(s,"F(2)",3,.86f,.38f,"c"):s.symbol("F(2)",Form::Set,.86f,.38f)};
    }else{
        os={finite?set(s,"F(0)",3,.14f,.58f,"a"):s.symbol("F(0)",Form::Set,.14f,.58f),
            finite?set(s,"F(1)",2,.86f,.58f,"b"):s.symbol("F(1)",Form::Set,.86f,.58f),
            finite?set(s,"F(2)",2,.50f,.86f,"c"):s.symbol("F(2)",Form::Set,.50f,.86f)};
    }
    Map fs;
    for(size_t j=0;j<cat.generators.size();++j){
        auto e=cat.generators[j];
        S label="F("+e.name+")";int id=finite?s.map(os[e.from],os[e.to],label,colimit?(j?Map{1,1}:Map{0,1}):(j?Map{1,0}:Map{0,1,1})):
            s.map(os[e.from],os[e.to],label);
        fs.push_back(id);
    }
    functor(b,cat,os,fs);
    FiniteDiagram::Diagram diag{os,{}};
    std::vector<S> labels;for(int x:os)labels.push_back(s.nodes.at(x));
    for(size_t j=0;j<fs.size();++j){auto e=cat.generators[j];diag.edges.push_back({e.from,e.to,fs[j]});}
    auto result=colimit?FiniteDiagram::buildColimit(s.w,diag,Morph::Function,labels):FiniteDiagram::buildLimit(s.w,diag,Morph::Function,labels);
    int L=result.object;s.nodes[L]=colimit?"\\mathrm{colim} F":"\\lim F";
    s.w.objects.at(L).x=.50f;s.w.objects.at(L).y=colimit?.65f:.34f;
    for(size_t j=0;j<result.arrows.size();++j)s.edges[result.arrows[j]]=(colimit?S("i_{"):S("p_{"))+std::to_string(j)+"}";
    int T=finite?set(s,"T",2,.50f,colimit?.92f:.07f,"t"):s.symbol("T",Form::Set,.50f,colimit?.92f:.07f);
    Map legs;
    std::vector<Map> tables=colimit?std::vector<Map>{{0,0},{0,0,1},{1,0,1}}:std::vector<Map>{{0,1},{1,0},{0,1}};
    for(size_t j=0;j<os.size();++j){
        int f=finite?s.map(colimit?os[j]:T,colimit?T:os[j],"t_{"+std::to_string(j)+"}",tables[j]):
            s.map(colimit?os[j]:T,colimit?T:os[j],"t_{"+std::to_string(j)+"}");
        legs.push_back(f);
    }
    auto mediator=FiniteDiagram::universal(s.w,L,legs);
    if(!mediator)throw std::runtime_error("Authored cone does not induce a mediator");
    int u=FiniteDiagram::addMediator(s.w,*mediator);s.edges[u]="u";
    s.step(result.arrows,finite?"Редактор Categories содержит реальный конечный функтор; предельный объект и канонические стрелки построены из его таблиц.":"Схема в Set; универсальность записана символически. В произвольной категории предел/копредел может не существовать.");
    int i=0,j=colimit?1:2;
    int comp=colimit?s.composite(fs[0],result.arrows[1],"i_1\\circ F(a)"):s.composite(result.arrows[0],fs[0],"F(a)\\circ p_0");
    s.compare(comp,result.arrows[colimit?i:j],finite?"Совместимость проверяется по всей конечной таблице.":"Один из определяющих треугольников схемы.",finite);
    int composed=colimit?s.composite(result.arrows[0],u,"u\\circ i_0"):s.composite(u,result.arrows[0],"p_0\\circ u");
    s.compare(composed,legs[0],finite?"Медиатор вычислен из полного семейства стрелок; существование и единственность для этого конечного конуса проверены моделью. Измените исходную карту, чтобы увидеть отсоединение старого результата.":"Пунктирный медиатор обозначает универсальное условие; для символических данных он не сертифицирован.",finite);
    return b;
}
inline Built natural(bool finite,bool iso){
    Built b;auto& s=b.scene;
    int A=finite?set(s,"F(A)",2,.15f,.18f,"a"):obj(s,"F(A)",.15f,.18f);
    int B=finite?set(s,"F(B)",3,.85f,.18f,"b"):obj(s,"F(B)",.85f,.18f);
    int C=finite?set(s,"G(A)",iso?2:3,.15f,.81f,"c"):obj(s,"G(A)",.15f,.81f);
    int D=finite?set(s,"G(B)",iso?3:2,.85f,.81f,"d"):obj(s,"G(B)",.85f,.81f);
    Map ff{0,2},gg=iso?Map{0,1}:Map{0,0,1},etaA=iso?Map{1,0}:Map{0,2},etaB=iso?Map{1,2,0}:Map{0,1,1};
    int f=arrow(s,finite,A,B,"F(f)",ff),g=arrow(s,finite,C,D,"G(f)",gg);
    int e=arrow(s,finite,A,C,"\\eta_A",etaA),h=arrow(s,finite,B,D,"\\eta_B",etaB);
    int l=s.composite(e,g,"G(f)\\circ\\eta_A"),r=s.composite(f,h,"\\eta_B\\circ F(f)");
    if(finite){
        CategoryDiagram::Category c;c.name="J";c.objects={"A","B"};c.generators={{"f",0,1}};
        functor(b,c,{A,B},{f},"F");functor(b,c,{C,D},{g},"G",Morph::Function,0);
    }
    if(!iso){
        s.step({e,h},"Компоненты сопоставлены индексным объектам A и B; редактор Categories хранит обе конечные диаграммы F,G в примере.");
        s.step({e,g,f,h},"Две дороги между F(A) и G(B) составлены из реальных стрелок.");
        s.compare(l,r,finite?"Квадрат проверяется на каждом элементе F(A); редактирование любой компоненты пересчитывает композиты и показывает несовпадение.":"Коммутативность этого квадрата — условие естественности для каждой стрелки.",finite);
    }else{
        s.compare(l,r,finite?"Проверка естественности преобразования на двух элементах F(A).":"Естественность исходного преобразования.",finite);
        int ea=arrow(s,finite,C,A,"\\eta_A^{-1}",{1,0}),eb=arrow(s,finite,D,B,"\\eta_B^{-1}",{2,0,1});
        int u=s.composite(e,ea,"\\eta_A^{-1}\\circ\\eta_A"),i=idArrow(s,A,"1_{F(A)}",finite?Morph::Function:Morph::Formal);
        s.compare(u,i,finite?"В этом шаге проверяется левая обратная компоненты A. Обе обратные таблицы заданы отдельно; свойства каждой стрелки доступны в Properties.":"Обратимость каждой компоненты.",finite);
        int il=s.composite(ea,f,"F(f)\\circ\\eta_A^{-1}"),ir=s.composite(g,eb,"\\eta_B^{-1}\\circ G(f)");
        s.compare(il,ir,finite?"Обратный квадрат тоже проверен по всему носителю G(A).":"Из равенства в исходном квадрате и обратимости компонент следует обратный квадрат.",finite);
    }
    return b;
}
inline std::optional<Built> build(const S& id,bool example){
    if(id=="VIII.1.1")return functors(example);
    if(id=="VIII.1.2a")return forgetful(example);
    if(id=="VIII.1.2b")return contravariant(example);
    if(id=="VIII.1.3")return equivalence(example);
    if(id=="VIII.1.4a")return limits(example,false);
    if(id=="VIII.1.4b")return limits(example,true);
    if(id=="VIII.1.5a")return natural(example,false);
    if(id=="VIII.1.5b")return natural(example,true);
    return {};
}
inline bool supported(const S& id){
    return id=="VIII.1.1"||id=="VIII.1.2a"||id=="VIII.1.2b"||id=="VIII.1.3"||
        id=="VIII.1.4a"||id=="VIII.1.4b"||id=="VIII.1.5a"||id=="VIII.1.5b";
}
}
