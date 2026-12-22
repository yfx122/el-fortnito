#define _CRT_SECURE_NO_WARNINGS

#include "../sdk/sdk.h"
#include "../sdk/vector3d.h"
#include "../Settings/settings.h"
#include "../src/aimbot/aimbot.h"
#include <chrono>
#include <algorithm>
#include "../imgui/imgui_internal.h"
#include <thread>
#include <mutex>
#include <iostream>
#include <map>

void DrawBox(ImDrawList* draw_list, const ImVec2 a, const ImVec2 b, ImColor color, float thickness = 2.0f) {
    if (visuals.outline)
        draw_list->AddRect(a, b, IM_COL32(0, 0, 0, 255), 0.0f, ImDrawFlags_RoundCornersAll, thickness + 2.0f);
    draw_list->AddRect(a, b, color, 0.0f, ImDrawFlags_RoundCornersAll, thickness);
}

inline void DrawSkelLine(ImDrawList* draw_list, const ImVec2 a, const ImVec2 b, ImU32 color, float thickness) {
    if (visuals.outline)
        draw_list->AddLine(a, b, IM_COL32(0, 0, 0, 255), thickness + 2.0f);
    draw_list->AddLine(a, b, color, thickness);
}

inline void draw_chinese_hat(ImDrawList* draw_list, const Vector3& head, ImU32 color) {
    const ChineseHat hat = make_chinese_hat(Vector3d(head.x, head.y, head.z),
                                            22.0, 11.0, 11.0, 24, ImGui::GetTime() * 0.7);
    const float thickness = visuals.box_thickness;

    auto segment = [&](const Vector3d& a, const Vector3d& b) {
        const Vector2 pa = project_world_to_screen(Vector3(a.x, a.y, a.z));
        const Vector2 pb = project_world_to_screen(Vector3(b.x, b.y, b.z));
        if (pa.x <= 0 || pa.y <= 0 || pb.x <= 0 || pb.y <= 0) return;
        DrawSkelLine(draw_list,
                     ImVec2(static_cast<float>(pa.x), static_cast<float>(pa.y)),
                     ImVec2(static_cast<float>(pb.x), static_cast<float>(pb.y)),
                     color, thickness);
    };

    const size_t n = hat.rim.size();
    for (size_t i = 0; i < n; ++i) {
        const size_t j = (i + 1) % n;
        segment(hat.rim[i], hat.rim[j]);
        segment(hat.mid[i], hat.mid[j]);
        segment(hat.apex, hat.rim[i]);
    }
}

void draw_distance(Vector2 location, float distance, const ImColor color)
{
    char dist[64];
    sprintf_s(dist, "%.fm", distance);

    float offset = 1.5f;
    ImU32 outlineColor = IM_COL32(0, 0, 0, 255);

    ImVec2 textPos(location.x - ImGui::CalcTextSize(dist).x / 2, location.y);

    ImGui::GetForegroundDrawList()->AddText(ImVec2(textPos.x - offset, textPos.y - offset), outlineColor, dist);
    ImGui::GetForegroundDrawList()->AddText(ImVec2(textPos.x + offset, textPos.y - offset), outlineColor, dist);
    ImGui::GetForegroundDrawList()->AddText(ImVec2(textPos.x - offset, textPos.y + offset), outlineColor, dist);
    ImGui::GetForegroundDrawList()->AddText(ImVec2(textPos.x + offset, textPos.y + offset), outlineColor, dist);

    ImGui::GetForegroundDrawList()->AddText(ImVec2(textPos.x - 1, textPos.y - 1), outlineColor, dist);
    ImGui::GetForegroundDrawList()->AddText(ImVec2(textPos.x + 1, textPos.y - 1), outlineColor, dist);
    ImGui::GetForegroundDrawList()->AddText(ImVec2(textPos.x - 1, textPos.y + 1), outlineColor, dist);
    ImGui::GetForegroundDrawList()->AddText(ImVec2(textPos.x + 1, textPos.y + 1), outlineColor, dist);

    ImGui::GetForegroundDrawList()->AddText(textPos, color, dist);
}

