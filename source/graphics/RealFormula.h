#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace RealMath {
// A self-contained, side effect free expression language. Parse once per edit.
// Operands are indices into a postorder array. No callbacks to the OS or Lua.
struct Formula {
    enum Op {Number,Variable,Add,Sub,Mul,Div,Power,Rem,Neg,Sin,Cos,Tan,Asin,Acos,Atan,
        Sinh,Cosh,Tanh,Exp,Log,Log10,Log2,Sqrt,Cbrt,Abs,Sign,Floor,Ceil,Round,Min,Max,
        Atan2,Less,Le,Greater,Ge,Eq,Ne,If};
    struct Term{Op op;int a=0,b=0,c=0;double constant=0;};
    std::vector<Term> terms;
    std::string source,error;
    bool valid()const{return error.empty()&&!terms.empty();}
    double operator()(double x)const{return evaluate(&x,1);}
    double operator()(const std::vector<double>& x)const{return evaluate(x.data(),x.size());}
    int variablesUsed()const{
        int n=0;for(auto t:terms)if(t.op==Variable)n=std::max(n,int(t.constant)+1);return n;
    }
    bool potentiallyDiscontinuous()const{
        return std::any_of(terms.begin(),terms.end(),[](auto t){return t.op==Div||t.op==Rem||t.op==Tan||
            t.op==Sign||t.op==Floor||t.op==Ceil||t.op==Round||t.op>=Less;});
    }
    double evaluate(const double* x,size_t count)const{
        if(!valid()||size_t(variablesUsed())>count)return NAN;
        double stack[512];
        for(size_t i=0;i<terms.size();i++){
            auto t=terms[i];
            double a=i?stack[t.a]:0,b=i?stack[t.b]:0;
            auto run=[&]()->double{
                if(t.op==If)return std::isfinite(a)?stack[a?t.b:t.c]:NAN;
                if(t.op==Variable)return x[size_t(t.constant)];
                if(t.op==Number)return t.constant;
                if(!std::isfinite(a)||((t.b||t.op==Div)&&!std::isfinite(b)))return NAN;
                switch(t.op){
                case Add:return a+b; case Sub:return a-b; case Mul:return a*b;
                case Div:return b?a/b:NAN; case Power:return std::pow(a,b); case Rem:return b?std::fmod(a,b):NAN;
                case Neg:return -a; case Sin:return std::sin(a); case Cos:return std::cos(a);
                case Tan:return std::abs(std::cos(a))<1e-14?NAN:std::tan(a);
                case Asin:return std::asin(a);case Acos:return std::acos(a);case Atan:return std::atan(a);
                case Sinh:return std::sinh(a);case Cosh:return std::cosh(a);case Tanh:return std::tanh(a);
                case Exp:return std::exp(a);case Log:return std::log(a);case Log10:return std::log10(a);
                case Log2:return std::log2(a);case Sqrt:return std::sqrt(a);case Cbrt:return std::cbrt(a);
                case Abs:return std::abs(a);case Sign:return (a>0)-(a<0);
                case Floor:return std::floor(a);case Ceil:return std::ceil(a);case Round:return std::round(a);
                case Min:return std::min(a,b);case Max:return std::max(a,b);case Atan2:return std::atan2(a,b);
                case Less:return a<b;case Le:return a<=b;case Greater:return a>b;case Ge:return a>=b;
                case Eq:return a==b;case Ne:return a!=b;default:return NAN;
                }
            };
            stack[i]=run();
        }
        return stack[terms.size()-1];
    }
    Formula()=default;
    explicit Formula(std::string text,int dimensions=1):source(std::move(text)),dimensions(std::clamp(dimensions,1,26)){
        try{
            if(source.size()>2048)fail("Expression too long");
            input=source;
            const std::pair<std::string,std::string> replacements[]={
                {"\\left",""},{"\\right",""},{"\\cdot","*"},{"\\times","*"},{"\\pi","pi"},
                {"π","pi"},{"−","-"},{"×","*"},{"²","^2"},{"³","^3"},{"√","sqrt"},
                {"≤","<="},{"≥",">="},{"{","("},{"}",")"},{"\\",""}};
            for(auto& [key,value]:replacements){
                size_t p=0;
                while((p=input.find(key,p))!=std::string::npos){
                    input.replace(p,key.size(),value);p+=value.size();
                }
            }
            if(take("f(x)=")||take("y="))skip();
            expression();
            skip();if(pos!=input.size())fail("Unexpected character");
        }catch(const std::invalid_argument& ex){error=ex.what();terms.clear();}
        input.clear();
    }
private:
    std::string input;
    size_t pos=0;
    int depth=0,bar=0,dimensions=1;
    [[noreturn]] void fail(const std::string& msg)const{
        throw std::invalid_argument(msg+" at "+std::to_string(pos+1));
    }
    void skip(){while(std::isspace((unsigned char)input[pos]))++pos;}
    bool take(const char* token){
        skip();size_t len=std::char_traits<char>::length(token);
        if(input.compare(pos,len,token))return false;
        pos+=len;return true;
    }
    void need(const char* token){if(!take(token))fail(std::string("Expected ")+token);}
    int emit(Op op,int a=0,int b=0,int c=0,double number=0){
        if(terms.size()>=512)fail("Too many operations");
        terms.push_back({op,a,b,c,number});return int(terms.size())-1;
    }
    int expression(){
        int a=sum();
        for(auto& [symbol,op]:std::initializer_list<std::pair<const char*,Op>>{
             {"<=",Le},{">=",Ge},{"==",Eq},{"!=",Ne},{"<",Less},{">",Greater},{"=",Eq}}){
            if(take(symbol)){a=emit(op,a,sum());break;}
        }
        return a;
    }
    int sum(){
        int a=factor();
        while(take("+")||take("-")){
            Op op=input[pos-1]=='+'?Add:Sub;
            a=emit(op,a,factor());
        }
        return a;
    }
    int factor(){
        int a=unary();
        for(;;){
            if(take("*"))a=emit(Mul,a,unary());
            else if(take("/"))a=emit(Div,a,unary());
            else if(take("%"))a=emit(Rem,a,unary());
            else if(input[pos]=='('||std::isalpha((unsigned char)input[pos])||(!bar&&input[pos]=='|'))
                a=emit(Mul,a,unary());
            else return a;
        }
    }
    int unary(){
        if(++depth>48)fail("Expression nested too deeply");
        int a;
        if(take("-"))a=emit(Neg,unary());
        else if(take("+"))a=unary();
        else{
            a=primary();
            if(take("^")||take("**"))a=emit(Power,a,unary());
        }
        --depth;return a;
    }
    int primary(){
        if(take("(")){int a=expression();need(")");return a;}
        if(take("|")){++bar;int a=expression();need("|");--bar;return emit(Abs,a);}
        if(std::isdigit((unsigned char)input[pos])||input[pos]=='.'){
            char* end=nullptr;
            double n=std::strtod(input.c_str()+pos,&end);
            if(end==input.c_str()+pos||!std::isfinite(n))fail("Invalid number");
            pos=size_t(end-input.c_str());return emit(Number,0,0,0,n);
        }
        size_t start=pos;
        while(std::isalpha((unsigned char)input[pos]))++pos;
        std::string name=input.substr(start,pos-start);
        if(name.empty())fail("Expected x, a number or a function");
        if(name=="x"){
            int index=0;
            if(std::isdigit((unsigned char)input[pos])){
                while(std::isdigit((unsigned char)input[pos])){index=index*10+input[pos++]-'0';if(index>dimensions)fail("Coordinate out of range");}
                if(index<1)fail("Coordinates start at x1");
                --index;
            }
            return emit(Variable,0,0,0,index);
        }
        if(name=="pi"||name=="e")return emit(Number,0,0,0,name=="pi"?3.141592653589793:2.718281828459045);
        if(name=="log"||name=="atan")while(std::isdigit((unsigned char)input[pos]))name+=input[pos++];
        static const std::map<std::string,Op> names={
            {"sin",Sin},{"cos",Cos},{"tan",Tan},{"tg",Tan},{"asin",Asin},{"acos",Acos},{"atan",Atan},
            {"arcsin",Asin},{"arccos",Acos},{"arctan",Atan},{"sinh",Sinh},{"cosh",Cosh},{"tanh",Tanh},
            {"sqrt",Sqrt},{"cbrt",Cbrt},{"exp",Exp},{"ln",Log},{"log",Log},{"log2",Log2},{"log10",Log10},
            {"abs",Abs},{"sign",Sign},{"sgn",Sign},{"floor",Floor},{"ceil",Ceil},{"round",Round},
            {"min",Min},{"max",Max},{"pow",Power},{"atan2",Atan2},{"if",If},{"frac",Div}};
        auto entry=names.find(name);
        if(entry==names.end())fail("Unknown function "+name);
        Op op=entry->second;
        if(op==Div){
            need("(");int a=expression();need(")");need("(");int b=expression();need(")");
            return emit(Div,a,b);
        }
        if(op>=Sin&&op<=Round&&take("^")){
            int exponent=unary();
            int argument;
            if(take("(")){argument=expression();need(")");}
            else argument=unary();
            return emit(Power,emit(op,argument),exponent);
        }
        if(!take("(")){
            if(op>=Sin&&op<=Round)return emit(op,unary());
            fail("Expected (");
        }
        int a=expression(),b=0,c=0;
        if(op==Log&&take(",")){
            int base=expression();need(")");
            return emit(Div,emit(Log,a),emit(Log,base));
        }
        if(op==Min||op==Max||op==Power||op==Atan2||op==If){need(",");b=expression();}
        if(op==If){need(",");c=expression();}
        need(")");return emit(op,a,b,c);
    }
};

