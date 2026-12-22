#include "imgui_menu.h"
#include "imgui_internal.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace imgui {
namespace {

constexpr ImU32 white = IM_COL32_WHITE;
constexpr ImU32 knob = IM_COL32(37, 38, 42, 255);
constexpr ImU32 hoverFill = IM_COL32(40, 42, 47, 255);

ImU32 mix(ImU32 from, ImU32 to, float t) {
    return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(from),
                                                ImGui::ColorConvertU32ToFloat4(to), t));
}

ImU32 tone(ImU32 color, bool enabled, float disabledAmount = 0.63f) {
    return enabled ? color : mix(ink::card, color, disabledAmount);
}

void circle(const Ui& ui, float x, float y, float radius, ImU32 color) {
    ui.dl->AddCircleFilled(ui.pt(x, y), radius * ui.scale, color);
}

void mark(const Ui& ui, float x, float y, ImU32 color) {
    const ImVec2 points[] = {ui.pt(x - 4.9f, y), ui.pt(x - 1.5f, y + 3.3f), ui.pt(x + 5.2f, y - 4)};
    ui.dl->AddPolyline(points, 3, color, ImDrawFlags_None, 1.9f * ui.scale);
}

ImFont* face(const Ui& ui, Font font) {
    ImFont* f = ui.fonts[static_cast<size_t>(font)];
    return f ? f : ImGui::GetFont();
}


class NativeFont {
    float originalScale;
public:
    explicit NativeFont(const Ui& ui) : originalScale(ImGui::GetCurrentWindow()->FontWindowScale) {
        ImGui::PushFont(face(ui, Font::Medium));
        ImGui::SetWindowFontScale(originalScale * 13.0f * ui.scale / ImGui::GetFontSize());
    }
    ~NativeFont() {
        ImGui::SetWindowFontScale(originalScale);
        ImGui::PopFont();
    }
};

class PopupStyle {
public:
    explicit PopupStyle(float scale) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6 * scale, 6 * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4 * scale, 3 * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 9 * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, scale);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, ink::card);
        ImGui::PushStyleColor(ImGuiCol_Border, ink::edge);
        ImGui::PushStyleColor(ImGuiCol_Text, ink::bright);
        ImGui::PushStyleColor(ImGuiCol_Header, ink::raised);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, hoverFill);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, hoverFill);
    }
    ~PopupStyle() {
        ImGui::PopStyleColor(6);
        ImGui::PopStyleVar(4);
    }
};

std::string shortened(const Ui& ui, std::string text, float maxWidth, float size = 13) {
    if (ui.width(text.c_str(), size) <= maxWidth)
        return text;
    const float budget = maxWidth - ui.width("...", size);
    while (!text.empty() && ui.width(text.c_str(), size) > budget) {
        size_t last = text.size() - 1;
        while (last && (static_cast<unsigned char>(text[last]) & 0xc0) == 0x80)
            --last;
        text.resize(last);
    }
    return text + "...";
}

void placePopup(const Ui& ui, float left, float cy, float gap, float width, float height) {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 min = viewport->WorkPos;
    const ImVec2 max = {min.x + viewport->WorkSize.x, min.y + viewport->WorkSize.y};
    ImVec2 pos = ui.pt(left, cy + gap);
    pos.x = std::clamp(pos.x, min.x, std::max(min.x, max.x - width * ui.scale));
    const bool above = pos.y + height * ui.scale > max.y && ui.pt(left, cy - gap - height).y >= min.y;
    if (above) pos.y = ui.pt(left, cy - gap).y;
    ImGui::SetNextWindowPos(pos, ImGuiCond_Appearing, ImVec2(0, above ? 1.0f : 0.0f));
}

