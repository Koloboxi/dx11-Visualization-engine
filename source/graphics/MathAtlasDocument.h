#pragma once
#include "MathConstruction.h"
#include "ExerciseAtlas.h"
#include "FoundationAtlas.h"
#include "PresentationAtlas.h"
#include "ChapterIVAtlas.h"

// The source card and authored model are separate from the atlas browser.
// Legacy presets and executable supplements produce the same document model;
// a window only supplies the DTO and chooses how to present the result.
namespace MathAtlasDocument {
using namespace Algebra;
using Str=std::string;
struct CardSpec {
    Str id,section,preset,model;
    std::array<Str,3> symbols;
    bool example=false;
    int element=2;
    const ExerciseAtlas::Model* exercise=nullptr;
};
inline bool build(MathDocumentModel& doc,const CardSpec& card){
    const auto& preset=card.preset;
    constexpr int Mono=MathDocumentModel::Mono,Epi=MathDocumentModel::Epi,Iso=MathDocumentModel::Iso;
    auto& w=doc.w;
    auto& categories=doc.categories;
    auto& analysisInputs=doc.analysisInputs;
    auto& tensorInputs=doc.tensorInputs;
    auto& groupExampleChoice=doc.groupExampleChoice;
    auto& nodeTex=doc.nodeTex;
    auto& edgeTex=doc.edgeTex;
    auto& bindings=doc.bindings;
    auto& highlights=doc.highlights;
    auto& examples=doc.examples;
    auto& properties=doc.properties;
    auto& ends=doc.ends;
    auto& auxiliary=doc.auxiliary;
    auto& derived=doc.derived;
    auto& snakeLink=doc.snakeLink;
    auto& exampleOrder=doc.exampleOrder;
    auto& exampleDivisor=doc.exampleDivisor;
    auto& chain=doc.chain;
        auto foundation=FoundationAtlas::build(card.id,card.example);
        auto authored=card.exercise?std::optional<AtlasSemantics::Scene>{card.exercise->scene()}:foundation?std::optional<AtlasSemantics::Scene>{std::move(foundation->scene)}:
            PresentationAtlas::supported(card.id)?std::optional<AtlasSemantics::Scene>{PresentationAtlas::build(card.id,card.example)}:
            TensorAtlas::supported(card.id)?TensorAtlas::build(card.id,card.example,tensorInputs):
            ChapterIVAtlas::supported(card.id)?ChapterIVAtlas::build(card.id,card.example,groupExampleChoice):
            AnalysisAtlas::supported(card.id)?AnalysisAtlas::build(card.id,analysisInputs):AtlasSemantics::build(card.id,card.example);
        if(foundation)categories=std::move(foundation->categories);
        if(auto scene=std::move(authored)){
            w=std::move(scene->w);nodeTex=std::move(scene->nodes);edgeTex=std::move(scene->edges);
            bindings=std::move(scene->steps);MathConstruction::normalizeAuthoredCarriers(doc);doc.chooseObject(w.objects.begin()->first);
            if(doc.arrow)doc.chooseArrow(doc.arrow);
            return true;
        }
        auto node=[&](Str tex,float x,float y){
            int id=w.add({Kind::Abstract,1,1});
            nodeTex[id]=tex;
            auto& g=w.objects.at(id);g.x=x;g.y=y;
            return id;
        };
        auto edge=[&](int a,int b,Str tex){
            int i=w.link(a,b,{});
            edgeTex[i]=tex;
            return i;
        };
        auto cyclic=[&](int n){return w.add({Kind::Cyclic,n,1});};
        bool example=card.example;
        // A diagram represents actual domains, restrictions and inclusions.
        // The companion ribbons encode the pointwise argument of each step.
        auto function=[&](int a,int b,Str label){
            int k=w.byRule(a,b,Morph::Function,{});
            edgeTex[k]=label;
            return k;
        };
        auto inclusion=[&](int a,int b){
            return MathConstruction::includeObjects(doc,a,b);
        };
        auto pair=[&](Str a,Str b,Str name){
            node(a,.23f,.5f);node(b,.77f,.5f);return function(1,2,name);
        };
        auto square=[&](Str a,Str b,Str x,Str y,Str name){
            node(a,.23f,.2f);node(b,.77f,.2f);
            node(x,.23f,.8f);node(y,.77f,.8f);
            function(1,2,name);inclusion(1,3);inclusion(2,4);function(3,4,"f");
            highlights={3,2,1};
        };
        if(card.id[0]=='A'){
            Str R="\\mathbb{R}",N="\\mathbb{N}";
            auto& m=card.model;
            if(m=="nested"){
                int last=0;
                for(int i=0;i<5;i++){
                    double r=1./(1<<i);
                    last=MathConstruction::interval(doc,-r,r,.16f+.17f*i,i%2?.65f:.33f,"I_{"+std::to_string(i+1)+"}",last);
                }
                highlights={1,2,4};
                if(card.section=="A.2"){
                    node(N,.2f,.9f);node(R,.78f,.9f);
                    int k=function(6,7,"x_{k(n)}");
                    w.arrows.at(k).relation=Relation::Sequence;
                    if(example)w.arrows.at(k).formula=RealMath::Formula("1/2^x");
                    highlights.back()=k;
                }
            }else if(card.section=="A.3"){
                if(m=="layers"){
                    node("X",.15f,.72f);node("Y",.5f,.19f);node("Z",.85f,.72f);
                    function(1,2,"f");function(2,3,"g");
                    int composite=w.combine(1,2);
                    edgeTex[composite]="g\\circ f";highlights={2,1,composite};
                    if(example){
                        for(auto& [key,obj]:w.objects){obj.base="R";obj.rank=1;nodeTex[key]=R;}
                        w.arrows.at(1).polynomial={0,0,1,0};w.arrows.at(2).polynomial={1,1,0,0};
                    }
                }else if(m=="heine"){
                    node(N,.15f,.72f);node("D",.5f,.19f);node(R,.85f,.72f);
                    function(1,2,"x_n");function(2,3,"f");function(1,3,"f(x_n)");highlights={1,2,3};
                }else if(m=="ivt"){
                    pair("[a,b]",R,"f");
                }else if(m=="puncture")square("U^*","V","D",R,"f");
                else square("U","V",example?R:"X",example?R:"Y","f");
                if(example&&m!="layers"&&m!="heine"&&m!="ivt"){
                    for(int i:{3,4}){
                        auto& obj=w.objects.at(i);obj.base="R";obj.rank=1;obj.structure=Structure::Set;
                    }
                    w.arrows.at(4).formula=RealMath::Formula("0.7x+0.15x^2");
                    highlights={4,2,4};
                }
                if(example&&m=="ivt"){
                    auto& obj=w.objects.at(1);obj.form=Form::Interval;obj.base="R";obj.rank=1;
                    nodeTex[1]="[-1,1]";w.arrows.at(1).formula=RealMath::Formula("0.7x+0.15x^2");
                }
                if(m=="heine"){
                    w.arrows.at(1).relation=w.arrows.at(3).relation=Relation::Sequence;
                    if(example){
                        w.objects.at(2).base="R";w.objects.at(2).rank=1;
                        w.arrows.at(1).formula=RealMath::Formula("1/x");
                        w.arrows.at(2).formula=RealMath::Formula("0.7x+0.15x^2");
                        w.arrows.at(3).formula=RealMath::Formula("0.7/x+0.15/x^2");
                    }
                }
            }else if(card.section=="A.2"||m=="closed"){
                if(m=="subseq"||m=="cluster"||m=="cauchy"||m=="nested"){
                    node(N,.15f,.72f);node(N,.5f,.19f);node(R,.85f,.72f);
                    function(1,2,"k");properties[1]=Mono;
                    function(2,3,"x");function(1,3,"x\\circ k");highlights={1,2,3};
                    if(m=="cauchy")highlights={2,2,2,2,3,2};
                }else if(m=="sumlimit"||m=="closed"){
                    node(N,.15f,.5f);node(m=="closed"?"F":R+"^2",.5f,.5f);node(R,.85f,.5f);
                    function(1,2,m=="closed"?"x_n":"(x_n,y_n)");
                    if(m=="closed")inclusion(2,3);else function(2,3,"+");
                    highlights={1,1,2};
                }else{
                    pair(N,R,"x");
                    if(m=="squeeze"){function(1,2,"u");function(1,2,"v");highlights={2,1,3};}
                    else {node(m=="unique"?"U\\cap V":"U",.77f,.85f);inclusion(3,2);highlights={2,1,1};}
                }
                for(auto& [key,seq]:w.arrows)if(nodeTex[seq.from]==N){
                    seq.relation=Relation::Sequence;
                    if(example){
                        Str rule=m=="monotone"||m=="closed"?"-1/x":m=="squeeze"&&key==2?"-1/x":
                            m=="squeeze"&&key==3?"1/x":m=="squeeze"?"0.55*(-1)^(x+1)/x":
                            m=="subseq"||m=="cluster"||m=="cauchy"?(key==1?"2x":key==3?"-1/(2x)":"(-1)^(x+1)/x"):
                            m=="sumlimit"?"":"(-1)^(x+1)/x";
                        if(!rule.empty())seq.formula=RealMath::Formula(rule);
                    }
                }
            }else if(m=="distance")pair(R+"^2",R,"d");
            else if(card.id=="A.4.6")square("K","f(K)","X","Y","f");
            else if(m=="overlap"||m=="closure"){
                node(m=="closure"?"S":"D",.18f,.25f);node("U",.82f,.25f);node("X",.5f,.78f);
                inclusion(1,3);inclusion(2,3);highlights={1,2,2};
            }else if(m=="nested"||m=="cover"||m=="open"){
                node(m=="open"?"B(x,r)":m=="cover"?"K":"I_{n+1}",.17f,.5f);
                node(m=="open"?"U":m=="cover"?"\\cup U_i":"I_n",.5f,.5f);
                node(m=="nested"?R:"X",.83f,.5f);
                inclusion(1,2);inclusion(2,3);highlights={2,1,1};
            }else{
                pair(m=="rational"?"\\mathbb{Q}":card.id=="A.1.6"?N:"S",R,"\\iota");properties[1]=Mono;
            }
            for(auto& [id,obj]:w.objects){
                obj.structure=Structure::Set;
                if(nodeTex.contains(id)&&nodeTex.at(id)==R){obj.rank=1;obj.base="R";}
            }
        }else if(example&&(card.id=="II.5.1"||card.id=="II.5.2"||card.id=="II.5.4")){
            Group free{Kind::Abstract,1,1};free.freeWord=true;free.rank=3;
            free.tex="F_3";free.alias="Free group F3";
            int k=w.add(free),h=cyclic(12);
            w.objects.at(k).x=.23f;w.objects.at(h).x=.77f;
            w.objects.at(k).y=w.objects.at(h).y=.5f;
            examples[1]=w.byRule(k,h,Morph::Group,{{2},{4},{6}});
            edgeTex[1]="\\phi";
        }else if(card.model=="action"){
            bool regular=card.id=="II.9.2";
            if(example){
                int n=regular?3:2;
                Group product{Kind::Cyclic,n*3,1},space{Kind::Cyclic,3,1};
                product.structure=space.structure=Structure::Set;
                product.tex="C_"+std::to_string(n)+"\\times X";space.tex="X";
                product.alias="Product";space.alias="Set X";
                Map images;
                for(int g=0;g<n;g++)for(int x=0;x<3;x++){
                    product.labels.push_back("("+std::to_string(g)+","+std::to_string(x+1)+")");
                    images.push_back(x<n?(x+g)%n:x);
                }
                space.labels={"1","2","3"};
                w.add(product);w.add(space);
                w.link(1,2,images,false,Morph::Function);
                edgeTex[1]="\\alpha";
            }else{
                node(regular?"G\\times G":"G\\times X",.2f,.5f);node(regular?"G":"X",.8f,.5f);
                function(1,2,"\\alpha");
                w.arrows.at(1).representatives={{"(e,x)","x"},{"(g,x)","gx"},{"(h,x)","hx"},{"(g,hx)","ghx"}};
            }
            w.objects.at(1).x=.23f;w.objects.at(2).x=.77f;
            w.objects.at(1).y=w.objects.at(2).y=.32f;
            w.arrows.at(1).relation=Relation::Action;
            w.arrows.at(1).regular=regular;
        }else if(!example&&(card.id=="II.8.2"||card.id=="II.7.3"||card.id=="II.7.4"||
                   card.id=="II.7.2"||card.id=="II.8.1"||card.id=="III.3.2"||card.id=="III.5.3")){
            bool cosets=card.id=="II.8.2",ring=card.id=="III.3.2",module=card.id=="III.5.3";
            Str group=ring?"R":module?"M":"G",divisor=cosets?"H":ring?"I":card.id=="II.7.4"||card.id=="II.7.2"?"N":"K";
            node(divisor,.13f,.61f);node(group,.43f,.61f);node(group+"/"+divisor,.82f,.61f);
            int i=edge(1,2,"\\iota");
            w.arrows.at(i).relation=Relation::Inclusion;properties[i]=Mono;
            int q=edge(2,3,"q");
            auto& target=w.objects.at(3);target.form=cosets?Form::Cosets:Form::Quotient;
            target.divisor=divisor;target.subgroup=1;target.ambient=2;target.structure=cosets?Structure::Set:ring?Structure::Ring:module?Structure::Module:Structure::Group;
            w.arrows.at(q).relation=Relation::Projection;properties[q]=Epi;
            if(cosets)w.arrows.at(q).type=Morph::Function;
            highlights={q,i,q};
            if(!cosets&&card.id!="II.7.4"){
                node(card.id=="II.7.2"||card.id=="II.7.3"?"H":"\\mathrm{im}f",.63f,.17f);
                int f=edge(2,4,"f"),induced=edge(3,4,"\\phi");
                w.arrows.at(f).projection=q;
                w.arrows.at(induced).projection=q;
                if(card.id!="II.7.2"&&card.id!="II.7.3")properties[induced]=Iso;
                highlights={q,f,induced};
            }
        }else if(!example&&(card.id=="II.6.1"||card.id=="III.3.3")){
            bool ideals=card.id=="III.3.3";
            node(ideals?"I\\cap J":"H\\cap K",.5f,.14f);
            node(ideals?"I":"H",.18f,.5f);node(ideals?"J":"K",.82f,.5f);node(ideals?"R":"G",.5f,.86f);
            inclusion(1,2);inclusion(1,3);inclusion(2,4);inclusion(3,4);highlights={1,3,4};
            for(auto& [key,inc]:w.arrows)inc.type=Morph::Group;
        }else if(!example&&card.id=="III.7.4"){
            node("B_n",.15f,.5f);node("Z_n",.5f,.5f);node("C_n",.85f,.5f);node("H_n",.5f,.87f);
            int i=inclusion(1,2),j=inclusion(2,3);
            w.arrows.at(i).type=w.arrows.at(j).type=Morph::Module;
            auto& quotient=w.objects.at(4);quotient.form=Form::Quotient;quotient.divisor="B_n";
            quotient.subgroup=1;quotient.ambient=2;quotient.structure=Structure::Module;
            int k=edge(2,4,"q");w.arrows.at(k).relation=Relation::Projection;
            properties[k]=Epi;highlights={j,i,k};
        }else if(!example&&card.id=="II.8.5"){
            node("G/N",.17f,.68f);node("G/H",.83f,.68f);node("(G/N)/(H/N)",.5f,.2f);
            for(auto& [i,obj]:w.objects){obj.form=Form::Quotient;obj.divisor=i==1?"N":i==2?"H":"(H/N)";}
            int f=edge(1,2,"p"),q=edge(1,3,"q"),u=edge(3,2,"\\phi");
            w.arrows.at(q).relation=Relation::Projection;
            properties[f]=properties[q]=Epi;properties[u]=Iso;
            highlights={q,f,u};
        }else if(!example&&card.id=="I.1.2"){
            node("A\\cap B",.5f,.14f);node("A",.18f,.5f);node("B",.82f,.5f);node("A\\cup B",.5f,.86f);
            inclusion(1,2);inclusion(1,3);inclusion(2,4);inclusion(3,4);highlights={1,3};
            w.objects.at(4).unionSet=true;
        }else if(preset=="snake"){
            for(int i=0;i<6;i++)node(Str(1,char('A'+i%3))+(i>=3?"'":""),.22f+.28f*(i%3),i<3?.32f:.68f);
            edge(1,2,"i");edge(2,3,"p");edge(4,5,"j");edge(5,6,"q");
            edge(1,4,"u");edge(2,5,"v");edge(3,6,"w");
            for(int i=0;i<3;i++){
                Str name(1,char('u'+i));
                int k=node("\\ker "+name,.22f+.28f*i,.075f);
                int q=node("\\mathrm{coker}\\,"+name,.22f+.28f*i,.925f);
                int a=edge(k,i+1,"\\iota"),b=edge(i+4,q,"\\pi");
                properties[a]=Mono;properties[b]=Epi;
                ends[5+i]={a,b,true};
                auxiliary[k]=auxiliary[q]=5+i;
                derived[k]={5+i,true};derived[q]={5+i,false};
                if(i){
                    int inducedKernel=edge(k-2,k," "),inducedCokernel=edge(q-2,q," ");
                    if(i==1)properties[inducedKernel]=Mono;
                    if(i==2)properties[inducedCokernel]=Epi;
                }
            }
            edge(node("0",.055f,.075f),7," ");
            edge(12,node("0",.945f,.925f)," ");
            for(int i:{1,4}){
                edge(node("0",.055f,w.objects.at(i).y),i," ");
                edge(i+2,node("0",.945f,w.objects.at(i).y)," ");
            }
            properties[1]=properties[3]=Mono;
            properties[2]=properties[4]=Epi;
            for(auto& [id,f]:w.arrows){
                if(nodeTex[f.from]=="0")properties[id]=Mono;
                if(nodeTex[f.to]=="0")properties[id]=Epi;
            }
            snakeLink=edge(11,8,"\\delta");
            highlights=card.id=="III.7.5"?Map{2,6,snakeLink}:Map{1,5,6};
        }else if(!example && (card.id=="II.3.2"||card.id=="II.4.1"||card.id=="II.4.3"||
                   card.id=="II.4.4"||card.id=="III.2.3")){
            bool ring=card.id=="III.2.3";
            node(ring?"R":"G",.25f,.5f);node(ring?"S":"H",.75f,.5f);
            edge(1,2,"f");
            if(preset=="iso")edge(2,1,"g");
        }else if(!example && (card.id=="II.6.4"||card.id=="III.6.4"||card.id=="II.5.2")){
            if(card.id=="III.6.4"){pair("\\langle S\\rangle","M","\\iota");properties[1]=Mono;}
            else if(card.id=="II.5.2")pair("A^*","F(A)","q");
            else pair("H^2","H","xy^{-1}");
        }else if(!example && (preset=="map"||preset=="iso"||preset=="exact"||preset=="split"||
                  preset=="subgroup"||preset=="cokernel"||preset=="homology"||preset=="zero")){
            bool shortRow=preset=="split"||card.id=="III.7.2";
            if(shortRow)node("0",.055f,.5f);
            for(int i=0;i<3;i++)node(card.symbols[i],.22f+.28f*i,.5f);
            int k=shortRow?2:1;
            if(shortRow)edge(1,2," ");
            bool intersection=card.id=="II.6.1";
            bool ker=card.id=="II.6.3"||card.id=="II.6.5"||card.id=="II.7.1"||card.id=="III.3.1"||card.id=="III.5.2";
            int left=edge(k,k+1,shortRow?"i":ker||intersection?"\\iota":"f");
            int right=intersection?edge(k+2,k+1,"j"):edge(k+1,k+2,shortRow?"p":preset=="cokernel"?"q":ker?"f":"g");
            if(shortRow)edge(k+2,node("0",.945f,.5f)," ");
            if(shortRow){
                properties[1]=properties[left]=Mono;
                properties[4]=properties[right]=Epi;
                if(preset=="split")properties[5]=Mono;
            }
            if(ker||intersection)properties[left]=Mono;
            if(intersection)properties[right]=Mono;
            if(preset=="cokernel")properties[right]=Epi;
            if(preset=="split")highlights={edge(k+2,k+1,"s"),left,right};
            else highlights={left,right,right};
        }else if(!example && (preset=="cyclic"||preset=="dihedral"||preset=="field"||preset=="ring"||preset=="polynomial")){

            auto id=card.id;
            if(id=="II.2.1"){pair("X","X","\\sigma");properties[1]=Iso;}
            else if(id=="II.2.2"){pair("\\mathbb{Z}","C_n","q");properties[1]=Epi;}
            else if(id=="II.1.5"||id=="II.1.7"||id=="II.4.2")pair("\\mathbb{Z}","G","n\\mapsto x^n");
            else if(id=="II.6.6"){pair("\\langle S\\rangle","G","\\iota");properties[1]=Mono;}
            else if(id=="III.5.1")pair("R\\times M","M","\\mu");
            else if(id=="III.2.2")pair("R","R","m_a");
            else if(preset=="polynomial")pair("R[x]","S","f");
            else if(id=="III.3.3"||id=="III.4.1"||id=="III.4.2"){
                node(id=="III.4.1"?"(a)":id=="III.3.3"?"I\\cap J":"I",.17f,.5f);
                node(id=="III.3.3"?"I":id=="III.4.1"?"R":"J",.5f,.5f);
                inclusion(1,2);
                if(id!="III.4.1"){node("R",.83f,.5f);inclusion(2,3);highlights={1,2,2};}
            }else{
                Str base=id.starts_with("III.")?"R":"G";
                pair(base+"\\times "+base,base,"\\mu");
                if(base=="R")function(1,2,"+");
            }
        }else if(preset=="cyclic"||preset=="dihedral"){
            if(preset=="cyclic"){
                int count=exampleOrder?exampleOrder:6;
                cyclic(count);cyclic(count);
                Map shift;
                for(int i=0;i<count;i++)shift.push_back((i+card.element)%count);
                int k=w.link(1,2,shift,false,Morph::Function);
                edgeTex[k]="L_{"+std::to_string(card.element)+"}";
            }else{
                int n=exampleOrder?exampleOrder:card.id=="II.2.1"?3:6;
                w.add({Kind::Dihedral,n,2});
                w.add({Kind::Dihedral,n,2});
                Map reflection,rotation;
                auto& group=w.objects.at(1);
                for(int i=0;i<2*n;i++){
                    reflection.push_back(group.mul(n,i));rotation.push_back(group.mul(1,i));
                }
                edgeTex[w.link(1,2,reflection,false,Morph::Function)]="L_s";
                edgeTex[w.link(1,2,rotation,false,Morph::Function)]="L_r";
                highlights={2,1,1};
            }
            w.objects.at(1).x=.22f;w.objects.at(2).x=.78f;
            w.objects.at(1).y=w.objects.at(2).y=.5f;

        }else if(preset=="zero"){
            int count=exampleOrder?exampleOrder:6;
            cyclic(1);cyclic(count);cyclic(1);
            w.link(1,2,{0});w.link(2,3,Map(count,0));
            highlights={1,2,1};
        }else if(preset=="subgroup"){
            int count=exampleOrder?exampleOrder:6,d=exampleDivisor?exampleDivisor:3;
            cyclic(d);cyclic(count);
            Map values;for(int j=0;j<d;j++)values.push_back(j*(count/d));
            w.link(1,2,std::move(values));edgeTex[1]="\\iota";

        }else if(preset=="homology"||preset=="cokernel"){
            cyclic(2);cyclic(4);
            w.link(1,2,preset=="homology"?Map{0,0}:Map{0,2});
            int g=preset=="homology"?w.link(2,cyclic(2),{0,1,0,1}):w.cokernel(1);
            highlights=chain={1,g};MathConstruction::arrangeChain(doc);
        }else if(preset=="map"||preset=="iso"||preset=="exact"||preset=="split"){
            int count=exampleOrder?exampleOrder:6,d=preset=="iso"?count:exampleDivisor?exampleDivisor:3;
            cyclic(count);cyclic(d);
            Map values;for(int j=0;j<count;j++)values.push_back(preset=="iso"?(count-j)%count:j%d);
            int f=w.link(1,2,std::move(values));
            edgeTex[f]="\\phi";
            examples[1]=f;
            if(preset!="map"&&preset!="iso"){
                chain=w.shortExact(f);
                edgeTex[chain[1]]="\\iota";edgeTex[chain[2]]="\\pi";
                highlights={chain[1],chain[2],chain[3]};
                if(preset=="split"){
                    auto& p=w.arrows.at(chain[2]);
                    int k=w.link(p.to,p.from,w.section(chain[2]));
                    edgeTex[k]="s";highlights={k,chain[1],chain[2]};
                }
                MathConstruction::arrangeChain(doc);
            }
        }else{
            for(int i=0;i<3;i++)node(card.symbols[i],.15f+.35f*i,.55f);
            if(preset=="product"||preset=="sum"){
                bool co=preset=="sum";
                w.objects.at(1).y=w.objects.at(2).y=w.objects.at(3).y=.75f;
                node("T",.5f,.16f);
                auto leg=[&](int a,int b,Str name){return co?edge(b,a,name):edge(a,b,name);};
                leg(2,1,co?"i_1":"\\pi_1");leg(2,3,co?"i_2":"\\pi_2");
                leg(4,1,"f");leg(4,3,"g");leg(4,2,"u");highlights={3,4,5};
            }else if(preset=="inverse"){
                w.remove(3,0);w.objects.at(1).x=.25f;w.objects.at(2).x=.75f;
                edge(1,2,"f");edge(2,1,"g");highlights={1,2,1};
            }else if(preset=="parallel"||preset=="epi"){
                if(preset=="parallel"){edge(1,2,"u");edge(1,2,"v");edge(2,3,"f");}
                else{edge(1,2,"f");edge(2,3,"u");edge(2,3,"v");}
                highlights={1,2,3};
            }else if(preset=="sets"){
                edge(1,2,"i");edge(1,3,"j");highlights={1,2};
            }else if(preset=="opposite"){
                edge(1,2,"f");edge(3,2,"f^{op}");highlights={1,2,2};
            }else{
                bool inc=preset=="inclusion";
                edge(1,2,inc?"i":preset=="factor"?"q":preset=="free"?"j":"f");
                edge(2,3,inc?"j":preset=="free"?"h":"g");
                int composite=w.combine(1,2);
                edgeTex[composite]=inc?"ji":preset=="free"?"u":preset=="factor"?"f":"g\\circ f";
                w.objects.at(2).y=.2f;
                w.objects.at(1).y=w.objects.at(3).y=.77f;
                highlights=preset=="free"?Map{1,composite,2}:Map{1,2,composite};
            }
        }
        if(!example){
            for(auto& [k,f]:w.arrows)if(f.type==Morph::Formal){
                if(card.id.starts_with("II.")&&preset!="free"&&card.model!="action")f.type=Morph::Group;
                if(card.id.starts_with("III.")&&preset!="free")
                    f.type=card.id[4]>='5'?Morph::Module:Morph::Ring;
                if(card.id.starts_with("I.1.")||card.id.starts_with("I.2.")||card.section=="I.5"&&card.id!="I.5.1")f.type=Morph::Function;
            }
            auto& id=card.id;
            if(preset=="inclusion")properties[1]=properties[2]=Mono;
            if(id=="I.2.3"){nodeTex[1]="A";nodeTex[2]="B";}
            if(id=="II.3.3"||id=="II.8.3"||id=="III.4.4"){
                properties[1]=Mono;properties[2]=Epi;
            }

            if(id=="III.4.3"){properties[1]=Epi;properties[2]=Mono;}
            if(id=="II.8.4")properties[1]=Mono;
            if(id=="II.8.5")properties[1]=Epi;
            if(id=="II.3.4")properties[1]=properties[2]=Epi;
            if(id=="III.6.2")properties[1]=properties[2]=Mono;

            if(preset=="factor")properties[1]=Epi;
            if(id=="I.1.2")properties[1]=properties[2]=Mono;
            if(id=="I.2.5")properties[2]=Mono;
            if(id=="I.2.2"||id=="I.2.3"){
                properties[1]=id=="I.2.2"?Mono:Epi;
                properties[2]=id=="I.2.2"?Epi:Mono;
            }else if(preset=="inverse"||preset=="iso")properties[1]=properties[2]=Iso;
            if(preset=="parallel")properties[3]=Mono;
            if(preset=="epi")properties[1]=Epi;
            if(id=="I.4.3")properties[1]=properties[2]=Mono;
            if(preset=="sum")properties[1]=properties[2]=Mono;

        }
        if(!example){
            for(auto& [i,g]:w.objects){
                if(!g.abstract()||g.form!=Form::Auto)continue;
                auto label=nodeTex[i];
                if(card.section=="I.3"||card.section=="I.4"||card.id=="I.5.1"){
                    g.form=Form::Category;continue;
                }
                if(label=="0"){g.form=Form::Zero;continue;}
                if(label.find("\\times")!=Str::npos||label=="G^2"||label=="H^2"||label=="G^3")g.form=Form::Product;
                else if(card.id.starts_with("II.")){
                    if((label=="G"&&card.id=="II.4.2")||label=="C_n")g.form=Form::Cyclic;
                    else if(label=="\\mathbb{Z}"){g.base="Z";g.rank=1;}
                    else if(label=="X"||(label=="A"&&preset=="free")){g.form=Form::Set;g.structure=Structure::Set;}
                    else g.form=Form::Group;
                }else if(card.id.starts_with("III.")){
                    bool mod=card.id[4]>='5';
                    g.form=mod?Form::Module:Form::Ring;g.structure=mod?Structure::Module:Structure::Ring;
                }else if(card.id.starts_with("I.1.")||card.id.starts_with("I.2.")||card.section=="I.5"||card.id[0]=='A'){
                    g.form=Form::Set;g.structure=Structure::Set;
                }
            }
            if(preset=="sum"&&card.section.starts_with("I.")){
                w.arrows.at(1).representatives={{"a","(0,a)"},{"a'","(0,a')"}};
                w.arrows.at(2).representatives={{"b","(1,b)"},{"b'","(1,b')"}};
                w.arrows.at(3).representatives={{"a","f(a)"},{"a'","f(a')"}};
                w.arrows.at(4).representatives={{"b","g(b)"},{"b'","g(b')"}};
                w.arrows.at(5).representatives={{"(0,a)","f(a)"},{"(0,a')","f(a')"},{"(1,b)","g(b)"},{"(1,b')","g(b')"}};
            }
            if(preset=="inclusion"||card.id=="III.6.2"){
                for(auto& [id,f]:w.arrows)if(!f.first)f.relation=Relation::Inclusion;
                if(preset=="inclusion")highlights={1,2,2};
            }
            if(card.id=="II.8.3"||card.id=="II.8.4"||card.id=="III.4.3"){
                bool prime=card.id=="III.4.3";
                int t=prime?2:3;
                auto& quotient=w.objects.at(t);quotient.form=Form::Quotient;
                quotient.divisor=prime?"I":"N";
                quotient.subgroup=card.id=="II.8.3"?1:0;quotient.ambient=t-1;
                auto& q=w.arrows.at(t-1);q.relation=Relation::Projection;
                edgeTex[t-1]="q";
                if(card.id=="II.8.3"){w.arrows.at(1).relation=Relation::Inclusion;edgeTex[1]="\\iota";}
            }
            if(card.id=="II.2.2"){
                auto& map=w.arrows.at(1);
                map.representatives={{"0","e"},{"1","a"},{"2","a^2"},{"n-1","a^{n-1}"},{"n","e"}};
            }
            if(card.id=="I.1.3"||card.id=="I.5.4"){
                w.objects.at(2).form=Form::Cosets;w.objects.at(2).structure=Structure::Set;
                w.arrows.at(1).relation=Relation::Projection;
            }
            if(card.id=="I.2.5")w.arrows.at(2).relation=Relation::Inclusion;
            for(auto& [k,f]:w.arrows){
                if(edgeTex[k]=="\\iota")f.relation=Relation::Inclusion;
                auto& domain=w.objects.at(f.from);auto& codomain=w.objects.at(f.to);
                if(codomain.form==Form::Cyclic&&domain.lattice()&&f.representatives.empty())
                    f.representatives={{"0","e"},{"1","a"},{"2","a^2"},{"-1","a^{-1}"}};
                if(domain.form==Form::Product&&f.type==Morph::Function&&f.relation!=Relation::Action){
                    f.relation=Relation::Operation;
                    if(codomain.form==Form::Group&&edgeTex[k]=="\\mu")
                        f.representatives={{"(e,g)","g"},{"(g,e)","g"},{"(g,g^{-1})","e"},{"(g^{-1},g)","e"},{"(g,h)","gh"}};
                    else if(card.id=="II.6.4")
                        f.representatives={{"(x,x)","e"},{"(e,y)","y^{-1}"},{"(x,e)","x"},{"(x,y)","xy^{-1}"}};
                    else if(card.id=="III.5.1")
                        f.representatives={{"(0,x)","0"},{"(1,x)","x"},{"(r,x)","rx"}};
                    else if(edgeTex[k]=="+")
                        f.representatives={{"(a,0)","a"},{"(0,a)","a"},{"(a,-a)","0"},{"(a,b)","a+b"}};
                    else if(codomain.form==Form::Ring)
                        f.representatives={{"(a,0)","0"},{"(0,a)","0"},{"(a,1)","a"},{"(a,b)","ab"}};
                }
            }
        }
        MathConstruction::normalizeAuthoredCarriers(doc);
        doc.chooseObject(1);
        if(doc.arrow)doc.chooseArrow(doc.arrow);
        return false;
    }
}
