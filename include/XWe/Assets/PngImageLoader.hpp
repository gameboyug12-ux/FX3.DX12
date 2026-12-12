#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "XWe/Assets/Mesh.hpp"
namespace XWe::Assets {
struct ImageRGBA final { std::uint32_t width=0,height=0; std::vector<std::uint8_t> pixels; [[nodiscard]] bool Valid()const noexcept{return width&&height&&pixels.size()==static_cast<std::size_t>(width)*height*4;} };
class XWE_ASSETS_API PngImageLoader final { public: static bool Load(const std::string&path,ImageRGBA&out,std::string*error=nullptr); };
}
