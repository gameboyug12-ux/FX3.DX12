#pragma once
#include <string>
#include <string_view>
#include <vector>
#include "XWe/ShaderTranspiler.hpp"
namespace XWe::Shader::DX12::Frontend {
enum class TokenKind { Identifier, Number, String, Punctuation };
struct Token { TokenKind kind; std::string text; unsigned line=1, column=1; };
struct ParseResult { bool success=false; std::string normalized; std::vector<Token> tokens; std::vector<Diagnostic> diagnostics; };
ParseResult parseXsl(std::string_view source, Stage expectedStage, std::string_view entry);
}
