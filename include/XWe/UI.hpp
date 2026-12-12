#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "XWe/UIRenderABI.h"
namespace XWe::UI {
struct Vec2 { float x{},y{}; };
struct Rect { float x{},y{},w{},h{}; };
struct Color { float r{},g{},b{},a{1.f}; };
enum class DrawKind : uint8_t { FilledRect, Border, Text, Line };
struct DrawCommand { DrawKind kind{}; Rect rect{}; Color color{}; std::string text; float thickness{1.f}; };
struct DrawData { std::vector<DrawCommand> commands; uint32_t display_width{},display_height{}; };
struct Style { Color panel{.12f,.13f,.16f,1}, button{.22f,.25f,.30f,1}, hover{.32f,.42f,.58f,1}, text{.92f,.94f,.97f,1}, accent{.20f,.55f,.95f,1}, border{.35f,.38f,.42f,1}; float padding{8.f},row_height{30.f}; };
struct Input { Vec2 mouse{}; bool mouse_down{},mouse_pressed{}; std::string_view text_utf8{}; bool backspace{}; };
class Context {
public:
 explicit Context(Style style={}) : style_(style) {}
 void begin(uint32_t width,uint32_t height,Input input) { data_={};data_.display_width=width;data_.display_height=height;input_=input;cursor_={style_.padding,style_.padding}; }
 const DrawData& end() const noexcept{return data_;}
 void setCursor(Vec2 p) noexcept{cursor_=p;}
 Vec2 cursor()const noexcept{return cursor_;}
 void label(std::string_view text,float width=240.f){emit(DrawKind::Text,{cursor_.x,cursor_.y,width,style_.row_height},style_.text,text);cursor_.y+=style_.row_height;}
 bool button(std::string_view text,float width=160.f){Rect r{cursor_.x,cursor_.y,width,style_.row_height};bool hot=inside(r);emit(DrawKind::FilledRect,r,hot?style_.hover:style_.button);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+style_.padding,r.y,r.w-2*style_.padding,r.h},style_.text,text);cursor_.y+=r.h+4;return hot&&input_.mouse_pressed;}
 bool checkbox(std::string_view text,bool& value){Rect r{cursor_.x,cursor_.y,style_.row_height,style_.row_height};emit(DrawKind::FilledRect,r,value?style_.accent:style_.button);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+r.w+6,r.y,220,r.h},style_.text,text);bool changed=inside(r)&&input_.mouse_pressed;if(changed)value=!value;cursor_.y+=r.h+4;return changed;}
 bool sliderFloat(std::string_view text,float& value,float min,float max,float width=220.f){label(text,width);Rect r{cursor_.x,cursor_.y,width,14};emit(DrawKind::FilledRect,r,style_.button);float t=max>min?(value-min)/(max-min):0;t=t<0?0:t>1?1:t;emit(DrawKind::FilledRect,{r.x,r.y,r.w*t,r.h},style_.accent);bool changed=input_.mouse_down&&inside(r);if(changed){float q=(input_.mouse.x-r.x)/r.w;q=q<0?0:q>1?1:q;value=min+q*(max-min);}cursor_.y+=20;return changed;}
 void panel(Rect r,std::string_view title){emit(DrawKind::FilledRect,r,style_.panel);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+style_.padding,r.y+style_.padding,r.w-2*style_.padding,style_.row_height},style_.text,title);cursor_={r.x+style_.padding,r.y+style_.padding+style_.row_height+4};}
 const Style& style()const noexcept{return style_;}
private:
 bool inside(Rect r)const noexcept{return input_.mouse.x>=r.x&&input_.mouse.y>=r.y&&input_.mouse.x<r.x+r.w&&input_.mouse.y<r.y+r.h;}
 void emit(DrawKind k,Rect r,Color c,std::string_view s={}){data_.commands.push_back({k,r,c,std::string(s),1.f});}
 Style style_; Input input_{}; DrawData data_{}; Vec2 cursor_{};
};
// Small typed facade widgets: declarative instances can be kept as members
// and drawn each frame into the immediate-mode Context.
class XWeButton final {
public:
 explicit XWeButton(std::string_view text,float width=160.f):text_(text),width_(width){}
 bool draw(Context& ctx) const{return ctx.button(text_,width_);}
 const std::string& text()const noexcept{return text_;}
private: std::string text_; float width_;
};
class XWeLabel final {
public:
 explicit XWeLabel(std::string_view text,float width=240.f):text_(text),width_(width){}
 void draw(Context& ctx)const{ctx.label(text_,width_);}
private: std::string text_; float width_;
};
class XWeCheckbox final {
public:
 explicit XWeCheckbox(std::string_view text):text_(text){}
 bool draw(Context& ctx,bool& value)const{return ctx.checkbox(text_,value);}
private: std::string text_;
};
class XWeFloatSlider final {
public:
 XWeFloatSlider(std::string_view text,float min,float max,float width=220.f):text_(text),min_(min),max_(max),width_(width){}
 bool draw(Context& ctx,float& value)const{return ctx.sliderFloat(text_,value,min_,max_,width_);}
private: std::string text_; float min_,max_,width_;
};
class XWePanel final {
public:
 XWePanel(std::string_view title,Rect bounds):title_(title),bounds_(bounds){}
 void begin(Context& ctx)const{ctx.panel(bounds_,title_);}
private: std::string title_; Rect bounds_;
};
using RenderDrawDataFn=void(*)(const DrawData&,void* user);
inline XWeUiResult renderUniversal(const DrawData& data,const XWeUiBackendApi* backend,uint64_t device) {
 std::vector<XWeUiCommand> commands; commands.reserve(data.commands.size());
 for(const auto& c:data.commands) {
  XWeUiCommand out{}; out.kind=static_cast<uint32_t>(c.kind); out.rect={c.rect.x,c.rect.y,c.rect.w,c.rect.h};
  out.color={c.color.r,c.color.g,c.color.b,c.color.a}; out.thickness=c.thickness;
  out.utf8=c.text.empty()?nullptr:c.text.data(); out.utf8_bytes=static_cast<uint32_t>(c.text.size()); commands.push_back(out);
 }
 XWeUiDrawList list{}; list.struct_size=sizeof(list);list.abi_version=XWE_UI_ABI_VERSION;list.display_width=data.display_width;list.display_height=data.display_height;list.commands=commands.data();list.command_count=static_cast<uint32_t>(commands.size());
 return XWeUiSubmit(backend,device,&list);
}
inline void render(const DrawData& data,RenderDrawDataFn renderer,void* user){if(renderer)renderer(data,user);}
}
