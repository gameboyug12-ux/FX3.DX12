#include "XWe/Assets/XWTX.hpp"
#include <array>
#include <fstream>
#include <limits>
#include <filesystem>
#include <random>
#include <system_error>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#else
#include <cstdio>
#endif

namespace XWe::Assets { namespace {
constexpr std::array<unsigned char,8> Magic={'X','W','T','X','0','0','0','1'};
constexpr std::uint16_t Version=1, FormatRGBA8=1;
constexpr std::uint64_t MaxPayload=512ull*1024ull*1024ull;
void P16(std::ostream&s,std::uint16_t v){unsigned char b[2]={(unsigned char)v,(unsigned char)(v>>8)};s.write((char*)b,2);}
void P32(std::ostream&s,std::uint32_t v){unsigned char b[4]={(unsigned char)v,(unsigned char)(v>>8),(unsigned char)(v>>16),(unsigned char)(v>>24)};s.write((char*)b,4);}
void P64(std::ostream&s,std::uint64_t v){for(int i=0;i<8;i++){unsigned char b=(unsigned char)(v>>(8*i));s.write((char*)&b,1);}}
bool G16(std::istream&s,std::uint16_t&v){unsigned char b[2];if(!s.read((char*)b,2))return false;v=b[0]|(std::uint16_t(b[1])<<8);return true;}
bool G32(std::istream&s,std::uint32_t&v){unsigned char b[4];if(!s.read((char*)b,4))return false;v=std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);return true;}
bool G64(std::istream&s,std::uint64_t&v){v=0;for(int i=0;i<8;i++){unsigned char b;if(!s.read((char*)&b,1))return false;v|=std::uint64_t(b)<<(8*i);}return true;}
void E(std::string*e,const char*m){if(e)*e=m;}
std::filesystem::path MakeTemporaryPath(const std::filesystem::path& target){
    std::random_device rd;
    for(unsigned attempt=0;attempt<32;++attempt){
        auto candidate=target;
        candidate += ".tmp." + std::to_string((static_cast<unsigned long long>(rd())<<32)^rd());
        std::error_code ec;
        if(!std::filesystem::exists(candidate,ec)&&!ec)return candidate;
    }
    return {};
}
bool ReplaceAtomically(const std::filesystem::path& temporary,const std::filesystem::path& target,std::string*e){
#ifdef _WIN32
    if(!MoveFileExW(temporary.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        E(e,"XWTX: atomic replacement failed (MoveFileExW)");
        return false;
    }
#else
    if(std::rename(temporary.c_str(),target.c_str())!=0){
        E(e,"XWTX: atomic replacement failed (rename)");
        return false;
    }
#endif
    return true;
}
}
bool XWTX::Load(const std::string&p,ImageRGBA&o,std::string*e){o={};std::ifstream f(p,std::ios::binary);if(!f){E(e,"XWTX: cannot open file");return false;}
std::array<unsigned char,8>m{};std::uint16_t v=0,fmt=0;std::uint32_t flags=0,w=0,h=0;std::uint64_t n=0;
if(!f.read((char*)m.data(),8)||!G16(f,v)||!G16(f,fmt)||!G32(f,flags)||!G32(f,w)||!G32(f,h)||!G64(f,n)){E(e,"XWTX: truncated 32-byte header");return false;}
if(m!=Magic||v!=Version||fmt!=FormatRGBA8||flags){E(e,"XWTX: bad magic/version/format or reserved flags");return false;}
if(!w||!h||w>16384||h>16384){E(e,"XWTX: dimensions must be 1..16384");return false;}
std::uint64_t expected=std::uint64_t(w)*h*4;if(expected>MaxPayload||n!=expected||n>std::numeric_limits<std::size_t>::max()){E(e,"XWTX: invalid payload length (512 MiB maximum)");return false;}
std::error_code sizeError;const auto actualSize=std::filesystem::file_size(p,sizeError);if(sizeError||actualSize!=32+n){E(e,"XWTX: file length mismatch, unreadable file, or trailing bytes");return false;}
o.width=w;o.height=h;o.pixels.resize((std::size_t)n);if(!f.read((char*)o.pixels.data(),(std::streamsize)n)){o={};E(e,"XWTX: truncated payload");return false;}return true;}
bool XWTX::Save(const std::string&p,const ImageRGBA&i,std::string*e){
    if(!i.Valid()||i.width>16384||i.height>16384){E(e,"XWTX: invalid image");return false;}
    const std::uint64_t n=std::uint64_t(i.width)*i.height*4;
    if(n>MaxPayload){E(e,"XWTX: payload exceeds 512 MiB");return false;}
    const std::filesystem::path target(p);
    const auto temporary=MakeTemporaryPath(target);
    if(temporary.empty()){E(e,"XWTX: unable to allocate a temporary output path");return false;}
    {
        std::ofstream f(temporary,std::ios::binary|std::ios::trunc);
        if(!f){E(e,"XWTX: cannot create temporary output");return false;}
        f.write((char*)Magic.data(),8);P16(f,Version);P16(f,FormatRGBA8);P32(f,0);P32(f,i.width);P32(f,i.height);P64(f,n);
        f.write((char*)i.pixels.data(),(std::streamsize)n);
        f.flush();
        if(!f){f.close();std::error_code ignored;std::filesystem::remove(temporary,ignored);E(e,"XWTX: temporary write/flush failed");return false;}
    }
    if(!ReplaceAtomically(temporary,target,e)){std::error_code ignored;std::filesystem::remove(temporary,ignored);return false;}
    return true;
}
}