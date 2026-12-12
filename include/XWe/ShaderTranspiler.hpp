#pragma once
#include <string>
#include <string_view>
#include <vector>
namespace XWe::Shader {
enum class Backend { D3D12, Vulkan, OpenGL, OpenGLES, Metal, WebGPU, Xbox, SonyPS5, XSLIR };
enum class Stage { Vertex, Pixel, Compute };
enum class OutputKind { Source, Binary };
enum class InputLanguage { XSL, HLSL };
struct Options {
 Backend backend=Backend::D3D12;
 InputLanguage language=InputLanguage::XSL;
 Stage stage=Stage::Vertex;
 OutputKind output=OutputKind::Source;
 std::string entry="main";
 std::string profile;
 bool debug=false;
 bool optimize=true;
};
struct Diagnostic { unsigned line=0,column=0; std::string message; };
struct CompileResult { bool success=false; std::string output; std::vector<Diagnostic> diagnostics; };
// XSL frontend/backend API. Native binary compilation is delegated to configured
// vendor tools; transpile() emits target source for supported source backends.
CompileResult transpile(std::string_view source, Backend backend, Stage stage,
                        std::string_view entry="main");
CompileResult transpile(std::string_view source, const Options& options);
const char* targetName(Backend backend) noexcept;
}
