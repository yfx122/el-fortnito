#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "imgui_menu.h"
#include "../../driver/driver.hpp"
#include "../../sdk/sdk.h"
#include "../../Settings/settings.h"
#include "../../src/aimbot/aimbot.h"

#include <cstdio>

namespace imgui {
namespace {

constexpr float cardLeft = 418, cardRight = 807, cardWidth = 373;
constexpr float left = cardLeft + 16, right = cardRight + 16, inner = cardWidth - 32;
constexpr float top = 239;


void colorSwatch(Ui& u, const char* id, float x, float y, ImColor& color, bool enabled=true) {
    ImU32 value = color;
    u.swatch(id, x, y, value, enabled);
    color = ImColor(value);
}




bool g_capturing = false;
const char* g_capture_id = nullptr;
ULONGLONG g_capture_start = 0;
bool g_prev_down[256]{};

void keyBind(Ui& u, const char* id, float x, float y, float w, int& key) {
    const bool listening = g_capturing && g_capture_id == id;
    const char* label = listening ? "Press any key..." : aimbot::key_name_for(key);
    if (u.button(id, x, y, w, 22, label, "", ButtonStyle::Normal)) {
        if (listening) {
            g_capturing = false;
            g_capture_id = nullptr;
        } else {
            g_capturing = true;
            g_capture_id = id;
            g_capture_start = ::GetTickCount64();
            for (int vk = 0; vk < 256; ++vk)
                g_prev_down[vk] = (::GetAsyncKeyState(vk) & 0x8000) != 0;
        }
    }
    if (g_capturing && g_capture_id == id) {
        const ULONGLONG now = ::GetTickCount64();
        for (int vk = 1; vk < 256; ++vk) {
            const bool down = (::GetAsyncKeyState(vk) & 0x8000) != 0;
            const bool pressed = down && !g_prev_down[vk] && (now - g_capture_start > 200);
            g_prev_down[vk] = down;
            if (!pressed || vk == VK_LWIN || vk == VK_RWIN) {
                continue;
            }
            if (vk != VK_ESCAPE) {
                key = vk;
            }
            g_capturing = false;
            g_capture_id = nullptr;
            break;
        }
    }
}

void general(Ui& u) {
    u.card(cardLeft, top, cardWidth, 218, "Aimbot");
    u.toggle("Enabled", left, 294, inner, aimbot::enabled);
    u.text(left, 326, "Activation key", ink::label);
    keyBind(u, "Activation key", left + inner - 150, 315, 112, aimbot::aim_key);
    u.check("Visible only", left, 358, aimbot::visibility_check, aimbot::enabled);
    u.check("Ignore teammates", left, 390, aimbot::team_check, aimbot::enabled);
    u.check("Draw FOV", left, 422, aimbot::draw_fov, aimbot::enabled);
    colorSwatch(u, "FOV color", left + inner - 23, 422, aimbot::fov_color,
                aimbot::enabled && aimbot::draw_fov);

    u.card(cardLeft, 475, cardWidth, 95, "Field of view");
    u.slider("Radius", left, 528, inner, aimbot::fov, 10, 300, "%.0f px");

    u.card(cardRight, top, cardWidth, 218, "Smoothing");
    
    
    float smoothPct = std::clamp((1.0f - aimbot::smooth) / 0.99f, 0.0f, 1.0f) * 100.0f;
    u.slider("Smoothness", right, 292, inner, smoothPct, 0, 100, "%.0f%%", aimbot::enabled);
    aimbot::smooth = 1.0f - (smoothPct / 100.0f) * 0.99f;
    u.combo("Aim bone", right, 340, inner, aimbot::bone_index,
            {"Head (68)", "Neck (66)", "Chest (7)", "Stomach (3)", "Pelvis (2)"}, aimbot::enabled);

    u.card(cardRight, 475, cardWidth, 150, "Prediction");
    u.toggle("Predict movement", right, 530, inner, aimbot::prediction, aimbot::enabled);
    float predictionPct = aimbot::prediction_strength * 100.0f;
    u.slider("Strength", right, 582, inner, predictionPct, 0, 200, "%.0f%%",
             aimbot::enabled && aimbot::prediction);
    aimbot::prediction_strength = predictionPct / 100.0f;

    u.card(cardLeft, 641, cardWidth * 2 + 16, 90, "Humanization");
    u.toggle("Enabled", left, 695, 340, aimbot::humanization, aimbot::enabled);
    u.slider("Amount", right, 673, inner, aimbot::humanization_amount, 0, 3, "%.1f px",
             aimbot::enabled && aimbot::humanization);
}

void players(Ui& u) {
    const bool on = visuals.enabled;

    u.card(cardLeft, top, cardWidth, 312, "ESP");
    u.toggle("Enabled", left, 294, inner, visuals.enabled);
    u.check("Box", left, 326, visuals.box, on);
    u.check("Skeleton", left, 358, visuals.skeleton, on);
    u.check("Distance", left, 390, visuals.showdistance, on);
    u.check("Tracer", left, 422, visuals.tracer, on);
    u.check("Outline", left, 454, visuals.outline, on);
    u.check("BOT tag", left, 486, visuals.show_bot, on);
    u.check("Chinese hat", left, 518, visuals.chinese_hat, on);

    u.card(cardRight, top, cardWidth, 312, "Colors");
    u.text(right, 295, "Box visible", on && visuals.box ? ink::label : ink::muted);
    colorSwatch(u, "Box visible color", right + inner - 23, 294, visuals.boxvis, on && visuals.box);
    u.text(right, 327, "Box invisible", on && visuals.box ? ink::label : ink::muted);
    colorSwatch(u, "Box invisible color", right + inner - 23, 326, visuals.boxinvis, on && visuals.box);
    u.text(right, 359, "Skeleton visible", on && visuals.skeleton ? ink::label : ink::muted);
    colorSwatch(u, "Skeleton visible color", right + inner - 23, 358, visuals.skeletonvis, on && visuals.skeleton);
    u.text(right, 391, "Skeleton invisible", on && visuals.skeleton ? ink::label : ink::muted);
    colorSwatch(u, "Skeleton invisible color", right + inner - 23, 390, visuals.skeletoninvis, on && visuals.skeleton);

    u.slider("Thickness", right, 438, inner, visuals.box_thickness, 0.5f, 8, "%.1f px", on && visuals.box);
    u.slider("Gap", right, 470, inner, visuals.box_gap, 0, 40, "%.0f %%", on && visuals.box);
}

void debugPage(Ui& u) {
    constexpr float wide = cardWidth * 2 + 16;
    u.card(cardLeft, top, wide, 400, "Resolved addresses");
    const struct Row { const char* label; std::uintptr_t value; } rows[] = {
        {"Gamebase", gamebase},
        {"UWorld", CachePointers.UWorld},
        {"GameInstance", CachePointers.GameInstance},
        {"LocalPlayer", CachePointers.LocalPlayer},
        {"PlayerController", CachePointers.PlayerController},
        {"AcknowledgedPawn", CachePointers.AcknownledgedPawn},
        {"PlayerState", CachePointers.PlayerState},
        {"RootComponent", CachePointers.RootComponent},
        {"Mesh", CachePointers.Mesh},
        {"LocalWeapon", CachePointers.LocalWeapon},
        {"WeaponData", CachePointers.WeaponData},
    };
    for (size_t i = 0; i < IM_ARRAYSIZE(rows); ++i) {
        const float y = 292 + 32 * static_cast<float>(i);
        u.text(left, y, rows[i].label, ink::label);
        if (rows[i].value) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "0x%llX", static_cast<unsigned long long>(rows[i].value));
            u.text(cardLeft + wide - 16, y, buf, u.accent, 13, Font::Medium, 1);
        } else {
            u.text(cardLeft + wide - 16, y, "NULL", ink::muted, 13, Font::Medium, 1);
        }
    }
}

