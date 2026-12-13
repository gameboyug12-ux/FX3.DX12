#include "XWe/Scripting/LuaMissionRuntime.hpp"
#include "XWe/Scripting/Compiler.hpp"
#include "XWe/Scripting/VirtualMachine.hpp"
#include <cctype>
#include <sstream>
#include <string>
namespace XWe::Scripting { namespace {
std::string trim(std::string s){auto a=s.find_first_not_of(" \t\r");if(a==s.npos)return {};return s.substr(a,s.find_last_not_of(" \t\r")-a+1);}
std::string comment(const std::string&s){bool q=false,e=false;for(size_t i=0;i+1<s.size();++i){if(e){e=false;continue;}if(q&&s[i]=='\\'){e=true;continue;}if(s[i]=='"')q=!q;if(!q&&s[i]=='-'&&s[i+1]=='-')return s.substr(0,i);}return s;}
bool id(const std::string&s){if(s.empty()||!(std::isalpha((unsigned char)s[0])||s[0]=='_'))return false;for(char c:s)if(!(std::isalnum((unsigned char)c)||c=='_'))return false;return true;}
}
LuaMissionRuntime::LuaMissionRuntime(NativeRegistry&r):registry(r){}
ScriptResult LuaMissionRuntime::Execute(std::string_view src)const{
 ScriptResult fail;if(src.size()>16*1024*1024){fail.message="Mission Lua source exceeds 16 MiB.";return fail;}
 std::ostringstream translated;std::istringstream in{std::string(src)};std::string line;size_t n=0;
 while(std::getline(in,line)){++n;line=trim(comment(line));if(line.empty()||line=="do"||line=="end")continue;
 if(line.starts_with("if ")||line.starts_with("while ")||line.starts_with("for ")||line=="else"||line.starts_with("elseif ")||line=="repeat"||line.starts_with("until ")){fail.line=n;fail.message="Control-flow is not supported in this Lua-inspired subset yet.";return fail;}
 if(line.starts_with("local "))line=trim(line.substr(6));
 if(line=="return"||line=="return nil")continue;
 auto eq=line.find('=');if(eq!=std::string::npos&&(eq+1==line.size()||line[eq+1]!='=')){auto name=trim(line.substr(0,eq)),rhs=trim(line.substr(eq+1));if(!id(name)||rhs.empty()){fail.line=n;fail.message="Invalid assignment.";return fail;}translated<<"let "<<name<<" = "<<rhs<<"\n";continue;}
 auto op=line.find('('),cl=line.rfind(')');if(op==line.npos||cl==line.npos||cl<op||!trim(line.substr(cl+1)).empty()){fail.line=n;fail.message="Expected one native call or assignment per line.";return fail;}translated<<"native "<<trim(line.substr(0,op))<<line.substr(op)<<"\n";
 }
 auto c=XwsCompiler{}.Compile(translated.str());if(!c.success){fail.line=c.line;fail.message="Lua-to-XWS: "+c.message;return fail;}return XwsVirtualMachine(registry).Execute(c.module);
}}
