#include "port/nso.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
namespace port::nso {
namespace {
constexpr std::uint64_t maxImage = 512ull * 1024 * 1024;
std::uint32_t u32(const Bytes& b, std::size_t p) {
    return std::uint32_t(b[p]) | (std::uint32_t(b[p+1])<<8) |
        (std::uint32_t(b[p+2])<<16) | (std::uint32_t(b[p+3])<<24);
}
bool overlaps(std::uint64_t a, std::uint64_t n, std::uint64_t b, std::uint64_t m) {
    return n && m && a < b+m && b < a+n;
}
// Raw LZ4 block decoder with explicit input/output bounds.
bool decode(const std::uint8_t* src, std::size_t n, std::uint8_t* dst, std::size_t cap) {
    std::size_t i=0,o=0;
    auto length = [&](std::size_t base, std::size_t& out) {
        out=base;
        if(base!=15) return true;
        for(;;) {
            if(i>=n) return false;
            auto extra=src[i++];
            if(out>cap || extra>cap-out) return false;
            out+=extra;
            if(extra!=255) return true;
        }
    };
    while(i<n) {
        auto token=src[i++];
        std::size_t literals=0;
        if(!length(token>>4,literals) || literals>n-i || literals>cap-o) return false;
        std::copy_n(src+i,literals,dst+o);
        i+=literals; o+=literals;
        if(i==n) return o==cap;
        if(n-i<2) return false;
        auto offset=std::size_t(src[i]) | (std::size_t(src[i+1])<<8);
        i+=2;
        if(!offset || offset>o) return false;
        std::size_t match=0;
        if(!length(token&15,match) || cap-o<4 || match>cap-o-4) return false;
        match+=4;
        for(std::size_t k=0;k<match;++k) { dst[o]=dst[o-offset]; ++o; }
    }
    return o==cap;
}
}
Result inspect(const Bytes& b, std::uint64_t fileSize) {
    Result r;
    auto fail=[&](const char* s){ r.error=s; return r; };
    if(b.size()<headerSize || fileSize<headerSize) return fail("Truncated NSO header");
    if(b[0]!='N'||b[1]!='S'||b[2]!='O'||b[3]!='0') return fail("Invalid NSO0 magic");
    auto& h=r.header;
    h.version=u32(b,4); h.flags=u32(b,12); h.bssSize=u32(b,0x3c);
    if(h.version!=0) return fail("Unsupported NSO version");
    if(h.flags & ~0x3fu) return fail("Unsupported NSO flags");
    std::copy_n(b.begin()+0x40,32,h.moduleId.begin());
    for(std::size_t i=0;i<3;++i) {
        auto& s=h.segments[i]; auto p=0x10+i*0x10;
        s.fileOffset=u32(b,p); s.memoryOffset=u32(b,p+4); s.memorySize=u32(b,p+8);
        s.compressed=(h.flags&(1u<<i))!=0;
        s.hashRequested=(h.flags&(1u<<(i+3)))!=0;
        s.storedSize=u32(b,0x60+i*4);
        std::copy_n(b.begin()+0xa0+i*32,32,s.expectedHash.begin());
        if(!s.compressed && s.storedSize!=s.memorySize) return fail("Uncompressed size mismatch");
        if(s.compressed && (!s.storedSize || !s.memorySize)) return fail("Empty compressed segment");
        auto end=std::uint64_t(s.fileOffset)+s.storedSize;
        if(s.storedSize && (s.fileOffset<headerSize || end>fileSize)) return fail("Segment outside file");
        auto memoryLength=std::uint64_t(s.memorySize)+(i==2?h.bssSize:0);
        auto memoryEnd=std::uint64_t(s.memoryOffset)+memoryLength;
        if(memoryEnd>maxImage) return fail("Image exceeds analysis limit");
        h.imageSize=std::max(h.imageSize,memoryEnd);
        for(std::size_t j=0;j<i;++j) {
            const auto& t=h.segments[j];
            if(overlaps(s.fileOffset,s.storedSize,t.fileOffset,t.storedSize)) return fail("Overlapping file segments");
            if(overlaps(s.memoryOffset,memoryLength,t.memoryOffset,t.memorySize)) return fail("Overlapping memory segments");
        }
    }
    if(!h.segments[0].memorySize) return fail("Missing text segment");
    return r;
}
Result inspectFile(const std::filesystem::path& path) {
    std::error_code ec;
    auto s=std::filesystem::symlink_status(path,ec);
    if(ec || !std::filesystem::is_regular_file(s)) return {{}, "Not a regular module file"};
    auto size=std::filesystem::file_size(path,ec);
    if(ec) return {{}, "Could not read file size"};
    Bytes header(headerSize);
    std::ifstream in(path,std::ios::binary);
    if(!in.read(reinterpret_cast<char*>(header.data()),header.size())) return {{}, "Could not read NSO header"};
    return inspect(header,size);
}
Image loadAnalysisImage(const Bytes& file) {
    auto r=inspect(file,file.size());
    Image image; image.header=r.header;
    if(!r) { image.error=r.error; return image; }
    image.bytes.resize(static_cast<std::size_t>(r.header.imageSize),0);
    for(const auto& s:r.header.segments) {
        if(!s.memorySize) continue;
        auto src=file.data()+s.fileOffset;
        auto dst=image.bytes.data()+s.memoryOffset;
        if(s.compressed) {
            if(!decode(src,s.storedSize,dst,s.memorySize)) {
                image.bytes.clear(); image.error="Invalid LZ4 segment"; return image;
            }
        } else std::copy_n(src,s.memorySize,dst);
    }
    return image;
}
std::string report(const Result& r) {
    if(!r) return "NSO validation failed: "+r.error+"\n";
    std::ostringstream out;
    out<<"NSO0 header valid (structural checks only)\nVersion: "<<r.header.version
       <<"\nFlags: 0x"<<std::hex<<r.header.flags<<std::dec<<"\nModule ID: ";
    for(auto byte:r.header.moduleId) out<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(byte);
    out<<std::dec<<"\n";
    const char* names[]={"TEXT","RODATA","DATA"};
    for(std::size_t i=0;i<3;++i) {
        const auto& s=r.header.segments[i];
        out<<names[i]<<": file="<<s.fileOffset<<" stored="<<s.storedSize<<" memory="<<s.memoryOffset
           <<" size="<<s.memorySize<<" compressed="<<s.compressed<<" hash_requested="<<s.hashRequested<<"\n";
    }
    out<<"BSS: "<<r.header.bssSize<<"\nImage bytes: "<<r.header.imageSize
       <<"\nHashes not verified; no relocations or execution.\n";
    return out.str();
}
}
