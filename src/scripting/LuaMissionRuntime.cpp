#include "XWe/Scripting/LuaMissionRuntime.hpp"
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include <stdexcept>
#include <limits>
namespace XWe::Scripting { namespace {
using V=ScriptValue;
struct T{std::string s;size_t line;int k;};
class Lex{std::string_view s;size_t p=0,l=1;public:Lex(std::string_view x):s(x){}std::vector<T> run(){std::vector<T>v;while(p<s.size()){char c=s[p];if(c==' '||c=='\t'||c=='\r'){p++;continue;}if(c=='\n'){p++;l++;continue;}if(c=='-'&&p+1<s.size()&&s[p+1]=='-'){while(p<s.size()&&s[p]!='\n')p++;continue;}T t{"",l,3};if(std::isalpha((unsigned char)c)||c=='_'){t.k=0;while(p<s.size()&&(std::isalnum((unsigned char)s[p])||s[p]=='_'))t.s+=s[p++];}else if(std::isdigit((unsigned char)c)){t.k=1;while(p<s.size()&&(std::isdigit((unsigned char)s[p])||s[p]=='.'))t.s+=s[p++];}else if(c=='"'||c=='\''){t.k=2;char q=c;p++;while(p<s.size()&&s[p]!=q){if(s[p]=='\\'&&p+1<s.size()){p++;char e=s[p++];t.s+=e=='n'?'\n':e=='t'?'\t':e;}else t.s+=s[p++];}if(p==s.size())throw std::runtime_error("Unterminated string at line "+std::to_string(l));p++;}else{t.s+=c;p++;if(p<s.size()){std::string d=t.s+s[p];if(d=="=="||d=="~="||d=="<="||d==">="){t.s=d;p++;}}}v.push_back(t);if(v.size()>1000000)throw std::runtime_error("Token limit");}v.push_back({"",l,4});return v;}};
double N(const V&v){if(auto x=std::get_if<int64_t>(&v))return(double)*x;if(auto x=std::get_if<double>(&v))return*x;if(auto x=std::get_if<bool>(&v))return *x?1:0;throw std::runtime_error("Expected number");}
bool B(const V&v){if(std::holds_alternative<std::monostate>(v))return false;if(auto x=std::get_if<bool>(&v))return*x;return true;}
std::string S(const V&v){if(auto x=std::get_if<std::string>(&v))return*x;if(auto x=std::get_if<int64_t>(&v))return std::to_string(*x);if(auto x=std::get_if<double>(&v))return std::to_string(*x);if(auto x=std::get_if<bool>(&v))return*x?"true":"false";return"nil";}
class Run{std::vector<T>t;size_t p=0,steps=0;NativeRegistry&r;std::vector<std::unordered_map<std::string,V>>env{1};bool done=false;V result;
T&c(){return t[p];}bool is(const char*x){return c().s==x;}bool eat(const char*x){if(is(x)){p++;return true;}return false;}void need(const char*x){if(!eat(x))throw std::runtime_error("Line "+std::to_string(c().line)+": expected "+x);}
V get(std::string n,bool active){if(!active)return{};for(auto i=env.rbegin();i!=env.rend();++i){auto f=i->find(n);if(f!=i->end())return f->second;}if(n=="true")return true;if(n=="false")return false;if(n=="nil")return{};throw std::runtime_error("Undefined variable: "+n);}
void put(std::string n,V v,bool local){if(local){env.back()[n]=v;return;}for(auto i=env.rbegin();i!=env.rend();++i){auto f=i->find(n);if(f!=i->end()){f->second=v;return;}}env.front()[n]=v;}
int pr(){if(is("or"))return 1;if(is("and"))return 2;if(is("==")||is("~=")||is("<")||is(">")||is("<=")||is(">="))return 3;if(is("+")||is("-"))return 4;if(is("*")||is("/")||is("%"))return 5;return 0;}
V atom(bool a){if(eat("(")){V v=ex(a);need(")");return v;}if(eat("not"))return !B(atom(a));if(eat("-"))return -N(atom(a));T x=t[p++];if(x.k==1){if(x.s.find('.')!=std::string::npos)return std::stod(x.s);return(int64_t)std::stoll(x.s);}if(x.k==2)return x.s;if(x.k==0){if(eat("(")){std::vector<V>args;if(!eat(")")){do{args.push_back(ex(a));}while(eat(","));need(")");}return a?r.Invoke(x.s,args):V{};}return get(x.s,a);}throw std::runtime_error("Line "+std::to_string(x.line)+": expected expression");}
V ex(bool a,int min=1){V x=atom(a);while(pr()>=min&&pr()!=0){int q=pr();std::string op=t[p++].s;V y=ex(a,q+1);if(op=="and")x=B(x)?y:x;else if(op=="or")x=B(x)?x:y;else if(op=="==")x=x==y;else if(op=="~=")x=x!=y;else if(op=="<")x=N(x)<N(y);else if(op==">")x=N(x)>N(y);else if(op=="<=")x=N(x)<=N(y);else if(op==">=")x=N(x)>=N(y);else{double u=N(x),v=N(y),w=op=="+"?u+v:op=="-"?u-v:op=="*"?u*v:op=="/"?u/v:std::fmod(u,v);x=std::isfinite(w)&&std::floor(w)==w&&w>=-9.22e18&&w<9.22e18?V((int64_t)w):V(w);}}return x;}
void block(bool active,const std::vector<std::string>&stops){while(c().k!=4&&!done){for(auto&s:stops)if(is(s.c_str()))return;if(++steps>1000000)throw std::runtime_error("Execution budget exceeded");stmt(active);}}
void scoped(bool a,const std::vector<std::string>&s){env.emplace_back();block(a,s);env.pop_back();}
void stmt(bool a){if(eat(";"))return;if(eat("local")){if(c().k!=0)throw std::runtime_error("Expected local name");std::string n=t[p++].s;V v;if(eat("="))v=ex(a);put(n,v,true);return;}
if(eat("if")){bool taken=false;V q=ex(a);need("then");bool active=a&&B(q);scoped(active,{"elseif","else","end"});taken=active;while(eat("elseif")){V z=ex(a&&!taken);need("then");bool use=a&&!taken&&B(z);scoped(use,{"elseif","else","end"});taken|=use;}if(eat("else"))scoped(a&&!taken,{"end"});need("end");return;}
if(eat("while")){size_t cond=p;bool first=true;for(;;){p=cond;V q=ex(a&&first);need("do");size_t body=p;if(!a||!B(q)){block(false,{"end"});need("end");break;}scoped(true,{"end"});need("end");size_t after=p;if(done)break;if(++steps>100000)throw std::runtime_error("Loop iteration limit");p=cond;first=true; // body re-evaluated from source by rewinding after parsing condition
(void)body;(void)after;}return;}
if(eat("for")){if(c().k!=0)throw std::runtime_error("Expected loop variable");std::string n=t[p++].s;need("=");double start=N(ex(a));need(",");double finish=N(ex(a));double step=eat(",")?N(ex(a)):1;need("do");size_t body=p;if(step==0)throw std::runtime_error("for step cannot be zero");bool ran=false;for(double i=start;a&&(step>0?i<=finish:i>=finish)&&steps<100000; i+=step){p=body;env.emplace_back();env.back()[n]=(int64_t)i;block(true,{"end"});env.pop_back();need("end");ran=true;if(done)break;}if(!ran){p=body;block(false,{"end"});need("end");}return;}
if(eat("return")){result=eat(";")?V{}:(is("end")?V{}:ex(a));done=a;return;}
if(c().k==0&&p+1<t.size()&&t[p+1].s=="="){std::string n=t[p++].s;p++;V v=ex(a);if(a)put(n,v,false);return;}
if(c().k==0){T n=t[p++];if(eat("(")){std::vector<V>args;if(!eat(")")){do{args.push_back(ex(a));}while(eat(","));need(")");}if(a)r.Invoke(n.s,args);eat(";");return;}}
throw std::runtime_error("Line "+std::to_string(c().line)+": unsupported statement");}
public:Run(std::vector<T>x,NativeRegistry&z):t(std::move(x)),r(z){}ScriptResult go(){ScriptResult q;try{block(true,{});q.success=true;q.returnValue=result;}catch(std::exception&e){q.message=e.what();q.line=c().line;}return q;}
};}
LuaMissionRuntime::LuaMissionRuntime(NativeRegistry&x):registry(x){}
ScriptResult LuaMissionRuntime::Execute(std::string_view s)const{ScriptResult r;if(s.size()>16*1024*1024){r.message="Source exceeds 16 MiB";return r;}try{return Run(Lex(s).run(),registry).go();}catch(std::exception&e){r.message=e.what();return r;}}
}