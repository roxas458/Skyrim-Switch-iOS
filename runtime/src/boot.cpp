#include "port/boot.hpp"
#include "port/startup.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <limits>
#include <cstdint>
#include <functional>
namespace port::boot {
namespace {
constexpr std::uint64_t cap=128ull*1024*1024;
bool contains(std::uint64_t base,std::uint64_t size,std::uint64_t p,std::uint64_t n) {
    return p>=base && p-base<=size && n<=size-(p-base);
}
std::uint64_t get(const nso::Bytes& b,std::size_t p,unsigned n) {
    std::uint64_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint64_t(b[p+i])<<(i*8);return v;
}
std::int64_t signed32(std::uint64_t v) {return static_cast<std::int64_t>(v)-(v&0x80000000ull?0x100000000ll:0);}
void put(nso::Bytes& b,std::size_t p,std::uint64_t v,unsigned n=4) {
    for(unsigned i=0;i<n;++i)b[p+i]=static_cast<std::uint8_t>(v>>(8*i));
}
bool mapped(const nso::Header& h,std::uint64_t p,std::uint64_t n){
    for(auto& s:h.segments)if(contains(s.memoryOffset,s.memorySize,p,n))return true;
    return false;
}
std::string quote(const std::string& str){
    std::ostringstream s;s<<'"';const char* hex="0123456789abcdef";
    for(unsigned char c:str){if(c=='"'||c=='\\')s<<'\\'<<char(c);else if(c<32||c>=127)s<<"\\u00"<<hex[c>>4]<<hex[c&15];else s<<char(c);}s<<'"';return s.str();
}
bool moduleName(const std::string& n){
    if(n=="main"||n=="rtld"||n=="sdk")return true;
    if(n.size()==7&&n.compare(0,6,"subsdk")==0&&n[6]>='0'&&n[6]<='9')return true;
    return n.size()>4&&n.substr(n.size()-4)==".nso";
}
}
Module inspect(const nso::Bytes& file,nso::Bytes* relocated,const LinkContext* context){
    if(relocated)relocated->clear();
    Module m;
    m.linkAttempted=context!=nullptr;
    m.plannedBase=context?context->base:0;
    auto h=nso::inspect(file,file.size());
    if(!h){m.detail=h.error;return m;}
    m.headerValid=true;m.imageBytes=h.header.imageSize;
    if(file.size()>cap||m.imageBytes>cap){m.detail="Module exceeds analysis budget";return m;}
    auto image=nso::loadAnalysisImage(file);
    if(!image){m.detail=image.error;return m;}
    auto& b=image.bytes;auto& t=h.header.segments[0];
    if(t.memorySize<8){m.detail="Missing module start metadata";return m;}
    auto start=std::uint64_t(t.memoryOffset);
    auto branch=get(b,start,4);
    if((branch&0xfc000000)==0x14000000){
        auto v=branch&0x03ffffff;
        auto delta=static_cast<std::int64_t>(v)-(v&0x02000000?0x04000000:0);
        auto target=static_cast<std::int64_t>(start)+delta*4;
        if(target>=0&&contains(start,t.memorySize,target,4)){m.entryBranch=true;m.entryCandidate=target;}
    }
    auto mod=start+get(b,start+4,4);
    if(!mapped(h.header,mod,28)||get(b,mod,4)!=0x30444f4d){m.detail="MOD0 not found at declared location";return m;}
    m.mod0=true;m.mod0Offset=mod;
    auto dyn=static_cast<std::int64_t>(mod)+signed32(get(b,mod+4,4));
    if(dyn<0||dyn%8||!mapped(h.header,dyn,16)){m.detail="Dynamic offset invalid";return m;}
    m.dynamicOffset=dyn;
    std::map<std::uint64_t,std::uint64_t> tags;
    std::vector<std::uint64_t> needed;
    bool terminated=false;
    for(unsigned i=0;i<4096;++i){
        auto p=std::uint64_t(dyn)+16ull*i;
        if(!mapped(h.header,p,16))break;
        auto tag=get(b,p,8),value=get(b,p+8,8);
        if(tag==0){terminated=true;break;}
        if(tag==1)needed.push_back(value);
        else if(tag==2||tag==4||tag==5||tag==6||tag==7||tag==8||tag==9||tag==10||tag==11||tag==12||tag==14||tag==17||tag==18||tag==19||tag==20||tag==23||tag==25||tag==27||tag==32||tag==33||tag==35||tag==36||tag==37||tag==0x6ffffef5){
            if(!tags.emplace(tag,value).second){m.detail="Duplicate dynamic metadata";return m;}
        }
    }
    if(!terminated){m.detail="Dynamic table not terminated within bounds";return m;}
    if(!needed.empty()){
        if(!tags.count(5)||!tags.count(10)||!tags[10]||!mapped(h.header,tags[5],tags[10])){m.detail="Invalid dynamic string table";return m;}
        for(auto offset:needed){
            if(offset>=tags[10]){m.detail="Invalid dependency name offset";return m;}
            std::string name;bool ended=false;
            for(std::uint64_t i=offset;i<tags[10]&&i-offset<256;++i){
                auto c=b[tags[5]+i];if(!c){ended=true;break;}name+=char(c);
            }
            if(!ended||name.empty()){m.detail="Invalid dependency name";return m;}
            m.needed.push_back(name);
        }
    }
    if(tags.count(8)&&tags[8]){
        if(!tags.count(7)||!tags.count(9)||tags[9]!=24||tags[8]%24||!mapped(h.header,tags[7],tags[8])){m.detail="Invalid RELA metadata";return m;}
        m.relaCount=tags[8]/24;
    }
    if(tags.count(2)&&tags[2]){
        if(!tags.count(23)||!tags.count(20)||tags[20]!=7||tags[2]%24||!mapped(h.header,tags[23],tags[2])){m.detail="Invalid or unsupported PLT relocation metadata";return m;}
        m.pltRelaCount=tags[2]/24;
    }
    m.dynamicValid=true;
    auto stringAt=[&](std::uint64_t offset,std::string& value){
        value.clear();
        if(!tags.count(5)||!tags.count(10)||offset>=tags[10]||!mapped(h.header,tags[5],tags[10]))return false;
        for(auto i=offset;i<tags[10]&&i-offset<256;++i){auto c=b[tags[5]+i];if(!c)return true;value+=char(c);}
        return false;
    };
    if(tags.count(14)&&!stringAt(tags[14],m.soname)){m.detail="Invalid SONAME";return m;}
    if(tags.count(4)){
        auto pos=tags[4];
        if(!mapped(h.header,pos,8)){m.detail="Invalid SysV hash header";return m;}
        auto buckets=get(b,pos,4),chains=get(b,pos+4,4);
        if(!buckets||!chains||buckets>1000000||chains>1000000||!mapped(h.header,pos,8+4*(buckets+chains))||
           !tags.count(6)||!tags.count(11)||tags[11]!=24||!mapped(h.header,tags[6],chains*24)){
            m.detail="Invalid SysV hash or symbol table";return m;
        }
        m.symbolTableKnown=true;m.symbolCount=chains;
    }
    if(m.symbolTableKnown) {
        m.exportsComplete=true;
        for(std::uint64_t i=1;i<m.symbolCount;++i){
            auto sym=tags[6]+i*24;
            auto info=get(b,sym+4,1),visibility=get(b,sym+5,1)&3,section=get(b,sym+6,2),value=get(b,sym+8,8);
            if((info>>4)!=1||(info&15)>2||visibility!=0||!section||section>=0xff00||!mapped(h.header,value,1))continue;
            std::string name;
            if(!stringAt(get(b,sym,4),name)||name.empty()){m.detail="Invalid export name";m.exportsComplete=false;return m;}
            if(m.exports.size()>=16384){m.exportsComplete=false;break;}
            m.exports.push_back({std::move(name),value});
        }
    }
    if(m.relaCount+m.pltRelaCount>1000000){m.detail="Relocation count exceeds budget";return m;}
    if(tags.count(18)&&tags[18])++m.unsupported; // REL, not RELA
    if(tags.count(35)&&tags[35])++m.unsupported; // RELR
    const auto& data=h.header.segments[2];
    const std::uint64_t guestBase=context?context->base:0x40000000;
    if(guestBase>std::numeric_limits<std::uint64_t>::max()-m.imageBytes){m.detail="Invalid planned base";return m;}
    std::set<std::uint64_t> targets;
    std::set<std::string> imports;
    struct Patch {std::uint64_t offset,value;bool relative;bool external=false;};
    std::vector<Patch> patches;
    auto addSigned=[](std::uint64_t base,std::uint64_t bits,std::uint64_t& result){
        if(bits>>63){auto magnitude=~bits+1;if(magnitude>base)return false;result=base-magnitude;}
        else{if(bits>std::numeric_limits<std::uint64_t>::max()-base)return false;result=base+bits;}
        return true;
    };
    auto table=[&](std::uint64_t offset,std::uint64_t count){
        for(std::uint64_t i=0;i<count;++i){
            auto p=offset+i*24, dest=get(b,p,8),info=get(b,p+8,8),addend=get(b,p+16,8);
            auto type=static_cast<std::uint32_t>(info),symbol=static_cast<std::uint32_t>(info>>32);
            if(type==0)continue;
            if(type!=1027&&type!=257&&type!=1025&&type!=1026){++m.unsupported;continue;}
            if(dest%8||!contains(data.memoryOffset,std::uint64_t(data.memorySize)+h.header.bssSize,dest,8)||!targets.insert(dest).second){
                m.detail="Invalid or duplicate relocation destination";return false;
            }
            std::uint64_t value=0;
            if(type==1027){
                if(symbol||!addSigned(guestBase,addend,value)){m.detail="Invalid RELATIVE relocation";return false;}
                patches.push_back({dest,value,true});continue;
            }
            if(!m.symbolTableKnown){++m.unresolved;continue;}
            if(symbol>=m.symbolCount){m.detail="Relocation symbol index outside table";return false;}
            auto sym=tags[6]+std::uint64_t(symbol)*24;
            auto nameOffset=get(b,sym,4),infoByte=get(b,sym+4,1),section=get(b,sym+6,2),symValue=get(b,sym+8,8);
            std::string name;
            if(!stringAt(nameOffset,name)){m.detail="Invalid relocation symbol name";return false;}
            // Resolve ordinary undefined global symbols only in the explicit
            // dependency scope supplied by the analysis planner.
            if(context&&!section&&(infoByte>>4)==1&&(infoByte&15)<=2&&(get(b,sym+5,1)&3)==0){
                auto binding=context->symbols.find(name);
                if(binding!=context->symbols.end()){
                    if(!addSigned(binding->second,addend,value)){m.detail="External relocation overflow";return false;}
                    patches.push_back({dest,value,false,true});continue;
                }
            }
            // Only defined local symbols are resolved here. Global interposition,
            // weak symbols, TLS and IFUNC require a real linker.
            if(!section||(infoByte>>4)!=0||(infoByte&15)>2||section>=0xff00||!mapped(h.header,symValue,1)){
                ++m.unresolved;if(!name.empty()&&imports.size()<4096)imports.insert(name);continue;
            }
            if(!addSigned(guestBase+symValue,addend,value)){m.detail="Symbol relocation overflow";return false;}
            patches.push_back({dest,value,false});
        }
        return true;
    };
    if((m.relaCount&&!table(tags[7],m.relaCount))||(m.pltRelaCount&&!table(tags[23],m.pltRelaCount)))return m;
    for(auto& patch:patches){
        put(b,patch.offset,patch.value,8);
        if(patch.relative)++m.relativeApplied;else if(patch.external)++m.externalApplied;else ++m.localApplied;
    }
    m.imports.assign(imports.begin(),imports.end());
    // Read constructor pointers only after the analysis relocations have been applied.
    auto inText=[&](std::uint64_t address){
        return address>=guestBase && (address-guestBase)%4==0 &&
            contains(t.memoryOffset,t.memorySize,address-guestBase,4);
    };
    bool initOK=true;
    if(tags.count(12)&&tags[12]){
        if(tags[12]>m.imageBytes||!inText(guestBase+tags[12]))initOK=false;
        else m.initAddresses.push_back(guestBase+tags[12]);
    }
    auto array=[&](std::uint64_t addrTag,std::uint64_t sizeTag,std::uint64_t& count,bool collect){
        if(!tags.count(addrTag)&&!tags.count(sizeTag))return true;
        if(!tags.count(addrTag)||!tags.count(sizeTag))return false;
        auto size=tags[sizeTag],addr=tags[addrTag];
        if(size%8||addr%8||size/8>4096||!mapped(h.header,addr,size))return false;
        count=size/8;
        if(!collect)return true; // preinit execution remains unsupported
        for(std::uint64_t i=0;i<count;++i){
            auto ptr=get(b,addr+8*i,8);
            if(!ptr)continue;
            if(!inText(ptr))return false;
            m.initAddresses.push_back(ptr);
        }
        return true;
    };
    if(!array(25,27,m.initArrayCount,true)||!array(32,33,m.preinitArrayCount,false))initOK=false;
    m.initMetadataValid=initOK;
    if(!initOK)m.initAddresses.clear();
    m.relocationValid=true;
    if(relocated)*relocated=std::move(b);
    m.detail=initOK?"Analysis-only relocations; full symbol binding and game execution unavailable":"Invalid initialization metadata";
    return m;
}
namespace {
using Reader=std::function<bool(const std::string&,nso::Bytes&)>;
bool readModule(const std::filesystem::path& path,nso::Bytes& bytes){
    std::error_code ec;
    auto st=std::filesystem::symlink_status(path,ec);
    if(ec||!std::filesystem::is_regular_file(st))return false;
    auto size=std::filesystem::file_size(path,ec);
    if(ec||size>cap)return false;
    bytes.resize(static_cast<std::size_t>(size));
    std::ifstream in(path,std::ios::binary);
    return bool(in.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(size)));
}
void planAndLink(Inventory& out,const Reader& reader,LinkedImages* images=nullptr){
    std::uint64_t retained=0;
    std::sort(out.modules.begin(),out.modules.end(),[](auto& a,auto& b){return a.name<b.name;});
    std::uint64_t next=0x40000000;
    constexpr std::uint64_t limit=0x140000000ull, align=0x10000;
    std::map<std::string,std::set<std::size_t>> providers;
    for(std::size_t i=0;i<out.modules.size();++i){
        auto& m=out.modules[i];
        if(!m.relocationValid||!m.imageBytes)continue;
        auto size=(m.imageBytes+align-1)&~(align-1);
        if(next>limit||size>limit-next){out.complete=false;continue;}
        m.plannedBase=next;next+=size;
        providers[m.name].insert(i);
        if(!m.soname.empty())providers[m.soname].insert(i);
    }
    // Snapshot metadata first; never let a failed second pass alter lookup order.
    auto metadata=out.modules;
    for(std::size_t i=0;i<metadata.size();++i){
        const auto& m=metadata[i];
        if(!m.plannedBase)continue;
        LinkContext context;context.base=m.plannedBase;
        std::set<std::size_t> scope;
        std::vector<std::string> missing;
        bool scopeComplete=true;
        for(const auto& n:m.needed){
            auto it=providers.find(n);
            if(it==providers.end()||it->second.size()!=1){missing.push_back(n);scopeComplete=false;continue;}
            auto index=*it->second.begin();
            if(index==i){scopeComplete=false;continue;}
            scope.insert(index);
            if(!metadata[index].exportsComplete)scopeComplete=false;
        }
        // No guessed binding if a dependency is missing, ambiguous or its
        // export list is incomplete. Duplicate names are not resolved.
        if(scopeComplete){
            std::set<std::string> ambiguous;
            for(auto index:scope){
                const auto& provider=metadata[index];
                for(const auto& e:provider.exports){
                    auto address=provider.plannedBase+e.offset;
                    if(!context.symbols.emplace(e.name,address).second)ambiguous.insert(e.name);
                }
            }
            for(const auto& n:ambiguous)context.symbols.erase(n);
        }
        nso::Bytes bytes;
        if(!reader(m.name,bytes)){out.complete=false;out.modules[i].detail="Could not reread module for linking";continue;}
        nso::Bytes image;
        if(images&&m.imageBytes>256ull*1024*1024-retained){out.complete=false;continue;}
        auto linked=inspect(bytes,images?&image:nullptr,&context);
        linked.name=m.name;linked.missingDependencies=std::move(missing);
        if(linked.imageBytes!=m.imageBytes||linked.soname!=m.soname||linked.needed!=m.needed||
            linked.symbolCount!=m.symbolCount||linked.exports.size()!=m.exports.size()||
            !std::equal(linked.exports.begin(),linked.exports.end(),m.exports.begin(),[](const Export& a,const Export& b){return a.name==b.name&&a.offset==b.offset;})){
            out.complete=false;out.modules[i].detail="Module metadata changed between passes";continue;
        }
        if(images&&linked.relocationValid&&!image.empty()){
            retained+=image.size();images->emplace(m.name,std::move(image));
        }
        out.modules[i]=std::move(linked);
    }
    // Preserve missing-name diagnostics for invalid modules as well.
    for(auto& m:out.modules)if(!m.linkAttempted)
        for(auto& n:m.needed)if(!providers.count(n)||providers[n].size()!=1)m.missingDependencies.push_back(n);
}
}
Inventory linkModules(const std::vector<NamedModule>& modules,LinkedImages* images){
    if(images)images->clear();
    Inventory out;out.rootValid=true;out.complete=true;
    std::set<std::string> names;
    if(modules.size()>32){out.complete=false;return out;}
    for(const auto& entry:modules){
        if(!names.insert(entry.name).second){out.complete=false;return out;}
        auto m=inspect(entry.file);m.name=entry.name;
        if((m.name=="main"||m.name=="main.nso")&&m.headerValid)out.mainPresent=true;
        out.modules.push_back(std::move(m));
    }
    planAndLink(out,[&](const std::string& n,nso::Bytes& b){
        for(const auto& m:modules)if(m.name==n){b=m.file;return true;}return false;
    },images);
    if(images&&!out.complete)images->clear();
    return out;
}
Inventory scan(const std::filesystem::path& root){
    Inventory out;std::error_code ec;
    auto st=std::filesystem::symlink_status(root,ec);
    if(ec||!std::filesystem::is_directory(st))return out;
    out.rootValid=true;out.complete=true;
    std::filesystem::directory_iterator it(root,ec),end;
    unsigned count=0;
    for(;!ec&&it!=end;it.increment(ec)){
        if(++count>1024){out.complete=false;break;}
        auto name=it->path().filename().u8string();if(!moduleName(name))continue;
        if(out.modules.size()>=32){out.complete=false;break;}
        Module m;m.name=name;
        auto status=it->symlink_status(ec);
        if(ec){out.complete=false;break;}
        if(!std::filesystem::is_regular_file(status)){m.detail="Not a regular file";out.modules.push_back(m);continue;}
        auto size=it->file_size(ec);
        if(ec){out.complete=false;break;}
        if(size>cap){m.detail="Module exceeds file budget";out.modules.push_back(m);continue;}
        nso::Bytes data(static_cast<std::size_t>(size));std::ifstream in(it->path(),std::ios::binary);
        if(in.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(size))){m=inspect(data);m.name=name;}
        else{m.detail="Could not read module";out.complete=false;}
        if((name=="main"||name=="main.nso")&&m.headerValid)out.mainPresent=true;
        out.modules.push_back(std::move(m));
    }
    if(ec)out.complete=false;
    planAndLink(out,[&](const std::string& name,nso::Bytes& bytes){return readModule(root/std::filesystem::u8path(name),bytes);});
    return out;
}
std::string json(const Inventory& out){
    std::ostringstream s;s<<std::boolalpha<<"{\n\"root_valid\":"<<out.rootValid<<",\n\"complete\":"<<out.complete<<",\n\"main_header_valid\":"<<out.mainPresent<<",\n\"game_booted\":false,\n\"modules\":[";
    bool first=true;
    for(auto& m:out.modules){
        if(!first)s<<',';first=false;
        s<<"\n{\"name\":"<<quote(m.name)<<",\"detail\":"<<quote(m.detail)<<",\"header_valid\":"<<m.headerValid
         <<",\"mod0\":"<<m.mod0<<",\"dynamic_valid\":"<<m.dynamicValid<<",\"image_bytes\":"<<m.imageBytes
         <<",\"entry_branch\":"<<m.entryBranch<<",\"entry_candidate\":"<<m.entryCandidate<<",\"mod0_offset\":"<<m.mod0Offset
         <<",\"dynamic_offset\":"<<m.dynamicOffset<<",\"rela_count\":"<<m.relaCount<<",\"plt_rela_count\":"<<m.pltRelaCount
         <<",\"relocation_valid\":"<<m.relocationValid<<",\"symbol_table_known\":"<<m.symbolTableKnown
         <<",\"symbol_count\":"<<m.symbolCount<<",\"relative_applied\":"<<m.relativeApplied
         <<",\"local_applied\":"<<m.localApplied<<",\"unresolved\":"<<m.unresolved<<",\"unsupported\":"<<m.unsupported
         <<",\"planned_base\":"<<m.plannedBase<<",\"link_attempted\":"<<m.linkAttempted
         <<",\"external_applied\":"<<m.externalApplied<<",\"export_count\":"<<m.exports.size()<<",\"exports_complete\":"<<m.exportsComplete
         <<",\"init_metadata_valid\":"<<m.initMetadataValid<<",\"init_array_count\":"<<m.initArrayCount
         <<",\"preinit_array_count\":"<<m.preinitArrayCount<<",\"init_addresses\":[";
        for(std::size_t i=0;i<m.initAddresses.size();++i){if(i)s<<',';s<<m.initAddresses[i];}
        s<<"],\"soname\":"<<quote(m.soname)<<",\"needed\":[";
        bool firstName=true;for(auto& n:m.needed){if(!firstName)s<<',';firstName=false;s<<quote(n);}s<<"],\"missing_dependencies\":[";firstName=true;for(auto& n:m.missingDependencies){if(!firstName)s<<',';firstName=false;s<<quote(n);}s<<"],\"imports\":[";firstName=true;for(auto& n:m.imports){if(!firstName)s<<',';firstName=false;s<<quote(n);}s<<"]}";
    }
    s<<"\n],\n\"startup\":"<<startup::json(startup::plan(out))<<",\n\"boot_blockers\":[\"real_game_module_validation\",\"full_relocation_application\",\"full_symbol_and_import_resolution\",\"startup_ABI_and_TLS\",\"CPU_and_Horizon_coverage\",\"NVN_and_engine_integration\",\"device_validation\"]\n}\n";return s.str();
}
nso::Bytes fixture(){
    // Original synthetic module: TEXT + RODATA + DATA, no copyrighted code.
    nso::Bytes b(0x100+0x40+0x20+0x100,0);
    b[0]='N';b[1]='S';b[2]='O';b[3]='0';
    put(b,0x10,0x100);put(b,0x18,0x40);put(b,0x60,0x40);
    put(b,0x20,0x140);put(b,0x24,0x1000);put(b,0x28,0x20);put(b,0x64,0x20);
    put(b,0x30,0x160);put(b,0x34,0x2000);put(b,0x38,0x100);put(b,0x68,0x100);
    put(b,0x100,0x14000008);put(b,0x104,0x8);
    put(b,0x108,0x30444f4d);put(b,0x10c,0x2000-8);
    put(b,0x120,0xd65f03c0);
    const char name[]="libfixture.so";for(unsigned i=0;i<sizeof(name);++i)b[0x141+i]=name[i];
    const std::uint64_t pairs[][2]={{1,1},{5,0x1000},{10,0x20},{7,0x2080},{8,24},{9,24},{0,0}};
    for(unsigned i=0;i<7;++i){put(b,0x160+16*i,pairs[i][0],8);put(b,0x168+16*i,pairs[i][1],8);}
    // Valid RELATIVE relocation into DATA, away from metadata.
    put(b,0x1e0,0x20f0,8);put(b,0x1e8,1027,8);put(b,0x1f0,0x20,8);
    return b;
}
nso::Bytes relocationFixture(){
    auto b=fixture();b.resize(0x160+0x300,0);
    put(b,0x38,0x300);put(b,0x68,0x300);
    // Dynamic table at DATA start; strings in RODATA, symbols and RELA in DATA.
    const std::uint64_t pairs[][2]={{1,1},{5,0x1000},{10,0x20},{6,0x2100},{11,24},{4,0x2180},{7,0x2200},{8,72},{9,24},{0,0}};
    for(unsigned i=0;i<10;++i){put(b,0x160+16*i,pairs[i][0],8);put(b,0x168+16*i,pairs[i][1],8);}
    // 3 symbols: null, local defined object, undefined global import.
    put(b,0x260+24,1);b[0x260+28]=1;put(b,0x260+30,1,2);put(b,0x260+32,0x22e0,8);
    put(b,0x260+48,1);b[0x260+52]=0x12;
    put(b,0x2e0,1);put(b,0x2e4,3);
    const std::uint64_t rel[][3]={{0x22e0,1027,0x20},{0x22e8,(1ull<<32)|257,4},{0x22f0,(2ull<<32)|1025,0}};
    for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)put(b,0x360+24*i+8*j,rel[i][j],8);
    return b;
}
std::vector<NamedModule> linkerFixture(){
    auto consumer=relocationFixture();
    auto provider=relocationFixture();
    // Convert DT_NEEDED to DT_SONAME and define the ordinary global symbol.
    put(provider,0x160,14,8);
    put(provider,0x260+48+6,1,2);
    put(provider,0x260+48+8,0x22f8,8);
    // No third relocation in provider.
    put(provider,0x390+8,0,8);
    return {{"main",std::move(consumer)},{"sdk",std::move(provider)}};
}
std::vector<NamedModule> startupFixture(){
    auto modules=linkerFixture();
    for(auto& module:modules){
        // Replace DT_NULL with DT_INIT, DT_INIT_ARRAY and DT_INIT_ARRAYSZ.
        // The array's single slot is the RELATIVE relocation at DATA+0x2e0.
        const std::uint64_t tags[][2]={{12,0x20},{25,0x22e0},{27,8},{0,0}};
        for(unsigned i=0;i<4;++i){
            put(module.file,0x1f0+16*i,tags[i][0],8);
            put(module.file,0x1f8+16*i,tags[i][1],8);
        }
    }
    return modules;
}
}
