#pragma once
#include "GroupTheory.h"
#include "Categorical.h"
#include <sstream>

namespace GroupConstructions {
using namespace Algebra;
using S=std::string;
inline S wordLabel(const Map& word){
    S out;
    for(size_t i=0;i<word.size();){
        int x=word[i];size_t j=i+1;
        while(j<word.size()&&word[j]==x)++j;
        out+=char('a'+std::abs(x)-1);
        int n=(x>0?1:-1)*int(j-i);
        if(n!=1)out+="^{"+std::to_string(n)+"}";
        i=j;
    }
    return out.empty()?"1":out;
}
inline Map parseWord(S text,int rank){
    Map result;
    for(size_t i=0;i<text.size();){
        char ch=text[i++];
        if(ch==' '||ch=='*'||ch=='1')continue;
        int k=ch>='a'&&ch<='z'?ch-'a'+1:ch>='A'&&ch<='Z'?-(ch-'A'+1):0;
        if(!k||std::abs(k)>rank)throw std::invalid_argument("Unknown generator");
        int exponent=1;
        if(i<text.size()&&text[i]=='^'){
            ++i;bool negative=i<text.size()&&text[i]=='-';if(negative)++i;
            if(i==text.size()||!isdigit((unsigned char)text[i]))throw std::invalid_argument("Missing exponent");
            exponent=0;
            while(i<text.size()&&isdigit((unsigned char)text[i])){
                exponent=exponent*10+text[i++]-'0';
                if(exponent>128)throw std::invalid_argument("Exponent exceeds 128");
            }
            if(negative)k=-k;
        }
        while(exponent--){
            if(!result.empty()&&result.back()==-k)result.pop_back();else result.push_back(k);
            if(result.size()>256)throw std::invalid_argument("Relation too long");
        }
    }
    return result;
}
inline std::vector<Map> parseRelations(S text,int rank){
    for(auto& c:text)if(c==','||c=='\n')c=';';
    std::istringstream in(text);std::vector<Map> result;
    for(S s;std::getline(in,s,';');){
        if(s.find_first_not_of(" ")==S::npos)continue;
        auto eq=s.find('=');
        Map r=parseWord(s.substr(0,eq),rank);
        if(eq!=S::npos){
            if(!eq||eq+1==s.size())throw std::invalid_argument("Incomplete equation");
            auto rhs=parseWord(s.substr(eq+1),rank);
            for(auto it=rhs.rbegin();it!=rhs.rend();++it)r.push_back(-*it);
        }
        if(result.size()>=32||r.size()>256)throw std::invalid_argument("Too many or too long relations");
        result.push_back(std::move(r));
    }
    return result;
}
inline int substitute(const Group& h,const Map& gen,const Map& word){
    int x=0;
    for(int k:word){
        int y=gen.at(std::abs(k)-1);
        x=h.mul(x,k>0?y:h.power(y,h.order(y)-1));
    }
    return x;
}
inline S presentationLabel(int rank,const std::vector<Map>& relators){
    S tex="\\langle ";
    for(int i=0;i<rank;++i){if(i)tex+=",";tex+=char('a'+i);}
    tex+="\\,\\mid\\,";
    if(relators.empty())tex+="\\varnothing";
    for(size_t i=0;i<relators.size();i++){if(i)tex+=",";tex+=wordLabel(relators[i]);}
    return tex+"\\rangle";
}
// Coset enumeration for the trivial subgroup. Edges are right multiplication
// by generators and their inverses. Only forced coincidences are identified.
// A budget stop has no mathematical meaning and leaves the object symbolic.
class Cosets {
    int rank;
    std::vector<Map> table;
    Map parent;
    struct Limit{};
    int budget=250000;
    int fresh(){
        if(parent.size()>=768)throw Limit{};
        int k=int(parent.size());parent.push_back(k);table.emplace_back(2*rank,-1);return k;
    }
    int root(int i){while(i!=parent[i]){parent[i]=parent[parent[i]];i=parent[i];}return i;}
    void merge(int a,int b){
        std::vector<std::pair<int,int>> pending{{a,b}};
        while(!pending.empty()){
            auto [x,y]=pending.back();pending.pop_back();x=root(x);y=root(y);
            if(x==y)continue;
            if(y<x)std::swap(x,y);
            parent[y]=x;
            for(int j=0;j<2*rank;j++){
                int& left=table[x][j];int right=table[y][j];
                if(left<0)left=right;
                else if(right>=0)pending.emplace_back(left,right);
            }
        }
    }
    int step(int x,int k){
        if(--budget<0)throw Limit{};
        x=root(x);int j=2*(std::abs(k)-1)+(k<0);
        if(table[x][j]<0){
            int y=fresh();table[x][j]=y;table[y][j^1]=x;
        }
        return root(table[x][j]);
    }
public:
    explicit Cosets(int n):rank(n){}
    void enumerate(Group& g){
        try{
            fresh();
            for(int x=0;x<int(table.size());x++)if(root(x)==x){
                for(auto& relation:g.relators){
                    int y=x;for(int k:relation)y=step(y,k);
                    merge(x,y);
                }
                for(int j=1;j<=rank;++j){step(x,j);step(x,-j);}
            }
            Map ids(table.size(),-1),reps;std::vector<Map> words(1);
            ids[0]=0;reps.push_back(0);
            for(size_t i=0;i<reps.size();i++)for(int j=1;j<=rank;j++){
                int y=step(reps[i],j);if(ids.at(y)>=0)continue;
                ids[y]=int(reps.size());reps.push_back(y);
                auto word=words[i];word.push_back(j);words.push_back(word);
            }
            if(reps.size()>GroupTheory::MaxTableSize)return;
            Map products,images;std::vector<S> labels;
            for(auto& word:words)labels.push_back(wordLabel(word));
            for(int x:reps)for(auto& word:words){
                int y=x;for(int k:word)y=step(y,k);products.push_back(ids.at(y));
            }
            for(int j=1;j<=rank;j++)images.push_back(ids.at(step(0,j)));
            auto result=GroupTheory::fromTable(int(reps.size()),std::move(products),std::move(labels),g.tex);
            result.presentationRank=rank;result.presentedGenerators=images;
            result.relators=g.relators;result.alias="Presented group";g=std::move(result);
        }catch(Limit&){}
    }
};
inline Group presented(int rank,const std::vector<Map>& relators){
    if(rank<1||rank>26)throw std::invalid_argument("Expected 1 to 26 generators");
    Group g{Kind::Abstract,1,1};g.form=Form::Group;g.alias="Presented group (order unknown)";
    g.presentationRank=rank;g.relators=relators;g.tex=presentationLabel(rank,relators);
    Cosets(rank).enumerate(g);
    return g;
}

enum Variant {Hom=1,End,Aut,Inn,Out};
struct Family {Group object;std::vector<Map> maps;};
inline Family family(const Workspace& w,int a,int b,Morph cat,int kind,const S& label){
    auto& g=w.objects.at(a);auto& h=w.objects.at(b);
    Group object{Kind::Abstract,1,1};object.structure=kind>=Aut?Structure::Group:Structure::Set;
    object.form=kind>=Aut?Form::Group:Form::Set;
    object.tex=label;object.alias="Map family (symbolic)";
    auto wrap=[&](Group result,std::vector<Map> maps={}){
        result.homSource=a;result.homTarget=b;result.homCategory=int(cat);result.homKind=kind;
        result.tex=label;return Family{std::move(result),std::move(maps)};
    };
    if(kind==Hom&&cat==Morph::Group&&g.freeWord&&!h.abstract()&&!h.set()){
        // Hom(F_n,H) is finite even though F_n is not: one ordered
        // n-tuple of images per morphism, not a table on all words.
        int count=1;
        for(int i=0;i<g.rank;i++){count*=h.size();if(count>256)return wrap(object);}
        Group set{Kind::Cyclic,count,1};set.structure=Structure::Set;set.form=Form::Set;
        std::vector<Map> tuples;
        for(int i=0;i<count;i++){
            int index=i;Map tuple;
            for(int j=0;j<g.rank;j++){tuple.push_back(index%h.size());index/=h.size();}
            tuples.push_back(std::move(tuple));set.labels.push_back("f_{"+std::to_string(i+1)+"}");
        }
        return wrap(std::move(set),std::move(tuples));
    }
    if(g.abstract()||h.abstract()||cat==Morph::Formal)return wrap(object);
    std::vector<Map> maps,inner;
    Map identity(g.size());std::iota(identity.begin(),identity.end(),0);
    if(kind==Inn||kind==Out){
        if(g.size()>128)return wrap(object);
        for(int x=0;x<g.size();++x){
            int inv=g.power(x,g.order(x)-1);Map f;
            for(int y=0;y<g.size();++y)f.push_back(g.mul(g.mul(x,y),inv));
            if(std::find(inner.begin(),inner.end(),f)==inner.end())inner.push_back(std::move(f));
        }
    }
    if(kind==Inn)maps=inner;
    else if(cat==Morph::Function){
        if(kind==Aut){
            if(g.size()>5)return wrap(object);
            Map p=identity;do{maps.push_back(p);}while(std::next_permutation(p.begin(),p.end()));
        }else{
            int count=1;for(int i=0;i<g.size();i++){count*=h.size();if(count>256)return wrap(object);}
            for(int j=0;j<count;j++){
                Map f(g.size());int t=j;
                for(int& x:f){x=t%h.size();t/=h.size();}
                maps.push_back(std::move(f));
            }
        }
    }else{
        if(g.set()||h.set()||g.size()>128||h.size()>128)return wrap(object);
        auto gen=generators(g);
        size_t choices=1;
        for(int x:gen){
            int n=0;for(int y=0;y<h.size();y++)if(!h.power(y,g.order(x)))++n;
            choices*=n;if(choices>8192||choices*g.size()*g.size()>8000000)return wrap(object);
        }
        for(auto& f:hom(g,h,8192)){
            if(cat!=Morph::Group&&!validMap(g,h,f,cat))continue;
            if(kind>=Aut&&std::set<int>(f.begin(),f.end()).size()!=size_t(g.size()))continue;
            maps.push_back(f);
            if(maps.size()>256)return wrap(object);
        }
    }
    int n=int(maps.size());
    if(kind>=Aut){
        if(n==0||n>GroupTheory::MaxTableSize)return wrap(object);
        auto e=std::find(maps.begin(),maps.end(),identity);if(e==maps.end())return wrap(object);
        std::iter_swap(maps.begin(),e);
        std::map<Map,int> index;Map products;
        for(int i=0;i<n;++i)index[maps[i]]=i;
        for(auto& f:maps)for(auto& t:maps){
            Map ft;for(int y:t)ft.push_back(f.at(y));
            products.push_back(index.at(ft));
        }
        auto group=GroupTheory::fromTable(n,std::move(products),{},label);
        for(int i=0;i<n;++i)group.labels[i]=i?"u_{"+std::to_string(i)+"}":"\\mathrm{id}";
        if(kind==Out){
            Map ids;for(auto& f:inner)ids.push_back(index.at(f));
            return wrap(GroupTheory::quotient(group,ids,label).group);
        }
        return wrap(std::move(group),std::move(maps));
    }
    Group set{Kind::Cyclic,std::max(n,1),1};set.structure=Structure::Set;set.form=Form::Set;set.emptySet=n==0;
    for(int i=0;i<n;i++)set.labels.push_back("f_{"+std::to_string(i+1)+"}");
    return wrap(std::move(set),std::move(maps));
}

// Extend a set map on a basis by evaluation of words or linearity.
inline std::optional<Arrow> extension(const Workspace& w,int free,int map){
    if(!w.objects.contains(free)||!w.arrows.contains(map))return {};
    auto& g=w.objects.at(free);auto& f=w.arrows.at(map);auto& h=w.objects.at(f.to);
    if(!g.freeBasis||f.from!=g.freeBasis||f.generatorInclusion||h.set())return {};
    Arrow result{free,f.to};result.type=Morph::Group;
    if(g.module()){
        if(!h.module()||!Categorical::sameScalars(g,h))return {};
        result.type=Morph::Module;
    }
    if(!g.freeWord&&!g.strips())return {};
    if(g.rank<=0||g.rank!=w.objects.at(f.from).size()||w.objects.at(f.from).abstract())return {};
    for(int i=0;i<g.rank;i++){
        auto value=w.evaluate(map,{i});if(!value)return {};
        if(h.rank<0)return {};
        if(!h.abstract()&&(value->size()!=1||value->front()<0||value->front()>=h.size()))return {};
        if(h.abstract()&&!h.freeWord&&(!h.strips()||int(value->size())!=h.rank))return {};
        result.columns.push_back(*value);
    }
    if(!g.freeWord){
        if(h.freeWord)return {};
        if(!h.abstract())for(auto& a:result.columns)for(auto& b:result.columns)
            if(h.mul(a[0],b[0])!=h.mul(b[0],a[0]))return {};
    }
    return result;
}
}
