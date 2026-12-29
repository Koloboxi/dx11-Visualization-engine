#pragma once
#include "AtlasSemantics.h"
#include <sstream>

// ExerciseModels.tsv describes a small editable diagram. References are
// one-based indexes into the authored node and edge lists, never live IDs.
namespace ExerciseAtlas {
using namespace Algebra;
using S=std::string;
struct Model {
    std::vector<S> nodes,edges,steps;
    static Model read(std::istream& line){
        Model result;
        for(auto column:{&result.nodes,&result.edges,&result.steps}){
            S data;std::getline(line,data,'\t');std::istringstream input(data);
            for(S part;std::getline(input,part,';');)column->push_back(part);
        }
        return result;
    }
    bool valid(size_t count)const{
        auto index=[](char c,size_t n){return c>='1'&&c<='9'&&size_t(c-'0')<=n;};
        if(nodes.empty()||edges.empty()||steps.size()!=count)return false;
        for(auto& n:nodes)if(n.size()<2||S("srgmc").find(n[0])==S::npos)return false;
        for(auto& e:edges)if(e.size()<3||!index(e[0],nodes.size())||!index(e[1],nodes.size()))return false;
        for(auto& r:steps){
            if(r.empty())return false;
            for(char i:r)if(!index(i,edges.size()))return false;
        }
        return true;
    }
    AtlasSemantics::Scene scene()const{
        AtlasSemantics::Scene out;
        Map objects,maps;
        bool chain=true;
        for(auto& e:edges)if(std::abs(e[0]-e[1])!=1)chain=false;
        for(int i=0;i<int(nodes.size());++i){
            auto& item=nodes[i];
            float x=.5f,y=.5f;
            if(nodes.size()>1&&chain)x=.11f+.78f*i/(nodes.size()-1);
            else if(nodes.size()==2){x=i?.78f:.22f;}
            else if(nodes.size()==3){x=i==2?.5f:i?.8f:.2f;y=i==2?.78f:.24f;}
            else if(nodes.size()==4){x=i%2?.76f:.24f;y=i<2?.23f:.77f;}
            auto form=Form::Set;auto type=Structure::Set;
            switch(item[0]){
                case 'c':form=Form::Category;break;
                case 'g':form=Form::Group;type=Structure::Group;break;
                case 'm':form=Form::Module;type=Structure::Module;break;
                case 'r':form=Form::Ring;type=Structure::Ring;break;
            }
            objects.push_back(out.symbol(item.substr(1),form,x,y,type));
        }
        // Schematic arrows need not be homomorphisms (e.g. power maps).
        for(auto& e:edges)maps.push_back(out.map(objects.at(e[0]-'1'),objects.at(e[1]-'1'),e.substr(2),{},Relation::Map,Morph::Formal));
        for(auto& refs:steps){
            Map ids;
            for(char i:refs)ids.push_back(maps.at(i-'1'));
            out.step(std::move(ids),"Морфизмы, используемые на этом шаге.");
        }
        return out;
    }
};
}
