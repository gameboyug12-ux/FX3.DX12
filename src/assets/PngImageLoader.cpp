#include "XWe/Assets/PngImageLoader.hpp"
#ifdef XWE_HAS_LIBPNG
#include <png.h>
#endif
namespace XWe::Assets {
bool PngImageLoader::Load(const std::string&path,ImageRGBA&out,std::string*error){out={};
#ifdef XWE_HAS_LIBPNG
 png_image image{};image.version=PNG_IMAGE_VERSION;if(!png_image_begin_read_from_file(&image,path.c_str())){if(error)*error=image.message;return false;}
 image.format=PNG_FORMAT_RGBA;out.width=image.width;out.height=image.height;out.pixels.resize(PNG_IMAGE_SIZE(image));
 if(!png_image_finish_read(&image,nullptr,out.pixels.data(),0,nullptr)){if(error)*error=image.message;png_image_free(&image);out={};return false;}
 png_image_free(&image);return out.Valid();
#else
 (void)path;if(error)*error="PNG unavailable: install libpng development files and reconfigure";return false;
#endif
}
}
