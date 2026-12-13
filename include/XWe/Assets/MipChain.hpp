#pragma once
#include "XWe/Assets/PngImageLoader.hpp"
#include <vector>
namespace XWe::Assets {
// Deterministic box-filter mip chain for RGBA8. Level 0 is copied unchanged.
class XWE_ASSETS_API MipChain final {
public:
 static bool Generate(const ImageRGBA& base, std::vector<ImageRGBA>& levels, std::string* error=nullptr);
};
}
