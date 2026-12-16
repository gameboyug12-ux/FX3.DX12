#include "XWe/Scripting/MissionScriptDispatcher.hpp"
#include <algorithm>
#include <cctype>
#include <utility>

namespace XWe::Scripting {
namespace {
bool validName(std::string_view name) {
    if(name.empty()||name.size()>128) return false;
    const auto first=static_cast<unsigned char>(name.front());
    if(!(std::isalpha(first)||first=='_')) return false;
    for(unsigned char c:name) if(!(std::isalnum(c)||c=='_')) return false;
    return true;
}
}
MissionScriptDispatcher::MissionScriptDispatcher(LuaMissionRuntime& runtime,std::size_t limit)
    :runtime_(runtime),queueLimit_(std::max<std::size_t>(1,limit)){}
bool MissionScriptDispatcher::Bind(std::string eventName,std::string functionName) {
    if(!validName(eventName)||!validName(functionName)) return false;
    const auto duplicate=std::find_if(bindings_.begin(),bindings_.end(),[&](const Binding& b){
        return b.eventName==eventName&&b.functionName==functionName;
    });
    if(duplicate!=bindings_.end()) return false;
    bindings_.push_back({std::move(eventName),std::move(functionName)});
    return true;
}
bool MissionScriptDispatcher::Enqueue(std::string eventName,std::vector<ScriptValue> arguments) {
    if(!validName(eventName)||arguments.size()>64||queue_.size()>=queueLimit_) return false;
    const bool bound=std::any_of(bindings_.begin(),bindings_.end(),[&](const Binding& b){return b.eventName==eventName;});
    if(!bound) return false;
    queue_.push_back({std::move(eventName),std::move(arguments)});
    return true;
}
std::vector<MissionDispatchResult> MissionScriptDispatcher::Drain(std::size_t maxEvents) {
    std::vector<MissionDispatchResult> results;
    if(draining_||maxEvents==0) return results;
    draining_=true;
    struct Reset { bool& value; ~Reset(){value=false;} } reset{draining_};
    std::size_t dispatched=0;
    while(!queue_.empty()&&dispatched<maxEvents) {
        Event event=std::move(queue_.front());queue_.pop_front();++dispatched;
        for(const auto& binding:bindings_) {
            if(binding.eventName!=event.eventName) continue;
            MissionDispatchResult item;
            item.event=event.eventName;item.function=binding.functionName;
            item.result=runtime_.Call(binding.functionName,event.arguments);
            results.push_back(std::move(item));
        }
    }
    return results;
}
void MissionScriptDispatcher::Clear(){queue_.clear();bindings_.clear();}
std::size_t MissionScriptDispatcher::Pending()const noexcept{return queue_.size();}
}
