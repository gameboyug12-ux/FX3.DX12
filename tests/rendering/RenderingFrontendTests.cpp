#include "XWe/ShaderTranspiler.hpp"
#include "XWe/RenderingABI3.h"
#include "XWe/XSLRayTracing.hpp"
#include "dx12/XslFrontend.hpp"
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
int failures = 0;
void check(bool condition, const char* label) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << label << '\n';
    }
}
}

int main() {
    check(XWeRender3ValidateApi(nullptr, XWE_RENDER_ABI3_VERSION) ==
              XWE_RENDER3_ABI_MISMATCH,
          "null ABI table is rejected");
    XWeRender3Api invalidApi{};
    invalidApi.struct_size = sizeof(XWeRender3Api);
    invalidApi.abi_version = XWE_RENDER_ABI3_VERSION;
    invalidApi.backend = 0;
    check(XWeRender3ValidateApi(&invalidApi, XWE_RENDER_ABI3_VERSION) ==
              XWE_RENDER3_INVALID,
          "unknown backend id is rejected");
    check(XWeRender3ValidateApi(&invalidApi, XWE_RENDER_ABI3_VERSION + 1) ==
              XWE_RENDER3_ABI_MISMATCH,
          "unsupported requested ABI version is rejected");
    using XWe::Shader::Stage;
    using XWe::Shader::DX12::Frontend::parseXsl;

    const std::string valid =
        "// @stage(pixel) is documentation, not a directive\n"
        "/* @entry(Other) */\n"
        "@stage(vertex)\n@entry(VSMain)\n"
        "float4 VSMain() { return float4(0,0,0,1); }";
    auto parsed = parseXsl(valid, Stage::Vertex, "VSMain");
    check(parsed.success, "valid vertex source parses");
    check(parsed.normalized.find("@stage(vertex)") == std::string::npos,
          "active stage directive is removed");
    check(parsed.normalized.find("@stage(pixel)") != std::string::npos,
          "directive in line comment is preserved");
    check(parsed.normalized.find("@entry(Other)") != std::string::npos,
          "directive in block comment is preserved");

    const std::string stringDirective =
        "@stage(vertex) @entry(VSMain)\n"
        "const char* example = \"@stage(pixel)\";\n"
        "void VSMain() {}";
    check(parseXsl(stringDirective, Stage::Vertex, "VSMain").success,
          "directive-looking string literal is ignored");

    check(!parseXsl("@stage(pixel) @entry(VSMain) void VSMain(){}",
                    Stage::Vertex, "VSMain").success,
          "wrong stage directive is rejected");
    check(!parseXsl("@stage(vertex) @entry(VSMain) void VSMain( {",
                    Stage::Vertex, "VSMain").success,
          "unclosed delimiters are rejected");

    XWe::Shader::Options transpileOptions;
    transpileOptions.backend = XWe::Shader::Backend::D3D12;
    transpileOptions.stage = Stage::Vertex;
    transpileOptions.entry = "VSMain";
    auto hlsl = XWe::Shader::transpile(
        "@stage(vertex) @entry(VSMain) vec4 VSMain() { return vec4(0,0,0,1); }",
        transpileOptions);
    check(hlsl.success, "XSL HLSL transpilation succeeds for supported subset");
    check(hlsl.output.find("float4 VSMain") != std::string::npos,
          "XSL vector aliases lower to HLSL types");
    check(hlsl.output.find("@stage") == std::string::npos,
          "XSL directives are stripped from emitted HLSL");

    transpileOptions.language = XWe::Shader::InputLanguage::HLSL;
    const std::string nativeHlsl = "float4 PSMain() : SV_Target { return float4(1,0,0,1); }";
    auto passthrough = XWe::Shader::transpile(nativeHlsl, transpileOptions);
    check(passthrough.success && passthrough.output == nativeHlsl,
          "native HLSL mode preserves source exactly");

    using namespace XWe::XSL::RayTracing;
    PipelineDesc pipeline;
    pipeline.exports.push_back({ShaderKind::RayGeneration, "RayGen", {}});
    check(validate(pipeline).valid, "minimal raygen pipeline validates");
    pipeline.exports.push_back({ShaderKind::RayGeneration, "RayGen2", {}});
    check(!validate(pipeline).valid, "multiple raygen exports are rejected");

    AccelerationStructureDesc blas;
    GeometryDesc triangles;
    triangles.vertexCount = 3;
    blas.geometries.push_back(triangles);
    check(validate(blas).valid, "minimal triangle BLAS descriptor validates");
    triangles.vertexStride = 8;
    blas.geometries[0] = triangles;
    check(!validate(blas).valid, "invalid triangle vertex stride is rejected");

    if (failures) {
        std::cerr << failures << " rendering test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "Rendering frontend/RT validation tests passed\n";
    return EXIT_SUCCESS;
}