void choiceRow(const Ui& ui, const char* label, float x, float y, float w, int& value,
               std::initializer_list<const char*> choices, bool enabled, bool multiple) {
    ImGui::PushID(&value);
    const float fieldWidth = std::min(124.0f, w);
    const float left = x + w - fieldWidth;
    std::string preview;
    for (size_t i = 0; i < choices.size(); ++i) {
        const bool selected = multiple ? (i < 31 && (value & (1 << i))) : (static_cast<int>(i) == value);
        if (!selected) continue;
        if (!preview.empty()) preview += ", ";
        preview += choices.begin()[i];
    }
    preview = shortened(ui, preview.empty() ? "None" : preview, fieldWidth - 30);

    ImGui::BeginDisabled(!enabled);
    if (ui.hit("##choices", left, y - 12, fieldWidth, 24))
        ImGui::OpenPopup("##list");
    const bool hover = enabled && ImGui::IsItemHovered();
    ImGui::EndDisabled();
    ui.text(x, y + 1, label, tone(ink::label, enabled));
    ui.fill(left, y - 12, fieldWidth, 24, 8, tone(hover ? hoverFill : ink::raised, enabled));
    ui.text(left + 9, y + 1, preview.c_str(), tone(ink::bright, enabled));
    const float cx = x + w - 12;
    const ImVec2 chevron[] = {ui.pt(cx - 3.2f, y - 1.5f), ui.pt(cx, y + 1.5f), ui.pt(cx + 3.2f, y - 1.5f)};
    ui.dl->AddPolyline(chevron, 3, tone(ink::muted, enabled), ImDrawFlags_None, ui.scale);

    if (enabled && ImGui::IsPopupOpen("##list")) {
        PopupStyle style(ui.scale);
        placePopup(ui, left, y, 15, fieldWidth, 12 + 24 * static_cast<float>(choices.size()));
        ImGui::SetNextWindowSizeConstraints(ImVec2(fieldWidth * ui.scale, 0), ImVec2(FLT_MAX, FLT_MAX));
        if (ImGui::BeginPopup("##list")) {
            {
                NativeFont native(ui);
                for (size_t i = 0; i < choices.size(); ++i) {
                    if (multiple && i >= 31) break;
                    const bool selected = multiple ? (value & (1 << i)) != 0 : static_cast<int>(i) == value;
                    const auto flags = multiple ? ImGuiSelectableFlags_NoAutoClosePopups : ImGuiSelectableFlags_None;
                    if (ImGui::Selectable(choices.begin()[i], selected, flags, ImVec2(0, 21 * ui.scale))) {
                        if (multiple) value ^= 1 << i;
                        else value = static_cast<int>(i);
                    }
                    if (selected && !multiple) ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndPopup();
        }
    }
    ImGui::PopID();
}

void sliderPart(const Ui& ui, const char* id, float hitLeft, float hitRight, float cy,
                float trackStart, float trackEnd, float& value, float lo, float hi,
                float boundLow, float boundHigh, float step) {
    ui.hit(id, hitLeft, cy - 11, hitRight - hitLeft, 22);
    const ImGuiID item = ImGui::GetItemID();
    float next = value;
    if (ImGui::IsItemActive() && ImGui::GetCurrentContext()->ActiveIdSource == ImGuiInputSource_Mouse) {
        const float rx = (ImGui::GetIO().MousePos.x - ui.origin.x) / ui.scale;
        next = lo + (hi - lo) * std::clamp((rx - trackStart) / (trackEnd - trackStart), 0.0f, 1.0f);
    }
    if (ImGui::IsItemFocused()) {
        ImGui::SetKeyOwner(ImGuiKey_LeftArrow, item);
        ImGui::SetKeyOwner(ImGuiKey_RightArrow, item);
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, ImGuiInputFlags_Repeat, item)) next -= step;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, ImGuiInputFlags_Repeat, item)) next += step;
    }
    if (next != value)
        value = std::clamp(lo + std::round((next - lo) / step) * step, boundLow, boundHigh);
}

void sliderRow(const Ui& ui, const char* label, float x, float y, float w, float& first,
               float* second, float lo, float hi, const char* format, bool enabled) {
    const float left = x + 5, right = x + w - 5, cy = y + 22;
    if (right <= left || hi <= lo) return;
    const auto position = [&](float value) {
        return left + (right - left) * std::clamp((value - lo) / (hi - lo), 0.0f, 1.0f);
    };
    if (enabled) {
        ImGui::PushID(&first);
        const int precision = std::clamp(ImParseFormatPrecision(format, 0), 0, 6);
        const float step = std::pow(0.1f, static_cast<float>(precision));
        if (second) {
            const float middle = (position(first) + position(*second)) * 0.5f;
            sliderPart(ui, "##low", x, middle, cy, left, right, first, lo, hi, lo, *second, step);
            sliderPart(ui, "##high", middle, x + w, cy, left, right, *second, lo, hi, first, hi, step);
        } else {
            sliderPart(ui, "##value", x, x + w, cy, left, right, first, lo, hi, lo, hi, step);
        }
        ImGui::PopID();
    }
    char buf[64];
    std::snprintf(buf, sizeof(buf), format, static_cast<double>(first));
    std::string display = buf;
    if (second) {
        std::snprintf(buf, sizeof(buf), format, static_cast<double>(*second));
        display += u8" \u2013 ";
        display += buf;
    }
    ui.text(x, y, label, tone(ink::label, enabled));
    ui.text(x + w, y, display.c_str(), tone(ink::muted, enabled), 13, Font::Medium, 1);
    ui.fill(left, cy - 3, right - left, 6, 2, tone(ink::edge, enabled));
    const float start = second ? position(first) : left;
    const float end = position(second ? *second : first);
    if (end > start) ui.fill(start, cy - 3, end - start, 6, 2, tone(ui.accent, enabled, 0.32f));
    const auto handle = [&](float cx) {
        circle(ui, cx, cy + 0.75f, 7.5f, IM_COL32(0, 0, 0, 80));
        circle(ui, cx, cy, 7, tone(white, enabled, 0.63f));
        circle(ui, cx, cy, 2.35f, enabled ? ink::dark : ink::faint);
    };
    if (second) handle(start);
    handle(end);
}

