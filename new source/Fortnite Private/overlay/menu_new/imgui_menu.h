#pragma once

#include "imgui.h"
#include <array>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <vector>

namespace imgui {

enum class Page { Aim, Visuals, Misc, Configs, Settings };
enum class Font { Regular, Medium, Semibold, Icon };
enum class ButtonStyle { Normal, Primary, Danger };
namespace ink {
constexpr ImU32 card = IM_COL32(18,20,24,255), raised = IM_COL32(29,30,34,255);
constexpr ImU32 edge = IM_COL32(38,40,44,255), bright = IM_COL32(243,245,249,255);
constexpr ImU32 label = IM_COL32(174,175,179,255), muted = IM_COL32(119,120,124,255);
constexpr ImU32 faint = IM_COL32(80,81,85,255), dark = IM_COL32(24,25,29,255);
constexpr ImU32 danger = IM_COL32(244,134,142,255);
}
namespace icon {
constexpr auto home=u8"\uE0F8";
constexpr auto aim=u8"\uE0B0", eye=u8"\uE0BE", zap=u8"\uE1B4", folder=u8"\uE0DC", gear=u8"\uE158";
constexpr auto save=u8"\uE151", load=u8"\uE0B6", trash=u8"\uE18E", refresh=u8"\uE149", open=u8"\uE247";
constexpr auto power=u8"\uE144", keyboard=u8"\uE284", check=u8"\uE070", success=u8"\uE226", down=u8"\uE071";
constexpr auto terminal=u8"\uE185"; 
}



struct Options {
    int scale=2; 
    bool animations=true, watermark=true, keybinds=true, notifications=true;
    int menuKey=0x2D; 
    ImU32 accent=ink::bright;
};

struct State {
    Options opt;
    Page page=Page::Aim;
    int aimTab=0, visualTab=0;
    bool menu=true;
};

struct Ui {
    ImDrawList* dl{};
    ImVec2 origin{};
    float scale=1;
    ImU32 accent=ink::bright;
    bool animations=true;
    std::array<ImFont*,4> fonts{};
    ImVec2 pt(float x,float y) const {return ImVec2(origin.x+x*scale,origin.y+y*scale);}
    
    float width(const char* str,float size=13,Font font=Font::Medium) const;
    void text(float x,float y,const char* str,ImU32 color=ink::bright,float size=13,Font font=Font::Medium,float align=0) const;
    void fill(float x,float y,float w,float h,float rounding,ImU32 color) const;
    void outline(float x,float y,float w,float h,float rounding,ImU32 color) const;
    void shadow(float x,float y,float w,float h,float rounding) const;
    bool hit(const char* id,float x,float y,float w,float h) const;
    void card(float x,float y,float w,float h,const char* title) const;
    
    void toggle(const char* label,float x,float y,float w,bool& value,bool enabled=true) const;
    void check(const char* label,float x,float y,bool& value,bool enabled=true) const;
    void combo(const char* label,float x,float y,float w,int& value,std::initializer_list<const char*> choices,bool enabled=true) const;
    void multi(const char* label,float x,float y,float w,int& bits,std::initializer_list<const char*> choices,bool enabled=true) const;
    
    void slider(const char* label,float x,float y,float w,float& value,float lo,float hi,const char* format,bool enabled=true) const;
    void range(const char* label,float x,float y,float w,float& a,float& b,float lo,float hi,const char* format,bool enabled=true) const;
    
    void bind(const char* id,float x,float y,float w,ImGuiKey& key) const;
    void swatch(const char* id,float x,float y,ImU32& color,bool enabled=true) const;
    bool button(const char* id,float x,float y,float w,float h,const char* label,const char* glyph,ButtonStyle style=ButtonStyle::Normal,bool enabled=true) const;
    void input(const char* id,float x,float y,float w,float h,char* buf,size_t capacity,const char* hint) const;
};

const char* keyName(ImGuiKey key);
bool isBinding();
void notify(const char* title,const char* detail);
void drawPages(Ui& ui,State& state);
void init(const std::filesystem::path& assets,ImTextureID marble,ImTextureID backdrop);
void selectPage(const char* slug);
void render(bool capture=false,float sampleSeconds=0);
void shutdown();
void saveMenuSettings(const std::filesystem::path& file);
void loadMenuSettings(const std::filesystem::path& file);
bool bindCaptureActive();
}
