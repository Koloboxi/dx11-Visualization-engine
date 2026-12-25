// Concrete, editable illustrations for the analysis atlas. The mathematical
// statements and Lean source remain independent of this numerical model.
#pragma once
#include "AtlasSemantics.h"
#include <iomanip>
#include <locale>
#include <sstream>

namespace AnalysisAtlas {
using namespace AtlasSemantics;
struct Inputs {
    double center=0, radius=1, epsilon=.25, other=1;
    int family=0, stride=2, offset=0;
    bool operator==(const Inputs&)const=default;
    bool valid()const{
        return std::isfinite(center)&&std::abs(center)<=10&&std::isfinite(other)&&std::abs(other)<=10&&
            std::isfinite(radius)&&radius>=.1&&radius<=5&&std::isfinite(epsilon)&&epsilon>=.01&&epsilon<=2&&
            family>=0&&family<=2&&stride>=1&&stride<=8&&offset>=0&&offset<=8;
    }
};
inline S number(double x){
    std::ostringstream s;s.imbue(std::locale::classic());s<<std::setprecision(7)<<x;return s.str();
}
inline S par(double x){return "("+number(x)+")";}
inline S intervalName(double l,double r,bool open=false){return S(open?"(":"[")+number(l)+","+number(r)+(open?")":"]");}
inline S tail(const Inputs& p,S x="x"){
    S n="("+x+"+1)";
    if(p.family==1)return "1/"+n+"^2";
    if(p.family==2)return "0.5^("+x+")";
    return "1/"+n;
}
inline S value(const Inputs& p,int sign=1,bool alternating=false,S x="x"){
    return par(p.center)+(sign<0?"-":"+")+par(p.radius)+"*"+(alternating?"(-1)^("+x+")*":"")+tail(p,x);
}
inline S function(const Inputs& p,double shift=0){
    // Continuous families on all R. The parameters change the actual function,
    // not the LaTeX caption; no inference about arbitrary edited functions.
    S t="(x-"+par(p.center)+")";
    if(p.family==1)return par(shift)+"+"+par(p.radius)+"*sin"+t;
    if(p.family==2)return par(shift)+"+"+par(p.radius)+"*"+t+"^3";
    return par(shift)+"+"+par(p.radius)+"*"+t+"^2";
}
inline bool supported(const S& id){return id.starts_with("A.");}
inline std::optional<AtlasSemantics::Scene> build(const S& id,const Inputs& p){
    if(!supported(id)||!p.valid())return {};
    AtlasSemantics::Scene s;
    auto line=[&](S label,float x,float y,S base="R"){
        Group g{Kind::Abstract,1,1};g.structure=Structure::Set;g.form=Form::Set;
        g.base=base;g.rank=1;return s.object(g,std::move(label),x,y);
    };
    auto span=[&](double l,double r,float x,float y,S label="",bool open=false,int parent=0){
        Group g{Kind::Abstract,1,1};g.structure=Structure::Set;g.form=Form::Interval;
        g.base="R";g.rank=1;g.lo=l;g.hi=r;g.parent=parent;g.tex=intervalName(l,r,open);
        return s.object(g,label.empty()?g.tex:std::move(label),x,y);
    };
    auto arrow=[&](int a,int b,S label,S expr,Relation relation=Relation::Map){
        int k=s.map(a,b,std::move(label),{},relation);auto& f=s.w.arrows.at(k);
        f.formula=RealMath::Formula(expr);if(!f.formula.valid())throw std::runtime_error(f.formula.error);
        return k;
    };
    auto inc=[&](int a,int b){return arrow(a,b,"\\iota","x",Relation::Inclusion);};
    auto seq=[&](int a,int b,S label,S expr){return arrow(a,b,std::move(label),std::move(expr),Relation::Sequence);};
    auto step=[&](Map ks,S note){s.step(std::move(ks),std::move(note),Evidence::Numerical);};
    auto L=number(p.center),r=number(p.radius),e=number(p.epsilon);
    S f=value(p,1,true),down=value(p,-1),up=value(p),kt=std::to_string(p.stride)+"*x+"+std::to_string(p.offset);
    S R="\\mathbb{R}",N="\\mathbb{N}";
    if(id=="A.1.1"){
        int a=span(p.center-p.radius,p.center+p.radius,.2f,.5f),b=line(R,.8f,.5f);
        int d=arrow(a,b,"d(x,a)","abs(x-"+par(p.center)+")"),t=arrow(a,b,"t(x)","x+"+par(p.other));
        step({t},"Сдвиг x ↦ x+"+number(p.other)+" сохраняет порядок на выбранном отрезке.");
        step({d},"Расстояние до точки "+L+": |x−a|. Численный образец.");
    }else if(id=="A.1.2"||id=="A.1.3"||id=="A.1.4"){
        auto l=p.center-p.radius,h=p.center+p.radius;
        int a=span(l,h,.16f,.50f),b=line(R,.84f,.50f);
        int i=inc(a,b),u=arrow(a,b,"s",number(h)),m=arrow(a,b,"M",number(h+p.epsilon)),lo=arrow(a,b,"\\inf S",number(l));
        if(id=="A.1.2"){
            step({i,u},"Все x из "+intervalName(l,h)+" не больше s="+number(h)+".");
            step({u,m},"Другая верхняя грань M="+number(h+p.epsilon)+"; s ≤ M.");
            step({lo,i},"Инфимум выбранного отрезка равен "+number(l)+".");
        }else if(id=="A.1.3"){
            int v=arrow(a,b,"b",number(h));
            step({u,v},"В этом примере a=b="+number(h)+": конец отрезка является верхней гранью.");
            step({v,u},"Две наименьшие верхние грани примера равны.");
            step({u,v},"Антисимметричность относится к общему доказательству, не к выбору сэмплов.");
        }else{
            int v=arrow(a,b,"b",number(h-p.epsilon)),x=arrow(a,b,"x_0",number(h));
            step({v,u},"b="+number(h-p.epsilon)+" строго ниже s="+number(h)+".");
            step({v,x},"Выбранный x₀=s из S превосходит b: b не верхняя грань.");
            step({x,u},"Для произвольного множества общий аргумент использует минимальность s.");
        }
    }else if(id=="A.1.5"||id=="A.4.7"){
        Map inclusions;int parent=0;
        int count=5;
        if(id=="A.4.7")while(p.radius/std::pow(2.,count-1)>=p.epsilon&&count<12)++count;
        for(int i=0;i<count;i++){
            double q=p.radius/std::pow(2.,i);
            int k=span(p.center-q,p.center+q,.16f+.68f*i/(count-1),i%2?.65f:.33f,"I_{"+std::to_string(i+1)+"}",false,parent);
            if(parent)inclusions.push_back(inc(k,parent));parent=k;
        }
        step({inclusions[0]},"Iₙ=[a−r/2ⁿ,a+r/2ⁿ] с a="+L+", r="+r+". Отрезки вложены.");
        step({inclusions[1]},"Общая точка a="+L+" лежит во всех Iₙ.");
        if(id=="A.4.7"){
            int u=span(p.center-p.epsilon,p.center+p.epsilon,.50f,.91f,"U="+intervalName(p.center-p.epsilon,p.center+p.epsilon,true),true);
            int i=inc(parent,u);
            step({inclusions.back(),i},"Последний Iₙ целиком лежит внутри выбранного U; общий аргумент исключает отсутствие конечного подпокрытия.");
        }else step({inclusions.back()},"Каждый отрезок содержит a; общее утверждение следует из полноты.");
    }else if(id=="A.1.6"){
        int a=line(N,.2f,.5f,"N"),b=line(R,.8f,.5f);
        int i=inc(a,b),t=arrow(a,b,"s-1",number(p.center-1)),u=arrow(a,b,"n+1","x+1");
        int n=std::max(0,int(std::floor(p.center-1))+1);
        step({t,i},"Рассмотрим произвольный численный порог s="+L+". Это не настоящий супремум ℕ.");
        step({i},"n="+std::to_string(n)+" > s−1.");
        step({u},"n+1="+std::to_string(n+1)+" > s.");
    }else if(id=="A.1.7"){
        double a=p.center-p.radius,b=p.center+p.radius;
        int n=int(std::floor(1/(b-a)))+1,m=int(std::floor(n*a))+1;
        double q=double(m)/n;
        int z=line("\\mathbb{Q}",.19f,.5f,"Q"),y=line(R,.82f,.5f);
        int i=inc(z,y),k=arrow(z,y,"m/n",number(q));
        step({i},"a="+number(a)+", b="+number(b)+", n="+std::to_string(n)+"; 1/n < b−a.");
        step({k},"m="+std::to_string(m)+"; m/n="+number(q)+".");
        step({k,i},"a < m/n < b: выбранная рациональная точка.");
    }else if(id=="A.2.5"||id=="A.2.7"||id=="A.2.6"){
        int n=line(N,.15f,.72f,"N"),k=line(N,.50f,.19f,"N"),y=line(R,.85f,.72f);
        if(id=="A.2.7"){
            // A bounded oscillatory sequence with two cluster values. Even
            // indices select the explicitly converging subsequence.
            f=par(p.center)+"+"+par(p.radius)+"*(-1)^x+"+par(p.radius)+"*"+tail(p);
            kt="2*x+"+std::to_string(2*p.offset);
        }
        int a=seq(n,k,"k",kt),b=seq(k,y,"x",f),c=s.composite(a,b,"x\\circ k");
        if(id=="A.2.5"){
            step({b},"x(n)="+f+"; численный предел "+L+".");
            step({a},"k(n)="+kt+" удовлетворяет k(n)≥n.");
            step({c},"Композиция вычисляет x(k(n)) на каждом выбранном индексе.");
        }else if(id=="A.2.6"){
            step({b},"x(n)="+f+"; ε="+e+".");
            step({b},"Численный хвост приближается к "+L+".");
            step({b},"Расстояния между поздними членами становятся малы.");
            step({b},"Начало и хвост ограничены для выбранной формулы.");
            step({a,c},"Пример подпоследовательности k(n)="+kt+".");
            step({b,c},"Численные сэмплы не заменяют доказательство критерия Коши.");
        }else{
            Map nested;int parent=0;
            for(int j=0;j<4;j++){
                double z=p.center+p.radius;
                auto bound=RealMath::Formula(tail(p))(std::pow(2.,j));
                int t=span(z,z+p.radius*bound,.22f+.19f*j,.88f,"J_{"+std::to_string(j+1)+"}",false,parent);
                if(parent)nested.push_back(inc(t,parent));parent=t;
            }
            step({b},"Ограниченная последовательность x(n)="+f+".");
            step({a,c,nested.front()},"Чётные индексы k(n)="+kt+" выбирают одну ветвь; её хвосты заключены в сужающиеся Jⱼ.");
            step({c,nested.back()},"x(k(n)) стремится к "+number(p.center+p.radius)+".");
        }
    }else if(id=="A.2.9"){
        int n=line(N,.17f,.5f,"N"),y=line(R,.83f,.5f);
        S g=par(p.other)+"-"+par(p.radius)+"*"+tail(p);
        int a=seq(n,y,"x_n",up),b=seq(n,y,"y_n",g);
        int c=seq(n,y,"x_n+y_n","("+up+")+("+g+")"),d=seq(n,y,"x_ny_n","("+up+")*("+g+")");
        auto pair=s.symbol("\\mathbb{R}^2",Form::Product,.50f,.18f);
        int q=s.map(n,pair,"(x_n,y_n)",{},Relation::Sequence);
        int plus=s.map(pair,y,"+",{},Relation::Operation),prod=s.map(pair,y,"\\cdot",{},Relation::Operation);
        // Keep the symbolic binary operations explicit, and the numerical
        // scalar evaluations as separate computed arrows sharing the inputs.
        step({plus,prod,c,d},"Вводные: x(n)="+up+"; y(n)="+g+".");
        step({a,b,q},"Пределы x и y равны "+L+" и "+number(p.other)+".");
        step({c,d},"Сумма стремится к "+number(p.center+p.other)+", произведение к "+number(p.center*p.other)+".");
    }else if(id.starts_with("A.2.")||id=="A.4.3"){
        int n=line(N,.16f,.5f,"N"),y=line(R,.84f,.50f);
        int a=seq(n,y,"x",id=="A.2.4"?down:f);
        if(id=="A.2.3"){
            // |x(n)-L| <= radius*tail(n) for all n, all three choices.
            int b=seq(n,y,"u",down),c=seq(n,y,"v",up);
            step({b,c},"u(n)="+down+"; v(n)="+up+".");
            step({b,a,c},"x(n)="+f+" лежит между u(n) и v(n).");
            step({a,b,c},"Все три формулы стремятся к "+L+".");
        }else if(id=="A.2.4"){
            step({a},"x(n)="+down+"; супремум "+L+".");
            step({a},"Для ε="+e+" можно взять достаточно большой индекс.");
            step({a},"Выбранная последовательность не убывает и ограничена сверху.");
        }else if(id=="A.2.2"){
            step({a},"x(n)="+f+"; выбранный предел "+L+".");
            step({a},"Отдельный кандидат "+number(p.center+2*p.radius)+" не является пределом этого примера.");
            step({a},"Общее противоречие для двух различных пределов доказано отдельно.");
        }else if(id=="A.4.3"){
            int q=span(p.center-p.radius,p.center+p.radius,.50f,.82f);
            int h=seq(n,q,"x_n",f),i=inc(q,y);
            s.w.remove(0,a);s.edges.erase(a);a=s.composite(h,i,"x");
            step({h,i},"Все члены выбранной x(n) лежат в замкнутом отрезке.");
            step({h},"Численный предел "+L+" внутри отрезка.");
            step({a,h,i},"Формула и вложение иллюстрируют замкнутость, не доказывают её.");
        }else{
            int q=span(p.center-p.epsilon,p.center+p.epsilon,.50f,.83f,"U="+intervalName(p.center-p.epsilon,p.center+p.epsilon,true),true);
            int i=inc(q,y);
            step({i},"ε="+e+"; окрестность предела "+L+".");
            step({a},"x(n)="+f+".");
            step({a,i},"Для большого n значения попадают в U; показаны только сэмплы.");
        }
    }else if(id=="A.3.2"){
        int n=line(N,.15f,.72f,"N"),a=line(R,.5f,.19f),b=line(R,.85f,.72f);
        int x=seq(n,a,"x_n",up),g=arrow(a,b,"f",function(p,p.other)),c=s.composite(x,g,"f(x_n)");
        step({g},"f непрерывна в a="+L+"; f(a)="+number(p.other)+".");
        step({x},"x(n)="+up+" не принимает a и стремится к нему.");
        step({c},"Составное отображение вычисляет f(x(n)).");
    }else if(id=="A.4.6"){
        int a=span(p.center-p.radius,p.center+p.radius,.15f,.25f,"K"),b=line(R,.85f,.25f);
        // The image bounds are exact for the supported continuous families.
        double extent=p.family==0?p.radius*p.radius*p.radius:
            p.family==1?p.radius*std::sin(std::min(p.radius,1.5707963267948966)):p.radius*std::pow(p.radius,3);
        double lo=p.other-(p.family?extent:0),hi=p.other+extent;
        int image=span(lo,hi,.5f,.55f,"f(K)");
        int f1=arrow(a,image,"f",function(p,p.other)),i=inc(image,b);
        int u=span(lo-p.epsilon,hi+p.epsilon,.83f,.82f,"U",true),j=inc(u,b);
        step({i,j},"Изображение f(K) содержится в открытом интервале U="+intervalName(lo-p.epsilon,hi+p.epsilon,true)+".");
        step({f1,i},"f(x)="+function(p,p.other)+"; прообраз данного U содержит весь K.");
        step({f1,j},"Один U покрывает этот образ. Общая теорема относится к произвольным открытым покрытиям.");
    }else if(id=="A.3.4"){
        int a=line(R,.15f,.72f);
        int b=line(R,.5f,.19f),c=line(R,.85f,.72f);
        int f1=arrow(a,b,"f",function(p,0)),f2=arrow(b,c,"g","x+"+par(p.other));
        int h=s.composite(f1,f2,"g\\circ f");
        step({f2},"g(x)=x+"+number(p.other)+".");
        step({f1},"f(x)="+function(p,0)+".");
        step({h},id=="A.4.6"?"Непрерывный образ выбранного компактного отрезка; общий аргумент про покрытия в тексте.":"Оба отображения и их композиция вычисляются на численных входах.");
    }else if(id.starts_with("A.3.")){
        double l=p.center-p.radius,h=p.center+p.radius;
        int a=span(l,h,.18f,.5f),b=line(R,.82f,.5f);
        S rule=id=="A.3.5"?par(p.other)+"+(x-"+par(p.center)+")*"+par(p.radius):function(p,p.other);
        int k=arrow(a,b,"f",rule);
        if(id=="A.3.5"){
            int t=arrow(a,b,"y",number(p.other));
            step({t,k},"f(x)="+rule+"; выбран y="+number(p.other)+" строго между f(a), f(b).");
            step({k},"В этой линейной иллюстрации x="+L+" решает f(x)=y.");
            step({k,t},"Общий аргумент через супремум относится к произвольной непрерывной функции.");
        }else{
            int q=span(p.other-p.epsilon,p.other+p.epsilon,.82f,.85f,"V="+intervalName(p.other-p.epsilon,p.other+p.epsilon,true),true);
            int i=inc(q,b);
            step({i},"Открытая окрестность f(a) с ε="+e+".");
            step({k},"Функция f(x)="+rule+", a="+L+".");
            step({k,i},id=="A.3.1"?"При пределе условие проверяется для x≠a, численный рисунок не проверяет все x.":"Образ окрестности a и прообраз V иллюстрируют непрерывность.");
        }
    }else if(id=="A.4.2"){
        double l=p.center-p.radius,h=p.center+p.radius;
        int a=span(l,h,.16f,.50f,"S="+intervalName(l,h,true),true);
        int b=span(l,h,.5f,.50f,"\\overline{S}="+intervalName(l,h));
        int c=line(R,.84f,.50f);
        int u=span(h-p.epsilon,h+p.epsilon,.55f,.15f,"U",true);
        int f1=inc(a,b),f2=inc(b,c),f3=inc(u,c);
        step({f1},"S="+intervalName(l,h,true)+" открыто, его внутренность равна S.");
        step({f1,f2},"Замыкание содержит граничную точку "+number(h)+", которой нет в S.");
        step({f1,f3},"Выбранная окрестность правого конца пересекается с S; общий критерий квантифицирует по всем окрестностям.");
    }else if(id=="A.4.4"){
        double l=p.center-p.radius,h=p.center+p.radius;
        int d=span(l,h,.17f,.25f,"D="+intervalName(l,h));
        int u=span(p.center,h+p.radius,.83f,.25f,"U="+intervalName(p.center,h+p.radius,true),true);
        int r=line(R,.5f,.78f);
        int inter=span(p.center,h,.5f,.10f,"D\\cap U=("+L+","+number(h)+"]");
        s.w.objects.at(inter).tex="("+L+","+number(h)+"]";
        int a=inc(d,r),b=inc(u,r),c=inc(inter,d),e=inc(inter,u);
        step({a,b},"U="+intervalName(p.center,h+p.radius,true)+" открыто в ℝ.");
        step({c,e},"Пересечение D∩U=("+L+","+number(h)+"] полуоткрыто в ℝ.");
        step({a,c},"Этот интервал открыт в относительной топологии D.");
    }else if(id.starts_with("A.4.")){
        int a=span(p.center-p.radius,p.center+p.radius,.15f,.50f,"",id=="A.4.1"||id=="A.4.2");
        int b=span(p.center-2*p.radius,p.center+2*p.radius,.50f,.50f,"",true);
        int c=line(R,.85f,.50f);
        int f1=inc(a,b),f2=inc(b,c);
        if(id=="A.4.5"){
            int u=span(p.center-1.2*p.radius,p.center+.15*p.radius,.27f,.15f,"U_1="+intervalName(p.center-1.2*p.radius,p.center+.15*p.radius,true),true);
            int v=span(p.center-.15*p.radius,p.center+1.2*p.radius,.70f,.15f,"U_2="+intervalName(p.center-.15*p.radius,p.center+1.2*p.radius,true),true);
            int i=inc(u,c),j=inc(v,c);
            step({i,j},"Два открытых интервала покрывают выбранный K="+intervalName(p.center-p.radius,p.center+p.radius)+".");
            step({i,j,f1},"Каждая точка K лежит хотя бы в одном Uᵢ.");
            step({i,j},"Это конкретное конечное подпокрытие, не доказательство компактности.");
        }else{
            step({f1},"Численная иллюстрация на интервале с центром "+L+".");
            step({f1,f2},"Отображения включения представляют вложение интервалов.");
            step({f1,f2},"Открытые интервалы и их точки иллюстрируют определения, не проверяют произвольное пространство.");
        }
    }else return {};
    return s;
}
}
