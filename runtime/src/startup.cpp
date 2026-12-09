#include "port/startup.hpp"
#include <map>
#include <set>
#include <functional>
#include <sstream>
namespace port::startup {
namespace {
std::string quote(const std::string& str){
    std::ostringstream s;s<<'"';const char* hex="0123456789abcdef";
    for(unsigned char c:str){if(c=='"'||c=='\\')s<<'\\'<<char(c);else if(c<32||c>=127)s<<"\\u00"<<hex[c>>4]<<hex[c&15];else s<<char(c);}s<<'"';return s.str();
}
}
Plan plan(const boot::Inventory& inventory){
    Plan p;const auto& modules=inventory.modules;
    if(!inventory.rootValid||!inventory.complete)p.blockers.push_back("inventory_incomplete");
    if(modules.size()>32){p.blockers.push_back("module_limit");return p;}
    std::map<std::string,std::set<std::size_t>> names;
    std::vector<std::size_t> main,rtld;
    for(std::size_t i=0;i<modules.size();++i){
        const auto& m=modules[i];
        names[m.name].insert(i);if(!m.soname.empty())names[m.soname].insert(i);
        if(m.name=="main"||m.name=="main.nso")main.push_back(i);
        if(m.name=="rtld"||m.name=="rtld.nso")rtld.push_back(i);
        if(!m.headerValid||!m.dynamicValid||!m.relocationValid||!m.linkAttempted||!m.plannedBase)
            p.blockers.push_back(m.name+": invalid_or_unplanned");
        if(m.unresolved||m.unsupported||!m.missingDependencies.empty())p.blockers.push_back(m.name+": unresolved_linkage");
        if(!m.initMetadataValid)p.blockers.push_back(m.name+": invalid_init_metadata");
        if(m.preinitArrayCount)p.blockers.push_back(m.name+": preinit_not_supported");
    }
    p.rtldPresent=rtld.size()==1;
    if(main.size()!=1)p.blockers.push_back("missing_or_ambiguous_main");
    if(rtld.size()>1)p.blockers.push_back("ambiguous_rtld");
    std::vector<unsigned> visit(modules.size());
    std::vector<std::size_t> ordered;
    std::function<void(std::size_t)> dfs=[&](std::size_t i){
        if(visit[i]==2)return;
        if(visit[i]==1){p.blockers.push_back(modules[i].name+": dependency_cycle");return;}
        visit[i]=1;
        for(auto& dep:modules[i].needed){
            auto it=names.find(dep);
            if(it==names.end()||it->second.size()!=1){p.blockers.push_back(modules[i].name+": missing_or_ambiguous_dependency");continue;}
            dfs(*it->second.begin());
        }
        visit[i]=2;ordered.push_back(i);
    };
    for(std::size_t i=0;i<modules.size();++i)dfs(i);
    if(main.size()==1&&rtld.size()<=1){
        const auto& entry=modules[rtld.empty()?main[0]:rtld[0]];
        if(!entry.entryBranch||entry.entryCandidate>=entry.imageBytes||entry.plannedBase>UINT64_MAX-entry.entryCandidate)
            p.blockers.push_back("entry_candidate_invalid");
        else{p.entryModule=entry.name;p.pc=entry.plannedBase+entry.entryCandidate;}
    }
    if(!p.blockers.empty()){p.pc=0;return p;}
    // Reserved synthetic regions above the module planning window, not real
    // Horizon addresses. No host memory is executable or exposed to the guest.
    p.stackBase=0x200000000ull;p.tlsBase=0x200020000ull;
    p.stack.resize(64*1024,0);p.tls.resize(4096,0);
    p.sp=p.stackBase+p.stack.size()-16;
    for(auto i:ordered){
        const auto& m=modules[i];p.order.push_back(m.name);
        for(auto address:m.initAddresses)p.constructors.push_back({m.name,address});
    }
    p.ready=true;return p;
}
std::string json(const Plan& p){
    std::ostringstream s;s<<std::boolalpha<<"{\"synthetic_plan_ready\":"<<p.ready
      <<",\"rtld_present\":"<<p.rtldPresent<<",\"entry_module\":"<<quote(p.entryModule)
      <<",\"pc\":"<<p.pc<<",\"sp\":"<<p.sp<<",\"stack_base\":"<<p.stackBase
      <<",\"stack_bytes\":"<<p.stack.size()<<",\"tls_base\":"<<p.tlsBase<<",\"tls_bytes\":"<<p.tls.size()
      <<",\"real_tls_initialized\":false,\"entry_executed\":false,\"order\":[";
    bool first=true;for(auto& n:p.order){if(!first)s<<',';first=false;s<<quote(n);}
    s<<"],\"constructors\":[";first=true;
    for(auto& c:p.constructors){if(!first)s<<',';first=false;s<<"{\"module\":"<<quote(c.module)<<",\"address\":"<<c.address<<"}";}
    s<<"],\"blockers\":[";first=true;
    for(auto& b:p.blockers){if(!first)s<<',';first=false;s<<quote(b);}s<<"]}";return s.str();
}
}
