#pragma once
#include "MapPlot.h"
#include <array>
#include <set>

// A probe stores an actual element (finite index, signed reduced word,
// integer coordinates, numerical scalars or full real tuples), not a position in a view.
// Traversal never mixes forward and reverse edges into a purported composition.
namespace ElementProbes {
using namespace Algebra;
struct Value {
    Map coordinates;
    std::optional<double> scalar;
    std::vector<double> tuple;
    bool operator==(const Value&) const=default;
};
struct Pin {
    int object=0,slot=0;
    Value value;
    bool operator==(const Pin&) const=default;
};
constexpr int maxPins=6,maxHits=384,maxDepth=12,maxInverseEvaluations=24000;
inline bool approximatelyEqual(double a,double b){return std::abs(a-b)<=1e-8*(1+std::max(std::abs(a),std::abs(b)));}
inline bool match(const Value& a,const Value& b){
    // Real inverse witnesses are approximations, never a proof of equality.
    if(a.scalar&&b.scalar)return approximatelyEqual(*a.scalar,*b.scalar);
    if(!a.tuple.empty()&&!b.tuple.empty())return a.tuple.size()==b.tuple.size()&&std::equal(a.tuple.begin(),a.tuple.end(),b.tuple.begin(),approximatelyEqual);
    return a==b;
}
inline std::vector<double> components(const Value& v){
    if(v.scalar)return {*v.scalar};if(!v.tuple.empty())return v.tuple;return std::vector<double>(v.coordinates.begin(),v.coordinates.end());
}
inline bool numerical(const Value& v){return v.scalar.has_value()||!v.tuple.empty();}
inline bool realTupleCarrier(const Group& g){return coordinateCarrier(g)&&(g.base=="R"||g.base=="Q")&&g.rank>1;}
inline const Group& scalarCarrier(const Workspace& w,int id){
    auto& g=w.objects.at(id);
    if(g.graphOf&&w.arrows.contains(g.graphOf))return w.objects.at(w.arrows.at(g.graphOf).from);
    return g;
}
inline std::optional<Value> canonical(const Workspace& w,int id,Value v){
    auto found=w.objects.find(id);if(found==w.objects.end())return {};
    const auto& g=found->second;const auto& carrier=scalarCarrier(w,id);
    if(v.coordinates.size()>128||v.tuple.size()>52||v.scalar&&!std::isfinite(*v.scalar)||
       v.scalar&&!v.coordinates.empty()||!v.tuple.empty()&&(v.scalar||!v.coordinates.empty())||
       std::any_of(v.tuple.begin(),v.tuple.end(),[](double x){return !std::isfinite(x);}))return {};
    if(!g.abstract()){
        if(!v.tuple.empty()){
            if(!allowsCoordinates(g,v.tuple))return {};v={{int(v.tuple[0])},{},{}};
        }
        if(v.scalar||v.coordinates.size()!=1||v.coordinates[0]<0||v.coordinates[0]>=g.size())return {};
        return v;
    }
    if(g.symbolicFree||g.form==Form::Category)return {};
    if(g.graphOf&&w.arrows.contains(g.graphOf)){
        auto& f=w.arrows.at(g.graphOf);auto& a=w.objects.at(f.from);auto& b=w.objects.at(f.to);
        if(w.realMap(g.graphOf)){
            if(!v.tuple.empty())return {};
            if(!v.scalar){if(v.coordinates.size()!=1)return {};v={{},double(v.coordinates[0])};}
            if(!MapPlot::allowedScalar(carrier,*v.scalar)||!(MapPlot::scalarMap(w,g.graphOf)?MapPlot::evaluateScalar(w,g.graphOf,*v.scalar):w.evaluateReal(g.graphOf,*v.scalar)))return {};
            return v;
        }
        // Γ with real or mixed coordinate factors contains the complete
        // numeric (x,f(x)) tuple, including coordinates not projected.
        int n=coordinateDimension(a),m=coordinateDimension(b);
        if(w.coordinateMap(g.graphOf)&&(a.base=="R"||a.base=="Q"||b.base=="R"||b.base=="Q")){
            auto values=components(v);if(v.scalar||n<=0||m<=0||int(values.size())!=n+m)return {};
            std::vector<double> left(values.begin(),values.begin()+n),right(values.begin()+n,values.end());
            if(!allowsCoordinates(a,left)||!allowsCoordinates(b,right))return {};
            auto y=w.evaluateCoordinates(g.graphOf,left);if(!y||y->size()!=right.size()||!std::equal(y->begin(),y->end(),right.begin(),approximatelyEqual))return {};
            left.insert(left.end(),y->begin(),y->end());return Value{{},{},std::move(left)};
        }
        // Indexed graph points are genuine (x,f(x)) tuples. The abstract graph
        // itself has rank zero, so its factors determine the dimensions.
        if(!v.tuple.empty()){
            Map ints;for(double x:v.tuple){if(std::floor(x)!=x||std::abs(x)>1e8)return {};ints.push_back(int(x));}v={std::move(ints),{},{}};
        }
        if(v.scalar||n<=0||m<=0||int(v.coordinates.size())!=n+m)return {};
        Map left(v.coordinates.begin(),v.coordinates.begin()+n),right(v.coordinates.begin()+n,v.coordinates.end());
        if(!canonical(w,f.from,{left,{}})||!canonical(w,f.to,{right,{}}))return {};
        try{auto evaluated=w.evaluate(g.graphOf,left);if(!evaluated||*evaluated!=right)return {};}catch(const std::exception&){return {};}
        return v;
    }
    if(realTupleCarrier(g)){
        auto values=components(v);if(!allowsCoordinates(g,values))return {};
        return Value{{},{},std::move(values)};
    }
    if(!v.tuple.empty()){
        if(!allowsCoordinates(g,v.tuple))return {};
        if(MapPlot::scalar(g)&&g.base!="Z"&&g.base!="N")v={{},v.tuple.front(),{}};
        else{Map ints;for(double x:v.tuple){if(std::floor(x)!=x||std::abs(x)>1e8)return {};ints.push_back(int(x));}v={std::move(ints),{},{}};}
    }
    if(MapPlot::scalar(g)&&g.base!="Z"&&g.base!="N"){
        if(!v.scalar){if(v.coordinates.size()!=1)return {};v={{},double(v.coordinates[0])};}
        return MapPlot::allowedScalar(g,*v.scalar)?std::optional<Value>{v}:std::nullopt;
    }
    if(v.scalar){double x=*v.scalar;if(!MapPlot::allowedScalar(g,x)||x!=std::floor(x)||std::abs(x)>1e8)return {};v={{int(x)},std::nullopt};}
    if(g.freeWord){
        Map reduced;for(int a:v.coordinates){if(a==0||a>g.rank||a< -g.rank)return {};
            if(!reduced.empty()&&reduced.back()==-a)reduced.pop_back();else reduced.push_back(a);}
        v.coordinates=std::move(reduced);return v;
    }
    if(g.rank==0||g.rank<0)return {}; // no invented elements of schematic carriers
    if(int(v.coordinates.size())!=g.rank)return {};
    for(int x:v.coordinates){if(x>100000000||x< -100000000)return {};
        if(g.base=="N"&&x<0)return {};
        if(g.integerStep?x%g.integerStep!=0:x!=0)return {};}
    return v;
}
inline std::optional<Value> discrete(const Workspace& w,int id,Map v){return canonical(w,id,{std::move(v),{}});}
inline std::optional<Value> scalar(const Workspace& w,int id,double x){return canonical(w,id,{{},x});}
inline std::optional<Value> realTuple(const Workspace& w,int id,std::vector<double> x){return canonical(w,id,{{},{},std::move(x)});}
inline std::optional<Value> graphPoint(const Workspace& w,int graphId,Value parameter){
    const auto& g=w.objects.at(graphId);if(!g.graphOf||!w.arrows.contains(g.graphOf))return {};
    auto& f=w.arrows.at(g.graphOf);auto cv=canonical(w,f.from,std::move(parameter));if(!cv)return {};
    if(!g.abstract())return discrete(w,graphId,cv->coordinates);
    if(w.realMap(g.graphOf)){
        if(cv->scalar)return scalar(w,graphId,*cv->scalar);
        if(cv->coordinates.size()==1)return scalar(w,graphId,cv->coordinates[0]);
        return {};
    }
    if(w.coordinateMap(g.graphOf)&&(numerical(*cv)||w.objects.at(f.to).base=="R"||w.objects.at(f.to).base=="Q")){
        auto x=components(*cv);auto y=w.evaluateCoordinates(g.graphOf,x);if(!y)return {};x.insert(x.end(),y->begin(),y->end());return realTuple(w,graphId,std::move(x));
    }
    if(cv->scalar||!cv->tuple.empty())return {};
    try{if(auto y=w.evaluate(g.graphOf,cv->coordinates)){auto tuple=cv->coordinates;tuple.insert(tuple.end(),y->begin(),y->end());return discrete(w,graphId,std::move(tuple));}}catch(const std::exception&){}
    return {};
}
inline std::optional<double> asScalar(const Value& v){if(v.scalar)return v.scalar;if(v.tuple.size()==1)return v.tuple[0];if(v.coordinates.size()==1)return double(v.coordinates[0]);return {};}
inline bool toggle(std::vector<Pin>& pins,const Workspace& w,int id,Value v){
    auto cv=canonical(w,id,std::move(v));if(!cv)return false;
    auto same=std::find_if(pins.begin(),pins.end(),[&](auto& p){return p.object==id&&p.value==*cv;});
    if(same!=pins.end()){pins.erase(same);return true;}
    if(pins.size()>=maxPins)return false;
    int slot=0;while(std::any_of(pins.begin(),pins.end(),[&](auto& p){return p.slot==slot;}))++slot;
    pins.push_back({id,slot,*cv});return true;
}
inline void prune(std::vector<Pin>& pins,const Workspace& w){
    std::erase_if(pins,[&](auto& p){return !canonical(w,p.object,p.value);});
}
struct Hit {Value value;int distance=0;bool numerical=false;};
struct Link {Value from,to;int distance=0;bool numerical=false;};
struct Trace {
    Pin pin;
    std::map<int,std::vector<Hit>> nodes;
    std::map<int,std::vector<Link>> arrows;
    std::map<int,std::vector<Value>> reverseNodes;
    bool sampled=false,truncated=false,unknown=false;
    int count=0;
    bool canReverse(int id,const Value& v)const{
        auto it=reverseNodes.find(id);return it!=reverseNodes.end()&&std::any_of(it->second.begin(),it->second.end(),[&](auto& value){return match(value,v);});
    }
    const Hit* find(int id,const Value& v)const{
        auto it=nodes.find(id);if(it==nodes.end())return nullptr;
        for(auto& h:it->second)if(match(h.value,v))return &h;
        return nullptr;
    }
};
struct Result {Value value;bool numerical=false;};
inline std::optional<Result> image(const Workspace& w,int id,const Value& x,int depth=0){
    if(depth>32||!w.arrows.contains(id))return {};
    auto& f=w.arrows.at(id);if(f.type==Morph::Formal)return {};
    if(f.first){auto a=image(w,f.first,x,depth+1);if(!a)return {};auto b=image(w,f.second,a->value,depth+1);if(b)b->numerical|=a->numerical;return b;}
    const auto& g=w.objects.at(f.from);const auto& h=w.objects.at(f.to);
    try{
        if(g.graphOf&&g.constructionArrows.size()==3&&id==g.constructionArrows[2]&&x.scalar){
            auto y=w.evaluateReal(g.graphOf,*x.scalar);if(!y)return {};
            if(auto v=realTuple(w,f.to,{*x.scalar,*y}))return Result{*v,true};return {};
        }
        if(g.graphOf&&!x.tuple.empty()&&g.constructionArrows.size()>=2){
            auto& original=w.arrows.at(g.graphOf);int n=coordinateDimension(w.objects.at(original.from)),m=coordinateDimension(w.objects.at(original.to));
            if(n<=0||m<=0||int(x.tuple.size())!=n+m)return {};
            if(g.constructionArrows.size()==3&&id==g.constructionArrows[2]){
                if(auto v=realTuple(w,f.to,x.tuple))return Result{*v,true};return {};
            }
            bool first=id==g.constructionArrows[0];if(!first&&id!=g.constructionArrows[1])return {};
            std::vector<double> values(first?x.tuple.begin():x.tuple.begin()+n,first?x.tuple.begin()+n:x.tuple.end());
            if(auto v=realTuple(w,f.to,std::move(values)))return Result{*v,true};return {};
        }
        if(w.coordinateMap(id)&&(numerical(x)||realTupleCarrier(g)||realTupleCarrier(h)||!f.coordinateFormulas.empty())){
            auto y=w.evaluateCoordinates(id,components(x));if(y)if(auto v=realTuple(w,f.to,std::move(*y)))return Result{*v,true};return {};
        }
        if(auto a=asScalar(x);a&&(MapPlot::scalarMap(w,id)&&(!MapPlot::indexedMap(w,id)||x.scalar.has_value())||g.graphOf&&w.realMap(g.graphOf))){
            auto y=MapPlot::scalarMap(w,id)?MapPlot::evaluateScalar(w,id,*a):w.evaluateReal(id,*a);
            if(y)if(auto v=scalar(w,f.to,*y))return Result{*v,true};
            return {};
        }
        if(x.scalar||!x.tuple.empty())return {};
        // Workspace path.empty() is only a trustworthy identity when typed;
        // symbolic rules without a computed evaluation must stay unknown.
        if(f.image.empty()&&f.columns.empty()&&!f.path.empty()&&!f.generatorInclusion&&!g.graphOf)return {};
        if(auto y=w.evaluate(id,x.coordinates))if(auto v=discrete(w,f.to,*y))return Result{*v,false};
    }catch(const std::exception&){}
    return {};
}
inline std::vector<Result> inverse(const Workspace& w,int id,const Value& target,Trace& t,int& budget){
    std::vector<Result> results;
    const auto& f=w.arrows.at(id);const auto& g=w.objects.at(f.from);
    auto add=[&](Value x,bool approximate){
        if(budget--<=0){t.truncated=true;return;}
        auto y=image(w,id,x);if(!y||!match(y->value,target))return;
        if(results.size()>=128){t.truncated=true;return;}
        if(std::none_of(results.begin(),results.end(),[&](auto& item){return match(item.value,x);}))results.push_back({std::move(x),approximate||y->numerical});
    };
    if(f.type==Morph::Formal){t.unknown=true;return results;}
    if(!g.abstract()){
        if(f.image.empty()&&f.columns.empty()&&!f.first&&!g.emptySet)t.unknown=true;
        for(int i=0;i<g.size()&&budget>0;i++)add({{i},{}},false);
        if(budget<=0)t.truncated=true;
        return results;
    }
    const auto& carrier=scalarCarrier(w,f.from);auto val=asScalar(target);
    if(g.graphOf&&g.constructionArrows.size()>=2&&id==g.constructionArrows.front()){
        if(auto point=graphPoint(w,f.from,target))add(*point,numerical(*point));return results;
    }
    if(g.graphOf&&g.constructionArrows.size()==3&&id==g.constructionArrows[2]){
        auto& original=w.arrows.at(g.graphOf);int n=coordinateDimension(w.objects.at(original.from)),m=coordinateDimension(w.objects.at(original.to));
        auto values=components(target);if(n>0&&m>0&&int(values.size())==n+m){values.resize(n);if(auto parameter=realTuple(w,original.from,std::move(values)))if(auto point=graphPoint(w,f.from,*parameter))add(*point,numerical(*point));}
        return results;
    }
    if(MapPlot::scalar(carrier)){
        t.sampled=true;
        if(carrier.base=="N"||carrier.base=="Z"){
            int step=std::max(1,carrier.integerStep);
            for(int i=(carrier.base=="N"?0:-64);i<=64&&budget>0;i++)
                if(auto x=scalar(w,f.from,double(i)*step))add(*x,false);
        }else if(carrier.base=="Q"){
            for(int denominator=1;denominator<=8&&budget>0;denominator++)for(int numerator=-16*denominator;numerator<=16*denominator&&budget>0;numerator++)
                if(auto x=scalar(w,f.from,double(numerator)/denominator))add(*x,true);
        }else if(val&&budget>=1024){
            double lo=carrier.form==Form::Interval?carrier.lo:-16,hi=carrier.form==Form::Interval?carrier.hi:16;
            if(lo==hi){if(auto x=scalar(w,f.from,lo))add(*x,true);return results;}
            auto eval=[&](double x){auto v=scalar(w,f.from,x);if(!v)return NAN+0.;auto y=image(w,id,*v);if(!y)return NAN+0.;return asScalar(y->value).value_or(NAN);};
            budget-=1024;
            RealMath::Samples samples(eval,lo,hi,768);
            for(auto span:samples.inverse(eval,*val)){
                for(int j=0;j<=8;j++)if(auto x=scalar(w,f.from,span.lo+(span.hi-span.lo)*j/8.))add(*x,true);
            }
        }else if(!val&&budget>0){
            // Scalar parameter, vector result: check complete sampled values,
            // never solve a single projected coordinate and claim all others.
            double lo=carrier.form==Form::Interval?carrier.lo:-16,hi=carrier.form==Form::Interval?carrier.hi:16;
            for(int j=0;j<=256&&budget>0;j++)if(auto x=scalar(w,f.from,lo+(hi-lo)*j/256.))add(*x,true);
        }else t.truncated=true;
        if(budget<=0)t.truncated=true;
        return results;
    }
    // Infinite group/lattice fibres are never declared complete. Search
    // actual bounded words or integer coordinate tuples, not display labels.
    if(g.freeWord&&g.rank>0){
        t.sampled=true;std::vector<Map> words(1);
        for(size_t k=0;k<words.size()&&budget>0;k++){
            auto word=words[k];add({word,{}},false);if(word.size()>=3)continue;
            for(int j=1;j<=g.rank;j++)for(int sign:{-1,1}){
                int letter=sign*j;if(!word.empty()&&word.back()==-letter)continue;
                if(words.size()>=512){t.truncated=true;break;}auto next=word;next.push_back(letter);words.push_back(std::move(next));
            }
        }return results;
    }
    if(g.rank>1&&g.rank<=26&&!g.symbolicFree&&(g.base=="Z"||g.base=="N")){
        t.sampled=true;Map tuple(g.rank,0);int count=0;
        auto walk=[&](auto&& self,int dimension)->void{
            if(count>=512||budget<=0){t.truncated=true;return;}
            if(dimension==g.rank){++count;add({tuple,{}},false);return;}
            for(int k=g.base=="N"?0:-2;k<=2;k++){tuple[dimension]=k*g.integerStep;self(self,dimension+1);if(count>=512||budget<=0)break;}
        };walk(walk,0);return results;
    }
    // A general formal/higher-dimensional real inverse is not guessed.
    t.unknown=true;return results;
}
inline Trace trace(const Workspace& w,const Pin& pin){
    Trace t;t.pin=pin;auto initial=canonical(w,pin.object,pin.value);if(!initial)return t;
    t.nodes[pin.object].push_back({*initial,0,numerical(*initial)});t.count=1;
    int budget=maxInverseEvaluations;
    for(bool reverse:{false,true}){
        struct Work {int id;Hit hit;};std::vector<Work> queue{{pin.object,{*initial,0,numerical(*initial)}}};
        std::map<int,std::vector<Value>> seen;seen[pin.object].push_back(*initial);
        for(size_t n=0;n<queue.size();n++){
            auto current=queue[n];
            if(reverse)t.reverseNodes[current.id].push_back(current.hit.value);
            if(current.hit.distance>=maxDepth){t.truncated=true;continue;}
            for(auto& [id,f]:w.arrows){
                if((reverse?f.to:f.from)!=current.id)continue;
                int next=reverse?f.from:f.to;
                std::vector<Result> found;
                if(reverse)found=inverse(w,id,current.hit.value,t,budget);
                else if(auto y=image(w,id,current.hit.value))found.push_back(*y);else t.unknown=true;
                for(auto& r:found){
                    Hit h{r.value,current.hit.distance+1,current.hit.numerical||r.numerical};
                    auto &links=t.arrows[id];Link link{reverse?r.value:current.hit.value,reverse?current.hit.value:r.value,h.distance,h.numerical};
                    if(links.size()<maxHits&&std::none_of(links.begin(),links.end(),[&](auto& l){return match(l.from,link.from)&&match(l.to,link.to);}))links.push_back(link);
                    if(!t.find(next,h.value)){if(t.count>=maxHits){t.truncated=true;continue;}t.nodes[next].push_back(h);++t.count;}
                    auto& visited=seen[next];
                    if(std::none_of(visited.begin(),visited.end(),[&](auto& v){return match(v,h.value);})){
                        if(queue.size()>=maxHits){t.truncated=true;continue;}visited.push_back(h.value);queue.push_back({next,h});
                    }
                }
            }
        }
    }
    return t;
}
inline std::vector<Trace> traces(const Workspace& w,const std::vector<Pin>& pins){std::vector<Trace> out;for(auto& p:pins)out.push_back(trace(w,p));return out;}
inline std::string label(const Workspace& w,int id,const Value& value){
    auto& g=w.objects.at(id);
    if(value.scalar){if(g.graphOf&&w.arrows.contains(g.graphOf))if(auto y=w.evaluateReal(g.graphOf,*value.scalar))return "("+RibbonVisual::decimal(*value.scalar)+","+RibbonVisual::decimal(*y)+")";return RibbonVisual::decimal(*value.scalar);}
    if(!value.tuple.empty()){
        std::string out="(";for(size_t i=0;i<value.tuple.size();i++){if(i)out+=",";char number[48];std::snprintf(number,sizeof(number),"%.9g",value.tuple[i]);out+=number;}return out+")";
    }
    return element(g,value.coordinates);
}
inline constexpr std::array<ImU32,maxPins> palette={IM_COL32(92,216,255,255),IM_COL32(255,131,194,255),IM_COL32(183,227,104,255),IM_COL32(255,170,90,255),IM_COL32(190,156,255,255),IM_COL32(255,229,107,255)};
inline ImU32 color(int slot){return palette.at(slot);}
inline bool pinGesture(){return ImGui::GetIO().KeyAlt&&ImGui::IsMouseClicked(0)&&!ImGui::GetIO().KeyCtrl&&!ImGui::GetIO().KeyShift;}
inline ImU32 faded(ImU32 c,bool approximate){return (c&0xffffff)|(ImU32(approximate?185:255)<<24);}
inline void marker(auto& c,float x,float y,float radius,int slot,bool numerical=false,int layer=0){
    c.dl->AddCircle(c.at(x,y),std::max(3.f,(radius+layer*2.7f)*c.z),faded(color(slot),numerical),20,std::max(1.3f,1.8f*c.z));
}
inline void highlight(auto& c,const std::vector<Trace>& all,int id,const Value& v,float x,float y,float radius=8){
    int layer=0;for(auto& t:all)if(auto h=t.find(id,v))marker(c,x,y,radius,t.pin.slot,h->numerical,layer++);
}
inline std::optional<Value> pointValue(const Workspace& w,int id,const MapPlot::Point& p,bool output,int dimension){
    const auto& real=output?p.realOutput:p.realInput;const auto& discreteValues=output?p.output:p.input;
    if(!real.empty())return realTuple(w,id,real);
    if(!discreteValues.empty())return discrete(w,id,discreteValues);
    if(dimension==1)return scalar(w,id,output?p.y:p.x);
    return {}; // projected scalar is not a full coordinate tuple
}
// All unvaried coordinates must agree with the current slice. A marker
// cannot appear just because another point shares its projected x/y/z.
inline bool onSlice(const Workspace& w,const MapPlot::Data& d,const Value& value){
    auto x=components(value);if(int(x.size())!=d.xdim)return false;
    if(d.xdim==1&&!d.spatial)return true;
    std::vector<double> reference;std::vector<bool> varied(d.xdim,false);
    std::vector<double> lower(d.xdim,INFINITY),upper(d.xdim,-INFINITY);
    std::vector<bool> represented(d.xdim,false);
    if(d.spatial){for(int k:d.space.varied)varied.at(k)=true;}
    else varied.at(d.xCoordinate)=true;
    for(auto& p:d.points)if(p.valid){
        std::vector<double> q;
        if(!p.realInput.empty())q=p.realInput;else if(!p.input.empty())q.assign(p.input.begin(),p.input.end());else if(d.xdim==1)q={p.x};
        if(q.size()!=x.size())continue;
        if(reference.empty())reference=q;
        for(int k=0;k<d.xdim;k++){
            lower[k]=std::min(lower[k],q[k]);upper[k]=std::max(upper[k],q[k]);represented[k]=represented[k]||q[k]==x[k];
            if(!d.spatial&&d.scatter&&q[k]!=reference[k])varied[k]=true;
        }
        if(!d.spatial&&!d.scatter)break;
    }
    if(reference.empty())return false;
    for(int k=0;k<d.xdim;k++){
        if(!varied[k]&&x[k]!=reference[k])return false;
        if(d.spatial&&varied[k]&&(x[k]<lower[k]||x[k]>upper[k]))return false;
        if(!d.spatial&&d.scatter&&k!=d.xCoordinate&&varied[k]&&!represented[k])return false;
    }
    return true;
}
inline std::optional<MapPlot::Point> projectedPoint(const Workspace& w,const MapPlot::Data& d,const Value& x,const Value& y){
    if(!onSlice(w,d,x))return {};
    auto a=components(x),b=components(y);if(int(a.size())!=d.xdim||int(b.size())!=d.ydim)return {};
    MapPlot::Point p;p.valid=true;p.x=a[d.xCoordinate];p.y=b[d.yCoordinate];p.realInput=a;p.realOutput=b;
    if(d.spatial)for(int j=0;j<3;j++){int k=d.space.axes[j];p.xyz[j]=k<d.xdim?a[k]:b[k-d.xdim];}
    if(!MapPlot::visible(p,d))return {};return p;
}
inline void plot(auto& c,const Workspace& w,const MapPlot::Data& d,MapPlot::Box box,const std::vector<Trace>& all,auto pin,int graphObject=0){
    if(box.w<90||box.h<80)return;
    auto& f=w.arrows.at(d.arrow);auto r=MapPlot::axes(box);
    if(c.hit(box.x,box.y,box.w*.5f,box.h*.5f)&&pinGesture())if(auto hit=MapPlot::nearest(d,box,c.mouse.x,c.mouse.y,12/std::max(.3f,c.z))){
        auto& p=d.points[*hit];int id=graphObject?graphObject:f.from;
        auto value=pointValue(w,f.from,p,false,d.xdim);
        if(graphObject&&value)value=graphPoint(w,graphObject,*value);
        if(value)pin(id,*value);
    }
    auto a=d.spatial?c.at(box.x-box.w*.5f,box.y-box.h*.5f):c.at(r.l,r.t);
    auto b=d.spatial?c.at(box.x+box.w*.5f,box.y+box.h*.5f):c.at(r.r,r.b);c.dl->PushClipRect(a,b,true);
    for(auto& t:all){
        // A pin on Γ traces through its actual first projection; this source
        // value is already in nodes. Never recover x from a projected axis.
        if(auto it=t.nodes.find(f.from);it!=t.nodes.end())for(auto& hit:it->second){
            auto y=image(w,d.arrow,hit.value);if(!y)continue;
            auto point=projectedPoint(w,d,hit.value,y->value);if(!point)continue;
            auto p=MapPlot::screenPoint(d,box,*point);marker(c,p.x,p.y,6+t.pin.slot*.9f,t.pin.slot,hit.numerical||y->numerical);
        }
        // Visible sampled inverse witnesses only; a multidimensional inverse
        // has not been solved by observing a finite projected chart.
        for(auto& p:d.points)if(MapPlot::visible(p,d)){
            auto x=pointValue(w,f.from,p,false,d.xdim),y=pointValue(w,f.to,p,true,d.ydim);
            if(x&&y&&t.canReverse(f.to,*y)&&!t.find(f.from,*x)){
                auto q=MapPlot::screenPoint(d,box,p);marker(c,q.x,q.y,5+t.pin.slot*.9f,t.pin.slot,true);
            }
        }
    }
    c.dl->PopClipRect();
}
}
