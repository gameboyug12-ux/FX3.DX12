#include "XWe/Assets/MipChain.hpp"
#include <algorithm>
#include <utility>
namespace XWe::Assets {
bool MipChain::Generate(const ImageRGBA& base,std::vector<ImageRGBA>& levels,std::string* error){
 levels.clear();
 if(!base.Valid()||base.width>16384||base.height>16384){if(error)*error="MipChain: invalid RGBA8 source";return false;}
 levels.push_back(base);
 while(levels.back().width>1||levels.back().height>1){
  const auto& src=levels.back(); ImageRGBA dst; dst.width=std::max(1u,src.width/2);dst.height=std::max(1u,src.height/2);
  dst.pixels.resize(static_cast<size_t>(dst.width)*dst.height*4);
  for(uint32_t y=0;y<dst.height;++y)for(uint32_t x=0;x<dst.width;++x){
   const uint32_t x0=x*src.width/dst.width,x1=std::max(x0+1,(x+1)*src.width/dst.width);
   const uint32_t y0=y*src.height/dst.height,y1=std::max(y0+1,(y+1)*src.height/dst.height);
   for(unsigned c=0;c<4;++c){uint64_t sum=0,count=0;for(uint32_t sy=y0;sy<std::min(y1,src.height);++sy)for(uint32_t sx=x0;sx<std::min(x1,src.width);++sx){sum+=src.pixels[(static_cast<size_t>(sy)*src.width+sx)*4+c];++count;}dst.pixels[(static_cast<size_t>(y)*dst.width+x)*4+c]=static_cast<uint8_t>((sum+count/2)/count);}
  }
  levels.push_back(std::move(dst));
 }
 return true;
}
}
