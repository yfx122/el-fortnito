#pragma once

#include "../../sdk/sdk.h"
#include "../../Settings/settings.h"
#include "../input/input.h"
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace aimbot
{
    inline bool enabled = false;
    inline bool draw_fov = true;
    inline bool team_check = true;
    inline bool visibility_check = true;   
    inline float smooth = 0.15f;
    inline float fov = 80.0f;
    inline ImColor fov_color = ImColor(255, 40, 40, 180);
    inline int aim_key = VK_RBUTTON;
    inline int bone_index = 0;              
    inline bool humanization = false;
    inline float humanization_amount = 1.0f;
    inline bool prediction = true;          
    inline float prediction_strength = 1.0f; 
    inline float engine_gravity = 980.0f;   

    
    
    inline constexpr double fallback_bullet_speed_cm = 23900.0;
    
    
    inline constexpr double bullet_gravity_mps2 = 3.5;

    inline int current_bone()
    {
        switch (bone_index) {
        case 1: return 66;   
        case 2: return 7;    
        case 3: return 3;    
        case 4: return 2;    
        default: return 68;  
        }
    }

    
    
    inline const char* key_name_for(int vk)
    {
        switch (vk) {
        case VK_LBUTTON:  return "Left Mouse";
        case VK_RBUTTON:  return "Right Mouse";
        case VK_MBUTTON:  return "Middle Mouse";
        case VK_XBUTTON1: return "Mouse 4";
        case VK_XBUTTON2: return "Mouse 5";
        case VK_SHIFT:    return "Shift";
        case VK_LSHIFT:   return "LShift";
        case VK_RSHIFT:   return "RShift";
        case VK_CONTROL:  return "Ctrl";
        case VK_LCONTROL: return "LCtrl";
        case VK_RCONTROL: return "RCtrl";
        case VK_MENU:     return "Alt";
        case VK_LMENU:    return "LAlt";
        case VK_RMENU:    return "RAlt";
        default: break;
        }

        static char buf[32];
        UINT scan = MapVirtualKeyA(static_cast<UINT>(vk), MAPVK_VK_TO_VSC);
        switch (vk) {
        case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT:
        case VK_HOME: case VK_END: case VK_INSERT: case VK_DELETE:
        case VK_PRIOR: case VK_NEXT: case VK_SNAPSHOT:
            scan |= 0x100;
            break;
        default: break;
        }
        if (scan && GetKeyNameTextA(static_cast<LONG>(scan << 16) | 1, buf, sizeof(buf)) > 0) {
            return buf;
        }
        std::snprintf(buf, sizeof(buf), "VK_%02X", vk);
        return buf;
    }

    inline const char* key_name()
    {
        return key_name_for(aim_key);
    }

    
    
    
    
    inline double bullet_speed_cm()
    {
        const double fallback = fallback_bullet_speed_cm;

        const uintptr_t weapon = CachePointers.LocalWeapon;
        if (!weapon || !IsValidAddr(weapon)) {
            return fallback;
        }

        // 44.10 exposes projectile speed directly on the weapon.
        static std::uintptr_t cached_weapon{ 0 };
        static double cached_direct{ 0.0 };
        if (weapon != cached_weapon) {
            cached_weapon = weapon;
            const float direct = mem::Read1<float>(weapon + offsets::ProjectileSpeed);
            cached_direct = (std::isfinite(direct) && direct >= 5000.0f && direct <= 400000.0f)
                ? static_cast<double>(direct) : 0.0;
        }
        if (cached_direct > 0.0) {
            return cached_direct;
        }

        // Fallback: the weapon stat row, for builds where the direct field moves.
        static std::uintptr_t cached_itemdef{ 0 };
        static double cached_speed_cm{ 0.0 };

        const uintptr_t itemdef = mem::Read1<std::uintptr_t>(weapon + offsets::WeaponData);
        if (!itemdef || !IsValidAddr(itemdef)) {
            return fallback;
        }
        if (itemdef == cached_itemdef) {
            return cached_speed_cm > 0.0 ? cached_speed_cm : fallback;
        }
        cached_itemdef = itemdef;
        cached_speed_cm = 0.0;

        const uintptr_t table = mem::Read1<std::uintptr_t>(itemdef + offsets::WeaponStatHandle);
        const std::uint32_t row_name = mem::Read1<std::uint32_t>(itemdef + offsets::WeaponStatHandle + 8);
        if (!table || !IsValidAddr(table) || !row_name) {
            return fallback;
        }

        
        
        for (std::uintptr_t off = 0x30; off + sizeof(ue_tarray_header) <= 0x98; off += sizeof(std::uintptr_t))
        {
            const auto header = mem::Read1<ue_tarray_header>(table + off);
            if (!IsValidAddr(header.Data) || header.Count < 1 || header.Count > 4096 ||
                header.Max < header.Count || header.Max > 16384) {
                continue;
            }
            for (std::int32_t i = 0; i < header.Count; i++)
            {
                const std::uintptr_t elem = header.Data + static_cast<std::uintptr_t>(i) * 16;
                if (mem::Read1<std::uint32_t>(elem) != row_name) {
                    continue;
                }
                const uintptr_t row = mem::Read1<std::uintptr_t>(elem + 8);
                if (!row || !IsValidAddr(row)) {
                    continue;
                }
                const float v = mem::Read1<float>(row + offsets::WeaponProjectileVelocity);
                if (std::isfinite(v) && v >= 5000.0f && v <= 400000.0f) {
                    cached_speed_cm = static_cast<double>(v);
                    return cached_speed_cm;
                }
            }
        }
        return fallback;
    }

    
    
    
    
    
    
    inline Vector3 simulate_target_motion(const Vector3& pos, const Vector3& vel0,
                                          const Vector3& accel, std::uint8_t mode,
                                          float gravity_scale, float max_walk,
                                          float brake_walk, float brake_fall,
                                          double total)
    {
        Vector3 p = pos;
        Vector3 v = vel0;

        constexpr int steps = 12;
        const double dt = total / steps;
        const bool falling = (mode == 3);
        const bool walking = (mode == 1 || mode == 2);
        const double accel_h = std::hypot(accel.x, accel.y);

        for (int s = 0; s < steps; s++)
        {
            if (falling) {
                v.x += accel.x * dt;
                v.y += accel.y * dt;
                if (accel_h < 50.0 && brake_fall > 0.0f) {
                    const double hs = std::hypot(v.x, v.y);
                    if (hs > 0.0) {
                        const double ns = (std::max)(0.0, hs - static_cast<double>(brake_fall) * dt);
                        v.x *= ns / hs;
                        v.y *= ns / hs;
                    }
                }
                v.z -= static_cast<double>(engine_gravity) * gravity_scale * dt;
            }
            else if (walking) {
                v.x += accel.x * dt;
                v.y += accel.y * dt;
                double hs = std::hypot(v.x, v.y);
                if (accel_h < 50.0 && brake_walk > 0.0f && hs > 0.0) {
                    const double ns = (std::max)(0.0, hs - static_cast<double>(brake_walk) * dt);
                    v.x *= ns / hs;
                    v.y *= ns / hs;
                    hs = ns;
                }
                if (max_walk > 0.0f && hs > max_walk) {
                    const double k = static_cast<double>(max_walk) / hs;
                    v.x *= k;
                    v.y *= k;
                }
            }
            else {
                v.x += accel.x * dt;
                v.y += accel.y * dt;
                v.z += accel.z * dt;
            }

            p.x += v.x * dt;
            p.y += v.y * dt;
            p.z += v.z * dt;
        }
        return p;
    }

    
    
    
    inline Vector3 predict_bone(uintptr_t pawn, const Vector3& pos)
    {
        if (!prediction) return pos;

        const uintptr_t movement = mem::Read1<uintptr_t>(pawn + offsets::CharacterMovement);
        if (!movement || !IsValidAddr(movement)) return pos;

        const Vector3 vel = mem::Read1<Vector3>(movement + offsets::Velocity);
        const Vector3 accel = mem::Read1<Vector3>(movement + offsets::Acceleration);
        float gscale = mem::Read1<float>(movement + offsets::GravityScale);
        const uint8_t mode = mem::Read1<uint8_t>(movement + offsets::MovementMode);
        float max_walk = mem::Read1<float>(movement + offsets::MaxWalkSpeed);
        float brake_walk = mem::Read1<float>(movement + offsets::BrakingDecelerationWalking);
        float brake_fall = mem::Read1<float>(movement + offsets::BrakingDecelerationFalling);

        if (!std::isfinite(vel.x) || !std::isfinite(vel.y) || !std::isfinite(vel.z) ||
            !std::isfinite(accel.x) || !std::isfinite(accel.y) || !std::isfinite(accel.z)) {
            return pos;
        }
        if (!std::isfinite(gscale) || gscale <= 0.0f || gscale > 10.0f) gscale = 1.0f;
        if (!std::isfinite(max_walk) || max_walk <= 0.0f || max_walk > 10000.0f) max_walk = 0.0f;
        if (!std::isfinite(brake_walk) || brake_walk < 0.0f || brake_walk > 100000.0f) brake_walk = 0.0f;
        if (!std::isfinite(brake_fall) || brake_fall < 0.0f || brake_fall > 100000.0f) brake_fall = 0.0f;

        const double speed_cm = bullet_speed_cm();
        if (!(speed_cm > 0.0)) return pos;

        double latency = 0.0;
        if (CachePointers.PlayerState && IsValidAddr(CachePointers.PlayerState)) {
            const std::uint8_t compressed = mem::Read1<std::uint8_t>(
                CachePointers.PlayerState + offsets::CompressedPing);
            latency = (std::min)(static_cast<double>(compressed) * 4.0 / 1000.0 * 0.5, 0.5);
        }

        const Vector3& cam = cache::local_camera.location;

        const double strength = std::isfinite(prediction_strength)
            ? static_cast<double>((std::clamp)(prediction_strength, 0.0f, 3.0f)) : 1.0;

        double flight = cam.distance(pos) / speed_cm;
        Vector3 result = pos;
        for (int i = 0; i < 4; i++) {
            result = simulate_target_motion(pos, vel, accel, mode, gscale,
                                             max_walk, brake_walk, brake_fall,
                                             (flight + latency) * strength);
            flight = cam.distance(result) / speed_cm;
        }

        
        result.z += bullet_gravity_mps2 * 100.0 * flight * flight * 0.5 * strength;
        return result;
    }

    inline float wrap_angle(float a)
    {
        while (a > 180.0f) a -= 360.0f;
        while (a < -180.0f) a += 360.0f;
        return a;
    }

    
    
    inline bool target_visible(uintptr_t mesh)
    {
        return is_visible_mesh(mesh);
    }

    
    
    inline void run()
    {
        if (!enabled) return;
        if ((GetAsyncKeyState(aim_key) & 0x8000) == 0) return;

        const uintptr_t pc = CachePointers.PlayerController;
        if (!pc) return;

        const uintptr_t world = CachePointers.UWorld;
        if (!world) return;

        const float cx = static_cast<float>(globals.ScreenXHALF);
        const float cy = static_cast<float>(globals.ScreenYHALF);

        const uintptr_t game_state = mem::Read1<uintptr_t>(world + offsets::GameState);
        if (!game_state) return;

        const uintptr_t player_array = mem::Read1<uintptr_t>(game_state + offsets::PlayerArray);
        const int player_count = mem::Read1<int>(game_state + (offsets::PlayerArray + sizeof(uintptr_t)));
        if (!player_array || player_count < 1 || player_count > 200) return;

        float best = fov;
        Vector3 best_bone{ 0, 0, 0 };
        bool have_target = false;

        for (int i = 0; i < player_count; i++) {
            const uintptr_t player_state = mem::Read1<uintptr_t>(player_array + i * sizeof(uintptr_t));
            if (!player_state) continue;

            const uintptr_t pawn = mem::Read1<uintptr_t>(player_state + offsets::PawnPrivate);
            if (!pawn || pawn == CachePointers.AcknownledgedPawn) continue;

            
            const uint8_t dying = mem::Read1<uint8_t>(pawn + offsets::Dying);
            const uint8_t played = mem::Read1<uint8_t>(pawn + offsets::PlayedDying);
            if (((dying >> 1) & 1) || (played & 1)) continue;

            if (team_check && CachePointers.TeamIndex >= 0 &&
                mem::Read1<char>(player_state + offsets::TeamIndex) == CachePointers.TeamIndex)
                continue;

            const uintptr_t mesh = mem::Read1<uintptr_t>(pawn + offsets::Mesh);
            if (!mesh) continue;
            if (visibility_check && !target_visible(mesh)) continue;

            Vector3 bone = getplayerbone(mesh, current_bone());
            bone = predict_bone(pawn, bone);

            const Vector2 screen = project_world_to_screen(bone);
            if (screen.x == 0 && screen.y == 0) continue;

            const float dx = static_cast<float>(screen.x) - cx;
            const float dy = static_cast<float>(screen.y) - cy;
            const float dist = sqrtf(dx * dx + dy * dy);
            if (dist < best) {
                best = dist;
                best_bone = bone;
                have_target = true;
            }
        }

        if (!have_target) return;

        const Vector3& cam = cache::local_camera.location;
        const double dx = best_bone.x - cam.x;
        const double dy = best_bone.y - cam.y;
        const double dz = best_bone.z - cam.z;
        const double horiz = sqrt(dx * dx + dy * dy);

        const float want_yaw = static_cast<float>(std::atan2(dy, dx) * (180.0 / M_PI));
        const float want_pitch = static_cast<float>(std::atan2(dz, horiz) * (180.0 / M_PI));

        float factor = smooth;
        float wobble_x = 0.f, wobble_y = 0.f;
        if (humanization) {
            const float t = static_cast<float>(GetTickCount() & 0xFFFF) * 0.001f;
            factor *= 0.85f + 0.15f * sinf(t * 1.7f);
            wobble_x = sinf(t * 2.3f) * humanization_amount;
            wobble_y = cosf(t * 1.9f) * humanization_amount;
        }

        
        
        const uintptr_t rot_addr = pc + offsets::ControlRotation;
        const FRotatorD current = mem::Read1<FRotatorD>(rot_addr);
        if (!std::isfinite(current.pitch) || !std::isfinite(current.yaw) ||
            std::fabs(current.pitch) > 90.0 || std::fabs(current.yaw) > 400.0)
            return; // stale ControlRotation; never write garbage into the input path
        const float cur_pitch = static_cast<float>(current.pitch);
        const float cur_yaw = static_cast<float>(current.yaw);

        const float delta_yaw = wrap_angle(want_yaw - cur_yaw) * factor + wobble_x;
        const float delta_pitch = wrap_angle(want_pitch - cur_pitch) * factor + wobble_y;

        input::add_mouse_deltas(pc, { delta_yaw, delta_pitch });
    }

    inline void thread()
    {
        while (true) {
            run();
            Sleep(1);
        }
    }
}
