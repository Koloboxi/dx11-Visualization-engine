// A small, versioned overlay for edits to *existing finite tables*. It never
// serializes UI pointers or invents semantics for user-created constructions.
#pragma once
#include "AtlasSemantics.h"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>

namespace AtlasMapEdits {
using namespace Algebra;
struct Change {
    int key,from,to;
    Morph type;
    Map before,after;
    bool matches(const Workspace& w,const Map& expected)const{
        auto i=w.arrows.find(key);
        return i!=w.arrows.end()&&!i->second.first&&i->second.type==type&&i->second.from==from&&
            i->second.to==to&&i->second.image==expected&&w.objects.contains(from)&&w.objects.contains(to);
    }
};
using Batch=std::vector<Change>;
inline Batch diff(const Workspace& base,const Workspace& now){
    Batch changes;
    for(auto& [key,a]:base.arrows){
        if(a.first||a.image.empty()||!now.arrows.contains(key))continue;
        auto& b=now.arrows.at(key);
        if(b.image==a.image)continue;
        Change c{key,a.from,a.to,a.type,a.image,b.image};
        if(!c.matches(now,c.after)||!validMap(now.objects.at(a.from),now.objects.at(a.to),b.image,b.type))
            throw std::runtime_error("Incompatible table");
        changes.push_back(std::move(c));
    }
    return changes;
}
inline void write(std::ostream& out,const std::string& card,const Batch& list){
    out<<"AtlasTables 1 "<<card<<' '<<list.size()<<'\n';
    for(auto& c:list){
        out<<c.key<<' '<<c.from<<' '<<c.to<<' '<<int(c.type)<<' '<<c.before.size()<<'\n';
        for(auto& v:{&c.before,&c.after}){for(int i:*v)out<<i<<' ';out<<'\n';}
    }
    if(!out)throw std::runtime_error("Cannot write atlas changes");
}
// Fully validate this overlay *before* applying any changes. Verify the
// authored baseline, not just sizes: older scenes may reuse an arrow ID.
inline Batch read(std::istream& in,const std::string& card,const Workspace& base,const Workspace& now){
    std::string magic,id;int version=0,n=-1;
    if(!(in>>magic>>version>>id>>n)||magic!="AtlasTables"||version!=1||id!=card||n<0||n>512)
        throw std::runtime_error("Unknown file, scene or version");
    Batch result;std::set<int> seen;int total=0;
    for(int row=0;row<n;++row){
        int key,from,to,type,len;
        if(!(in>>key>>from>>to>>type>>len)||len<1||len>4096||(total+=len)>32768||!seen.insert(key).second||
           !base.arrows.contains(key)||!base.objects.contains(from)||!base.objects.contains(to))
            throw std::runtime_error("Invalid atlas table header");
        auto& a=base.arrows.at(key);
        if(a.first||a.from!=from||a.to!=to||int(a.type)!=type||int(a.image.size())!=len)
            throw std::runtime_error("Atlas table type changed");
        Change c{key,from,to,a.type,Map(len),Map(len)};
        for(auto v:{&c.before,&c.after})for(auto& x:*v)if(!(in>>x))throw std::runtime_error("Truncated atlas table");
        if(a.image!=c.before||!validMap(base.objects.at(from),base.objects.at(to),c.after,c.type))
            throw std::runtime_error("Invalid values or stale baseline");
        if(c.matches(now,c.after))continue;
        if(!c.matches(now,c.before)||!validMap(now.objects.at(from),now.objects.at(to),c.after,c.type))
            throw std::runtime_error("Conflicts with current edits");
        result.push_back(std::move(c));
    }
    in>>std::ws;if(!in.eof())throw std::runtime_error("Unexpected trailing data");
    return result;
}
inline std::filesystem::path file(const std::string& card){
    if(card.empty()||card.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.#-")!=std::string::npos)
        throw std::runtime_error("Invalid atlas card");
#if defined(_WIN32) && defined(_MSC_VER)
    // The project's /sdl setting treats insecure-CRT warnings as errors.
    // Read the native wide path, preserving Unicode account names.
    wchar_t* raw=nullptr;size_t count=0;
    auto error=_wdupenv_s(&raw,&count,L"LOCALAPPDATA");
    std::unique_ptr<wchar_t,decltype(&std::free)> data(raw,&std::free);
    if(error||!data||count<=1)throw std::runtime_error("Local AppData not available");
    auto dir=std::filesystem::path(data.get());
#elif defined(_WIN32)
    auto data=std::getenv("LOCALAPPDATA");if(!data)throw std::runtime_error("Local AppData not available");
    auto dir=std::filesystem::path(data);
#else
    std::filesystem::path dir;
    if(auto data=std::getenv("XDG_DATA_HOME"))dir=data;
    else if(auto home=std::getenv("HOME"))dir=std::filesystem::path(home)/".local/share";
    else throw std::runtime_error("User data directory not available");
#endif
    return dir/"DX11VisualizationEngine"/"AtlasTables"/(card+".txt");
}
inline void save(const std::filesystem::path& path,const std::string& card,const Batch& changes){
    namespace fs=std::filesystem;
    fs::create_directories(path.parent_path());
    auto tmp=path;tmp+="."+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".tmp";
    try{
        std::ofstream out(tmp,std::ios::trunc);write(out,card,changes);out.close();
        if(!out)throw std::runtime_error("Cannot finish writing changes");
        fs::rename(tmp,path);
    }catch(...){std::error_code ec;fs::remove(tmp,ec);throw;}
}
inline Batch load(const std::filesystem::path& path,const std::string& card,const Workspace& base,const Workspace& now){
    if(std::filesystem::file_size(path)>1024*1024)throw std::runtime_error("File too large");
    std::ifstream in(path);return read(in,card,base,now);
}
}