struct BindingCapture {
    ImGuiContext* context = nullptr;
    ImGuiID id = 0;
    int opened = -1, seen = -1, finished = -1;
};
BindingCapture capture;

} 

float Ui::width(const char* str, float size, Font font) const {
    return face(*this, font)->CalcTextSizeA(size, FLT_MAX, 0, str).x;
}

void Ui::text(float x, float y, const char* str, ImU32 color, float size, Font font, float align) const {
    if (!str || !*str) return;
    x -= align * width(str, size, font);
    dl->AddText(face(*this, font), size * scale, pt(x, y - size * 0.5f), color, str);
}

void Ui::fill(float x, float y, float w, float h, float rounding, ImU32 color) const {
    if (w > 0 && h > 0)
        dl->AddRectFilled(pt(x, y), pt(x + w, y + h), color, rounding * scale);
}

void Ui::outline(float x, float y, float w, float h, float rounding, ImU32 color) const {
    dl->AddRect(pt(x, y), pt(x + w, y + h), color, rounding * scale, ImDrawFlags_None, scale);
}

void Ui::shadow(float x, float y, float w, float h, float rounding) const {
    
    constexpr int opacity[] = {33, 23, 19, 16, 12, 8, 6};
    for (int i = IM_ARRAYSIZE(opacity) - 1; i >= 0; --i) {
        const float spread = static_cast<float>((i + 1) * 2);
        fill(x - spread, y - spread + 1, w + 2 * spread, h + 2 * spread, rounding + spread,
             IM_COL32(0, 0, 0, opacity[i]));
    }
}

bool Ui::hit(const char* id, float x, float y, float w, float h) const {
    ImGui::SetCursorScreenPos(pt(x, y));
    return ImGui::InvisibleButton(id, ImVec2(w * scale, h * scale), ImGuiButtonFlags_EnableNav);
}

void Ui::card(float x, float y, float w, float h, const char* title) const {
    shadow(x, y, w, h, 18);
    fill(x, y, w, h, 18, ink::card);
    outline(x, y, w, h, 18, IM_COL32(36, 38, 42, 255));
    text(x + 16, y + 22, title, ink::bright, 14, Font::Semibold);
}

void Ui::toggle(const char* label, float x, float y, float w, bool& value, bool enabled) const {
    const float trackX = x + w - 38;
    ImGui::PushID(&value);
    ImGui::BeginDisabled(!enabled);
    
    ImGui::SetCursorScreenPos(pt(x, y - 11));
    const bool labelPressed = ImGui::InvisibleButton("##label", ImVec2((width(label) + 5) * scale, 22 * scale));
    const bool trackPressed = hit(label, trackX - 2, y - 13, 42, 26);
    const bool hover = enabled && ImGui::IsItemHovered();
    if (labelPressed || trackPressed) value = !value;
    ImGui::EndDisabled();
    const float target = value ? 1.0f : 0.0f;
    const ImGuiID slideId = ImGui::GetID("position");
    auto* storage = ImGui::GetStateStorage();
    float position = storage->GetFloat(slideId, target);
    position = animations ? target + (position - target) * std::exp(-24 * ImGui::GetIO().DeltaTime) : target;
    storage->SetFloat(slideId, position);
    text(x, y + 1, label, tone(value ? ink::bright : ink::muted, enabled));
    fill(trackX, y - 11, 38, 22, 11, tone(mix(hover ? hoverFill : ink::raised, accent, position), enabled));
    circle(*this, trackX + 11 + 16 * position, y, 8.5f,
           tone(mix(IM_COL32(111, 112, 117, 255), knob, position), enabled));
    ImGui::PopID();
}

