#pragma once
#include <string>
#include <string_view>
#include <vector>
namespace XWe::Shader {
enum class Backend { D3D12, Vulkan, Metal, WebGPU };
enum class Stage { Vertex, Pixel, Compute };
struct Diagnostic { unsigned line=0,column=0; std::string message; };
struct CompileResult { bool success=false; std::string output; std::vector<Diagnostic> diagnostics; };
// XSL subset v1: stage declarations, typed parameters, semantic annotations and
// backend-neutral intrinsic names. Unsupported constructs fail closed.
CompileResult transpile(std::string_view source, Backend backend, Stage stage,
                        std::string_view entry="main");
const char* targetName(Backend backend) noexcept;
}
