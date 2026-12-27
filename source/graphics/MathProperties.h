#pragma once
#include <cstdint>
#include <array>
#include "FiniteDiagram.h"
#include <sstream>
#include <iomanip>

// Evidence is local to the current semantic model. It does not certify the
// general theorem represented by an Atlas scene and never consults Lean.
namespace MathProperties {
using namespace Algebra;
using S=std::string;
enum class Status { Exact, Derived, Numerical, Assumed, Refuted, NumericalViolation, Detached, Unknown };
struct Row { S property; Status status; S detail; };
using Report=std::vector<Row>;
inline const char* statusName(Status status) {
    switch(status){
    case Status::Exact:return "Exact";
    case Status::Derived:return "By construction";
    case Status::Numerical:return "Numerical";
    case Status::Assumed:return "Assumption";
    case Status::Refuted:return "False";
    case Status::NumericalViolation:return "Sample violation";
    case Status::Detached:return "Detached";
    default:return "Unchecked";
    }
}
inline void add(Report& r,S name,Status status,S explanation){r.push_back({std::move(name),status,std::move(explanation)});}
inline const char* constructionName(int k){
    switch(k){case Categorical::Product:return "Product";case Categorical::Coproduct:return "Coproduct";
    case FiniteDiagram::Limit:return "Limit";case FiniteDiagram::Colimit:return "Colimit";case FiniteDiagram::Graph:return "Graph";default:return "Construction";}
}
inline S point(const Group& g,int i){return g.label(i)+" [#"+std::to_string(i)+"]";}
inline S pairWitness(const Group& g,int i,int j){return point(g,i)+", "+point(g,j);}
inline S decimal(double value){std::ostringstream s;s<<std::setprecision(7)<<value;return s.str();}
inline void result(Report& r,S label,bool ok,S yes,S no){add(r,std::move(label),ok?Status::Exact:Status::Refuted,ok?std::move(yes):std::move(no));}
inline bool abelian(const Group& g){
    for(int x=0;x<g.size();++x)for(int y=0;y<x;++y)if(g.mul(x,y)!=g.mul(y,x))return false;
    return true;
}
inline bool finiteGroup(const Group& g,Report& r){
    const int n=g.size();
    if(n<=0){add(r,"Group laws",Status::Refuted,"An algebraic group must contain its identity.");return false;}
    if(g.kind!=Kind::Tabulated){
        bool model=g.n>0&&g.m>0&&(g.kind!=Kind::Dihedral||g.m==2);
        add(r,"Group laws",model?Status::Derived:Status::Refuted,model?"Normal form with modular coordinates; identity, associativity and inverses follow from the implemented construction.":"Invalid normal form dimensions.");
        return model;
    }
    if(n>128){add(r,"Group laws",Status::Unknown,"Table exceeds the exhaustive law-check budget.");return false;}
    if(g.products.size()!=size_t(n)*n||std::any_of(g.products.begin(),g.products.end(),[&](int p){return p<0||p>=n;})){
        add(r,"Group laws",Status::Refuted,"The multiplication table is not closed on the carrier.");return false;
    }
    for(int x=0;x<n;++x){
        if(g.mul(0,x)!=x||g.mul(x,0)!=x){add(r,"Identity",Status::Refuted,"Element 0 is not an identity at "+point(g,x));return false;}
        bool inverse=false;
        for(int y=0;y<n;++y)inverse|=g.mul(x,y)==0&&g.mul(y,x)==0;
        if(!inverse){add(r,"Inverses",Status::Refuted,"No inverse for "+point(g,x));return false;}
        for(int y=0;y<n;++y)for(int z=0;z<n;++z)if(g.mul(g.mul(x,y),z)!=g.mul(x,g.mul(y,z))){
            add(r,"Associativity",Status::Refuted,"Witness: "+pairWitness(g,x,y)+", "+point(g,z));return false;
        }
    }
    add(r,"Group laws",Status::Exact,"Checked closure, identity, all inverses and all "+std::to_string(n*n*n)+" associativity triples.");return true;
}
inline void finiteAlgebra(const Group& g,Report& r){
    if(!finiteGroup(g,r))return;
    const int n=g.size();
    bool commutes=true;int a=0,b=0;
    for(int i=0;i<n&&commutes;++i)for(int j=0;j<i;++j)if(g.mul(i,j)!=g.mul(j,i)){commutes=false;a=i;b=j;break;}
    result(r,g.ring()||g.module()?"Abelian addition":"Commutative",commutes,"All pairs commute.",pairWitness(g,a,b)+" do not commute.");
    if(g.ring()){
        bool supported=Categorical::residue(g)||(n<=128&&g.ringProducts.size()==size_t(n)*n&&g.ringUnit>=0&&g.ringUnit<n);
        if(!supported){add(r,"Ring laws",Status::Unknown,"No supported multiplication table.");return;}
        bool ring=commutes;S failure="Addition is not abelian.";
        if(!g.ringProducts.empty()&&std::any_of(g.ringProducts.begin(),g.ringProducts.end(),[&](int p){return p<0||p>=n;})){
            add(r,"Ring laws",Status::Refuted,"Multiplication is not closed on the carrier.");return;
        }
        for(int x=0;x<n&&ring;++x){
            if(g.ringMul(g.ringOne(),x)!=x||g.ringMul(x,g.ringOne())!=x){ring=false;failure="Unit law fails at "+point(g,x);break;}
            if(Categorical::residue(g))continue;
            for(int y=0;y<n&&ring;++y)for(int z=0;z<n;++z)
                if(g.ringMul(g.ringMul(x,y),z)!=g.ringMul(x,g.ringMul(y,z))||
                   g.ringMul(x,g.mul(y,z))!=g.mul(g.ringMul(x,y),g.ringMul(x,z))||
                   g.ringMul(g.mul(x,y),z)!=g.mul(g.ringMul(x,z),g.ringMul(y,z))){
                    ring=false;failure="Associativity or distributivity fails at "+pairWitness(g,x,y)+", "+point(g,z);break;
                }
        }
        if(!ring){add(r,"Ring laws",Status::Refuted,failure);return;}
        add(r,"Ring laws",Categorical::residue(g)?Status::Derived:Status::Exact,Categorical::residue(g)?"Modular addition and multiplication in Z/n.":"Checked the unit, associativity and both distributive laws.");
        bool multCommutes=true;
        for(int i=0;i<n&&multCommutes;++i)for(int j=0;j<i;++j)if(g.ringMul(i,j)!=g.ringMul(j,i)){multCommutes=false;a=i;b=j;break;}
        result(r,"Commutative multiplication",multCommutes,"All products commute.",pairWitness(g,a,b)+" do not commute under multiplication.");
        int units=0,nonunit=0;
        for(int x=0;x<n;++x){
            bool inv=false;
            for(int y=0;y<n;++y)if(g.ringMul(x,y)==g.ringOne()&&g.ringMul(y,x)==g.ringOne()){inv=true;break;}
            if(inv)++units;else if(x)nonunit=x;
        }
        add(r,"Units",Status::Exact,std::to_string(units)+" elements have two-sided multiplicative inverses.");
        bool field=n>1&&multCommutes&&units==n-1;
        result(r,"Field",field,"Every nonzero element is invertible and multiplication is commutative.",
            n==1?"The zero ring is excluded (0 = 1).":!multCommutes?"Multiplication is not commutative.":point(g,nonunit)+" is nonzero and not invertible.");
    }else if(g.module()){
        if(!commutes||g.scalars<=0){add(r,"Module laws",Status::Refuted,"An abelian group and a positive scalar modulus are required.");return;}
        int witness=-1;
        for(int x=0;x<n;++x)if(g.power(x,g.scalars)!=0){witness=x;break;}
        result(r,"Module laws",witness<0,"The implemented scalar action is repeated addition modulo "+std::to_string(g.scalars)+(g.action?" via coordinate projection.":".")+" Every element is annihilated by that modulus.",
            witness<0?"":point(g,witness)+" is not annihilated by the scalar modulus.");
    }else{
        int maximal=0;bool cyclic=false;
        // The group laws have been checked, so order() terminates.
        for(int i=0;i<n;++i){int o=g.order(i);maximal=std::max(maximal,o);if(o==n){cyclic=true;a=i;break;}}
        result(r,"Cyclic",cyclic,"Generator: "+point(g,a),"No element has order "+std::to_string(n)+". Largest order: "+std::to_string(maximal)+".");
    }
}
inline Report object(const Workspace& w,int id){
    Report r;
    if(!w.objects.contains(id))return r;
    auto& g=w.objects.at(id);
    if(g.detachedConstruction){
        add(r,constructionName(g.detachedConstruction),Status::Detached,"Detached snapshot of a former construction. Former carrier and attached arrows are retained; no current universal-property certificate. Rebuild from the current diagram.");
    }else if(g.constructionKind){
        bool valid=false;
        try{
            valid=g.constructionKind==FiniteDiagram::Graph?FiniteDiagram::validGraph(w,id):
                g.constructionKind>=FiniteDiagram::Limit?FiniteDiagram::validDiagramConstruction(w,id):Categorical::validConstruction(w,id);
        }catch(const std::exception&){add(r,constructionName(g.constructionKind),Status::Unknown,"Construction validation could not finish within supported bounds.");return r;}
        bool families=g.rank<0&&g.constructionCategory==int(Morph::Module)&&g.constructionKind<=2;
        add(r,constructionName(g.constructionKind),
            !valid?Status::Refuted:g.constructionExact?Status::Exact:families?Status::Derived:Status::Assumed,
            !valid?"Construction or canonical leg data no longer matches the definition.":
                families?"Verified the basis families and the coordinate rule of every canonical map.":
                g.constructionExact?"Reconstructed the finite object and verified its canonical legs against the defining data.":"Symbolic construction recorded; existence/commutation is not computationally verified.");
    }
    if(g.abstract()){
        if(g.form==Form::Category||Categorical::generic(g)){
            add(r,"Category object",Status::Assumed,"Formal object; no enumerated carrier or operations.");return r;
        }
        const bool numeric=g.rank>0&&!g.freeWord&&!g.symbolicFree&&(g.base=="R"||g.base=="Q"||g.base=="Z"||g.base=="N"||g.base=="C");
        if(g.form==Form::Interval){
            bool openLo=g.tex.starts_with("("),openHi=g.tex.ends_with(")");
            bool empty=g.hi<g.lo||(g.hi==g.lo&&(openLo||openHi));
            add(r,"Interval",Status::Derived,"Recorded real interval: "+S(openLo?"(":"[")+decimal(g.lo)+", "+decimal(g.hi)+(openHi?")":"]")+".");
            result(r,"Nonempty",!empty,"Interval contains a point.", "Reversed bounds or an excluded singleton.");
            add(r,"Bounded",Status::Derived,"Both endpoints are finite.");
        }else if(g.freeWord){
            add(r,"Free group",Status::Derived,"Reduced signed words on "+std::to_string(g.rank)+" generators with cancellation.");
            add(r,"Finite carrier",Status::Refuted,"A positive-rank free group is infinite.");
            result(r,"Commutative",g.rank==1,"Rank one is infinite cyclic.","Distinct generator words ab and ba are unequal.");
        }else if(g.symbolicFree){
            add(r,"Free group",Status::Assumed,"Symbolic generator family; no exhaustive element enumeration.");
        }else if(numeric){
            if(g.integerStep==0&&g.base=="Z"&&g.rank==1)add(r,"Cardinality",Status::Derived,"Only the zero coordinate is represented.");
            else add(r,"Finite carrier",Status::Refuted,"The modeled numeric carrier "+g.base+" with nonzero dimension is infinite.");
            if(g.ring()&&g.rank==1&&g.integerStep==1&&g.form!=Form::Product&&g.form!=Form::Quotient){
                if(g.base=="Q"||g.base=="R"||g.base=="C")
                    add(r,"Field",Status::Derived,"Standard "+g.base+" operations form a field; not an enumeration.");
                else if(g.base=="Z")add(r,"Field",Status::Refuted,"2 has no inverse in the integers.");
            }
        }else add(r,"Carrier cardinality",Status::Unknown,"The symbolic carrier is not enumerated.");
        if(!g.set()&&!g.freeWord&&!g.ring()&&!g.module())add(r,"Group laws",Status::Assumed,"The object is declared a group; its operations are not exhaustively evaluated.");
        if(g.ring())add(r,"Ring laws",Status::Assumed,"Ring structure is declared; no exhaustive table is present.");
        if(g.module())add(r,"Module laws",Status::Assumed,"Module structure is declared; no exhaustive action table is present.");
        return r;
    }
    add(r,"Cardinality",Status::Exact,std::to_string(g.size())+" elements in the enumerated carrier.");
    result(r,"Nonempty",g.size()!=0,"At least one element.","Empty carrier.");
    if(!g.set())finiteAlgebra(g,r);
    return r;
}
inline void assumptions(Report& r,int flags){
    for(auto [mask,name]:{std::pair{1,"Monomorphism"},std::pair{2,"Epimorphism"},std::pair{4,"Isomorphism"}}){
        if(!(flags&mask))continue;
        auto found=std::find_if(r.begin(),r.end(),[&](auto& p){return p.property==name;});
        if(found==r.end()||found->status==Status::Unknown){
            if(found!=r.end()){found->status=Status::Assumed;found->detail="Declared by the diagram/Atlas tag; not independently checked.";}
            else add(r,name,Status::Assumed,"Declared by the diagram/Atlas tag; not independently checked.");
        }else if(found->status==Status::Refuted)found->detail+=" Conflicts with the declared diagram tag.";
    }
}
inline bool finiteImage(const Group& a,const Group& b,const Arrow& f){
    return !a.abstract()&&!b.abstract()&&(!f.image.empty()||f.emptyMap)&&int(f.image.size())==a.size()&&
        std::all_of(f.image.begin(),f.image.end(),[&](int y){return y>=0&&y<b.size();});
}
inline bool scalar(const Group& g){return g.abstract()&&g.rank==1&&!g.freeWord&&!g.symbolicFree&&(g.form==Form::Interval||g.base=="R"||g.base=="Q"||g.base=="Z"||g.base=="N");}
inline bool allowed(const Group& g,double x){
    if(!std::isfinite(x))return false;
    if(g.form==Form::Interval&&(x<g.lo||x>g.hi||(x==g.lo&&g.tex.starts_with("("))||(x==g.hi&&g.tex.ends_with(")"))))return false;
    if((g.tex=="R^*"||g.tex=="R*"||g.tex=="\\mathbb{R}^*"||g.tex=="\\mathbb{R}^{*}"||g.tex=="\\mathbb{R}^\\times"||g.tex=="\\mathbb{R}^{\\times}")&&x==0)return false;
    if(g.base=="N")return x>=0&&std::floor(x)==x;
    if(g.base=="Z")return std::floor(x)==x&&(g.integerStep?std::fmod(x,g.integerStep)==0:x==0);
    return true;
}
inline bool scalarEvaluable(const Workspace& w,int id,std::map<int,bool>& cache,int depth=0){
    if(depth>64||!w.arrows.contains(id))return false;
    if(cache.contains(id))return cache.at(id);
    auto& f=w.arrows.at(id);auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
    if(f.type==Morph::Formal||!scalar(a)||!scalar(b))return cache[id]=false;
    if(f.first)return cache[id]=scalarEvaluable(w,f.first,cache,depth+1)&&scalarEvaluable(w,f.second,cache,depth+1);
    return cache[id]=f.formula.valid()||!f.polynomial.empty()||(f.from==f.to&&f.path.empty()&&f.columns.empty());
}
inline std::optional<double> evaluateSample(const Workspace& w,int id,double x,int& budget,int depth=0){
    if(--budget<0||depth>64||!w.arrows.contains(id))return {};
    auto& f=w.arrows.at(id);auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
    if(!scalar(a)||!scalar(b)||!allowed(a,x))return {};
    if(f.first){
        auto y=evaluateSample(w,f.first,x,budget,depth+1);
        return y?evaluateSample(w,f.second,*y,budget,depth+1):std::nullopt;
    }
    if(f.formula.valid()){
        budget-=int(f.formula.terms.size());
        if(budget<0)return {};
        double y=f.formula(x);return std::isfinite(y)?std::optional<double>{y}:std::nullopt;
    }
    if(!f.polynomial.empty()){
        budget-=int(f.polynomial.size());
        if(budget<0)return {};
        double y=0;for(auto it=f.polynomial.rbegin();it!=f.polynomial.rend();++it)y=y*x+*it;
        return std::isfinite(y)?std::optional<double>{y}:std::nullopt;
    }
    if(f.path.empty()&&f.from==f.to)return x;
    return {};
}
inline void sample(const Workspace& w,int id,Report& r){
    const auto& f=w.arrows.at(id);const auto& a=w.objects.at(f.from);const auto& b=w.objects.at(f.to);
    std::map<int,bool> cache;
    if(!scalarEvaluable(w,id,cache))return;
    // Explicit, bounded probe set, independent of user zoom. No inference
    // of global continuity, injectivity, or surjectivity from samples.
    double lo=a.form==Form::Interval?a.lo:a.base=="N"?0:-8;
    double hi=a.form==Form::Interval?a.hi:a.base=="N"?32:8;
    std::set<double> points;
    if(a.base=="N"||a.base=="Z")for(int i=a.base=="N"?0:-64;i<=64;++i)points.insert(double(i)*(a.base=="Z"?a.integerStep:1));
    else for(int step=0;step<=128;++step)points.insert(lo+(hi-lo)*step/128);
    int total=0,ok=0;S failure,rangeFailure,orderFailure,collision;
    double prev=0,prevX=0;bool have=false;
    // Exact equality of floating values is still only numerical evidence.
    std::map<double,double> seen;
    for(double x:points)if(allowed(a,x)){
        ++total;int budget=4096;auto y=evaluateSample(w,id,x,budget);
        if(budget<0){add(r,"Numerical sampling",Status::Unknown,"Composition exceeded the per-sample evaluation budget.");return;}
        if(!y){if(failure.empty())failure="Undefined/nonfinite evaluation at x = "+decimal(x);continue;}
        ++ok;
        if(!allowed(b,*y)&&rangeFailure.empty())rangeFailure="x = "+decimal(x)+" gives y = "+decimal(*y)+", outside the modeled target.";
        if(have&&*y<prev&&orderFailure.empty())orderFailure="f("+decimal(prevX)+") = "+decimal(prev)+" > f("+decimal(x)+") = "+decimal(*y);
        auto [it,inserted]=seen.emplace(*y,x);
        if(!inserted&&collision.empty())collision="Equal sampled values at x = "+decimal(it->second)+" and x = "+decimal(x)+" (y = "+decimal(*y)+").";
        prev=*y;prevX=x;have=true;
    }
    if(!total)return;
    const S scope=std::to_string(total)+" domain samples on ["+decimal(*points.begin())+", "+decimal(*points.rbegin())+"].";
    add(r,"Defined on sampled domain",failure.empty()?Status::Numerical:Status::NumericalViolation,failure.empty()?scope+" All evaluations finite.":failure+". "+scope);
    add(r,"Sampled target membership",!rangeFailure.empty()?Status::NumericalViolation:b.base=="Q"?Status::Unknown:ok<total?Status::Unknown:Status::Numerical,
        !rangeFailure.empty()?rangeFailure:b.base=="Q"?"Floating values do not establish rationality.":ok<total?"Some domain points are undefined.":"All "+std::to_string(ok)+" finite sampled outputs are in the modeled target.");
    if(ok>=2){
        add(r,"Nondecreasing on samples",orderFailure.empty()?Status::Numerical:Status::NumericalViolation,orderFailure.empty()?scope+" No decreasing sampled pair found.":orderFailure);
        add(r,"Distinct sampled outputs",collision.empty()?Status::Numerical:Status::NumericalViolation,collision.empty()?std::to_string(ok)+" outputs are distinct; not a global injectivity proof.":collision);
    }
    if(a.base=="R"||a.form==Form::Interval||a.base=="Q")add(r,"Continuity",Status::Unknown,"Sampling cannot certify continuity or exclude narrow discontinuities.");
}
// Multivariate formula sampling uses the same coordinate model as plots.
// Keep the raw final vector so a codomain violation is distinct from a
// nonfinite evaluation; intermediate domain violations are also reported.
// We deliberately do not infer a theorem from finitely many floating values.
using Vector=std::vector<double>;
inline S vectorText(const Vector& value){
    S result="(";
    for(double x:value){if(result.size()>1)result+=", ";result+=decimal(x);}
    return result+")";
}
inline bool coordinateFormulaTree(const Workspace& w,int id,std::map<int,int>& cache,int depth=0){
    // State 0 unsupported, 1 supported scalar/identity/linear leaf,
    // 2 supported tree containing at least one multivariate formula.
    if(depth>64||!w.arrows.contains(id))return false;
    if(cache.contains(id))return cache.at(id)>0;
    auto& f=w.arrows.at(id);auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
    int n=coordinateDimension(a),m=coordinateDimension(b);
    if(!coordinateCarrier(a)||!coordinateCarrier(b)||f.type==Morph::Formal){cache[id]=0;return false;}
    if(f.first){
        bool supported=coordinateFormulaTree(w,f.first,cache,depth+1)&&coordinateFormulaTree(w,f.second,cache,depth+1);
        cache[id]=supported?std::max(cache.at(f.first),cache.at(f.second)):0;return supported;
    }
    if(!f.coordinateFormulas.empty()){
        bool supported=coordinateFormulaEndpoints(a,b)&&f.type==Morph::Function&&
            int(f.coordinateFormulas.size())==m&&std::all_of(f.coordinateFormulas.begin(),f.coordinateFormulas.end(),
                [&](const auto& formula){return formula.valid()&&formula.variablesUsed()<=n;});
        cache[id]=supported?2:0;return supported;
    }
    if(f.formula.valid()||!f.polynomial.empty()){
        cache[id]=n==1&&m==1?1:0;return cache.at(id)>0;
    }
    if(f.path.empty()&&f.from==f.to&&n==m&&f.columns.empty()){
        cache[id]=1;return true;
    }
    // Real/rational linear-column rules match Workspace::evaluateCoordinates.
    bool linear=(realCoordinates(a)||a.base=="Q")&&(realCoordinates(b)||b.base=="Q")&&
        (f.type==Morph::Function||(f.type==Morph::Module&&a.module()&&b.module()&&a.base==b.base))&&
        int(f.columns.size())==n&&std::all_of(f.columns.begin(),f.columns.end(),[&](const auto& col){return int(col.size())==m;});
    cache[id]=linear?1:0;return linear;
}
enum class CoordinateEvaluation { Value, Undefined, IntermediateDomain, Budget };
struct CoordinateSample { CoordinateEvaluation state=CoordinateEvaluation::Undefined; Vector output; int stage=0; };
inline CoordinateSample evaluateCoordinateSample(const Workspace& w,int id,const Vector& x,int& budget,int depth=0){
    if(--budget<0||depth>64)return {CoordinateEvaluation::Budget,{},id};
    auto& f=w.arrows.at(id);auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
    if(!allowsCoordinates(a,x))return {CoordinateEvaluation::IntermediateDomain,x,id};
    if(f.first){
        auto y=evaluateCoordinateSample(w,f.first,x,budget,depth+1);
        if(y.state!=CoordinateEvaluation::Value)return y;
        return evaluateCoordinateSample(w,f.second,y.output,budget,depth+1);
    }
    Vector y;
    if(!f.coordinateFormulas.empty()){
        for(auto& formula:f.coordinateFormulas){
            budget-=int(formula.terms.size());
            if(budget<0)return {CoordinateEvaluation::Budget,{},id};
            y.push_back(formula(x));
        }
    }else if(f.formula.valid()){
        budget-=int(f.formula.terms.size());
        if(budget<0)return {CoordinateEvaluation::Budget,{},id};
        y.push_back(f.formula(x.front()));
    }else if(!f.polynomial.empty()){
        budget-=int(f.polynomial.size());
        if(budget<0)return {CoordinateEvaluation::Budget,{},id};
        double value=0;for(auto it=f.polynomial.rbegin();it!=f.polynomial.rend();++it)value=value*x.front()+*it;
        y.push_back(value);
    }else if(f.path.empty()&&f.from==f.to&&f.columns.empty())y=x;
    else {
        int m=coordinateDimension(b);
        budget-=int(x.size())*m;
        if(budget<0)return {CoordinateEvaluation::Budget,{},id};
        y.assign(size_t(m),0.);
        for(size_t i=0;i<x.size();++i)for(int j=0;j<m;++j)y[j]+=x[i]*f.columns[i][j];
    }
    if(std::any_of(y.begin(),y.end(),[](double value){return !std::isfinite(value);}))return {CoordinateEvaluation::Undefined,{},id};
    return {CoordinateEvaluation::Value,std::move(y),id};
}
inline std::set<Vector> coordinateProbeSet(const Group& g){
    int n=coordinateDimension(g);std::set<Vector> points;
    if(n<=0||n>26)return points;
    auto insert=[&](Vector x){if(allowsCoordinates(g,x))points.insert(std::move(x));};
    if(n==1&&g.form==Form::Interval){
        for(int i=0;i<=32;++i)insert({g.lo+(g.hi-g.lo)*i/32.});
        return points;
    }
    double lo=g.base=="N"?0.:g.base=="Q"?-.5:g.base=="Z"?-double(g.integerStep):-1.;
    double hi=g.base=="N"?2.:g.base=="Q"?.5:g.base=="Z"?double(g.integerStep):1.;
    double mid=g.base=="N"?1.:0.;
    std::array<double,3> values{lo,mid,hi};
    if(n==1){
        for(int k=-8;k<=8;++k)insert({g.base=="N"?double(k+8):g.base=="Z"?double(k)*g.integerStep:g.base=="Q"?k*.5:double(k)});
    }else if(n<=5){
        int count=1;for(int j=0;j<n;++j)count*=3;
        for(int code=0;code<count;++code){
            int digit=code;Vector x(n);
            for(double& v:x){v=values[digit%3];digit/=3;}
            insert(std::move(x));
        }
    }else{
        // No exponential grid in high rank. Probe origin/center, axes,
        // diagonals, neighboring-coordinate pairs; total <= 158 points.
        Vector center(n,mid);insert(center);
        insert(Vector(n,lo));insert(Vector(n,hi));
        for(int i=0;i<n;++i){
            for(double v:{lo,hi}){auto x=center;x[i]=v;insert(x);}
            for(double v:{lo,hi}){auto x=center;x[i]=v;x[(i+1)%n]=v;insert(x);}
        }
    }
    return points;
}
inline void sampleCoordinateMap(const Workspace& w,int id,Report& r){
    std::map<int,int> cache;
    if(!coordinateFormulaTree(w,id,cache)||cache.at(id)!=2)return;
    const auto& f=w.arrows.at(id);const auto& a=w.objects.at(f.from);const auto& b=w.objects.at(f.to);
    auto points=coordinateProbeSet(a);
    if(points.empty()){add(r,"Coordinate sampling",Status::Unknown,"No eligible probes in the modeled domain.");return;}
    S scope=std::to_string(points.size())+" valid input probes ("+std::to_string(coordinateDimension(a))+" input coordinates, "+
        std::to_string(coordinateDimension(b))+" output coordinates; "+(coordinateDimension(a)>5?"center/axis/pair samples":coordinateDimension(a)==1?"one-dimensional sample":"small tensor grid")+").";
    S undefined,rangeFailure,collision;
    int passed=0,finiteValues=0;
    std::map<Vector,Vector> seen;
    for(auto& x:points){
        int budget=4096;auto value=evaluateCoordinateSample(w,id,x,budget);
        if(value.state==CoordinateEvaluation::Budget){add(r,"Coordinate sampling",Status::Unknown,"Composition exceeded the per-sample evaluation budget.");return;}
        if(value.state!=CoordinateEvaluation::Value){
            if(undefined.empty())undefined=value.state==CoordinateEvaluation::IntermediateDomain?
                "At x = "+vectorText(x)+", intermediate vector "+vectorText(value.output)+" is outside map #"+std::to_string(value.stage)+"'s domain.":
                "Undefined/nonfinite evaluation at x = "+vectorText(x)+" in map #"+std::to_string(value.stage)+".";
            continue;
        }
        ++finiteValues;
        if(!allowsCoordinates(b,value.output)){
            if(rangeFailure.empty())rangeFailure="x = "+vectorText(x)+" gives y = "+vectorText(value.output)+", outside the modeled target.";
            continue;
        }
        ++passed;
        auto [it,inserted]=seen.emplace(value.output,x);
        if(!inserted&&collision.empty())collision="Equal sampled vectors at x = "+vectorText(it->second)+" and x = "+vectorText(x)+" (y = "+vectorText(value.output)+").";
    }
    add(r,"Defined on sampled domain",undefined.empty()?Status::Numerical:Status::NumericalViolation,undefined.empty()?scope+" All evaluations finite.":undefined+" "+scope);
    add(r,"Sampled target membership",!rangeFailure.empty()?Status::NumericalViolation:b.base=="Q"||finiteValues<int(points.size())?Status::Unknown:Status::Numerical,
        !rangeFailure.empty()?rangeFailure:b.base=="Q"?"Floating vectors do not establish rationality.":finiteValues<int(points.size())?"Some probe evaluations were undefined.":std::to_string(passed)+" output vectors lie in the modeled target.");
    if(passed>=2)add(r,"Distinct sampled outputs",collision.empty()?Status::Numerical:Status::NumericalViolation,
        collision.empty()?std::to_string(passed)+" sampled output vectors are distinct; not a global injectivity proof.":collision+" Numerical equality only.");
    if(a.base=="R"||a.base=="Q"||a.form==Form::Interval)add(r,"Continuity",Status::Unknown,"Finite vector probes cannot certify continuity.");
}
inline Report arrow(const Workspace& w,int id,int flags=0){
    Report r;
    if(!w.arrows.contains(id))return r;
    auto& f=w.arrows.at(id);auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
    if(f.universalKind){
        try{
            bool valid=f.universalKind>=FiniteDiagram::LimitMediator?FiniteDiagram::validMediator(w,id):Categorical::validMediator(w,id);
            add(r,"Unique mediator",!valid?Status::Refuted:finiteImage(a,b,f)?Status::Exact:!f.basisRule.empty()?Status::Derived:Status::Assumed,
                !valid?"Recorded mediator no longer matches its defining maps.":!f.basisRule.empty()?"Reconstructed the rule from the component maps.":finiteImage(a,b,f)?"Rebuilt the finite factor map from its defining legs; agrees with the current table.":"Recorded symbolic universal rule; not a verified finite mediator.");
        }catch(const std::exception&){add(r,"Unique mediator",Status::Unknown,"Unable to complete validation.");}
    }
    if(finiteImage(a,b,f)){
        add(r,"Total function",Status::Exact,"All "+std::to_string(a.size())+" domain elements have valid target indices.");
        Map first(b.size(),-1);int left=-1,right=-1,missing=-1;
        for(int x=0;x<a.size();++x){
            int y=f.image[x];if(first[y]<0)first[y]=x;else if(left<0){left=first[y];right=x;}
        }
        for(int y=0;y<b.size();++y)if(first[y]<0){missing=y;break;}
        bool mono=left<0,epi=missing<0;
        S collision=mono?"":pairWitness(a,left,right)+" both map to "+point(b,f.image[left])+".";
        S missed=epi?"":point(b,missing)+" has no preimage.";
        result(r,"Injective",mono,"No two domain elements have the same image.",collision);
        result(r,"Surjective",epi,"Every target element has a preimage.",missed);
        result(r,"Bijective",mono&&epi,"The image table has an inverse.",!mono?collision:missed);
        bool structure=validMap(a,b,f.image,f.type);
        if(f.type!=Morph::Function){
            S bad="The image table violates the declared homomorphism laws.";
            if(!structure&&!a.set()&&!b.set()){
                bool found=false;for(int x=0;x<a.size()&&!found;++x)for(int y=0;y<a.size();++y)
                    if(f.image[a.mul(x,y)]!=b.mul(f.image[x],f.image[y])){bad="Operation preservation fails at "+pairWitness(a,x,y);found=true;break;}
                if(!found&&f.type==Morph::Ring&&a.ring()&&b.ring()){
                    if(f.image[a.ringOne()]!=b.ringOne())bad="The unit is not preserved.";
                    else for(int x=0;x<a.size()&&!found;++x)for(int y=0;y<a.size();++y)
                        if(f.image[a.ringMul(x,y)]!=b.ringMul(f.image[x],f.image[y])){bad="Multiplication is not preserved at "+pairWitness(a,x,y);found=true;break;}
                }
            }
            result(r,"Preserves declared structure",structure,"All operation checks for "+S(Categorical::categoryName(f.type))+" passed.",bad);
        }
        if(structure){
            result(r,"Monomorphism",mono,"Injective map in the declared concrete category.",collision);
            if(f.type==Morph::Ring&&!epi)add(r,"Epimorphism",Status::Unknown,"A nonsurjective ring map can still be epi; no categorical epi test is implemented.");
            else result(r,"Epimorphism",epi,"Surjectivity implies categorical epimorphism.",missed);
            result(r,"Isomorphism",mono&&epi,"Bijective structure-preserving map.",!mono?collision:missed);
        }else add(r,"Categorical properties",Status::Unknown,"The map is not validated as a morphism of the declared category.");
    }else if(!a.abstract()&&!b.abstract()&&(!f.image.empty()||f.emptyMap)){
        add(r,"Total function",Status::Refuted,"The image table has missing or out-of-range entries.");
    }else if(!f.basisRule.empty()&&validBasisRule(a,b,f.basisRule)){
        add(r,"Preserves declared structure",Status::Derived,"Each basis vector has a finitely supported image. Extending by linearity defines the map on every finite sum.");
        add(r,"Generator rule",Status::Exact,std::to_string(f.basisRule.size())+" terms with integer coefficients.");
    }else if(f.from==f.to&&f.path.empty()&&f.formula.source.empty()&&f.polynomial.empty()&&f.coordinateFormulas.empty()&&f.columns.empty()&&!f.first){
        add(r,"Identity",Status::Derived,"The workspace stores the identity on this object.");
        for(auto name:{"Monomorphism","Epimorphism","Isomorphism"})add(r,name,Status::Derived,"Identity morphisms have this property in every category.");
    }else {
        sample(w,id,r);
        if(r.empty()||std::none_of(r.begin(),r.end(),[](const auto& row){return row.property=="Defined on sampled domain";}))sampleCoordinateMap(w,id,r);
        if(f.type!=Morph::Function&&f.type!=Morph::Formal)add(r,"Preserves declared structure",Status::Assumed,"Declared "+S(Categorical::categoryName(f.type))+" morphism; no exhaustive operation check available.");
        if(r.empty())add(r,"Map definition",Status::Unknown,"Symbolic or partially specified map; no complete evaluable graph is available.");
        for(auto name:{"Monomorphism","Epimorphism","Isomorphism"})add(r,name,Status::Unknown,"Not established by the available data.");
    }
    assumptions(r,flags);return r;
}
}