void Ui::check(const char* label, float x, float y, bool& value, bool enabled) const {
    ImGui::PushID(&value);
    ImGui::BeginDisabled(!enabled);
    if (hit(label, x, y - 12, width(label) + 31, 24)) value = !value;
    const bool hover = enabled && ImGui::IsItemHovered();
    ImGui::EndDisabled();
    const ImU32 surface = value ? tone(accent, enabled, 0.29f) : tone(hover ? hoverFill : ink::raised, enabled);
    fill(x, y - 9, 18, 18, 5.5f, surface);
    if (value) mark(*this, x + 9, y, knob);
    else outline(x, y - 9, 18, 18, 5.5f, tone(ink::edge, enabled));
    text(x + 28, y + 1, label, tone(value ? ink::bright : ink::muted, enabled));
    ImGui::PopID();
}

void Ui::combo(const char* label, float x, float y, float w, int& value,
               std::initializer_list<const char*> choices, bool enabled) const {
    choiceRow(*this, label, x, y, w, value, choices, enabled, false);
}

void Ui::multi(const char* label, float x, float y, float w, int& bits,
               std::initializer_list<const char*> choices, bool enabled) const {
    choiceRow(*this, label, x, y, w, bits, choices, enabled, true);
}

void Ui::slider(const char* label, float x, float y, float w, float& value, float lo, float hi,
                const char* format, bool enabled) const {
    sliderRow(*this, label, x, y, w, value, nullptr, lo, hi, format, enabled);
}

void Ui::range(const char* label, float x, float y, float w, float& a, float& b, float lo,
               float hi, const char* format, bool enabled) const {
    sliderRow(*this, label, x, y, w, a, &b, lo, hi, format, enabled);
}

const char* keyName(ImGuiKey key) {
    switch (key) {
    case ImGuiKey_None: return "None";
    case ImGuiKey_MouseLeft: return "M1";
    case ImGuiKey_MouseRight: return "M2";
    case ImGuiKey_MouseMiddle: return "M3";
    case ImGuiKey_MouseX1: return "M4";
    case ImGuiKey_MouseX2: return "M5";
    case ImGuiKey_LeftAlt: return "LAlt";
    case ImGuiKey_RightAlt: return "RAlt";
    case ImGuiKey_LeftShift: return "LShift";
    case ImGuiKey_RightShift: return "RShift";
    case ImGuiKey_LeftCtrl: return "LCtrl";
    case ImGuiKey_RightCtrl: return "RCtrl";
    default: return ImGui::IsNamedKey(key) ? ImGui::GetKeyName(key) : "None";
    }
}

bool isBinding() {
    if (!ImGui::GetCurrentContext() || capture.context != ImGui::GetCurrentContext()) return false;
    const int frame = ImGui::GetFrameCount();
    return capture.finished == frame || (capture.id && capture.seen >= frame - 1 && capture.seen <= frame);
}

void Ui::bind(const char* id, float x, float y, float w, ImGuiKey& key) const {
    const int frame = ImGui::GetFrameCount();
    if (!isBinding()) capture = {};
    const ImGuiID item = ImGui::GetID(id);
    const bool wasListening = capture.id == item;
    if (hit(id, x, y - 11, w, 22) && !wasListening) {
        capture = {ImGui::GetCurrentContext(), item, frame, frame, -1};
    }
    const bool hover = ImGui::IsItemHovered();
    if (capture.id == item) {
        capture.seen = frame;
        if (frame > capture.opened) {
            bool finish = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
            if (!hover && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) finish = true;
            if (!finish) {
                for (int i = ImGuiKey_NamedKey_BEGIN; i <= ImGuiKey_MouseX2; ++i) {
                    if (i >= ImGuiKey_GamepadStart && i < ImGuiKey_MouseLeft) continue;
                    const auto candidate = static_cast<ImGuiKey>(i);
                    const bool pressed = candidate == ImGuiKey_MouseLeft
                        ? hover && ImGui::IsMouseReleased(ImGuiMouseButton_Left)
                        : ImGui::IsKeyPressed(candidate, false);
                    if (pressed) {
                        key = candidate;
                        finish = true;
                        break;
                    }
                }
            }
            if (finish) {
                capture.id = 0;
                capture.finished = frame;
            }
        }
    }
    const bool listening = capture.id == item;
    fill(x, y - 10, w, 20, 5, hover || listening ? hoverFill : ink::raised);
    if (listening) outline(x, y - 10, w, 20, 5, ink::muted);
    const char* name = listening ? "..." : keyName(key);
    const std::string display = shortened(*this, name, w - 5, 12.5f);
    text(x + w / 2 + 1, y, display.c_str(), ink::label, 12.5f, Font::Medium, 0.5f);
    if (hover && display != name) ImGui::SetItemTooltip("%s", name);
}

