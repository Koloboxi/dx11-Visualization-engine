#pragma once
#include "MathSceneCodec.h"
#include "../FoundationAtlas.h"
#include "../TensorAtlas.h"
#include "../PresentationAtlas.h"

// The ready-made workspaces are ordinary scene records, with no widget or
// active-tab mutation. They can be used by a launcher or by a test directly.
struct MathSceneDemos {
    using Str=MathDocument::Str;
    using LoadedScene=MathSceneCodec::LoadedScene;
    static constexpr int Diagram=MathDocument::Diagram,Ribbons=MathDocument::Ribbons,Cayley=MathDocument::Cayley,Proof=MathDocument::Proof;
    static constexpr int Mono=MathDocument::Mono,Epi=MathDocument::Epi;
    static constexpr std::array<const char*,11> demoTitles={"Finite groups and quotient","Rings and fields","Exact modules and splitting",
        "Infinite carriers and functions","Free objects and their bases","Spatial graphs and projections",
        "Products, projections and universal maps","Free products and group presentations","A finite functor and its pullback",
        "Tensor, symmetric and exterior powers","Sequences, curves, surfaces and graph objects"};
    static LoadedScene demoScene(const Str& title){
        using namespace Algebra;using namespace AtlasSemantics;
        AtlasSemantics::Scene s;LoadedScene out;Map chain;
        int focus=0,focusArrow=0;bool rich=false,analysisPlot=false;
        std::map<int,MapPlot::Options> initialPlots;
        auto locate=[&](int id,float x,float y,Str label){auto& g=s.w.objects.at(id);g.x=x;g.y=y;s.nodes[id]=std::move(label);};
        auto probe=[&](int id,ElementProbes::Value value){if(!ElementProbes::toggle(out.doc.elementPins,s.w,id,std::move(value)))throw std::logic_error("Invalid demo probe");};
        if(title=="Finite groups and quotient"){
            s=quotientProduct(true);out.claim="Representative independence in the quotient C6 / {0,3}.";
            auto& projection=s.w.arrows.at(3);projection.type=Morph::Group;
            int k=s.w.inclusion(3,true);s.edges[k]="\\iota";auto& a=s.w.arrows.at(k);
            s.nodes[a.from]="N";s.w.objects.at(a.from).x=.14f;s.w.objects.at(a.from).y=.85f;
            out.doc.properties[k]=Mono;out.doc.properties[3]=Epi;
        }else if(title=="Rings and fields"){
            s=*typedExample("III.2.4");out.claim="Evaluation of a polynomial commutes with reduction from Z/6 to the field Z/3.";
        }else if(title=="Exact modules and splitting"){
            s=*typedExample("III.7.6");out.claim="The short exact sequence Z/2 → Z/6 → Z/3 of Z/12-modules splits.";
            chain={1,2};
            out.doc.properties[1]=Mono;out.doc.properties[2]=Epi;
        }else if(title=="Infinite carriers and functions"){
            auto n=s.symbol("\\mathbb{N}",Form::Set,.12f,.62f),r=s.symbol("\\mathbb{R}",Form::Set,.50f,.20f),
                t=s.symbol("\\mathbb{R}",Form::Set,.85f,.62f);
            s.w.objects.at(n).base="N";s.w.objects.at(n).rank=1;
            for(int k:{r,t}){s.w.objects.at(k).base="R";s.w.objects.at(k).rank=1;}
            int f=s.map(n,r,"x_n",{},Relation::Sequence),g=s.map(r,t,"g");
            s.w.arrows.at(f).formula=RealMath::Formula("1/(x+1)");
            s.w.arrows.at(g).formula=RealMath::Formula("2*x+1");
            int h=s.composite(f,g,"g\\circ x");
            s.step({f},"x_n = 1/(n+1), n ≥ 0.",Evidence::Numerical);
            s.step({g},"g(x)=2x+1 on the real line.",Evidence::Numerical);
            s.step({h},"g(x_n) approaches 1; the visible windows are samples.",Evidence::Numerical);
            out.claim="An infinite sequence and its image under a continuous function.";
        }else if(title=="Free objects and their bases"){
            int a=s.carrier("S",{"x","y","z"},.12f,.18f);
            int f=s.w.freeGroup(a),free=s.w.arrows.at(f).to;
            s.nodes[free]="F(S)";s.edges[f]="\\iota";s.w.objects.at(free).x=.50f;s.w.objects.at(free).y=.18f;
            int n=s.symbol("\\mathbb{N}",Form::Set,.12f,.65f);s.w.objects.at(n).rank=1;s.w.objects.at(n).base="N";
            int h=s.w.freeGroup(n),infty=s.w.arrows.at(h).to;s.nodes[infty]="F(\\mathbb{N})";s.edges[h]="\\iota";
            s.w.objects.at(infty).x=.50f;s.w.objects.at(infty).y=.65f;
            int m=s.symbol("\\mathbb{Z}^{\\oplus 2}",Form::Module,.87f,.5f,Structure::Module);
            auto& module=s.w.objects.at(m);module.base="Z";module.rank=2;module.alias="Free module Z^2";
            int b=s.carrier("B",{"e_1","e_2"},.87f,.83f);module.freeBasis=b;
            int k=s.w.byRule(b,m,Morph::Function,{{1,0},{0,1}},{"s\\mapsto e_s"});
            auto& inc=s.w.arrows.at(k);inc.relation=Relation::Inclusion;inc.generatorInclusion=true;s.edges[k]="\\iota";
            out.doc.ownedBasis[b]=m;out.doc.properties[k]=Mono;
            s.step({f},"All three finite generators are genuine reduced-word letters.",Evidence::Schematic);
            s.step({h},"A symbolic family indexed by N, not a finite list.",Evidence::Schematic);
            s.step({k},"The free Z-module has two basis vectors; its carrier B is initially hidden.",Evidence::Schematic);
            out.claim="Free groups on sets and a free module on its basis.";
        }else if(title=="Spatial graphs and projections"){
            auto number=[&](Str base,int rank,float x,float y){
                Str t="\\mathbb{"+base+"}"+(rank>1?"^{"+std::to_string(rank)+"}":"");
                int k=s.symbol(t,Form::Set,x,y);auto& g=s.w.objects.at(k);g.base=base;g.rank=rank;g.alias=base+"^"+std::to_string(rank);
                return k;
            };
            int r=number("R",1,.77f,.18f),r2=number("R",2,.2f,.18f),r3=number("R",3,.2f,.66f),z2=number("Z",2,.77f,.66f);
            auto add=[&](int a,int b,Str name,std::initializer_list<Str> formulas){
                int f=s.w.byRule(a,b,Morph::Function,{});s.edges[f]=name;
                for(auto& text:formulas)s.w.arrows.at(f).coordinateFormulas.emplace_back(text,s.w.objects.at(a).rank);
                return f;
            };
            int f=add(r2,r,"f",{"sin(x1)*cos(x2)"}),g=add(r,r2,"g",{"cos(x1)","sin(x1)"}),
                h=add(z2,r,"h",{"x1*x2"}),k=add(r3,r2,"k",{"sin(x1)+x3","x1*x2"});
            s.step({f},"A sampled graph surface of a real function of two variables.",Evidence::Numerical);
            s.step({g},"A sampled parametric curve in the graph of R → R².",Evidence::Numerical);
            s.step({h},"Integer pairs evaluate to a discrete point cloud, not an interpolated surface.",Evidence::Numerical);
            s.step({k},"Choose three coordinates of a five-dimensional graph and hold the remaining input coordinates fixed.",Evidence::Numerical);
            out.claim="Real and discrete graphs, including a projected higher-dimensional graph.";
        }else if(title=="Products, projections and universal maps"){
            int a=s.object({Kind::Cyclic,3,1},"C_3",.18f,.18f),b=s.object({Kind::Cyclic,4,1},"C_4",.50f,.18f),
                c=s.object({Kind::Cyclic,2,1},"C_2",.82f,.18f),x=s.object({Kind::Cyclic,12,1},"C_{12}",.50f,.86f);
            auto p=Categorical::construct(s.w,{a,b,c},Categorical::Product,{"C_3","C_4","C_2"});
            locate(p.object,.50f,.48f,"C_3\\times C_4\\times C_2");
            Map legs;for(int j=0;j<3;j++){
                int k=std::array{a,b,c}[j],n=s.w.objects.at(k).size();s.edges[p.arrows[j]]="\\pi_{"+std::to_string(j+1)+"}";
                legs.push_back(s.table(x,k,"f_{"+std::to_string(j+1)+"}",[n](int i){return i%n;},Relation::Map,Morph::Group));
            }
            auto mediator=Categorical::universal(s.w,p.object,legs);
            if(!mediator||!mediator->exact())throw std::logic_error("Product mediator must be a finite map");
            int u=Categorical::addMediator(s.w,*mediator);s.edges[u]="u";
            s.step({u},"The unique map sends x to (x mod 3, x mod 4, x mod 2); all twelve images are computed.");
            for(int j=0;j<3;j++){
                int cmp=s.composite(u,p.arrows[j],"\\pi_{"+std::to_string(j+1)+"}u");
                s.compare(cmp,legs[j],"The corresponding projection recovers the original map on all twelve elements.",true);
            }
            probe(x,{{5},{},{}});probe(p.object,{{Categorical::encodeTuple({2,3,0},{3,4,2})},{},{}});
            focus=p.object;rich=true;
            out.claim="Three differently sized cyclic factors. Follow the pinned element through the unique universal map and projections.";
        }else if(title=="Free products and group presentations"){
            int a=s.object({Kind::Cyclic,3,1},"C_3",.14f,.22f),b=s.object({Kind::Cyclic,2,1},"C_2",.40f,.22f);
            auto cop=Categorical::construct(s.w,{a,b},Categorical::Coproduct,{"C_3","C_2"});locate(cop.object,.25f,.53f,"C_3*C_2");
            auto prod=Categorical::construct(s.w,{a,b},Categorical::Product,{"C_3","C_2"});locate(prod.object,.25f,.84f,"C_3\\times C_2");
            for(int j=0;j<2;j++){s.edges[cop.arrows[j]]="i_{"+std::to_string(j+1)+"}";s.edges[prod.arrows[j]]="\\pi_{"+std::to_string(j+1)+"}";}
            int bset=s.carrier("S=\\{a,b\\}",{"a","b"},.86f,.12f);
            int gen=s.w.freeGroup(bset),free=s.w.arrows.at(gen).to;locate(free,.67f,.22f,"F_2");s.edges[gen]="\\iota";
            out.doc.ownedBasis[bset]=free;out.doc.shownBasis.insert(bset);out.doc.properties[gen]=Mono;
            auto group=GroupConstructions::presented(2,GroupConstructions::parseRelations("a^3,b^2,baba",2));
            if(group.abstract()||group.size()!=6)throw std::logic_error("Expected a concrete six-element dihedral presentation");
            int dihedral=s.object(group,"D_3",.72f,.84f);
            std::vector<Map> columns;for(int i:group.presentedGenerators)columns.push_back({i});
            int q=s.w.byRule(free,dihedral,Morph::Group,columns);s.w.arrows.at(q).relation=Relation::Projection;s.edges[q]="q_D";out.doc.properties[q]=Epi;
            for(const auto& relation:group.relators)if(s.w.evaluate(q,relation)!=std::optional<Map>{Map{0}})throw std::logic_error("Presentation relator is not killed");
            Group normal{Kind::Abstract,1,1};normal.form=Form::Group;normal.parent=free;normal.alias="Normal closure of the presentation relators";
            int kernel=s.object(normal,"\\langle a^3,b^2,baba\\rangle^{F_2}",.90f,.50f);
            int inc=s.w.byRule(kernel,free,Morph::Group,{}, {"r\\mapsto r"});s.w.arrows.at(inc).relation=Relation::Inclusion;s.edges[inc]="\\iota";
            out.doc.ends[q]={inc,0,true,false};out.doc.auxiliary[kernel]=q;out.doc.derived[kernel]={q,true};out.doc.properties[inc]=Mono;
            int qfree=s.w.byRule(free,cop.object,Morph::Group,{}, {"a\\mapsto i_1(a)","b\\mapsto i_2(b)"});
            s.w.arrows.at(qfree).relation=Relation::Projection;s.edges[qfree]="q_*";out.doc.properties[qfree]=Epi;
            int qprod=s.w.byRule(free,prod.object,Morph::Group,{{1},{3}});s.w.arrows.at(qprod).relation=Relation::Projection;s.edges[qprod]="q_{ab}";out.doc.properties[qprod]=Epi;
            int aa=s.table(a,dihedral,"a^j",[&](int i){return group.power(group.presentedGenerators[0],i);},Relation::Inclusion,Morph::Group),
                bb=s.table(b,dihedral,"b^j",[&](int i){return group.power(group.presentedGenerators[1],i);},Relation::Inclusion,Morph::Group);
            auto m=Categorical::universal(s.w,cop.object,{aa,bb});if(!m)throw std::logic_error("Missing coproduct mediator");
            int u=Categorical::addMediator(s.w,*m);s.edges[u]="\\bar q_D";
            s.step({qfree},"The free product is F(a,b) with only a³=b²=1 imposed. The coproduct carrier and its map are symbolic, not a finite group table.");
            s.step({q,inc},"The additional relation baba=1 yields D₃. All reduced relators evaluate to the identity under the actual generator-image rule.");
            s.step({qprod},"Imposing commutation instead yields C₃×C₂. Both finite quotients have six elements, but only the direct product is abelian.");
            s.step({aa,bb,u},"The two factor embeddings into D₃ specify a unique map from the free product (symbolic universal rule)." );
            probe(free,{{2,1,2},{},{}});probe(dihedral,{{group.presentedGenerators[0]},{},{}});
            focus=free;rich=true;
            out.claim="One free group, three different quotients: the free product, the commuting product, and a dihedral presentation.";
        }else if(title=="A finite functor and its pullback"){
            int a=s.carrier("A",{"a_0","a_1","a_2","a_3"},.20f,.57f),b=s.carrier("B",{"b_0","b_1","b_2"},.80f,.57f),
                c=s.carrier("C",{"c_0","c_1"},.50f,.85f),x=s.carrier("X",{"x_0","x_1","x_2"},.12f,.18f);
            int f=s.map(a,c,"f",{0,0,1,1}),g=s.map(b,c,"g",{0,1,1});
            auto cat=CategoryDiagram::preset(2);cat.name="J";
            auto functor=CategoryDiagram::createFunctor(cat,0);functor.name="F";functor.objects={a,b,c};functor.arrows={f,g};
            if(CategoryDiagram::validate(s.w,cat,functor).evidence!=CategoryDiagram::Checked)throw std::logic_error("Functors must be checked finite");
            out.doc.categories.categories.push_back(cat);out.doc.categories.functors.push_back(functor);
            auto l=FiniteDiagram::buildLimit(s.w,{{a,b,c},{{0,2,f},{1,2,g}}},Morph::Function, {"A","B","C"});
            locate(l.object,.48f,.18f,"A\\times_C B");
            for(int j=0;j<3;j++)s.edges[l.arrows[j]]="p_{"+std::to_string(j+1)+"}";
            auto product=Categorical::construct(s.w,{a,b},Categorical::Product,{"A","B"});locate(product.object,.86f,.18f,"A\\times B");
            for(int j=0;j<2;j++)s.edges[product.arrows[j]]="\\pi_{"+std::to_string(j+1)+"}";
            auto embedding=Categorical::universal(s.w,product.object,{l.arrows[0],l.arrows[1]});
            if(!embedding||!embedding->exact())throw std::logic_error("Pullback embeds into full product");
            int embed=Categorical::addMediator(s.w,*embedding);s.edges[embed]="j";
            int u=s.map(x,a,"u",{0,2,3}),v=s.map(x,b,"v",{0,1,2});
            auto mediation=FiniteDiagram::universal(s.w,l.object,{u,v});
            if(!mediation||!mediation->exact)throw std::logic_error("Pullback mediator must be exact");
            int h=FiniteDiagram::addMediator(s.w,*mediation);s.edges[h]="h";
            int left=s.composite(l.arrows[0],f,"fp_1"),right=s.composite(l.arrows[1],g,"gp_2");
            s.step({f,g},"The Categories panel contains the actual finite index cospan J and the checked functor F:J→Set.");
            s.compare(left,right,"The pullback contains exactly six compatible triples; the third coordinate is determined by the first two.",true);
            s.step({embed},"The map j includes those six compatible pairs into the full twelve-element product.");
            s.compare(s.composite(h,l.arrows[0],"p_1h"),u,"The unique map from X lifts both compatible legs.",true);
            s.compare(s.composite(h,l.arrows[1],"p_2h"),v,"The other projection also recovers the entire given finite map.",true);
            probe(x,{{1},{},{}});focus=l.object;rich=true;
            out.claim="A checked functor from a finite indexing category, its limit, the ambient product, and a concrete compatible cone.";
        }else if(title=="Tensor, symmetric and exterior powers"){
            int m=s.object(TensorAlgebra::freeModule(3,2),"M=\\mathbb{F}_3^{\\oplus 2}",.20f,.18f);
            auto t=TensorAlgebra::power(s.w,m,2,TensorAlgebra::Tensor);
            TensorAtlas::layTensor(s,t,"M\\times M","M^{\\otimes 2}",.24f,.54f,.50f,.33f);
            for(int j=0;j<2;j++)s.edges[t.sourceProjections[j]]="\\pi_{"+std::to_string(j+1)+"}";
            auto sym=TensorAtlas::sharedQuotient(s,t,m,TensorAlgebra::Symmetric,"\\mathrm{Sym}^2 M",.84f,.18f),
                ext=TensorAtlas::sharedQuotient(s,t,m,TensorAlgebra::Exterior,"\\Lambda^2 M",.82f,.53f);
            int r=s.object(TensorAlgebra::freeModule(3,1),"R=\\mathbb{F}_3",.82f,.85f);
            int determinant=s.table(t.source,r,"\\det",[](int i){auto a=TensorAlgebra::decode(i%9,3,2),b=TensorAlgebra::decode(i/9,3,2);
                return TensorAlgebra::residue(a[0]*b[1]-a[1]*b[0],3);},Relation::Operation);
            auto factor=TensorAlgebra::factor(s.w,ext,determinant,r);if(!factor)throw std::logic_error("Determinant must factor through the exterior power");
            s.edges[*factor]="\\overline{\\det}";
            int kernel=s.w.inclusion(ext.projection,true);s.edges[kernel]="\\iota";locate(s.w.arrows.at(kernel).from,.49f,.12f,"\\ker q_\\Lambda");
            s.step({t.arrow},"The rank-two free module over F₃ has 9 elements. The tensor basis has four words, hence 81 elements.");
            s.step({sym.projection,sym.arrow},"The symmetric quotient has rank 3 (27 elements); it identifies permuted basis words.");
            s.step({ext.projection,kernel},"The alternating quotient has rank 1 (3 elements). Its actual kernel has 27 elements.");
            s.compare(s.composite(ext.arrow,*factor,"\\overline{\\det}\\circ\\wedge"),determinant,"The determinant factors through the exterior product on all 81 pairs of vectors.",true);
            int swap=TensorAtlas::swapFirst(s,t);s.compare(sym.arrow,s.composite(swap,sym.arrow,"\\odot\\sigma"),"Symmetric multiplication agrees after switching both inputs on all 81 pairs.",true);
            TensorAtlas::labelDefault(s);
            probe(t.source,{{1+9*3},{},{}});probe(ext.object,{{2},{},{}});
            focus=t.source;rich=true;
            out.claim="A common tensor module, its two quotient powers, the alternating kernel, and the determinant factorization.";
        }else if(title=="Sequences, curves, surfaces and graph objects"){
            auto number=[&](Str base,int rank,float x,float y,Str label){
                int k=s.symbol(std::move(label),Form::Set,x,y);auto& g=s.w.objects.at(k);g.base=base;g.rank=rank;g.alias=base+"^"+std::to_string(rank);return k;};
            int n=number("N",1,.12f,.20f,"\\mathbb{N}"),r=number("R",1,.36f,.20f,"\\mathbb{R}"),
                plane=number("R",2,.66f,.20f,"\\mathbb{R}^2"),space=number("R",3,.88f,.50f,"\\mathbb{R}^3"),
                y=number("R",1,.37f,.79f,"\\mathbb{R}_y");
            int seq=s.map(n,r,"x_n",{},Relation::Sequence);s.w.arrows.at(seq).formula=RealMath::Formula("1/(x+1)");
            int scalar=s.map(r,y,"g");s.w.arrows.at(scalar).formula=RealMath::Formula("sin(x)+x*x/4");
            auto coordinates=[&](int a,int b,Str label,std::initializer_list<Str> formulas){
                int k=s.w.byRule(a,b,Morph::Function,{});s.edges[k]=std::move(label);
                for(auto& text:formulas)s.w.arrows.at(k).coordinateFormulas.emplace_back(text,s.w.objects.at(a).rank);
                return k;
            };
            int circle=coordinates(r,plane,"c",{"cos(x1)","sin(x1)"}),surface=coordinates(plane,space,"s",{"x1","x2","sin(x1)*cos(x2)"}),
                norm=coordinates(plane,y,"\\rho",{"x1*x1+x2*x2"});
            int gseq=s.composite(seq,scalar,"gx_n"),curve=s.composite(circle,surface,"sc"),one=s.composite(circle,norm,"\\rho c");
            auto spatialSurface=MapPlot::defaults(s.w,surface);spatialSurface.space.axes={2,3,4};initialPlots[surface]=spatialSurface;
            auto spatialCurve=MapPlot::defaults(s.w,curve);spatialCurve.space.axes={1,2,3};initialPlots[curve]=spatialCurve;
            auto graph=FiniteDiagram::graph(s.w,scalar,"g","\\mathbb{R}","\\mathbb{R}_y");
            locate(graph.object,.13f,.64f,"\\Gamma_g");locate(graph.product,.62f,.80f,"\\mathbb{R}\\times\\mathbb{R}_y");
            s.edges[graph.first]="p_1";s.edges[graph.second]="p_2";s.edges[graph.inclusion]="\\iota";
            auto& p=s.w.objects.at(graph.product);for(int j=0;j<2;j++)s.edges[p.constructionArrows[j]]="\\pi_{"+std::to_string(j+1)+"}";
            s.step({seq,gseq},"The natural sequence xₙ=1/(n+1), followed by g, gives a sampled sequence tending to zero.",Evidence::Numerical);
            s.step({circle,norm,one},"The circle parameterization obeys ρ(c(t))=1. Samples illustrate, but do not formally prove, the trigonometric identity.",Evidence::Numerical);
            s.step({surface,curve},"The curve lies on the parametric surface. Choose three graph coordinates in the spatial plot; the full graph can have more dimensions.",Evidence::Numerical);
            s.step({scalar,graph.first,graph.second,graph.inclusion},"The graph Γ_g is an actual parameterized subset and its projections evaluate the original function.",Evidence::Numerical);
            out.doc.analysisLab=AnalysisLab::bind(s.w,scalar,AnalysisLab::Riemann);out.doc.analysisLab.left=-1;out.doc.analysisLab.right=2;out.doc.analysisLab.count=12;
            probe(n,{{3},{},{}});probe(r,{{},.75,{}});probe(plane,{{},{},{.5,-.4}});
            // The hybrid view shows the selected spatial surface alongside
            // Γ_g's own curve/Riemann overlay, not just another scalar plot.
            focus=plane;focusArrow=surface;rich=true;analysisPlot=true;
            out.claim="A discrete sequence, a planar curve, a surface, an actual graph object, and an editable Riemann-sum investigation linked by real maps.";
        }else throw std::runtime_error("Unknown demo");
        auto& d=out.doc;d.w=std::move(s.w);d.nodeTex=std::move(s.nodes);d.edgeTex=std::move(s.edges);d.bindings=std::move(s.steps);d.chain=std::move(chain);
        d.layout=3;d.views[0]={Ribbons};d.views[0].whole=true;d.views[1]={Proof};d.views[2]={Diagram};d.views[3]={Cayley};
        d.object=d.w.objects.begin()->first;d.target=d.object;d.arrow=0;
        if(title=="Spatial graphs and projections"){
            d.layout=0;d.views[0].whole=false;d.views[0].plotMode=MapPlot::Plot;
            d.arrow=d.w.arrows.begin()->first;auto& arrow=d.w.arrows.at(d.arrow);d.object=arrow.from;d.target=arrow.to;d.edges={d.arrow};
        }
        if(rich){
            d.layout=1;d.views[0]={Diagram};d.views[1]={Ribbons};
            d.views[1].whole=true;d.views[1].stackedProducts=true;d.views[2]={Proof};d.views[3]={Cayley};
            d.object=focus?focus:d.object;d.target=d.object;d.nodes={d.object};
            if(focusArrow){auto& f=d.w.arrows.at(focusArrow);d.object=f.from;d.target=f.to;d.arrow=focusArrow;d.edges={focusArrow};d.nodes.clear();}
            if(analysisPlot){d.views[1].plotMode=MapPlot::Hybrid;d.views[1].plotOptions=std::move(initialPlots);}
        }
        for(auto& step:d.bindings)out.proof.push_back({step.witness,"",0,step.arrows.empty()?0:step.arrows.front()});
        if(out.proof.empty())out.proof.push_back({"Inspect the diagram.","",0,0});
        return out;
    }
};
