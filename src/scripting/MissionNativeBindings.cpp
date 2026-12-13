#include "XWe/Scripting/MissionNativeBindings.hpp"
#include <algorithm>\n#include <cmath>
#include <limits>
#include <string>

namespace XWe::Scripting {
namespace {
const std::string* str(std::span<const ScriptValue> a, size_t i) { return i<a.size()?std::get_if<std::string>(&a[i]):nullptr; }
const std::int64_t* integer(std::span<const ScriptValue> a,size_t i){return i<a.size()?std::get_if<std::int64_t>(&a[i]):nullptr;}
const double* number(std::span<const ScriptValue> a,size_t i){return i<a.size()?std::get_if<double>(&a[i]):nullptr;}
const bool* boolean(std::span<const ScriptValue> a,size_t i){return i<a.size()?std::get_if<bool>(&a[i]):nullptr;}
ScriptValue b(bool v){return ScriptValue{v};}
}
void MissionNativeBindings::Reset(){values.clear();flags.clear();objectives.clear();counters.clear();labels.clear();}
bool MissionNativeBindings::RegisterAll(NativeRegistry& r){
 bool ok=true; auto add=[&](const char*n,NativeFunction f){ok=r.Register(n,std::move(f))&&ok;};
 add("Mission.Set", [this](auto a)->ScriptValue{auto k=str(a,0);if(!k||k->empty()||a.size()<2)return b(false);values[*k]=a[1];return b(true);});
 add("Mission.Get", [this](auto a)->ScriptValue{auto k=str(a,0);if(!k)return {};auto i=values.find(*k);return i==values.end()?ScriptValue{}:i->second;});
 add("Mission.Exists", [this](auto a)->ScriptValue{auto k=str(a,0);return b(k&&values.contains(*k));});
 add("Mission.Remove", [this](auto a)->ScriptValue{auto k=str(a,0);return b(k&&values.erase(*k)>0);});
 add("Mission.Clear", [this](auto)->ScriptValue{Reset();return b(true);});
 add("Mission.SetFlag", [this](auto a)->ScriptValue{auto k=str(a,0);auto v=boolean(a,1);if(!k||!v)return b(false);flags[*k]=*v;return b(true);});
 add("Mission.GetFlag", [this](auto a)->ScriptValue{auto k=str(a,0);if(!k)return b(false);auto i=flags.find(*k);return b(i!=flags.end()&&i->second);});
 add("Mission.ToggleFlag", [this](auto a)->ScriptValue{auto k=str(a,0);if(!k)return b(false);return b(flags[*k]=!flags[*k]);});
 add("Mission.SetObjective", [this](auto a)->ScriptValue{auto k=str(a,0);auto v=boolean(a,1);if(!k||!v)return b(false);objectives[*k]=*v;return b(true);});
 add("Mission.ObjectiveComplete", [this](auto a)->ScriptValue{auto k=str(a,0);auto i=k?objectives.find(*k):objectives.end();return b(i!=objectives.end()&&i->second);});
 add("Mission.CompleteObjective", [this](auto a)->ScriptValue{auto k=str(a,0);if(!k||k->empty())return b(false);objectives[*k]=true;return b(true);});
 add("Mission.FailObjective", [this](auto a)->ScriptValue{auto k=str(a,0);if(!k||k->empty())return b(false);objectives[*k]=false;return b(true);});
 add("Mission.SetCounter", [this](auto a)->ScriptValue{auto k=str(a,0);auto v=integer(a,1);if(!k||!v)return b(false);counters[*k]=*v;return b(true);});
 add("Mission.GetCounter", [this](auto a)->ScriptValue{auto k=str(a,0);auto i=k?counters.find(*k):counters.end();return ScriptValue{i==counters.end()?std::int64_t{0}:i->second};});
 add("Mission.AddCounter", [this](auto a)->ScriptValue{auto k=str(a,0);auto v=integer(a,1);if(!k||!v)return ScriptValue{std::int64_t{0}};auto& n=counters[*k];if((*v>0&&n>std::numeric_limits<std::int64_t>::max()-*v)||(*v<0&&n<std::numeric_limits<std::int64_t>::min()-*v))return ScriptValue{n};return ScriptValue{n+=*v};});
 add("Mission.SubCounter", [this](auto a)->ScriptValue{auto k=str(a,0);auto v=integer(a,1);if(!k||!v)return ScriptValue{std::int64_t{0}};auto& n=counters[*k];if(*v==std::numeric_limits<std::int64_t>::min())return ScriptValue{n};return ScriptValue{n-=*v};});
 add("Mission.CounterAtLeast", [this](auto a)->ScriptValue{auto k=str(a,0);auto v=integer(a,1);auto i=k?counters.find(*k):counters.end();return b(v&&i!=counters.end()&&i->second>=*v);});
 add("Mission.CounterAtMost", [this](auto a)->ScriptValue{auto k=str(a,0);auto v=integer(a,1);auto i=k?counters.find(*k):counters.end();return b(v&&i!=counters.end()&&i->second<=*v);});
 add("Mission.SetLabel", [this](auto a)->ScriptValue{auto k=str(a,0),v=str(a,1);if(!k||!v)return b(false);labels[*k]=*v;return b(true);});
 add("Mission.GetLabel", [this](auto a)->ScriptValue{auto k=str(a,0);auto i=k?labels.find(*k):labels.end();return i==labels.end()?ScriptValue{}:ScriptValue{i->second};});
 add("Mission.HasLabel", [this](auto a)->ScriptValue{auto k=str(a,0);return b(k&&labels.contains(*k));});
 add("Mission.RemoveLabel", [this](auto a)->ScriptValue{auto k=str(a,0);return b(k&&labels.erase(*k)>0);});
 add("Math.Abs", [](auto a)->ScriptValue{if(auto n=integer(a,0)){if(*n==std::numeric_limits<std::int64_t>::min())return ScriptValue{static_cast<double>(std::abs(static_cast<long double>(*n)))};return ScriptValue{static_cast<std::int64_t>(std::abs(*n))};}if(auto n=number(a,0))return ScriptValue{std::abs(*n)};return {};});
 add("Math.Min", [](auto a)->ScriptValue{auto x=number(a,0),y=number(a,1);return x&&y?ScriptValue{std::min(*x,*y)}:ScriptValue{};});
 add("Math.Max", [](auto a)->ScriptValue{auto x=number(a,0),y=number(a,1);return x&&y?ScriptValue{std::max(*x,*y)}:ScriptValue{};});
 add("Math.Clamp", [](auto a)->ScriptValue{auto x=number(a,0),lo=number(a,1),hi=number(a,2);return x&&lo&&hi&&*lo<=*hi?ScriptValue{std::clamp(*x,*lo,*hi)}:ScriptValue{};});
 add("Math.IsFinite", [](auto a)->ScriptValue{auto x=number(a,0);return b(x&&std::isfinite(*x));});
 add("String.Equals", [](auto a)->ScriptValue{auto x=str(a,0),y=str(a,1);return b(x&&y&&*x==*y);});
 add("String.Length", [](auto a)->ScriptValue{auto x=str(a,0);return ScriptValue{static_cast<std::int64_t>(x?x->size():0)};});
 add("String.Empty", [](auto a)->ScriptValue{auto x=str(a,0);return b(x&&x->empty());});
 add("Debug.Assert", [](auto a)->ScriptValue{auto v=boolean(a,0);return b(v&&*v);});
 add("Debug.IsTrue", [](auto a)->ScriptValue{auto v=boolean(a,0);return b(v&&*v);});
 add("Debug.IsFalse", [](auto a)->ScriptValue{auto v=boolean(a,0);return b(v&&!*v);});
 return ok;
}
}
