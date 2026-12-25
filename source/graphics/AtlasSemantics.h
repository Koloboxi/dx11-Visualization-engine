// Atlas constructions are authored against the same editable Workspace as the
// sandbox. Neither selection bindings nor mathematical witnesses depend on ImGui.
#pragma once
#include "Algebra.h"
#include <array>
#include <functional>

namespace AtlasSemantics {
using namespace Algebra;
using S=std::string;
enum class Evidence { Schematic, Numerical, Exact, Unchecked, Mismatch };
struct Step {
    Map arrows;
    S witness;
    Evidence evidence=Evidence::Schematic;
    // Exact equality is determined from the *current* total finite maps.
    std::pair<int,int> equality{};
    Evidence status(const Workspace& w)const{
        for(auto id:arrows)if(!w.arrows.contains(id))return Evidence::Unchecked;
        if(!equality.first)return evidence;
        auto a=w.arrows.find(equality.first),b=w.arrows.find(equality.second);
        if(a==w.arrows.end()||b==w.arrows.end())return Evidence::Unchecked;
        auto& f=a->second;auto& g=b->second;
        if(f.from!=g.from||f.to!=g.to||!w.objects.contains(f.from)||w.objects.at(f.from).abstract()||
           int(f.image.size())!=w.objects.at(f.from).size()||g.image.size()!=f.image.size())return Evidence::Unchecked;
        return f.image==g.image?Evidence::Exact:Evidence::Mismatch;
    }
};
inline const char* caption(Evidence e){
    switch(e){
        case Evidence::Mismatch:return "Не совпадает: таблицы дают разные значения";
        case Evidence::Exact:return "Точно: равенство на всём конечном носителе";
        case Evidence::Numerical:return "Численный пример, не доказательство";
        case Evidence::Schematic:return "Схема общего случая";
        default:return "Соответствие не проверено";
    }
}
struct Scene {
    Workspace w;
    std::map<int,S> nodes,edges;
    std::vector<Step> steps;
    int object(Group g,S label,float x,float y){
        int id=w.add(std::move(g));auto& n=w.objects.at(id);n.x=x;n.y=y;
        nodes[id]=std::move(label);return id;
    }
    int symbol(S label,Form form,float x,float y,Structure type=Structure::Set){
        Group g{Kind::Abstract,1,1};g.form=form;g.structure=type;
        return object(std::move(g),std::move(label),x,y);
    }
    int carrier(S label,std::vector<S> values,float x,float y){
        Group g{Kind::Cyclic,int(values.size()),1};g.structure=Structure::Set;
        g.labels=std::move(values);g.alias="Finite set";return object(std::move(g),std::move(label),x,y);
    }
    int residue(int n,float x,float y,bool module=false){
        Group g{Kind::Cyclic,n,1};g.structure=module?Structure::Module:Structure::Ring;
        g.form=module?Form::Module:Form::Ring;g.scalars=module?n:0;
        S name="\\mathbb{Z}/"+std::to_string(n);
        g.alias=(module?"Module Z/":"Ring Z/")+std::to_string(n);
        return object(std::move(g),name,x,y);
    }
    int map(int a,int b,S tex,Map values={},Relation r=Relation::Map,Morph m=Morph::Function){
        int k=w.link(a,b,std::move(values),false,m);w.arrows.at(k).relation=r;
        edges[k]=std::move(tex);return k;
    }
    int composite(int f,int g,S tex){int k=w.combine(f,g);edges[k]=std::move(tex);return k;}
    int table(int a,int b,S tex,std::function<int(int)> fun,Relation r=Relation::Map,Morph m=Morph::Function){
        Map vals;for(int i=0;i<w.objects.at(a).size();++i)vals.push_back(fun(i));
        return map(a,b,std::move(tex),std::move(vals),r,m);
    }
    void pairs(int k,std::initializer_list<std::pair<S,S>> rows){w.arrows.at(k).representatives=rows;}
    void step(Map k,S note,Evidence e=Evidence::Schematic){steps.push_back({std::move(k),std::move(note),e});}
    void compare(int a,int b,S note,bool finite){
        step({a,b},std::move(note));if(finite)steps.back().equality={a,b};
    }
};
inline Scene opposite(){
    Scene s;
    auto row=[&](float y,bool op){
        int a=s.symbol("A",Form::Category,.14f,y),b=s.symbol("B",Form::Category,.50f,y);
        int c=s.symbol("C",Form::Category,.86f,y);
        int f=s.map(op?b:a,op?a:b,op?"f^{op}":"f",{},Relation::Map,Morph::Formal);
        int g=s.map(op?c:b,op?b:c,op?"g^{op}":"g",{},Relation::Map,Morph::Formal);
        int h=op?s.composite(g,f,"f^{op}g^{op}"):s.composite(f,g,"gf");
        return std::array<int,3>{f,g,h};
    };
    auto u=row(.27f,false),v=row(.75f,true);
    s.step({u[0],v[0]},"Те же объекты; стрелке A → B соответствует B → A.");
    s.step({v[1],v[0]},"В нижнем ряду сначала gᵒᵖ, затем fᵒᵖ.");
    s.step({u[2],v[2]},"Обращение композита меняет порядок. Ряды принадлежат разным категориям.");
    return s;
}
inline Scene cancellation(){
    Scene s;auto obj=[&](S name,float x){return s.symbol(name,Form::Category,x,.50f);};
    int t=obj("T",.08f),a=obj("A",.36f),b=obj("B",.64f),z=obj("Z",.92f);
    auto arr=[&](int i,int j,S label){return s.map(i,j,label,{},Relation::Map,Morph::Formal);};
    int u=arr(t,a,"u"),v=arr(t,a,"v"),f=arr(a,b,"f"),p=arr(b,z,"u"),q=arr(b,z,"v");
    int fu=s.composite(u,f,"fu"),fv=s.composite(v,f,"fv"),pf=s.composite(f,p,"uf"),qf=s.composite(f,q,"vf");
    s.step({fu,fv,f,u,v},"Моно: для любой пары T → A из fu = fv следует u = v.");
    s.step({pf,qf,f,p,q},"Эпи: для любой пары B → Z из uf = vf следует u = v.");
    return s;
}
inline Scene associative(bool finite){
    Scene s;int a,b,c,d,unit,one;
    std::vector<S> triples,pairs;Group group{Kind::Dihedral,3,2};
    if(finite){
        for(int i=0;i<6;++i)for(int j=0;j<6;++j){
            pairs.push_back("("+group.label(i)+","+group.label(j)+")");
            for(int k=0;k<6;++k)triples.push_back("("+group.label(i)+","+group.label(j)+","+group.label(k)+")");
        }
        a=s.carrier("G^3",triples,.12f,.5f);b=s.carrier("G^2",pairs,.48f,.19f);
        c=s.carrier("G^2",pairs,.48f,.83f);d=s.object(group,"D_3",.85f,.5f);
        one=s.carrier("1",{"*"},.84f,.12f);unit=s.map(one,d,"e",{0});
    }else{
        a=s.symbol("G^3",Form::Product,.12f,.5f);b=s.symbol("G^2",Form::Product,.48f,.19f);
        c=s.symbol("G^2",Form::Product,.48f,.83f);d=s.symbol("G",Form::Category,.85f,.5f);
        one=s.symbol("1",Form::Category,.84f,.12f);unit=s.map(one,d,"e",{},Relation::Map,Morph::Formal);
    }
    auto arrow=[&](int x,int y,S label,auto fun){
        return finite?s.table(x,y,label,fun,Relation::Operation):s.map(x,y,label,{},Relation::Operation,Morph::Formal);
    };
    int l=arrow(a,b,"m\\times 1",[&](int i){return group.mul(i/36,(i/6)%6)*6+i%6;});
    int r=arrow(a,c,"1\\times m",[&](int i){return i/36*6+group.mul((i/6)%6,i%6);});
    auto m=[&](int i){return group.mul(i/6,i%6);};
    int lm=arrow(b,d,"m",m),rm=arrow(c,d,"m",m);
    int left=s.composite(l,lm,"(ab)c"),right=s.composite(r,rm,"a(bc)");
    if(!finite){
        s.pairs(l,{{"(a,b,c)","(ab,c)"}});s.pairs(r,{{"(a,b,c)","(a,bc)"}});
        s.pairs(lm,{{"(ab,c)","(ab)c"}});s.pairs(rm,{{"(a,bc)","a(bc)"}});
    }
    s.step({lm,unit},"Умножение G² → G и единица 1 → G.");
    s.step({l,r,lm,rm},finite?"Слева перемножаем первые две координаты, справа последние две.":"Для обобщённых элементов a,b,c: T → G слева соединяем первые две координаты, справа последние две.");
    s.compare(left,right,finite?"Сравнение двух таблиц на всех 216 тройках D₃.":"Оба композита имеют тип G³ → G. Аксиома требует их равенства.",finite);
    return s;
}
// Multiplication descends precisely when q(xy) factors through (q(x),q(y)).
inline Scene quotientProduct(bool finite){
    Scene s;int a,b,c,d;
    if(finite){
        std::vector<S> ambientPairs,quotientPairs;
        for(int i=0;i<6;++i)for(int j=0;j<6;++j)ambientPairs.push_back("("+std::to_string(i)+","+std::to_string(j)+")");
        for(int i=0;i<3;++i)for(int j=0;j<3;++j)quotientPairs.push_back("(["+std::to_string(i)+"],["+std::to_string(j)+"])");
        a=s.carrier("G^2",ambientPairs,.12f,.50f);b=s.carrier("Q^2",quotientPairs,.48f,.18f);
        c=s.object({Kind::Cyclic,6,1},"C_6",.48f,.82f);
        Group q{Kind::Cyclic,3,1};q.labels={"[0]","[1]","[2]"};d=s.object(q,"C_3",.87f,.50f);
    }else{
        a=s.symbol("G^2",Form::Product,.12f,.50f);b=s.symbol("(G/N)^2",Form::Product,.48f,.18f);
        c=s.symbol("G",Form::Group,.48f,.82f,Structure::Group);d=s.symbol("G/N",Form::Quotient,.87f,.50f,Structure::Group);
    }
    auto arr=[&](int x,int y,S label,Relation rel,auto fun){
        return finite?s.table(x,y,label,fun,rel):s.map(x,y,label,{},rel);
    };
    int qp=arr(a,b,"q\\times q",Relation::Projection,[](int i){return i/6%3*3+i%3;});
    int m=arr(a,c,"m",Relation::Operation,[](int i){return (i/6+i%6)%6;});
    int q=arr(c,d,"q",Relation::Projection,[](int i){return i%3;});
    int mult=arr(b,d,"\\bar m",Relation::Operation,[](int i){return (i/3+i%3)%3;});
    if(!finite){
        s.pairs(qp,{{"(x,y)","(xN,yN)"},{"(xn,ym)","(xN,yN)"}});
        s.pairs(q,{{"xy","xyN"},{"xnym","xyN"}});
        s.pairs(mult,{{"(xN,yN)","xyN"}});
    }
    int first=s.composite(qp,mult,"\\bar m(q\\times q)"),second=s.composite(m,q,"qm");
    s.step({qp,m},"Два представителя задают пару классов.");
    s.step({qp,q,m},finite?"В C₆, N={0,3}. Пары (1,2) и (4,5) дают один класс суммы.":"Нормальность N даёт (xn)(ym) ∈ xyN.");
    s.compare(first,second,finite?"Проверяются все 36 пар представителей, включая замены обоих.":"Умножить и спроецировать = спроецировать и умножить.",finite);
    return s;
}
inline Scene horner(bool finite){
    Scene s;std::array<int,4> n{};
    for(int i=0;i<4;i++){
        float x=.10f+i*.26f;
        n[i]=finite?s.residue(11,x,.49f):s.symbol("R",Form::Ring,x,.49f,Structure::Ring);
        s.nodes[n[i]]=finite?"(\\mathbb{Z}/11)_{"+std::to_string(3-i)+"}":"R_{"+std::to_string(3-i)+"}";
    }
    const int coeff[]={3,2,1};std::array<int,3> f{};
    for(int i=0;i<3;i++){
        S label=finite?std::to_string(coeff[i])+"+2t":"a_{"+std::to_string(2-i)+"}+xt";
        f[i]=finite?s.table(n[i],n[i+1],label,[&](int t){return (coeff[i]+2*t)%11;}):
            s.map(n[i],n[i+1],label);
    }
    int tail=s.composite(f[0],f[1],"h_1h_2"),h=s.composite(tail,f[2],"h_0h_1h_2");
    s.step({f[0]},finite?"В Z/11: p(X)=1+2X+3X², X=2. Начинаем с хвоста 0.":"Показаны три коэффициента; для любой длины повторяется тот же шаг.");
    s.step({f[0],f[1]},finite?"Читаем коэффициенты со старшего: 0 → 3 → 8.":"Из хвоста t следующий аккумулятор равен aᵢ+xt.");
    if(finite){
        int direct=s.table(n[0],n[3],"p(2)+2^3t",[](int t){return (1+2*2+3*4+8*t)%11;});
        s.compare(h,direct,"Из нулевого хвоста получается 6. Оба способа сравниваются для всех 11 начальных хвостов.",true);
    }else s.step({h},"При t=0 результат a₀+x(a₁+xa₂). Это схема вычисления, не проверка для всех колец.");
    return s;
}
inline Scene bounds(bool example){
    Scene s;int a=s.symbol(example?"[0,1]":"S",example?Form::Interval:Form::Set,.15f,.5f);
    int line=s.symbol("\\mathbb{R}",Form::Set,.83f,.5f);
    if(example){
        auto& dom=s.w.objects.at(a);dom.base="R";dom.rank=1;dom.lo=0;dom.hi=1;
        s.w.objects.at(line).base="R";s.w.objects.at(line).rank=1;
    }
    int incl=s.map(a,line,"\\iota",{},Relation::Inclusion);
    int sup=s.map(a,line,example?"s=1":"s"),upper=s.map(a,line,example?"M=2":"M");
    int inf=s.map(a,line,example?"i=0":"\\inf S");
    if(example){
        s.w.arrows.at(incl).polynomial={0,1};s.w.arrows.at(sup).polynomial={1};
        s.w.arrows.at(upper).polynomial={2};s.w.arrows.at(inf).polynomial={0};
    }else{
        s.pairs(incl,{{"x","x"}});s.pairs(sup,{{"x","s"}});s.pairs(upper,{{"x","M"}});
        s.pairs(inf,{{"x","i"}});
    }
    s.step({incl,sup},example?"Каждая точка [0,1] не больше 1; сравнивай включение и постоянную 1.":"Для каждого x ∈ S требуется x ≤ s.");
    s.step({sup,upper,incl},example?"1 принадлежит [0,1], поэтому любая верхняя грань M ≥ 1. Например, 2 тоже верхняя грань, но не наименьшая.":"Среди всех верхних граней s наименьшая: s ≤ M. Грань не обязана принадлежать S.");
    s.step({sup,upper,inf,incl},example?"Для верхних граней 1 ≤ M (например, 1 ≤ 2). Двойственно, 0 — наибольшая нижняя грань [0,1].":"Полнота даёт s для непустого ограниченного сверху S; обратив порядок, получаем инфимум.");
    return s;
}
inline Scene sequenceArithmetic(bool example){
    Scene s;
    if(!example){
        int n=s.symbol("\\mathbb{N}",Form::Set,.12f,.50f),p=s.symbol("\\mathbb{R}^2",Form::Product,.46f,.50f);
        int r=s.symbol("\\mathbb{R}",Form::Set,.85f,.50f);
        int pair=s.map(n,p,"(x_n,y_n)",{},Relation::Sequence);
        int sum=s.map(p,r,"+",{},Relation::Operation),prod=s.map(p,r,"\\cdot",{},Relation::Operation);
        s.pairs(pair,{{"n","(x_n,y_n)"}});s.pairs(sum,{{"(x_n,y_n)","x_n+y_n"},{"(a,b)","a+b"}});
        s.pairs(prod,{{"(x_n,y_n)","x_ny_n"},{"(a,b)","ab"}});
        int h=s.composite(pair,sum,"x_n+y_n"),k=s.composite(pair,prod,"x_ny_n");
        s.step({sum,prod},"Непрерывные операции + и · имеют общий источник ℝ².");
        s.step({pair},"Выбираем окрестности обоих пределов a и b.");
        s.step({h,k},"После максимума двух порогов суммы близки к a+b, а произведения к ab.");
    }else{
        // Keep the paired inputs and their two projections explicit. Both
        // branches use the same editable input table, not unrelated curves.
        std::vector<S> ns,points,results;
        Map sums,products;
        auto rational=[](int num,int den){
            int d=std::gcd(num,den);return den==d?std::to_string(num/d):std::to_string(num/d)+"/"+std::to_string(den/d);
        };
        auto index=[&](S x){
            auto p=std::find(results.begin(),results.end(),x);if(p!=results.end())return int(p-results.begin());
            results.push_back(x);return int(results.size()-1);
        };
        for(int n:{1,2,4,8,16}){
            ns.push_back(std::to_string(n));
            points.push_back("("+rational(n+1,n)+","+rational(2*n-1,n)+")");
            sums.push_back(index("3"));products.push_back(index(rational((n+1)*(2*n-1),n*n)));
        }
        int n=s.carrier("n",ns,.12f,.50f),p=s.carrier("(x_n,y_n)",points,.48f,.50f),r=s.carrier("\\mathbb{R}_{sample}",results,.87f,.50f);
        int pair=s.table(n,p,"(x_n,y_n)",[](int i){return i;},Relation::Sequence);
        int sum=s.map(p,r,"+",sums,Relation::Operation),prod=s.map(p,r,"\\cdot",products,Relation::Operation);
        int h=s.composite(pair,sum,"x_n+y_n"),k=s.composite(pair,prod,"x_ny_n");
        s.step({sum,prod},"xₙ = 1+1/n, yₙ = 2−1/n. Пять выбранных индексов, не весь хвост.",Evidence::Numerical);
        s.step({pair},"При n = 1, 2, 4, 8, 16 пары приближаются к (1,2).",Evidence::Numerical);
        s.step({h,k},"Сумма равна 3, произведение равно 2+1/n−1/n² и стремится к 2. Сэмплы не доказывают сходимость.",Evidence::Numerical);
    }
    return s;
}
// Concrete algebra examples use their actual scalar ring. A binary operation or
// multiplication by a fixed scalar need not itself be a unital ring map.
inline std::optional<Scene> typedExample(const S& id){
    if(!id.starts_with("III."))return std::nullopt;
    Scene s;
    auto sample=[&](Map f,S t){s.step(std::move(f),std::move(t),Evidence::Numerical);};
    auto pairs=[&](int n,S name){
        std::vector<S> labels;
        for(int i=0;i<n;++i)for(int j=0;j<n;++j)labels.push_back("("+std::to_string(i)+","+std::to_string(j)+")");
        return s.carrier(name,labels,.21f,.45f);
    };
    auto mod=[&](int n,float x,float y){
        int i=s.residue(n,x,y,true);s.w.objects.at(i).scalars=12;return i; // common scalar ring Z/12
    };
    auto linear=[&](int a,int b,S name,int k,Relation r=Relation::Map){
        return s.table(a,b,name,[&](int i){return k*i%s.w.objects.at(b).size();},r,Morph::Module);
    };
    if(id=="III.5.1"){
        int p=pairs(6,"R\\times M"),m=mod(6,.78f,.50f);s.w.objects.at(m).scalars=6;
        int f=s.table(p,m,"r x",[](int i){return (i/6)*(i%6)%6;},Relation::Operation);
        sample({f},"M = Z/6 над R = Z/6: умножение скаляра задано на всех парах.");
        sample({f},"Например (2·3)·4 = 2·(3·4) = 0 в M.");
    }else if(id=="III.5.2"||id=="III.5.3"||id=="III.6.4"||id=="III.7.1"||id=="III.7.2"||
             id=="III.7.3"||id=="III.7.4"||id=="III.7.6"){
        bool hom=id=="III.7.4";
        int a=mod(2,.18f,.50f),b=mod(hom?4:6,.50f,.50f),c=mod(hom?2:3,.82f,.50f);
        int f=linear(a,b,"i",hom?0:3,hom?Relation::Map:Relation::Inclusion);
        int p=linear(b,c,"q",1,Relation::Projection),h=s.composite(f,p,"qi");
        if(id=="III.5.2"){
            sample({p},"Редукция Z/6 → Z/3 линейна над Z/12.");sample({f,p},"Ядро равно {0,3}.");
            sample({f},"Кратные 3 остаются в ядре после умножения на скаляр.");
        }else if(id=="III.5.3"){
            sample({f,p},"Фактор по {0,3} имеет три класса.");sample({p},"Класс однозначно задаёт элемент образа Z/3.");
        }else if(id=="III.6.4"){
            int whole=linear(b,b,"1_M",1);sample({whole},"Класс 1 порождает весь модуль Z/6 над Z/12.");
            sample({f},"Контраст: класс 3 порождает только {0,3}.");
        }else if(id=="III.7.1"){sample({h},"Композит нулевой.");sample({f,p},"im i = {0,3} = ker q.");}
        else if(id=="III.7.2"){
            int l=mod(1,.05f,.16f),r=mod(1,.95f,.84f);
            int z1=linear(l,a,"0",0),z2=linear(c,r,"0",0);
            sample({z1,f},"Нулевой модуль и включение ядра.");sample({f,p},"Образ и ядро равны {0,3}.");
            sample({p,z2},"q сюръективна; последовательность завершается нулём.");
        }else if(id=="III.7.3"){
            sample({h},"q обращает образ i в ноль.");sample({f,p},"Линейная карта, зануляющая {0,3}, постоянна на его смежных классах.");
            sample({p},"Z/6 / {0,3} ≅ Z/3.");
        }else if(hom){
            int z=mod(2,.50f,.80f),inc=linear(z,b,"Z_n",2,Relation::Inclusion);
            sample({h},"Z/2 → Z/4 → Z/2: первая карта нулевая.");sample({inc,f},"Циклы {0,2}, границы {0}.");
            sample({inc},"H ≅ Z/2: класс 2 является нетривиальным циклом.");
        }else{
            int sec=linear(c,b,"s",4),identity=linear(c,c,"1",1),ps=s.composite(sec,p,"qs");
            s.compare(ps,identity,"Сечение s(y)=4y имеет qs=1 на Z/3.",true);
            sample({sec,p,f},"b−s(qb) принадлежит образу i.");sample({sec,f},"i(a)+s(c) восстанавливает каждый элемент.");
        }
    }else if(id=="III.2.4"||id=="III.2.1"||id=="III.2.3"||id.starts_with("III.3.")||id.starts_with("III.4.")){
        int a=s.residue(6,.48f,.5f),b=s.residue(3,.84f,.5f);
        int q=s.table(a,b,"q",[](int i){return i%3;},Relation::Projection,Morph::Ring);
        auto ideal=[&](int k,float y){
            Group g{Kind::Cyclic,6/k,1};g.structure=Structure::Ideal;g.scalars=6;g.parent=a;g.alias="Ideal";
            for(int i=0;i<6;i+=k){g.labels.push_back(std::to_string(i));g.embedding.push_back(i);}
            int n=s.object(g,"("+std::to_string(k)+")",.16f,y);
            return s.table(n,a,"i",[k](int i){return k*i;},Relation::Inclusion);
        };
        if(id=="III.2.4"){
            int p6=s.table(a,a,"p_6",[](int i){return (1+2*i+3*i*i)%6;});
            int p3=s.table(b,b,"p_3",[](int i){return (1+2*i+3*i*i)%3;});
            int l=s.composite(p6,q,"qp_6"),r=s.composite(q,p3,"p_3q");
            sample({q},"q: Z/6 → Z/3 сохраняет 0 и 1.");sample({p6,p3},"Берём p(X)=1+2X+3X² и редуцируем коэффициенты.");
            s.compare(l,r,"Вычисление и редукция согласуются на всех шести аргументах.",true);
        }else if(id=="III.2.1"){sample({q},"Редукция сохраняет сложение.");sample({q},"Она также сохраняет произведение и единицу.");}
        else if(id=="III.2.3"){sample({q},"5·5=1 в Z/6.");sample({q},"q(5)=2 и 2·2=1 в Z/3.");sample({q},"Образ обратного обратен образу.");}
        else if(id=="III.3.3"){
            int i=ideal(2,.19f),j=ideal(3,.78f),z=ideal(6,.49f);
            sample({i,j},"I=(2), J=(3) в Z/6.");sample({i,j},"Кратные 2 и кратные 3 замкнуты под умножением кольца.");
            sample({z},"В пересечении лежит только нулевой класс.");
        }else{
            int inc=ideal(3,.50f);
            if(id=="III.3.1"){sample({q},"Ядро q = {0,3}.");sample({inc,q},"Кратные 3 остаются в ядре при умножении с любой стороны.");}
            if(id=="III.3.2"){sample({q},"Редукция по (3).");sample({q,inc},"Представители 1 и 4 дают один образ.");sample({q},"Фактор изоморфен образу Z/3.");}
            if(id=="III.4.1"){sample({inc},"(3) = {0,3} в Z/6.");sample({inc},"Это пример главного идеала, не PID.");}
            if(id=="III.4.2"){sample({inc},"1 не лежит в (3).");sample({q},"Фактор Z/3 не имеет делителей нуля.");sample({q,inc},"Фактор — поле, значит идеал максимален.");}
            if(id=="III.4.3"){sample({q},"Фактор — ненулевое кольцо Z/3.");sample({q},"Из q(a)q(b)=0 следует q(a)=0 или q(b)=0.");sample({inc},"Следовательно, a или b лежит в (3).");}
            if(id=="III.4.4"){sample({q},"Сюръекция на поле Z/3 сохраняет 1.");sample({q},"Ненулевые классы 1 и 2 обратимы.");sample({inc,q},"Ядро (3) максимально.");}
        }
    }else if(id.starts_with("III.1.")||id=="III.2.2"){
        int n=(id=="III.1.3"||id=="III.1.4")?5:6;
        int p=pairs(n,"R^2"),r=s.residue(n,.78f,.60f);
        int plus=s.table(p,r,"+",[&](int i){return (i/n+i%n)%n;},Relation::Operation);
        int times=s.table(p,r,"\\cdot",[&](int i){return (i/n)*(i%n)%n;},Relation::Operation);
        if(id=="III.1.1"){sample({plus},"Сложение в Z/6.");sample({times,plus},"Например, 2(3+4)=2·3+2·4=2.");}
        if(id=="III.1.2"){sample({plus,times},"Сравним a(0+0) и a·0.");sample({plus},"В аддитивной группе можно сократить одинаковые слагаемые.");sample({times},"На всех парах (a,0) произведение равно 0.");}
        if(id=="III.1.3"){sample({times},"В Z/5 единица отлична от нуля.");sample({times},"Таблица симметрична.");sample({times},"Нули встречаются только при одном из множителей 0.");}
        if(id=="III.1.4"){sample({times},"Ненулевые элементы поля Z/5 обратимы.");sample({times},"Например, 2⁻¹=3.");sample({times},"Умножение на 3 сокращает ненулевой множитель 2.");}
        if(id=="III.1.6"){sample({times},"В Z/6 элементы 1 и 5 обратимы.");sample({times},"5·5 = 1.");sample({times},"Обратный к произведению единиц — произведение обратных в обратном порядке.");}
        if(id=="III.2.2"){
            int l=s.table(r,r,"L_2",[](int i){return 2*i%6;}),m=s.table(r,r,"L_4",[](int i){return 4*i%6;});
            int h=s.composite(l,l,"L_2L_2");sample({l,plus},"L₂ — аддитивная карта, не унитальный морфизм колец.");sample({l},"L₂(1)=2.");
            s.compare(h,m,"L₂L₂=L₄ на всём Z/6.",true);
        }
    }else return std::nullopt;
    if(s.steps.empty())return std::nullopt;
    return s;
}
inline Scene concrete(Scene s){
    for(auto& step:s.steps)if(!step.equality.first&&step.evidence==Evidence::Schematic)step.evidence=Evidence::Numerical;
    return s;
}
inline std::optional<Scene> build(const S& id,bool example){
    if(id=="I.3.2")return opposite();
    if(id=="I.4.2")return cancellation();
    if(id=="II.10.1")return example?concrete(associative(true)):associative(false);
    if(id=="II.7.4")return example?concrete(quotientProduct(true)):quotientProduct(false);
    if(id=="III.1.5")return example?concrete(horner(true)):horner(false);
    if(id=="A.1.2")return example?concrete(bounds(true)):bounds(false);
    if(id=="A.2.9")return sequenceArithmetic(example);
    if(example)return typedExample(id);
    return std::nullopt;
}
}