inline std::uintptr_t GetWorldFromGEngine()
{
    // GWorld global first; validate it by its GameInstance pointer.
    const uintptr_t direct = mem::Read1<uintptr_t>(gamebase + offsets::GWorld);
    if (IsValidAddr(direct) && IsValidAddr(mem::Read1<uintptr_t>(direct + offsets::OwningGameInstance)))
        return direct;

    const uintptr_t engine = mem::Read1<uintptr_t>(gamebase + offsets::Gengine);
    if (!engine) return 0;

    const uintptr_t viewport = mem::Read1<uintptr_t>(engine + offsets::GameViewport);
    if (!viewport) return 0;

    return mem::Read1<uintptr_t>(viewport + offsets::World);
}

inline bool is_dead(uintptr_t pawn)
{
    if (!pawn) return false;
    const uint8_t dying = mem::Read1<uint8_t>(pawn + offsets::Dying);
    const uint8_t played = mem::Read1<uint8_t>(pawn + offsets::PlayedDying);
    return ((dying >> 1) & 1) || (played & 1);
}

inline bool is_bot(uintptr_t player_state)
{
    if (!player_state) return false;
    return (mem::Read1<uint8_t>(player_state + offsets::IsBot) >> 3) & 1;
}

inline bool was_recently_rendered(std::uintptr_t component, float tolerance = 0.0f)
{
    return is_visible_mesh(component, tolerance);
}

inline bool is_visible(uintptr_t Mesh) {
    return was_recently_rendered(Mesh);
}



