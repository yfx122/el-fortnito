#pragma once

#include <windows.h>
#include <chrono>
#include <cwchar>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <thread>

#include "../Settings/settings.h"
#include "../src/aimbot/aimbot.h"
#include "menu_new/imgui_menu.h"




namespace cfg {

inline std::mutex save_mutex;

inline std::filesystem::path path()
{
    static const auto p = [] {
        wchar_t buf[MAX_PATH]{};
        const DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
        if (!n) return std::filesystem::path(L"blehh.ini");
        return std::filesystem::path(buf).parent_path() / L"blehh.ini";
    }();
    return p;
}

inline void ini_write(const wchar_t* section, const wchar_t* key, const std::wstring& value)
{
    WritePrivateProfileStringW(section, key, value.c_str(), path().c_str());
}

inline std::wstring ini_read(const wchar_t* section, const wchar_t* key, const wchar_t* fallback)
{
    wchar_t buf[128]{};
    GetPrivateProfileStringW(section, key, fallback, buf, 128, path().c_str());
    return buf;
}

inline void write_bool(const wchar_t* s, const wchar_t* k, bool v) { ini_write(s, k, v ? L"1" : L"0"); }
inline bool read_bool(const wchar_t* s, const wchar_t* k, bool def) { return ini_read(s, k, def ? L"1" : L"0")[0] == L'1'; }

inline void write_int(const wchar_t* s, const wchar_t* k, int v) { ini_write(s, k, std::to_wstring(v)); }
inline int read_int(const wchar_t* s, const wchar_t* k, int def) { return _wtoi(ini_read(s, k, std::to_wstring(def).c_str()).c_str()); }

inline void write_float(const wchar_t* s, const wchar_t* k, float v)
{
    wchar_t buf[64]{};
    swprintf_s(buf, L"%g", static_cast<double>(v));
    ini_write(s, k, buf);
}
inline float read_float(const wchar_t* s, const wchar_t* k, float def)
{
    wchar_t defbuf[64]{};
    swprintf_s(defbuf, L"%g", static_cast<double>(def));
    return static_cast<float>(std::wcstod(ini_read(s, k, defbuf).c_str(), nullptr));
}

inline void write_color(const wchar_t* s, const wchar_t* k, ImColor v)
{
    wchar_t buf[16]{};
    swprintf_s(buf, L"%08X", static_cast<unsigned>(static_cast<ImU32>(v)));
    ini_write(s, k, buf);
}
inline ImColor read_color(const wchar_t* s, const wchar_t* k, ImColor def)
{
    wchar_t defbuf[16]{};
    swprintf_s(defbuf, L"%08X", static_cast<unsigned>(static_cast<ImU32>(def)));
    const std::wstring raw = ini_read(s, k, defbuf);
    return ImColor(static_cast<ImU32>(wcstoul(raw.c_str(), nullptr, 16)));
}

inline void save_all()
{
    std::lock_guard<std::mutex> lock(save_mutex);

    write_bool(L"visuals", L"enabled", visuals.enabled);
    write_bool(L"visuals", L"box", visuals.box);
    write_bool(L"visuals", L"skeleton", visuals.skeleton);
    write_bool(L"visuals", L"distance", visuals.showdistance);
    write_bool(L"visuals", L"tracer", visuals.tracer);
    write_bool(L"visuals", L"outline", visuals.outline);
    write_bool(L"visuals", L"bot_tag", visuals.show_bot);
    write_bool(L"visuals", L"chinese_hat", visuals.chinese_hat);
    write_float(L"visuals", L"box_thickness", visuals.box_thickness);
    write_float(L"visuals", L"box_gap", visuals.box_gap);
    write_color(L"visuals", L"box_visible", visuals.boxvis);
    write_color(L"visuals", L"box_invisible", visuals.boxinvis);
    write_color(L"visuals", L"skeleton_visible", visuals.skeletonvis);
    write_color(L"visuals", L"skeleton_invisible", visuals.skeletoninvis);

    write_bool(L"aimbot", L"enabled", aimbot::enabled);
    write_bool(L"aimbot", L"draw_fov", aimbot::draw_fov);
    write_bool(L"aimbot", L"team_check", aimbot::team_check);
    write_bool(L"aimbot", L"visibility_check", aimbot::visibility_check);
    write_float(L"aimbot", L"smooth", aimbot::smooth);
    write_float(L"aimbot", L"fov", aimbot::fov);
    write_color(L"aimbot", L"fov_color", aimbot::fov_color);
    write_int(L"aimbot", L"aim_key", aimbot::aim_key);
    write_int(L"aimbot", L"bone_index", aimbot::bone_index);
    write_bool(L"aimbot", L"humanization", aimbot::humanization);
    write_float(L"aimbot", L"humanization_amount", aimbot::humanization_amount);
    write_bool(L"aimbot", L"prediction", aimbot::prediction);
    write_float(L"aimbot", L"prediction_strength", aimbot::prediction_strength);

    write_bool(L"exploits", L"anti_aim", Exploits::AntiAim);
    write_float(L"exploits", L"anti_aim_speed", Exploits::AntiAimSpeed);

    imgui::saveMenuSettings(path());
}

inline void load_all()
{
    visuals.enabled = read_bool(L"visuals", L"enabled", visuals.enabled);
    visuals.box = read_bool(L"visuals", L"box", visuals.box);
    visuals.skeleton = read_bool(L"visuals", L"skeleton", visuals.skeleton);
    visuals.showdistance = read_bool(L"visuals", L"distance", visuals.showdistance);
    visuals.tracer = read_bool(L"visuals", L"tracer", visuals.tracer);
    visuals.outline = read_bool(L"visuals", L"outline", visuals.outline);
    visuals.show_bot = read_bool(L"visuals", L"bot_tag", visuals.show_bot);
    visuals.chinese_hat = read_bool(L"visuals", L"chinese_hat", visuals.chinese_hat);
    visuals.box_thickness = read_float(L"visuals", L"box_thickness", visuals.box_thickness);
    visuals.box_gap = read_float(L"visuals", L"box_gap", visuals.box_gap);
    visuals.boxvis = read_color(L"visuals", L"box_visible", visuals.boxvis);
    visuals.boxinvis = read_color(L"visuals", L"box_invisible", visuals.boxinvis);
    visuals.skeletonvis = read_color(L"visuals", L"skeleton_visible", visuals.skeletonvis);
    visuals.skeletoninvis = read_color(L"visuals", L"skeleton_invisible", visuals.skeletoninvis);

    aimbot::enabled = read_bool(L"aimbot", L"enabled", aimbot::enabled);
    aimbot::draw_fov = read_bool(L"aimbot", L"draw_fov", aimbot::draw_fov);
    aimbot::team_check = read_bool(L"aimbot", L"team_check", aimbot::team_check);
    aimbot::visibility_check = read_bool(L"aimbot", L"visibility_check", aimbot::visibility_check);
    aimbot::smooth = read_float(L"aimbot", L"smooth", aimbot::smooth);
    aimbot::fov = read_float(L"aimbot", L"fov", aimbot::fov);
    aimbot::fov_color = read_color(L"aimbot", L"fov_color", aimbot::fov_color);
    aimbot::aim_key = read_int(L"aimbot", L"aim_key", aimbot::aim_key);
    aimbot::bone_index = read_int(L"aimbot", L"bone_index", aimbot::bone_index);
    aimbot::humanization = read_bool(L"aimbot", L"humanization", aimbot::humanization);
    aimbot::humanization_amount = read_float(L"aimbot", L"humanization_amount", aimbot::humanization_amount);
    aimbot::prediction = read_bool(L"aimbot", L"prediction", aimbot::prediction);
    aimbot::prediction_strength = read_float(L"aimbot", L"prediction_strength", aimbot::prediction_strength);

    Exploits::AntiAim = read_bool(L"exploits", L"anti_aim", Exploits::AntiAim);
    Exploits::AntiAimSpeed = read_float(L"exploits", L"anti_aim_speed", Exploits::AntiAimSpeed);
}

inline void save_loop()
{
    for (;;) {
        std::this_thread::sleep_for(std::chrono::seconds(5));
        save_all();
    }
}

} 
