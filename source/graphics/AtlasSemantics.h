// Atlas constructions are authored against the same editable Workspace as the
// sandbox. Neither selection bindings nor mathematical witnesses depend on ImGui.
#pragma once
#include "Algebra.h"
#include <array>
#include <functional>

namespace AtlasSemantics {
using namespace Algebra;
using S=std::string;
enum class Evidence { Schematic, Numerical, Exact, Unchecked };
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
           int(f.image.size())!=w.objects.at(f.from).size()||f.image!=g.image)return Evidence::Unchecked;
        return Evidence::Exact;
    }
};
inline const char* caption(Evidence e){
    switch(e){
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
    int u=arr(t,a,"u"),v=arr(t,a,"v"),f=arr(a,b,"f"),p=arr(b,z,"p"),q=arr(b,z,"q");
    int fu=s.composite(u,f,"fu"),fv=s.composite(v,f,"fv"),pf=s.composite(f,p,"pf"),qf=s.composite(f,q,"qf");
    s.step({fu,fv,f,u,v},"Моно: для любой пары T → A из fu = fv следует u = v.");
    s.step({pf,qf,f,p,q},"Эпи: для любой пары B → Z из pf = qf следует p = q.");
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
        c=s.symbol("G^2",Form::Product,.48f,.83f);d=s.symbol("G",Form::Group,.85f,.5f,Structure::Group);
        one=s.symbol("1",Form::Category,.84f,.12f);unit=s.map(one,d,"e");
    }
    auto arrow=[&](int x,int y,S label,auto fun){
        return finite?s.table(x,y,label,fun,Relation::Operation):s.map(x,y,label,{},Relation::Operation);
    };
    int l=arrow(a,b,"m\\times 1",[&](int i){return group.mul(i/36,(i/6)%6)*6+i%6;});
    int r=arrow(a,c,"1\\times m",[&](int i){return i/36*6+group.mul((i/6)%6,i%6);});
    auto m=[&](int i){return group.mul(i/6,i%6);};
    int lm=arrow(b,d,"m",m),rm=arrow(c,d,"m",m);
    int left=s.composite(l,lm,"(ab)c"),right=s.composite(r,rm,"a(bc)");
    s.step({lm,unit},"Умножение G² → G и единица 1 → G.");
    s.step({l,r,lm,rm},"Слева перемножаем первые две координаты, справа последние две.");
    s.compare(left,right,finite?"Сравнение двух таблиц на всех 216 тройках D₃.":"Оба композита имеют тип G³ → G. Аксиома требует их равенства.",finite);
    return s;
}
// Multiplication descends precisely when q(xy) factors through (q(x),q(y)).
inline Scene quotientProduct(bool finite){
    Scene s;int a,b,c,d;
    if(finite){
        std::vector<S> large,small;
        for(int i=0;i<6;++i)for(int j=0;j<6;++j)large.push_back("("+std::to_string(i)+","+std::to_string(j)+")");
        for(int i=0;i<3;++i)for(int j=0;j<3;++j)small.push_back("(["+std::to_string(i)+"],["+std::to_string(j)+"])");
        a=s.carrier("G^2",large,.12f,.50f);b=s.carrier("Q^2",small,.48f,.18f);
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
    s.step({inf,incl},example?"Двойственно, 0 принадлежит [0,1] и является наибольшей нижней гранью.":"Обратив порядок, получаем наибольшую нижнюю грань.");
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
inline std::optional<Scene> build(const S& id,bool example){
    if(id=="I.3.2")return opposite();
    if(id=="I.4.2")return cancellation();
    if(id=="II.10.1")return associative(example);
    if(id=="II.7.4")return quotientProduct(example);
    if(id=="III.1.5")return horner(example);
    if(id=="A.1.2")return bounds(example);
    if(id=="A.2.9")return sequenceArithmetic(example);
    return std::nullopt;
}
}