void miscPage(Ui& u) {
    u.card(cardLeft, top, cardWidth, 160, "Exploit");
    u.toggle("Anti-Aim", left, 294, inner, Exploits::AntiAim);
    u.slider("Anti-Aim speed", left, 326, inner, Exploits::AntiAimSpeed, 1, 180, "%.0f deg/frame", Exploits::AntiAim);
    u.text(left, 372, "The mesh spins, the camera stays.", ink::muted, 12.3f, Font::Regular);
}

void settingsPage(Ui& u, State& s) {
    Options& o = s.opt;
    u.card(cardLeft, top, cardWidth, 240, "Interface");
    u.text(left, 295, "Menu key", ink::label);
    keyBind(u, "##menukey", left + inner - 110, 284, 110, o.menuKey);
    u.combo("UI scale", left, 326, inner, o.scale, {"80%", "90%", "100%", "110%", "125%", "150%"});
    u.toggle("Animations", left, 358, inner, o.animations);
    u.toggle("Frame rate and clock", left, 390, inner, o.watermark);
    u.toggle("Keybind list", left, 422, inner, o.keybinds);
    u.toggle("Notifications", left, 454, inner, o.notifications);

    u.card(cardRight, top, cardWidth, 108, "Accent");
    u.text(right, 295, "Accent color", ink::label);
    u.swatch("Accent color", right + inner - 23, 294, o.accent);
    constexpr ImU32 presets[] = {
        ink::bright, IM_COL32(125, 211, 252, 255), IM_COL32(190, 242, 100, 255),
        IM_COL32(253, 164, 175, 255), IM_COL32(253, 224, 71, 255), IM_COL32(196, 181, 253, 255)
    };
    for (int i = 0; i < IM_ARRAYSIZE(presets); ++i) {
        const float cx = right + 9 + 28 * static_cast<float>(i);
        ImGui::PushID(i);
        if (u.hit("Accent preset", cx - 12, 312, 24, 24))
            o.accent = presets[i];
        if (o.accent == presets[i] || ImGui::IsItemHovered())
            u.dl->AddCircle(u.pt(cx, 324), 11 * u.scale, ink::bright, 0, 1.3f * u.scale);
        u.dl->AddCircleFilled(u.pt(cx, 324), 8 * u.scale, presets[i]);
        ImGui::PopID();
    }
}

} 

bool bindCaptureActive() { return g_capturing; }

void drawPages(Ui& u, State& s) {
    ImGui::PushID(static_cast<int>(s.page));
    switch (s.page) {
    case Page::Aim:
        general(u);
        break;
    case Page::Visuals:
        players(u);
        break;
    case Page::Misc: miscPage(u); break;
    case Page::Configs: debugPage(u); break;
    case Page::Settings: settingsPage(u, s); break;
    }
    ImGui::PopID();
}
} 
