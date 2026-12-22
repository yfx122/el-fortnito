#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "imgui_menu.h"
#include "marble_shader.h"
#include "../../driver/driver.hpp"
#include "../../sdk/sdk.h"
#include "../../Settings/settings.h"
#include "../../src/aimbot/aimbot.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <cwchar>
#include <cstdlib>

namespace imgui {
namespace {
State state;
Ui canvas;
ImTextureID marbleTexture{}, backgroundTexture{};
float selectedTabX = 526;
ImVec2 dragOffset{0,0}; 
bool dragActive = false;
POINT lastDragPos{};
double pageChanged = -1, noticeStarted = 0;
double marbleSeconds = 0;
constexpr double marblePeriod = 8.0;
std::string noticeTitle, noticeBody;
bool hadPopup = false;
constexpr float zoom[] = {0.8f, 0.9f, 1.f, 1.1f, 1.25f, 1.5f};
constexpr float toastDuration = 4.0f;

void loadFonts(const std::filesystem::path& assets) {
    const auto directory = assets / L"fonts";
    const char* files[] = {"Inter-Regular.ttf", "Inter-Medium.ttf", "Inter-SemiBold.ttf", "lucide.ttf"};
    constexpr float sizes[] = {13,13,14,16};
    static const ImWchar textRanges[] = {0x20,0xFF,0x2013,0x2014,0x2026,0x2026,0};
    static const ImWchar iconRanges[] = {0xe000,0xe420,0};
    auto& io = ImGui::GetIO();
    for (size_t i=0; i<canvas.fonts.size(); ++i) {
        const auto file = directory / files[i];
        if (!std::filesystem::exists(file))
            throw std::runtime_error("Missing font: " + file.u8string());
        ImFontConfig config;
        config.RasterizerDensity = 1.5f;
        if (i==static_cast<size_t>(Font::Semibold)) config.RasterizerMultiply=1.10f;
        config.OversampleH = 3;
        config.OversampleV = 2;
        canvas.fonts[i] = io.Fonts->AddFontFromFileTTF(file.u8string().c_str(), sizes[i],
                                                       &config, i==3 ? iconRanges : textRanges);
        if (!canvas.fonts[i]) throw std::runtime_error("Could not load " + file.u8string());
    }
    io.FontDefault = canvas.fonts[0];
}

void applyStyle() {
    auto& st = ImGui::GetStyle();
    st.WindowPadding = {0,0};
    st.WindowBorderSize = 0;
    st.PopupRounding = 9;
    st.PopupBorderSize = 1;
    st.FrameRounding = 7;
    st.GrabRounding = 5;
    st.ScrollbarSize = 6;
    st.Colors[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(ink::bright);
    st.Colors[ImGuiCol_PopupBg] = ImGui::ColorConvertU32ToFloat4(ink::card);
    st.Colors[ImGuiCol_Border] = ImGui::ColorConvertU32ToFloat4(ink::edge);
    st.Colors[ImGuiCol_FrameBg] = ImGui::ColorConvertU32ToFloat4(ink::raised);
    st.Colors[ImGuiCol_NavCursor] = ImGui::ColorConvertU32ToFloat4(ink::label);
}

void surface(const Ui& u,float x,float y,float w,float h,float r,ImU32 color=ink::card) {
    u.shadow(x,y,w,h,r);
    u.fill(x,y,w,h,r,color);
    u.outline(x,y,w,h,r,ink::edge);
}

void dot(const Ui& u,float x,float y,float radius,ImU32 color) {
    u.dl->AddCircleFilled(u.pt(x,y),radius*u.scale,color);
}

void changePage(Page next) {
    if (next == state.page) return;
    state.page = next;
    pageChanged = ImGui::GetTime();
}

void iconLabel(const Ui& u,float cx,float cy,const char* glyph,const char* text,ImU32 color,
               float labelSize,float glyphSize,float gap,Font weight=Font::Medium,Font glyphFont=Font::Icon) {
    const float left = cx - (glyphSize+gap+u.width(text,labelSize,weight))*0.5f;
    u.text(left+glyphSize*0.5f,cy,glyph,color,glyphSize,glyphFont,0.5f);
    u.text(left+glyphSize+gap,cy+1,text,color,labelSize,weight);
}

void navigation(const Ui& u,bool capture,double seconds) {
    surface(u,520,115,560,52,26,IM_COL32(14,14,15,255));
    if (u.animations) {
        constexpr double fullTurn=6.283185307179586;
        marble::begin(u.dl,static_cast<float>(std::fmod(seconds,marblePeriod)*fullTurn/marblePeriod));
    }
    u.dl->AddImageRounded(marbleTexture,u.pt(521,116),u.pt(1079,166),{0,0},{1,1},
                          IM_COL32_WHITE,25*u.scale);
    if (u.animations) marble::end(u.dl);
    const char* labels[] = {"Aimbot","Visuals","Misc","Debug","Settings"};
    const char* glyphs[] = {icon::aim,icon::eye,icon::zap,icon::terminal,icon::gear};
    bool hovered[5]{};
    for (int i=0;i<5;++i) {
        if (u.hit(labels[i],526.f+i*110,120,110,42)) changePage(static_cast<Page>(i));
        hovered[i]=ImGui::IsItemHovered();
    }
    const float target=526.f+110*static_cast<int>(state.page);
    const float easing = (capture || !u.animations) ? 1.f : 1.f-std::exp(-24*ImGui::GetIO().DeltaTime);
    selectedTabX += (target-selectedTabX)*easing;
    if (std::abs(target-selectedTabX)<0.1f) selectedTabX=target;
    u.fill(selectedTabX,121,110,40,20,IM_COL32(255,255,255,38));
    u.outline(selectedTabX,121,110,40,20,IM_COL32(255,255,255,55));
    for (int i=0;i<5;++i) {
        const bool selected=static_cast<Page>(i)==state.page;
        const float x=526.f+110*i;
        if (hovered[i] && !selected) u.fill(x,121,110,40,20,IM_COL32(255,255,255,14));
        iconLabel(u,x+55,141, glyphs[i],labels[i],
                  selected || hovered[i] ? ink::bright : IM_COL32(172,172,172,255),13,16,7);
    }

    
    
    const float dragX = 1092;
    surface(u, dragX, 115, 84, 52, 26);
    u.hit("##dragMenu", dragX, 115, 84, 52);
    if (ImGui::IsItemHovered()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) dragOffset = {0,0};
    }
    if (ImGui::IsItemActive() && !dragActive) {
        dragActive = true;
        ::GetCursorPos(&lastDragPos);
    }
    if (dragActive) {
        POINT cur{};
        ::GetCursorPos(&cur);
        if ((::GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0) {
            dragActive = false;
        } else {
            dragOffset.x += static_cast<float>(cur.x - lastDragPos.x);
            dragOffset.y += static_cast<float>(cur.y - lastDragPos.y);
        }
        lastDragPos = cur;
    }
    u.text(dragX + 42, 141, "drag menu", ink::label, 12, Font::Medium, .5f);
}

void subnav(const Ui& u) {
    struct Caption { const char* title; const char* detail; const char* glyph; float width; };
    constexpr Caption captions[]={
        {"Aimbot","Mouse input aim and prediction",icon::aim,320},
        {"Visuals","Player ESP rendering",icon::eye,290},
        {"Misc","Exploits and extras",icon::zap,254},
        {"Debug","Resolved memory addresses",icon::terminal,300},
        {"Settings","Interface and accent",icon::gear,264},
    };
    const auto& c=captions[static_cast<int>(state.page)];
    const float left=800-c.width*0.5f;
    surface(u,left,181,c.width,38,19);
    const float initial=800-(16+9+u.width(c.title,13,Font::Semibold)+14+u.width(c.detail))*0.5f;
    u.text(initial+8,200,c.glyph,ink::bright,15,Font::Icon,.5f);
    const float titleX=initial+25;
    u.text(titleX,201,c.title,ink::bright,13,Font::Semibold);
    const float end=titleX+u.width(c.title,13,Font::Semibold);
    dot(u,end+6.5f,200,1.45f,ink::faint);
    u.text(end+14,201,c.detail,ink::label,13,Font::Regular);
}


float contentBottomY() {
    switch (state.page) {
    case Page::Aim: return 731; 
    case Page::Visuals: return 551;
    case Page::Misc: return 399;
    case Page::Configs: return 639;
    case Page::Settings: return 479;
    }
    return 239;
}

void dockChip(const Ui& u,float x,float y,float w,const char* label,bool& on) {
    if (u.hit(label,x,y,w,28)) on=!on;
    if (on || ImGui::IsItemHovered()) u.fill(x,y,w,28,14,IM_COL32(32,33,37,255));
    if (on) dot(u,x+15,y+14,5.6f,IM_COL32(71,72,76,255));
    dot(u,x+15,y+14,3,on ? u.accent : ink::faint);
    u.text(x+25,y+14,label,on ? ink::bright : ink::muted,12.5f);
}

void dock(const Ui& u, float topY) {
    ImGui::PushID("dock");
    const float keyW=std::max(38.f,u.width(aimbot::key_name_for(state.opt.menuKey),11)+14);
    const float x=800-(416+keyW)*0.5f;
    surface(u,x+2,topY,416+keyW,44,22);
    dockChip(u,x+10,topY+8,72,"Aimbot",aimbot::enabled);
    dockChip(u,x+84,topY+8,72,"ESP",visuals.enabled);
    dockChip(u,x+157,topY+8,72,"Pred",aimbot::prediction);
    u.fill(x+237,topY+12,1,20,0,ink::edge);
    const float split=x+250;
    if (u.hit("##hide",split-3,topY+6,keyW+58,31)) state.menu=false;
    u.fill(split+11,topY+12,keyW,20,5,ink::raised);
    u.text(split+11+keyW*.5f,topY+22,aimbot::key_name_for(state.opt.menuKey),ink::bright,11,Font::Medium,.5f);
    u.text(split+18+keyW,topY+22,"hide",ink::muted,12);
    ImGui::PopID();
}

void keybinds(const Ui& u,float x,float y) {
    surface(u,x,y,196,114,7);
    u.text(x+19,y+16,icon::keyboard,ink::muted,15,Font::Icon,.5f);
    u.text(x+34,y+17,"Keybinds",ink::bright,13,Font::Semibold);
    u.fill(x+1,y+32,194,1,0,ink::edge);
    struct Row { const char* text; const char* key; bool enabled; bool pressed; };
    const Row rows[]={
        {"Aimbot",aimbot::key_name(),aimbot::enabled,(::GetAsyncKeyState(aimbot::aim_key)&0x8000)!=0},
        {"Prediction","RMB hold",aimbot::prediction,false},
        {"Menu",aimbot::key_name_for(state.opt.menuKey),true,false},
    };
    for (int i=0;i<3;++i) {
        const auto& r=rows[i];
        const float cy=y+48+24*i;
        const ImU32 color=r.enabled && r.pressed?u.accent:ink::muted;
        u.text(x+14,cy,r.text,color,12.5f);
        u.text(x+181-u.width(r.key,12)-8,cy,"hold",ink::faint,10,Font::Regular,1);
        u.text(x+182,cy,r.key,color,12,Font::Medium,1);
    }
}

void frameRateAndClock(const Ui& u,float right,float y,bool capture) {
    char fps[24],clock[16];
    snprintf(fps,sizeof(fps),"%d fps",capture?60:static_cast<int>(ImGui::GetIO().Framerate+.5f));
    if (capture) snprintf(clock,sizeof(clock),"19:51");
    else {
        const auto now=std::time(nullptr);
        std::tm local{};
        localtime_s(&local,&now);
        std::strftime(clock,sizeof(clock),"%H:%M",&local);
    }
    constexpr float size=12.5f, padding=10, gap=18;
    const float fpsWidth=u.width(fps,size);
    const float width=2*padding+fpsWidth+gap+u.width(clock,size);
    const float x=right-width;
    surface(u,x,y,width,25,5);
    u.text(x+padding,y+13,fps,ink::bright,size);
    u.fill(x+padding+fpsWidth+gap*.5f,y+5,1,15,0,ink::edge);
    u.text(x+padding+fpsWidth+gap,y+13,clock,ink::label,size);
}

void toast(const Ui& u,float right,float bottom,bool capture) {
    const double age=ImGui::GetTime()-noticeStarted;
    if (noticeTitle.empty() || (!capture && age>=toastDuration)) return;
    const float w=std::max(268.f,std::max(u.width(noticeTitle.c_str(),13),u.width(noticeBody.c_str(),12))+55);
    const float x=right-w,y=bottom-54;
    surface(u,x,y,w,54,8,IM_COL32(24,25,29,255));
    u.text(x+22,y+26,icon::success,u.accent,17,Font::Icon,.5f);
    u.text(x+42,y+18,noticeTitle.c_str(),ink::bright,13);
    u.text(x+42,y+34,noticeBody.c_str(),ink::muted,12,Font::Regular);
    const float fraction=capture?.72f:std::clamp(1.f-static_cast<float>(age)/toastDuration,0.f,1.f);
    u.fill(x+12,y+49,w-24,2,1,ink::edge);
    u.fill(x+12,y+49,(w-24)*fraction,2,1,u.accent);
}



bool shortcutPressed(int vk) {
    if (!vk) return false;
    if (state.menu && vk==VK_LBUTTON && ImGui::IsAnyItemHovered()) return false;
    static std::pair<int,bool> prevState[8]{};
    static int prevCount=0;
    std::pair<int,bool>* entry=nullptr;
    for (int i=0;i<prevCount;++i) {
        if (prevState[i].first==vk) { entry=&prevState[i]; break; }
    }
    if (!entry) {
        if (prevCount>=8) return false;
        entry=&prevState[prevCount++];
        *entry={vk,false};
    }
    const bool down=(::GetAsyncKeyState(vk)&0x8000)!=0;
    const bool pressed=down && !entry->second;
    entry->second=down;
    return pressed;
}

bool popupOpen() {
    return ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
}

void shortcuts() {
    if (isBinding() || bindCaptureActive() || ImGui::GetIO().WantTextInput || ImGui::IsAnyItemActive()) return;
    if (hadPopup || popupOpen()) return;
    auto& o=state.opt;
    if (shortcutPressed(o.menuKey)) {
        state.menu=!state.menu;
    } else if (state.menu && shortcutPressed(VK_ESCAPE)) state.menu=false;
}
} 

void notify(const char* title,const char* detail) {
    noticeTitle=title;
    noticeBody=detail;
    noticeStarted=ImGui::GetTime();
}

void init(const std::filesystem::path& assets,ImTextureID marble,ImTextureID backdrop) {
    state=State{};
    hadPopup=false;
    marbleSeconds=0;
    selectedTabX=526;
    pageChanged=-1;
    marbleTexture=marble;
    backgroundTexture=backdrop;
    loadFonts(assets);
    applyStyle();
    notify("Menu ready","Press Insert to toggle the menu");
}

void selectPage(const char* slug) {
    const std::string_view name=slug;
    if (name=="aim_general" || name=="aim_trigger") {
        state.page=Page::Aim;
        state.aimTab=name=="aim_trigger";
    } else if (name=="vis_players" || name=="vis_world") {
        state.page=Page::Visuals;
        state.visualTab=name=="vis_world";
    } else if (name=="misc") state.page=Page::Misc;
    else if (name=="configs") state.page=Page::Configs;
    else if (name=="settings") state.page=Page::Settings;
}

void render(bool capture,float sampleSeconds) {
    auto& u=canvas;
    auto& o=state.opt;
    const ImVec2 viewport=ImGui::GetIO().DisplaySize;
    if (viewport.x<=0 || viewport.y<=0) return;
    const float fit=std::min({1.f,viewport.x/1600,viewport.y/900});
    u.scale=fit*zoom[std::clamp(o.scale,0,5)];
    const ImVec2 baseOrigin{std::round(viewport.x*.5f-800*u.scale),std::round(viewport.y*.5f-450*u.scale)};
    
    dragOffset.x=std::clamp(dragOffset.x, -(baseOrigin.x+1092*u.scale), viewport.x-(baseOrigin.x+1176*u.scale));
    dragOffset.y=std::clamp(dragOffset.y, -(baseOrigin.y+115*u.scale), viewport.y-(baseOrigin.y+167*u.scale));
    u.origin={baseOrigin.x+dragOffset.x,baseOrigin.y+dragOffset.y};
    u.accent=o.accent;
    u.animations=o.animations;
    
    
    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize(viewport);
    constexpr ImGuiWindowFlags flags=ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoBringToFrontOnFocus;
    if (ImGui::Begin("Imgui###canvas",nullptr,flags)) {
        u.dl=ImGui::GetWindowDrawList();
        if (state.menu) {
            
            const float top=-u.origin.y/u.scale;
            const float bottom=(viewport.y-u.origin.y)/u.scale;
            const float navTop=std::max(115.f,top+8);
            const float subTop=std::max(181.f,navTop+52+6);
            const float bodyTop=std::max(239.f,subTop+38+6);
            Ui bar=u;
            bar.origin.y+=(navTop-115)*u.scale;
            if (!capture && u.animations)
                marbleSeconds=std::fmod(marbleSeconds+ImGui::GetIO().DeltaTime,marblePeriod);
            navigation(bar,capture,capture ? sampleSeconds : marbleSeconds);
            bar.origin.y=u.origin.y+(subTop-181)*u.scale;
            subnav(bar);
            Ui body=u;
            body.origin.y+=(bodyTop-239)*u.scale;
            if (!capture && u.animations)
                body.origin.y+=4*u.scale*std::clamp(1.f-static_cast<float>((ImGui::GetTime()-pageChanged)/.14),0.f,1.f);
            drawPages(body,state);
            
            
            const float dockTop = contentBottomY() + (bodyTop - 239) + 16;
            bar.origin.y=u.origin.y+std::min(0.f,bottom-8-(dockTop+44))*u.scale;
            dock(bar, dockTop);
        }
        Ui hud=u;
        
        hud.scale=std::min(u.scale,(viewport.x*.5f-382*u.scale)/224);
        hud.origin={0,0};
        const float right=viewport.x/hud.scale, bottom=viewport.y/hud.scale;
        if (o.keybinds) keybinds(hud,20,bottom*.36f);
        if (o.watermark) frameRateAndClock(hud,right-18,16,capture);
        if (o.notifications) toast(hud,right-20,bottom-20,capture);
        if (!capture) shortcuts();
        hadPopup=popupOpen();
    }
    ImGui::End();
}

void shutdown() { canvas={}; }

void saveMenuSettings(const std::filesystem::path& file) {
    const auto& o=state.opt;
    const auto write=[&](const wchar_t* key,const std::wstring& value){
        WritePrivateProfileStringW(L"menu",key,value.c_str(),file.c_str());
    };
    write(L"scale",std::to_wstring(o.scale));
    write(L"menu_key",std::to_wstring(o.menuKey));
    write(L"animations",o.animations?L"1":L"0");
    write(L"watermark",o.watermark?L"1":L"0");
    write(L"keybinds",o.keybinds?L"1":L"0");
    write(L"notifications",o.notifications?L"1":L"0");
    wchar_t buf[16];
    swprintf_s(buf,L"%08X",static_cast<unsigned>(o.accent));
    write(L"accent",buf);
    write(L"drag_x",std::to_wstring(static_cast<int>(dragOffset.x)));
    write(L"drag_y",std::to_wstring(static_cast<int>(dragOffset.y)));
}

void loadMenuSettings(const std::filesystem::path& file) {
    wchar_t buf[64];
    const auto read=[&](const wchar_t* key,const wchar_t* fallback){
        GetPrivateProfileStringW(L"menu",key,fallback,buf,64,file.c_str());
        return std::wstring(buf);
    };
    auto& o=state.opt;
    o.scale=std::clamp(_wtoi(read(L"scale",std::to_wstring(o.scale).c_str()).c_str()),0,5);
    o.menuKey=std::clamp(_wtoi(read(L"menu_key",std::to_wstring(o.menuKey).c_str()).c_str()),0,255);
    o.animations=read(L"animations",o.animations?L"1":L"0")[0]==L'1';
    o.watermark=read(L"watermark",o.watermark?L"1":L"0")[0]==L'1';
    o.keybinds=read(L"keybinds",o.keybinds?L"1":L"0")[0]==L'1';
    o.notifications=read(L"notifications",o.notifications?L"1":L"0")[0]==L'1';
    wchar_t defbuf[16];
    swprintf_s(defbuf,L"%08X",static_cast<unsigned>(o.accent));
    o.accent=static_cast<ImU32>(wcstoul(read(L"accent",defbuf).c_str(),nullptr,16));
    dragOffset.x=static_cast<float>(std::wcstod(read(L"drag_x",L"0").c_str(),nullptr));
    dragOffset.y=static_cast<float>(std::wcstod(read(L"drag_y",L"0").c_str(),nullptr));
}
} 
