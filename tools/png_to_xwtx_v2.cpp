#include "XWe/Assets/PngImageLoader.hpp"
#include <DirectXTex.h>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>
#include <limits>
namespace {
void u16(std::ostream& o,uint16_t v){o.put(char(v));o.put(char(v>>8));}
void u32(std::ostream& o,uint32_t v){for(int i=0;i<4;++i)o.put(char(v>>(8*i)));}
void u64(std::ostream& o,uint64_t v){for(int i=0;i<8;++i)o.put(char(v>>(8*i)));}
struct Entry{uint32_t w,h;uint64_t row,slice,offset;};
}
int main(int argc,char**argv){
 if(argc!=3){std::cerr<<"Usage: png_to_xwtx_v2 <input.png> <output.xwtx>\n";return 2;}
 XWe::Assets::ImageRGBA rgba;std::string error;
 if(!XWe::Assets::PngImageLoader::Load(argv[1],rgba,&error)){std::cerr<<"PNG decode: "<<error<<"\n";return 1;}
 if(!rgba.Valid()||rgba.width>16384||rgba.height>16384){std::cerr<<"Invalid RGBA8 source dimensions\n";return 1;}
 DirectX::Image src{};src.width=rgba.width;src.height=rgba.height;src.format=DXGI_FORMAT_R8G8B8A8_UNORM;
 src.rowPitch=uint64_t(rgba.width)*4;src.slicePitch=src.rowPitch*rgba.height;src.pixels=rgba.pixels.data();
 DirectX::TexMetadata meta{};meta.width=src.width;meta.height=src.height;meta.depth=1;meta.arraySize=1;meta.mipLevels=1;meta.miscFlags=0;meta.miscFlags2=0;meta.dimension=DirectX::TEX_DIMENSION_TEXTURE2D;meta.format=src.format;
 DirectX::ScratchImage mips,bc7;
 HRESULT hr=DirectX::GenerateMipMaps(src,DirectX::TEX_FILTER_DEFAULT,0,mips);
 if(FAILED(hr)){std::cerr<<"GenerateMipMaps failed: 0x"<<std::hex<<hr<<"\n";return 1;}
 hr=DirectX::Compress(mips.GetImages(),mips.GetImageCount(),mips.GetMetadata(),DXGI_FORMAT_BC7_UNORM,DirectX::TEX_COMPRESS_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT,bc7);
 if(FAILED(hr)){std::cerr<<"BC7 compression failed: 0x"<<std::hex<<hr<<"\n";return 1;}
 const auto& md=bc7.GetMetadata();if(md.mipLevels==0||md.mipLevels>32){std::cerr<<"Unexpected mip count\n";return 1;}
 std::vector<Entry> entries;entries.reserve(md.mipLevels);uint64_t payload=0;
 for(size_t mip=0;mip<md.mipLevels;++mip){const DirectX::Image* im=bc7.GetImage(mip,0,0);if(!im){std::cerr<<"Missing compressed mip\n";return 1;}entries.push_back({uint32_t(im->width),uint32_t(im->height),im->rowPitch,im->slicePitch,payload});if(im->slicePitch>std::numeric_limits<uint64_t>::max()-payload){std::cerr<<"Payload overflow\n";return 1;}payload+=im->slicePitch;}
 std::ofstream out(argv[2],std::ios::binary|std::ios::trunc);if(!out){std::cerr<<"Cannot create output\n";return 1;}
 // XWTX v2 fixed header (40 bytes), then 32-byte mip directory entries, then BC7 blocks.
 out.write("XWTX0002",8);u16(out,2);u16(out,2);u32(out,1);u32(out,uint32_t(md.width));u32(out,uint32_t(md.height));u32(out,uint32_t(md.mipLevels));u32(out,0);u64(out,payload);u32(out,0);
 for(const auto&e:entries){u32(out,e.w);u32(out,e.h);u64(out,e.row);u64(out,e.slice);u64(out,e.offset);}
 for(size_t mip=0;mip<md.mipLevels;++mip){const DirectX::Image* im=bc7.GetImage(mip,0,0);out.write(reinterpret_cast<const char*>(im->pixels),static_cast<std::streamsize>(im->slicePitch));}
 if(!out){std::cerr<<"Output write failed\n";return 1;}
 std::cout<<md.width<<"x"<<md.height<<" BC7_UNORM, "<<md.mipLevels<<" mips, "<<payload<<" compressed bytes\n";return 0;
}