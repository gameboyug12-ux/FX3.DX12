#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "XWe/UIRenderABI.h"
namespace XWe::UI {
struct Vec2{float x{},y{};}; struct Rect{float x{},y{},w{},h{};}; struct Color{float r{},g{},b{},a{1.f};};
enum class DrawKind:uint8_t{FilledRect,Border,Text,Line};
struct DrawCommand{DrawKind kind{};Rect rect{};Color color{};std::string text;float thickness{1.f};};
struct DrawData{std::vector<DrawCommand> commands;uint32_t display_width{},display_height{};};
struct Style{Color panel{.12f,.13f,.16f,1},button{.22f,.25f,.30f,1},hover{.32f,.42f,.58f,1},text{.92f,.94f,.97f,1},accent{.20f,.55f,.95f,1},border{.35f,.38f,.42f,1};float padding{8.f},row_height{30.f};};
struct Input{Vec2 mouse{};bool mouse_down{},mouse_pressed{};std::string_view text_utf8{};bool backspace{};};
class Context{
public:
 explicit Context(Style s={}):style_(s){}
 void begin(uint32_t w,uint32_t h,Input in){data_={};data_.display_width=w;data_.display_height=h;input_=in;cursor_={style_.padding,style_.padding};}
 const DrawData& end()const noexcept{return data_;} void setCursor(Vec2 p){cursor_=p;} Vec2 cursor()const{return cursor_;}
 void label(std::string_view t,float w=240){emit(DrawKind::Text,{cursor_.x,cursor_.y,w,style_.row_height},style_.text,t);cursor_.y+=style_.row_height;}
 bool button(std::string_view t,float w=160){Rect r{cursor_.x,cursor_.y,w,style_.row_height};bool h=inside(r);emit(DrawKind::FilledRect,r,h?style_.hover:style_.button);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+8,r.y,r.w-16,r.h},style_.text,t);cursor_.y+=r.h+4;return h&&input_.mouse_pressed;}
 bool checkbox(std::string_view t,bool& v){Rect r{cursor_.x,cursor_.y,style_.row_height,style_.row_height};emit(DrawKind::FilledRect,r,v?style_.accent:style_.button);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+r.w+6,r.y,220,r.h},style_.text,t);bool ch=inside(r)&&input_.mouse_pressed;if(ch)v=!v;cursor_.y+=r.h+4;return ch;}
 bool sliderFloat(std::string_view t,float& v,float lo,float hi,float w=220){label(t,w);Rect r{cursor_.x,cursor_.y,w,14};emit(DrawKind::FilledRect,r,style_.button);float q=hi>lo?(v-lo)/(hi-lo):0;q=clamp(q);emit(DrawKind::FilledRect,{r.x,r.y,r.w*q,r.h},style_.accent);bool ch=input_.mouse_down&&inside(r);if(ch)v=lo+clamp((input_.mouse.x-r.x)/r.w)*(hi-lo);cursor_.y+=20;return ch;}
 void panel(Rect r,std::string_view t){emit(DrawKind::FilledRect,r,style_.panel);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+8,r.y+8,r.w-16,style_.row_height},style_.text,t);cursor_={r.x+8,r.y+style_.row_height+16};}
 void progress(float v,Rect r,Color fill){emit(DrawKind::FilledRect,r,style_.button);emit(DrawKind::FilledRect,{r.x,r.y,r.w*clamp(v),r.h},fill);emit(DrawKind::Border,r,style_.border);cursor_.y+=r.h+6;}
 bool radio(std::string_view t,bool& selected){Rect r{cursor_.x,cursor_.y,style_.row_height,style_.row_height};emit(DrawKind::FilledRect,r,selected?style_.accent:style_.button);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+r.w+6,r.y,220,r.h},style_.text,t);bool hit=inside(r)&&input_.mouse_pressed;if(hit)selected=true;cursor_.y+=r.h+4;return hit;}
 void separator(float w=240){emit(DrawKind::FilledRect,{cursor_.x,cursor_.y,w,1},style_.border);cursor_.y+=8;}
 bool textInput(std::string_view label,std::string& value,bool focused=false,float w=240){this->label(label,w);Rect r{cursor_.x,cursor_.y,w,style_.row_height};emit(DrawKind::FilledRect,r,focused?style_.hover:style_.button);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+8,r.y,r.w-16,r.h},style_.text,value);bool hit=inside(r)&&input_.mouse_pressed;if(focused)value.append(input_.text_utf8);if(focused&&input_.backspace&&!value.empty()){value.pop_back();while(!value.empty()&&(static_cast<unsigned char>(value.back())&0xC0)==0x80)value.pop_back();}cursor_.y+=r.h+4;return hit;}
 bool combo(std::string_view label,const std::vector<std::string>& items,int& sel,bool open=false,float w=240){this->label(label,w);if(items.empty()){sel=-1;return false;}sel=sel<0?0:(sel>=int(items.size())?int(items.size())-1:sel);Rect r{cursor_.x,cursor_.y,w,style_.row_height};emit(DrawKind::FilledRect,r,style_.button);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+8,r.y,r.w-16,r.h},style_.text,items[size_t(sel)]);bool hit=inside(r)&&input_.mouse_pressed;cursor_.y+=r.h+4;if(open)for(size_t i=0;i<items.size();++i){Rect q{cursor_.x,cursor_.y,w,style_.row_height};emit(DrawKind::FilledRect,q,int(i)==sel?style_.hover:style_.panel);emit(DrawKind::Border,q,style_.border);emit(DrawKind::Text,{q.x+8,q.y,q.w-16,q.h},style_.text,items[i]);if(inside(q)&&input_.mouse_pressed){sel=int(i);hit=true;}cursor_.y+=q.h;}return hit;}
 bool tabs(const std::vector<std::string>& ts,int& sel,float w=300){if(ts.empty()){sel=-1;return false;}sel=sel<0?0:(sel>=int(ts.size())?int(ts.size())-1:sel);float cw=w/float(ts.size());bool changed=false;for(size_t i=0;i<ts.size();++i){Rect r{cursor_.x+cw*i,cursor_.y,cw,style_.row_height};emit(DrawKind::FilledRect,r,int(i)==sel?style_.accent:style_.button);emit(DrawKind::Border,r,style_.border);emit(DrawKind::Text,{r.x+4,r.y,r.w-8,r.h},style_.text,ts[i]);if(inside(r)&&input_.mouse_pressed){sel=int(i);changed=true;}}cursor_.y+=style_.row_height+4;return changed;}
 const Style& style()const{return style_;}
