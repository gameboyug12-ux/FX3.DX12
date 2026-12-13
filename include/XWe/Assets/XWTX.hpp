#pragma once
#include "XWe/Assets/PngImageLoader.hpp"
#include <string>
namespace XWe::Assets {
class XWE_ASSETS_API XWTX final {
public:
 static bool Load(const std::string& path, ImageRGBA& out, std::string* error=nullptr);
 static bool Save(const std::string& path, const ImageRGBA& image, std::string* error=nullptr);
};
}