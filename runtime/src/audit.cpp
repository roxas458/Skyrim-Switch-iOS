#include "port/audit.hpp"
#include "port/a64.hpp"
#include "port/integration.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
namespace port::audit {
namespace {
constexpr std::uint64_t byteCap=128ull*1024*1024;
std::string quote(const std::string& str){
    std::ostringstream s;s<<'"';const char* hex="0123456789abcdef";
    for(unsigned char c:str){if(c=='"'||c=='\\')s<<'\\'<<char(c);else if(c<32||c>=127)s<<"\\u00"<<hex[c>>4]<<hex[c&15];else s<<char(c);}s<<'"';return s.str();
}
const char* family(a64::Op op){
    using a64::Op;
    switch(op){
    case Op::nop:return "nop";
    case Op::movz:case Op::movn:case Op::movk:return "move_immediate";
    case Op::add:case Op::sub:case Op::adds:case Op::subs:case Op::regArithmetic:case Op::extendedArithmetic:return "integer_arithmetic";
    case Op::b:case Op::cbz:case Op::cbnz:case Op::bcond:case Op::testBranch:case Op::bl:case Op::blr:case Op::br:case Op::ret:return "control_flow";
    case Op::svc:return "svc";
    case Op::ldr:case Op::str:case Op::memory:return "memory";
    case Op::ldp:case Op::stp:return "pair_memory";
    case Op::logical:case Op::logicalImmediate:return "logical";
    case Op::adr:case Op::adrp:return "address";
    case Op::multiply:return "multiply";
    case Op::divide:return "divide";
    case Op::bitfield:return "bitfield";
    case Op::variableShift:return "shift";
    case Op::select:return "conditional_select";
    default:return "unknown";
    }
}
bool readFile(const std::filesystem::path& path,nso::Bytes& bytes){
    std::error_code ec;
    auto status=std::filesystem::symlink_status(path,ec);
    if(ec||!std::filesystem::is_regular_file(status))return false;
    auto size=std::filesystem::file_size(path,ec);
    if(ec||size>byteCap||size<nso::headerSize)return false;
    bytes.resize(static_cast<std::size_t>(size));std::ifstream in(path,std::ios::binary);
    return bool(in.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(size)));
}
void add(Report& r,Cpu c){
    r.words+=c.words;r.recognized+=c.recognized;r.unknown+=c.unknown;
    if(!c.scanned||c.truncated)r.complete=false;
    r.cpu.push_back(std::move(c));
}
}
bool modeledSvc(unsigned id) noexcept {
    switch(id){case 0x01:case 0x02:case 0x11:case 0x12:case 0x16:case 0x45:return true;default:return false;}
}
Cpu inspect(const nso::Bytes& file,std::uint64_t budget){
    Cpu c;
    if(file.size()>byteCap){c.detail="File exceeds audit budget";return c;}
    auto h=nso::inspect(file,file.size());
    if(!h){c.detail="NSO header invalid";return c;}
    const auto& t=h.header.segments[0];c.textBytes=t.memorySize;
    if(h.header.imageSize>byteCap){c.detail="Image exceeds audit budget";return c;}
    if(t.memoryOffset%4||t.memorySize%4||!t.memorySize){c.detail="Unaligned or empty TEXT";return c;}
    auto count=std::min({std::uint64_t(t.memorySize/4),budget,maxWordsPerModule});
    c.truncated=count<t.memorySize/4;
    if(!count){c.detail="Word budget exhausted";return c;}
    auto image=nso::loadAnalysisImage(file);
    if(!image){c.detail="Image decoding failed";return c;}
    c.scanned=true;c.words=count;
    for(std::uint64_t i=0;i<count;++i){
        auto pos=std::uint64_t(t.memoryOffset)+i*4;
        std::uint32_t w=0;for(unsigned j=0;j<4;++j)w|=std::uint32_t(image.bytes[pos+j])<<(8*j);
        auto d=a64::decode(w);
        if(d.op==a64::Op::unsupported){++c.unknown;++c.unknownGroups[(w>>25)&15];}
        else {++c.recognized;++c.families[family(d.op)];if(d.op==a64::Op::svc)++c.svcCandidates[static_cast<unsigned>(d.immediate)];}
    }
    c.detail="Linear TEXT word scan; may include data and padding, not execution coverage";
    return c;
}
Report scan(const std::filesystem::path& directory){
    Report r;r.boot=boot::scan(directory);
    r.complete=r.boot.rootValid&&r.boot.complete&&!r.boot.modules.empty();
    for(const auto& m:r.boot.modules){
        Cpu c;c.name=m.name;
        nso::Bytes bytes;
        if(!readFile(directory/std::filesystem::u8path(m.name),bytes))c.detail="Module unavailable or exceeds file budget";
        else{c=inspect(bytes,maxTotalWords-r.words);c.name=m.name;}
        add(r,std::move(c));
    }
    return r;
}
Report fixture(){
    Report r;r.synthetic=true;r.complete=true;
    auto modules=boot::startupFixture();r.boot=boot::linkModules(modules);
    for(const auto& m:modules){auto c=inspect(m.file);c.name=m.name;add(r,std::move(c));}
    auto c=inspect(integration::fixture());c.name="cpu_svc_fixture";add(r,std::move(c));
    return r;
}
std::string json(const Report& r){
    std::ostringstream s;s<<std::boolalpha<<"{\n\"schema\":1,\n\"source\":"<<quote(r.synthetic?"synthetic_fixture":"local_files")
      <<",\n\"scan_complete\":"<<r.complete<<",\n\"game_identity_verified\":false,\n\"game_booted\":false,"
      <<"\n\"words_scanned\":"<<r.words<<",\n\"recognized_words\":"<<r.recognized<<",\n\"unknown_words\":"<<r.unknown
      <<",\n\"note\":\"Counts are decoder recognition only; TEXT can contain data. SVC IDs are static candidates, not observed calls. Horizon model ABI is not verified.\",\n\"cpu_modules\":[";
    bool first=true;
    std::map<unsigned,std::uint64_t> groups,svc;
    for(auto& c:r.cpu){
        if(!first)s<<',';first=false;
        s<<"\n{\"name\":"<<quote(c.name)<<",\"detail\":"<<quote(c.detail)<<",\"scanned\":"<<c.scanned<<",\"truncated\":"<<c.truncated
         <<",\"text_bytes\":"<<c.textBytes<<",\"words\":"<<c.words<<",\"recognized\":"<<c.recognized<<",\"unknown\":"<<c.unknown<<",\"families\":{";
        bool sep=false;for(auto& f:c.families){if(sep)s<<',';sep=true;s<<quote(f.first)<<':'<<f.second;}
        s<<"},\"unknown_major_groups\":{";sep=false;for(auto& g:c.unknownGroups){if(sep)s<<',';sep=true;s<<quote(std::to_string(g.first))<<':'<<g.second;groups[g.first]+=g.second;}
        s<<"},\"svc_candidates\":{";sep=false;for(auto& g:c.svcCandidates){if(sep)s<<',';sep=true;s<<quote(std::to_string(g.first))<<':'<<g.second;svc[g.first]+=g.second;}s<<"}}";
    }
    s<<"\n],\n\"unknown_group_priority\":[";
    std::vector<std::pair<unsigned,std::uint64_t>> sorted(groups.begin(),groups.end());
    std::sort(sorted.begin(),sorted.end(),[](auto& a,auto& b){return a.second!=b.second?a.second>b.second:a.first<b.first;});
    first=true;for(auto& g:sorted){if(!first)s<<',';first=false;s<<"{\"major_group\":"<<g.first<<",\"words\":"<<g.second<<"}";}
    s<<"],\n\"svc_candidates\":[";first=true;for(auto& g:svc){if(!first)s<<',';first=false;s<<"{\"id\":"<<g.first<<",\"words\":"<<g.second<<",\"prototype_handler_exists\":"<<modeledSvc(g.first)<<"}";}
    s<<"],\n\"module_metadata\":"<<boot::json(r.boot)<<"\n}\n";return s.str();
}
}