private:
 static float clamp(float x){return x<0?0:(x>1?1:x);} bool inside(Rect r)const{return input_.mouse.x>=r.x&&input_.mouse.y>=r.y&&input_.mouse.x<r.x+r.w&&input_.mouse.y<r.y+r.h;}
 void emit(DrawKind k,Rect r,Color c,std::string_view s={}){data_.commands.push_back({k,r,c,std::string(s),1.f});}
 Style style_;Input input_{};DrawData data_{};Vec2 cursor_{};
};
class XWeButton final{public:explicit XWeButton(std::string_view s,float w=160):text_(s),w_(w){}bool draw(Context& c)const{return c.button(text_,w_);}const std::string& text()const{return text_;}private:std::string text_;float w_;};
class XWeLabel final{public:explicit XWeLabel(std::string_view s,float w=240):text_(s),w_(w){}void draw(Context& c)const{c.label(text_,w_);}private:std::string text_;float w_;};
class XWeCheckbox final{public:explicit XWeCheckbox(std::string_view s):text_(s){}bool draw(Context& c,bool& v)const{return c.checkbox(text_,v);}private:std::string text_;};
class XWeFloatSlider final{public:XWeFloatSlider(std::string_view s,float lo,float hi,float w=220):text_(s),lo_(lo),hi_(hi),w_(w){}bool draw(Context& c,float& v)const{return c.sliderFloat(text_,v,lo_,hi_,w_);}private:std::string text_;float lo_,hi_,w_;};
class XWePanel final{public:XWePanel(std::string_view t,Rect r):title_(t),r_(r){}void begin(Context& c)const{c.panel(r_,title_);}private:std::string title_;Rect r_;};
class XWeProgressBar final{public:explicit XWeProgressBar(Color f={.2f,.65f,.38f,1}):fill_(f){}void draw(Context& c,float v,float w=220)const{c.progress(v,{c.cursor().x,c.cursor().y,w,14},fill_);}private:Color fill_;};
class XWeRadioButton final{public:explicit XWeRadioButton(std::string_view s):text_(s){}bool draw(Context& c,bool& v)const{return c.radio(text_,v);}private:std::string text_;};
class XWeSeparator final{public:void draw(Context& c,float w=240)const{c.separator(w);}};
class XWeTextInput final{public:explicit XWeTextInput(std::string_view s):text_(s){}bool draw(Context& c,std::string& v,bool focus=false,float w=240)const{return c.textInput(text_,v,focus,w);}private:std::string text_;};
class XWeComboBox final{public:explicit XWeComboBox(std::string_view s):text_(s){}bool draw(Context& c,const std::vector<std::string>& v,int& sel,bool open=false,float w=240)const{return c.combo(text_,v,sel,open,w);}private:std::string text_;};
class XWeTabBar final{public:bool draw(Context& c,const std::vector<std::string>& v,int& sel,float w=300)const{return c.tabs(v,sel,w);}};
using RenderDrawDataFn=void(*)(const DrawData&,void*);
inline XWeUiResult renderUniversal(const DrawData& d,const XWeUiBackendApi* api,uint64_t device){std::vector<XWeUiCommand> cs;cs.reserve(d.commands.size());for(const auto& c:d.commands){XWeUiCommand o{};o.kind=static_cast<uint32_t>(c.kind);o.rect={c.rect.x,c.rect.y,c.rect.w,c.rect.h};o.color={c.color.r,c.color.g,c.color.b,c.color.a};o.thickness=c.thickness;o.utf8=c.text.empty()?nullptr:c.text.data();o.utf8_bytes=static_cast<uint32_t>(c.text.size());cs.push_back(o);}XWeUiDrawList l{};l.struct_size=sizeof(l);l.abi_version=XWE_UI_ABI_VERSION;l.display_width=d.display_width;l.display_height=d.display_height;l.commands=cs.data();l.command_count=static_cast<uint32_t>(cs.size());return XWeUiSubmit(api,device,&l);}
inline void render(const DrawData& d,RenderDrawDataFn f,void* u){if(f)f(d,u);}
}