void Ui::swatch(const char* id, float x, float y, ImU32& color, bool enabled) const {
    ImGui::PushID(id);
    ImGui::BeginDisabled(!enabled);
    if (hit("##swatch", x - 1, y - 10, 25, 20)) ImGui::OpenPopup("##picker");
    const bool hover = enabled && ImGui::IsItemHovered();
    ImGui::EndDisabled();
    constexpr float w = 23, h = 14, tile = 4;
    const float top = y - h / 2;
    const float opacity = static_cast<float>(color >> IM_COL32_A_SHIFT) / 255.0f;
    const ImU32 solid = color | IM_COL32_A_MASK;
    fill(x, top, w, h, 4, tone(mix(ink::dark, solid, opacity), enabled));
    if (opacity < 1) {
        const ImU32 light = tone(mix(IM_COL32(108, 110, 120, 255), solid, opacity), enabled);
        for (int row = 0; row < 4; ++row) {
            for (int col = row % 2; col < 6; col += 2) {
                ImDrawFlags corners = ImDrawFlags_None;
                if (row == 0 && col == 0) corners |= ImDrawFlags_RoundCornersTopLeft;
                if (row == 3 && col == 5) corners |= ImDrawFlags_RoundCornersBottomRight;
                const float dx = static_cast<float>(col) * tile, dy = static_cast<float>(row) * tile;
                dl->AddRectFilled(pt(x + dx, top + dy), pt(x + std::min(dx + tile, w), top + std::min(dy + tile, h)),
                                  light, corners ? 4 * scale : 0, corners);
            }
        }
    }
    if (hover) outline(x, top, w, h, 4, ink::label);
    if (enabled && ImGui::IsPopupOpen("##picker")) {
        PopupStyle style(scale);
        placePopup(*this, x + w - 212, y, 12, 212, 240);
        if (ImGui::BeginPopup("##picker")) {
            {
                NativeFont native(*this);
                ImGui::SetNextItemWidth(200 * scale);
                ImVec4 rgba = ImGui::ColorConvertU32ToFloat4(color);
                if (ImGui::ColorPicker4("##rgba", &rgba.x, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_NoSidePreview
                                         | ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_NoLabel))
                    color = ImGui::ColorConvertFloat4ToU32(rgba);
            }
            ImGui::EndPopup();
        }
    }
    ImGui::PopID();
}

bool Ui::button(const char* id, float x, float y, float w, float h, const char* label,
                const char* glyph, ButtonStyle style, bool enabled) const {
    ImGui::BeginDisabled(!enabled);
    const bool clicked = hit(id, x, y, w, h);
    const bool hover = enabled && ImGui::IsItemHovered();
    ImGui::EndDisabled();
    const bool primary = style == ButtonStyle::Primary;
    const ImU32 bg = primary ? (hover ? mix(accent, white, 0.35f) : accent) : (hover ? hoverFill : ink::raised);
    const ImU32 fg = !enabled ? ink::faint : primary ? ink::dark : style == ButtonStyle::Danger ? ink::danger : ink::label;
    fill(x, y, w, h, h / 2, bg);
    const bool hasGlyph = glyph && *glyph;
    const float iconWidth = hasGlyph ? 14.0f : 0.0f;
    const float groupWidth = width(label) + (hasGlyph ? iconWidth + 7 : 0);
    float start = x + (w - groupWidth) / 2;
    if (hasGlyph) {
        text(start + iconWidth / 2, y + h / 2, glyph, fg, 14, Font::Icon, 0.5f);
        start += iconWidth + 7;
    }
    text(start, y + h / 2 + 1, label, fg);
    return clicked;
}

void Ui::input(const char* id, float x, float y, float w, float h, char* buf, size_t capacity, const char* hint) const {
    ImGui::PushID(id);
    fill(x, y, w, h, 8, ink::raised);
    text(x + 16, y + h / 2, icon::save, ink::faint, 14, Font::Icon, 0.5f);
    if (hit("##icon", x, y, 25, h)) ImGui::SetKeyboardFocusHere();
    ImGui::SetCursorScreenPos(pt(x + 25, y));
    NativeFont native(*this);
    ImGui::SetNextItemWidth((w - 25) * scale);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Text, ink::bright);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, ink::faint);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(7 * scale, (h - 13) * scale * 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0);
    ImGui::InputTextWithHint("##text", hint, buf, capacity);
    const bool active = ImGui::IsItemActive();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
    if (active) outline(x, y, w, h, 8, ink::muted);
    ImGui::PopID();
}

} 
