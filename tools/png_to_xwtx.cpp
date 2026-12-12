#include "XWe/Assets/PngImageLoader.hpp"
#include "XWe/Assets/XWTX.hpp"
#include <iostream>
int main(int argc,char**argv){if(argc!=3){std::cerr<<"Usage: png_to_xwtx <input.png> <output.xwtx>\n";return 2;}XWe::Assets::ImageRGBA im;std::string err;if(!XWe::Assets::PngImageLoader::Load(argv[1],im,&err)){std::cerr<<"PNG decode: "<<err<<"\n";return 1;}if(!XWe::Assets::XWTX::Save(argv[2],im,&err)){std::cerr<<"XWTX encode: "<<err<<"\n";return 1;}std::cout<<im.width<<"x"<<im.height<<" RGBA8 written ("<<im.pixels.size()<<" bytes payload)\n";return 0;}