void actor_loop() {
    CachePointers.UWorld = GetWorldFromGEngine();
    if (!CachePointers.UWorld) return;
    CachePointers.GameInstance = mem::Read1<__int64>(CachePointers.UWorld + offsets::OwningGameInstance);
    CachePointers.LocalPlayer = mem::Read1<__int64>(mem::Read1<__int64>(CachePointers.GameInstance + offsets::LocalPlayers));
    CachePointers.PlayerController = mem::Read1<__int64>(CachePointers.LocalPlayer + offsets::PlayerController);
    CachePointers.AcknownledgedPawn = mem::Read1<__int64>(CachePointers.PlayerController + offsets::AcknowledgedPawn);

    const bool in_lobby = (CachePointers.AcknownledgedPawn == 0);

    if (!in_lobby) {
        CachePointers.Mesh = mem::Read1<__int64>(CachePointers.AcknownledgedPawn + offsets::Mesh);
        CachePointers.PlayerState = mem::Read1<__int64>(CachePointers.AcknownledgedPawn + offsets::PlayerState);
        CachePointers.RootComponent = mem::Read1<__int64>(CachePointers.AcknownledgedPawn + offsets::RootComponent);
        CachePointers.relative_location = CachePointers.RootComponent ? mem::Read1<Vector3>(CachePointers.RootComponent + offsets::RelativeLocation) : Vector3(0, 0, 0);
        CachePointers.LocalWeapon = mem::Read1<__int64>(CachePointers.AcknownledgedPawn + offsets::CurrentWeapon);
        CachePointers.WeaponData = mem::Read1<__int64>(CachePointers.LocalWeapon + offsets::WeaponData);
        CachePointers.LocalVehicle = mem::Read1<__int64>(CachePointers.AcknownledgedPawn + offsets::CurrentVehicle);
        CachePointers.TeamIndex = mem::Read1<char>(CachePointers.PlayerState + offsets::TeamIndex);
    } else {
        CachePointers.Mesh = 0;
        CachePointers.PlayerState = 0;
        CachePointers.RootComponent = 0;
        CachePointers.relative_location = Vector3(0, 0, 0);
        CachePointers.LocalWeapon = 0;
        CachePointers.WeaponData = 0;
        CachePointers.LocalVehicle = 0;
        CachePointers.TeamIndex = -1;
    }

    CachePointers.GameState = mem::Read1<__int64>(CachePointers.UWorld + offsets::GameState);
    CachePointers.PlayerArray = mem::Read1<__int64>(CachePointers.GameState + offsets::PlayerArray);
    CachePointers.PlayerArraySize = mem::Read1<int>(CachePointers.GameState + (offsets::PlayerArray + sizeof(uintptr_t)));
    g_lobby_mode = in_lobby;
    cache::local_camera = in_lobby ? get_lobby_camera() : get_camera();

    static int Spin = 0;
    if (Exploits::AntiAim && CachePointers.AcknownledgedPawn) {
        const uintptr_t mesh = mem::Read1<uintptr_t>(CachePointers.AcknownledgedPawn + offsets::Mesh);
        if (mesh && IsValidAddr(mesh)) {
            Spin = (Spin + static_cast<int>(Exploits::AntiAimSpeed)) % 360;
            FRotator rot{ 0.0f, static_cast<float>(Spin), 0.0f };
            mem::Write1<FRotator>(mesh + offsets::RelativeRotation, rot);
        }
    }

    ImDrawList* draw_list = ImGui::GetBackgroundDrawList();

    if (aimbot::enabled && aimbot::draw_fov) {
        draw_list->AddCircle(ImVec2(static_cast<float>(globals.ScreenXHALF), static_cast<float>(globals.ScreenYHALF)),
                             aimbot::fov, aimbot::fov_color, 64, 1.0f);
    }

    uintptr_t player_array = CachePointers.PlayerArray;
    int player_count = CachePointers.PlayerArraySize;
    struct EntityData { uintptr_t player_state; uintptr_t pawn; bool is_lobby; };
    std::vector<EntityData> entities;
    std::vector<uintptr_t> seen_pawns;

    auto add_entity = [&](uintptr_t ps, uintptr_t pawn, bool lobby_ent) {
        if (!pawn || pawn < 0x10000) return;
        if (std::find(seen_pawns.begin(), seen_pawns.end(), pawn) != seen_pawns.end()) return;
        seen_pawns.push_back(pawn);
        entities.push_back({ ps, pawn, lobby_ent });
    };

    auto iterate_actors = [&]() {
        const uintptr_t levels_array = mem::Read1<uintptr_t>(CachePointers.UWorld + offsets::Levels);
        const int levels_count = mem::Read1<int>(CachePointers.UWorld + offsets::Levels + sizeof(uintptr_t));
        if (!levels_array || levels_count <= 0 || levels_count >= 50) return;

        for (int l = 0; l < levels_count; l++) {
            const uintptr_t level = mem::Read1<uintptr_t>(levels_array + l * sizeof(uintptr_t));
            if (!level) continue;

            const uintptr_t actors = mem::Read1<uintptr_t>(level + offsets::Actors);
            const int actor_count = mem::Read1<int>(level + offsets::Actors + sizeof(uintptr_t));
            if (!actors || actor_count <= 0 || actor_count >= 20000) continue;

            const int limit = (actor_count > 2000) ? 2000 : actor_count;
            for (int a = 0; a < limit; a++) {
                const uintptr_t actor = mem::Read1<uintptr_t>(actors + a * sizeof(uintptr_t));
                if (!actor || !IsValidAddr(actor)) continue;

                const uintptr_t skeletalmesh = mem::Read1<uintptr_t>(actor + offsets::Mesh);
                if (!skeletalmesh || !IsValidAddr(skeletalmesh)) continue;

                uintptr_t bone_array = mem::Read1<uintptr_t>(skeletalmesh + offsets::BoneArray);
                if (!bone_array || !IsValidAddr(bone_array))
                    bone_array = mem::Read1<uintptr_t>(skeletalmesh + offsets::BoneCache);
                if (!bone_array || !IsValidAddr(bone_array)) continue;

                const uintptr_t ps = mem::Read1<uintptr_t>(actor + offsets::PlayerState);
                add_entity(ps, actor, true);
            }
        }
    };

    if (in_lobby) {
        iterate_actors();
    } else if (player_array && player_count > 0 && player_count < 200) {
        for (int i = 0; i < player_count; i++) {
            uintptr_t ps = mem::Read1<uintptr_t>(player_array + i * sizeof(uintptr_t));
            if (!ps) continue;
            if (ps == CachePointers.PlayerState) continue;
            if (CachePointers.TeamIndex >= 0 &&
                mem::Read1<uint8_t>(ps + offsets::TeamIndex) == static_cast<uint8_t>(CachePointers.TeamIndex)) continue;
            uintptr_t pawn = mem::Read1<uintptr_t>(ps + offsets::PawnPrivate);
            if (!pawn || pawn == CachePointers.AcknownledgedPawn) continue;
            add_entity(ps, pawn, false);
        }
    }

    struct BoxSmooth { float minx = 0, miny = 0, maxx = 0, maxy = 0; };
    static std::map<std::uintptr_t, BoxSmooth> box_smooth;

    for (const auto& ent : entities) {
        if (!visuals.enabled) continue;

        uintptr_t PlayerState = ent.player_state;
        uintptr_t pawn_private = ent.pawn;
        const bool is_lobby_ent = ent.is_lobby;

        uintptr_t skeletalmesh = mem::Read1<uintptr_t>(pawn_private + offsets::Mesh);
        if (!skeletalmesh) continue;
        if (!is_lobby_ent && is_dead(pawn_private)) continue;

        Vector3 head3d = getplayerbone(skeletalmesh, 68);
        Vector2 head2d = project_world_to_screen(Vector3(head3d.x, head3d.y, head3d.z + 5));

        Vector3 bottom3d = getplayerbone(skeletalmesh, 0);
        if (is_lobby_ent) {
            bottom3d = getplayerbone(skeletalmesh, 2);
            for (int foot : { 75, 82, 76, 83 }) {
                Vector3 p = getplayerbone(skeletalmesh, foot);
                if (p.z < bottom3d.z) bottom3d = p;
            }
        }

        static constexpr int SKEL_IDS[16] = {
            68, 66, 7, 2,
            9, 10, 11,
            38, 39, 40,
            71, 72, 75,
            78, 79, 82,
        };
        Vector2 skel2d[16];
        for (int b = 0; b < 16; b++)
            skel2d[b] = project_world_to_screen(getplayerbone(skeletalmesh, SKEL_IDS[b]));

        float meas_minx = 1e30f, meas_miny = 1e30f, meas_maxx = -1e30f, meas_maxy = -1e30f;
        auto include = [&](const Vector2& p) {
            if (p.x <= 0 || p.y <= 0) return;
            meas_minx = (std::min)(meas_minx, (float)p.x);
            meas_maxx = (std::max)(meas_maxx, (float)p.x);
            meas_miny = (std::min)(meas_miny, (float)p.y);
            meas_maxy = (std::max)(meas_maxy, (float)p.y);
        };
        include(head2d);
        for (const auto& p : skel2d) include(p);
        if (meas_maxx <= 0.0f) continue;

        float min_x = meas_minx, min_y = meas_miny, max_x = meas_maxx, max_y = meas_maxy;
        {
            auto& st = box_smooth[pawn_private];
            const float ref_h = meas_maxy - meas_miny;
            auto damp = [&](float cur, float measured) {
                float d = measured - cur;
                if (std::abs(d) > ref_h * 0.25f) return measured;
                const float max_step = (std::max)(2.0f, ref_h * 0.05f);
                d = std::clamp(d, -max_step, max_step);
                return cur + d * 0.35f;
            };
            if (st.maxx == 0.0f) {
                st = { meas_minx, meas_miny, meas_maxx, meas_maxy };
            } else {
                st.minx = damp(st.minx, meas_minx);
                st.miny = damp(st.miny, meas_miny);
                st.maxx = damp(st.maxx, meas_maxx);
                st.maxy = damp(st.maxy, meas_maxy);
            }
            min_x = st.minx;
            min_y = st.miny;
            max_x = st.maxx;
            max_y = st.maxy;
        }

        const float gap = ((std::max)(0.0f, max_y - min_y)) * (visuals.box_gap / 100.0f);
        ImVec2 topLeft(min_x - gap, min_y - gap);
        ImVec2 bottomRight(max_x + gap, max_y + gap);
        float box_height = (max_y - min_y) + 2.0f * gap;

        if (is_lobby_ent && box_height < 20.0f) continue;

        float distance = cache::local_camera.location.distance(bottom3d) / 100.0f;

        if (visuals.box) {
            bool visiblebox = is_lobby_ent ? true : is_visible(skeletalmesh);
            ImU32 col = visiblebox ? visuals.boxvis : visuals.boxinvis;
            DrawBox(draw_list, topLeft, bottomRight, col, visuals.box_thickness);
        }

        if (visuals.tracer) {
            bool visiblebox = is_lobby_ent ? true : is_visible(skeletalmesh);
            ImU32 col = visiblebox ? visuals.boxvis : visuals.boxinvis;
            const ImVec2 from(static_cast<float>(globals.ScreenXHALF), static_cast<float>(globals.ScreenY));
            const ImVec2 to((topLeft.x + bottomRight.x) * 0.5f, bottomRight.y);
            DrawSkelLine(draw_list, from, to, col, 1.0f);
        }

        if (visuals.showdistance) {
            const float dist_gap = (std::max)(4.0f, box_height * 0.04f);
            const Vector2 text_at((topLeft.x + bottomRight.x) * 0.5f, bottomRight.y + dist_gap);
            draw_distance(text_at, distance, ImColor(250, 250, 250, 250));
        }

        if (visuals.show_bot && PlayerState && is_bot(PlayerState)) {
            const ImVec2 at((topLeft.x + bottomRight.x) * 0.5f, topLeft.y - 16.0f);
            const ImVec2 size = ImGui::CalcTextSize("BOT");
            draw_list->AddText(ImVec2(at.x - size.x * 0.5f + 1.0f, at.y + 1.0f), IM_COL32(0, 0, 0, 255), "BOT");
            draw_list->AddText(ImVec2(at.x - size.x * 0.5f, at.y), IM_COL32(120, 200, 255, 255), "BOT");
        }

        if (visuals.skeleton) {
            bool visible = is_lobby_ent ? true : is_visible(skeletalmesh);
            ImU32 col = visible ? visuals.skeletonvis : visuals.skeletoninvis;

            static constexpr int LINKS[][2] = {
                { 0, 1 }, { 1, 2 }, { 2, 3 },
                { 1, 4 }, { 4, 5 }, { 5, 6 },
                { 1, 7 }, { 7, 8 }, { 8, 9 },
                { 3, 10 }, { 10, 11 }, { 11, 12 },
                { 3, 13 }, { 13, 14 }, { 14, 15 },
            };

            auto valid = [](const Vector2& bone) {
                return bone.x != 0 && bone.y != 0;
            };

            for (const auto& link : LINKS) {
                const Vector2& a = skel2d[link[0]];
                const Vector2& b = skel2d[link[1]];
                if (!valid(a) || !valid(b)) continue;
                DrawSkelLine(draw_list, ImVec2(a.x, a.y), ImVec2(b.x, b.y), col, visuals.box_thickness);
            }
        }

        if (visuals.chinese_hat) {
            bool visible = is_lobby_ent ? true : is_visible(skeletalmesh);
            ImU32 col = visible ? visuals.skeletonvis : visuals.skeletoninvis;
            draw_chinese_hat(draw_list, head3d, col);
        }
    }

    for (auto it = box_smooth.begin(); it != box_smooth.end(); ) {
        bool seen = false;
        for (const auto& ent : entities) {
            if (ent.pawn == it->first) { seen = true; break; }
        }
        if (seen) ++it;
        else it = box_smooth.erase(it);
    }
}

