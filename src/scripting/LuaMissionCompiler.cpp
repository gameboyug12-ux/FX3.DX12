#include "XWe/Scripting/LuaMissionCompiler.hpp"
#include "XWe/Scripting/Compiler.hpp"
#include <cctype>
#include <sstream>
#include <string>
#if defined(XWE_ENABLE_LUA54)
#include "XWe/Scripting/LuaMissionABI.h"
#include <lua.h>
#include <lauxlib.h>
#endif
namespace XWe::Scripting { namespace {
std::string trim(std::string s){auto a=s.find_first_not_of(" \t\r");if(a==s.npos)return {};return s.substr(a,s.find_last_not_of(" \t\r")-a+1);}
std::string strip(const std::string&s){bool q=false,e=false;for(size_t i=0;i+1<s.size();++i){if(e){e=false;continue;}if(q&&s[i]=='\\'){e=true;continue;}if(s[i]=='"')q=!q;if(!q&&s[i]=='-'&&s[i+1]=='-')return s.substr(0,i);}return s;}
bool ident(const std::string&s){if(s.empty()||!(std::isalpha((unsigned char)s[0])||s[0]=='_'))return false;for(char c:s)if(!(std::isalnum((unsigned char)c)||c=='_'))return false;return true;}
}
std::vector<std::uint8_t> LuaMissionCompiler::CompileToXwb(std::string_view src,std::string&error)const{
 error.clear();if(src.size()>16*1024*1024){error="Lua mission source exceeds 16 MiB.";return {};}
 std::ostringstream x;std::istringstream in{std::string(src)};std::string line;size_t n=0;
 while(std::getline(in,line)){++n;line=trim(strip(line));if(line.empty()||line=="do"||line=="end")continue;
 if(line.starts_with("if ")||line.starts_with("while ")||line.starts_with("for ")||line=="else"||line.starts_with("elseif ")||line=="repeat"||line.starts_with("until ")){error="Line "+std::to_string(n)+": control-flow is not yet supported by Lua subset.";return {};}
 if(line.starts_with("local "))line=trim(line.substr(6));if(line=="return"||line=="return nil")continue;
 auto eq=line.find('=');if(eq!=std::string::npos&&(eq+1==line.size()||line[eq+1]!='=')){auto name=trim(line.substr(0,eq)),rhs=trim(line.substr(eq+1));if(!ident(name)||rhs.empty()){error="Line "+std::to_string(n)+": invalid assignment.";return {};}x<<"let "<<name<<" = "<<rhs<<"\n";continue;}
 auto op=line.find('('),cl=line.rfind(')');if(op==line.npos||cl==line.npos||cl<op||!trim(line.substr(cl+1)).empty()){error="Line "+std::to_string(n)+": expected native call or assignment.";return {};}x<<"native "<<trim(line.substr(0,op))<<line.substr(op)<<"\n";
 }
 auto c=XwsCompiler{}.Compile(x.str());if(!c.success){error="Translated XWS line "+std::to_string(c.line)+": "+c.message;return {};}try{return XwbModule::Serialize(c.module);}catch(const std::exception&e){error=e.what();return {};}
}

std::vector<std::uint8_t> LuaMissionCompiler::CompileToLuaBytecode(std::string_view source,std::string& error)const {
    error.clear();
#if defined(XWE_ENABLE_LUA54)
    if(source.size()>16u*1024u*1024u){error="Lua mission source exceeds 16 MiB";return {};}
    lua_State* L=xwe_lua_mission_create();
    if(!L){error="Unable to allocate Lua 5.4 compiler state";return {};}
    const int status=luaL_loadbuffer(L,source.data(),source.size(),"@mission");
    if(status!=LUA_OK){
        const char* message=lua_tostring(L,-1);
        error=message?message:"Lua 5.4 compile error";
        xwe_lua_mission_destroy(L);
        return {};
    }
    std::vector<std::uint8_t> output;
    const auto writer=[](lua_State*,const void* data,std::size_t size,void* user)->int {
        try {
            auto* bytes=static_cast<std::vector<std::uint8_t>*>(user);
            const auto* first=static_cast<const std::uint8_t*>(data);
            bytes->insert(bytes->end(),first,first+size);
            return 0;
        } catch(...) {
            return 1;
        }
    };
    if(lua_dump(L,writer,&output,0)!=0){error="Lua bytecode serialization failed";output.clear();}
    xwe_lua_mission_destroy(L);
    return output;
#else
    (void)source;
    error="Lua 5.4 support is disabled; configure with XWE_ENABLE_LUA54=ON";
    return {};
#endif
}
}
