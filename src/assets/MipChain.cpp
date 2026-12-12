#include "XWe/Assets/MipChain.hpp"
namespace XWe::Assets {
bool MipChain::Generate(const ImageRGBA& base,std::vector<ImageRGBA>& levels,std::string* error){
 levels.clear();
 if(!base.Valid()||base.width>16384||base.height>16384){if(error)*error="MipChain: invalid RGBA8 source";return false;}
 levels.push_back(base);
 while(levels.back().width>1||levels.back().height>1){
  const auto& src=levels.back(); ImageRGBA dst;
  dst.width=src.width>1?src.width/2:1; dst.height=src.height>1?src.height/2:1;
  dst.pixels.resize(static_cast<size_t>(dst.width)*dst.height*4);
  for(uint32_t y=0;y<dst.height;++y)for(uint32_t x=0;x<dst.width;++x){
   const uint32_t x0=x*2,y0=y*2,x1=src.width>1?std::min(x0+1,src.width-1):x0,y1=src.height>1?std::min(y0+1,src.height-1):y0;
   const uint32_t xs[2]={x0,x1},ys[2]={y0,y1}; const unsigned samples=(src.width>1?2u:1u)*(src.height>1?2u:1u);
   for(unsigned c=0;c<4;++c){unsigned sum=0;for(unsigned iy=0;iy<(src.height>1?2u:1u);++iy)for(unsigned ix=0;ix<(src.width>1?2u:1u);++ix)sum+=src.pixels[(static_cast<size_t>(ys[iy])*src.width+xs[ix])*4+c];dst.pixels[(static_cast<size_t>(y)*dst.width+x)*4+c]=static_cast<uint8_t>((sum+samples/2)/samples);}
  }
  levels.push_back(std::move(dst));
 }
 return true;
}
}