// On the displayed domain, keep flat components as intervals, bracket
// crossings, and refine local minima of |f-y| to find touching roots.
// A sign change alone does not certify a root across a discontinuity.
struct Span {double lo,hi;bool openLeft=false,openRight=false;};
struct Samples {
    double left,right;
    int n;
    std::vector<double> y;
    double x(int i)const{return left+(right-left)*i/n;}
    Samples(auto f,double l,double r,int count=2048):left(l),right(r),n(count),y(count+1){
        for(int i=0;i<=n;i++)y[i]=f(x(i));
    }
    std::vector<Span> inverse(auto f,double value)const{
        std::vector<Span> result;
        auto err=[&](double u){return std::abs(f(u)-value);};
        auto equal=[&](double y){return std::isfinite(y)&&y==value;};
        auto add=[&](double a,double b){
            if(!result.empty()&&a<=result.back().hi+(right-left)*1e-10)
                result.back().hi=std::max(result.back().hi,b);
            else result.push_back({a,b});
        };
        auto refine=[&](double u,double v){
            for(int j=0;j<46;j++){
                double mid=(u+v)*.5;
                if(equal(f(mid)))u=mid;else v=mid;
            }
            return u;
        };
        for(int i=0;i<=n;i++){
            if(!std::isfinite(y[i]))continue;
            if(equal(y[i])){
                int j=i;while(i<n&&equal(y[i+1]))++i;
                double a=x(j),b=x(i);
                if(j&&j<i)a=refine(a,x(j-1));
                if(i<n&&j<i)b=refine(b,x(i+1));
                add(a,b);continue;
            }
            if(i&&i<n&&std::isfinite(y[i-1])&&std::isfinite(y[i+1])&&
               std::abs(y[i]-value)<std::abs(y[i-1]-value)&&std::abs(y[i]-value)<=std::abs(y[i+1]-value)){
                double l=x(i-1),r=x(i+1);
                for(int j=0;j<58;j++){
                    double a=(2*l+r)/3,b=(l+2*r)/3;
                    if(err(a)<err(b))r=b;else l=a;
                }
                double u=(l+r)*.5;
                if(err(u)<1e-10*(1+std::abs(value)))add(u,u);
            }
            if(i==n||!std::isfinite(y[i+1])||equal(y[i+1])||((y[i]<value)==(y[i+1]<value)))continue;
            double a=x(i),b=x(i+1);
            for(int j=0;j<54;j++){
                double u=(a+b)*.5,v=f(u);
                if(!std::isfinite(v)){a=b=u;break;}
                if((v<value)==(y[i]<value))a=u;else b=u;
            }
            double u=(a+b)*.5;
            if(err(u)<1e-9*(1+std::abs(value)))add(u,u);
        }
        for(auto& range:result)if(range.lo!=range.hi){
            auto open=[&](double u){
                // Recognize a jump at an exactly representable boundary, e.g.
                // a floor function or a piecewise rule split at an integer.
                double rounded=std::round(u*1e10)/1e10;
                return std::abs(u-rounded)<1e-12*(right-left)&&!equal(f(rounded));
            };
            range.openLeft=open(range.lo);range.openRight=open(range.hi);
        }
        return result;
    }
};
}
