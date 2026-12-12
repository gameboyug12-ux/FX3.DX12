#include "XslFrontend.hpp"
#include "XWe/ShaderTranspiler.hpp"
#include <algorithm>
#include <cstddef>
#include <cctype>
#include <utility>
namespace XWe::Shader::DX12::Frontend {
static void error(ParseResult& r,unsigned l,unsigned c,std::string m){r.diagnostics.push_back({l,c,std::move(m)});}
ParseResult parseXsl(std::string_view src,Stage expected,std::string_view entry){
 ParseResult r; r.normalized=std::string(src);
 auto stripDirective=[&](std::string_view key,std::string_view wanted)->bool{
  const std::string needle="@"+std::string(key)+"(";
  // Directives are syntax, not text: ignore occurrences inside comments and
  // quoted literals so examples/documentation cannot affect compilation.
  size_t i=0;
  while(i<r.normalized.size()){
   if(i+1<r.normalized.size()&&r.normalized[i]=='/'&&r.normalized[i+1]=='/'){
  if(c=='/'&&i+1<r.normalized.size()&&r.normalized[i+1]=='/'){while(i<r.normalized.size()&&r.normalized[i]!='\n'){advance(r.normalized[i++]);}continue;}
   }
   if(i+1<r.normalized.size()&&r.normalized[i]=='/'&&r.normalized[i+1]=='*'){
    auto close=r.normalized.find("*/",i+2);
    if(close==std::string::npos){error(r,1,1,"unterminated block comment");return false;}
    i=close+2;continue;
   }
   if(r.normalized[i]=='"'||r.normalized[i]=='\''){
    char quote=r.normalized[i++];while(i<r.normalized.size()){
     if(r.normalized[i]=='\\'){i=std::min(i+2,r.normalized.size());continue;}
     if(r.normalized[i++]==quote)break;
    }continue;
   }
   if(r.normalized.compare(i,needle.size(),needle)==0){
    auto end=r.normalized.find(')',i+needle.size());
    if(end==std::string::npos){error(r,1,1,"unterminated "+needle+" directive");return false;}
    auto value=r.normalized.substr(i+needle.size(),end-(i+needle.size()));
    if(value!=wanted){error(r,1,1,"directive "+needle+" value '"+value+"' does not match requested stage/entry");return false;}
    std::fill(r.normalized.begin()+static_cast<std::ptrdiff_t>(i),r.normalized.begin()+static_cast<std::ptrdiff_t>(end+1),' ');
    i=end+1;continue;
   }
   ++i;
  }
  return true;
 };
 const char* stageName=expected==Stage::Vertex?"vertex":expected==Stage::Pixel?"pixel":"compute";
 if(!stripDirective("stage",stageName)||!stripDirective("entry",entry))return r;
 std::vector<char> delimiters; std::vector<Token> toks;
 unsigned line=1,col=1; size_t i=0;
 auto advance=[&](char c){if(c=='\n'){++line;col=1;}else ++col;};
 while(i<r.normalized.size()){
  char c=r.normalized[i];
  if(std::isspace((unsigned char)c)){advance(c);++i;continue;}
  unsigned sl=line,sc=col;
  if(c=='/'&&i+1<r.normalized.size()&&r.normalized[i+1]=='/'){while(i<r.normalized.size()&&r.normalized[i]!='\n'){advance(r.normalized[i++]);}continue;}
  if(c=='/'&&i+1<r.normalized.size()&&r.normalized[i+1]=='*'){advance(c);advance(r.normalized[i+1]);i+=2;bool closed=false;while(i<r.normalized.size()){if(r.normalized[i]=='*'&&i+1<r.normalized.size()&&r.normalized[i+1]=='/'){advance('*');advance('/');i+=2;closed=true;break;}advance(r.normalized[i++]);}if(!closed){error(r,sl,sc,"unterminated block comment");return r;}continue;}
  Token t; t.line=sl;t.column=sc;
  if(std::isalpha((unsigned char)c)||c=='_'){t.kind=TokenKind::Identifier;while(i<r.normalized.size()&&(std::isalnum((unsigned char)r.normalized[i])||r.normalized[i]=='_')){t.text+=r.normalized[i];advance(r.normalized[i++]);}}
  else if(std::isdigit((unsigned char)c)){t.kind=TokenKind::Number;while(i<r.normalized.size()&&(std::isalnum((unsigned char)r.normalized[i])||r.normalized[i]=='.'||r.normalized[i]=='_')){t.text+=r.normalized[i];advance(r.normalized[i++]);}}
  else if(c=='"'||c=='\''){t.kind=TokenKind::String;char q=c;t.text+=c;advance(c);++i;bool closed=false;while(i<r.normalized.size()){char x=r.normalized[i];t.text+=x;advance(x);++i;if(x=='\\'&&i<r.normalized.size()){t.text+=r.normalized[i];advance(r.normalized[i++]);continue;}if(x==q){closed=true;break;}if(x=='\n')break;}if(!closed){error(r,sl,sc,"unterminated string literal");return r;}}
  else {t.kind=TokenKind::Punctuation;t.text=c;advance(c);++i; if(i<r.normalized.size()){std::string pair=t.text+r.normalized[i];if(pair=="=="||pair=="!="||pair=="<="||pair==">="||pair=="&&"||pair=="||"||pair=="++"||pair=="--"||pair=="+="||pair=="-="||pair=="*="||pair=="/="||pair=="%="||pair=="<<"||pair==">>"||pair=="->"||pair=="::"){t.text=pair;advance(r.normalized[i++]);}} if(t.text=="#") {error(r,sl,sc,"preprocessor directives are not part of portable XSL input");return r;} if(c=='('||c=='{'||c=='[')delimiters.push_back(c);else if(c==')'||c=='}'||c==']'){if(delimiters.empty()){error(r,sl,sc,"unmatched closing delimiter");return r;}char open=delimiters.back();delimiters.pop_back();if((open=='('&&c!=')')||(open=='{'&&c!='}')||(open=='['&&c!=']')){error(r,sl,sc,"mismatched delimiter");return r;}}}
  toks.push_back(std::move(t));
 }
 if(!delimiters.empty()){error(r,line,col,"unclosed delimiter");return r;}
 bool found=false;for(const auto&t:toks)if(t.kind==TokenKind::Identifier&&t.text==entry)found=true;
 if(!found){error(r,1,1,"entry point identifier not found: "+std::string(entry));return r;}
 r.tokens=std::move(toks);r.success=true;return r;
}
}
