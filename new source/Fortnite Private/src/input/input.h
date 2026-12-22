#pragma once

#include "../../sdk/sdk.h"
#include "../../Settings/settings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cwchar>
#include <utility>




namespace input
{
    
    struct vector2f {
        float x, y;
    };

    
    
    struct fkey {
        std::int32_t key_name;
        std::uintptr_t detail;
        std::uint8_t pad_0[0x8];
    };
    static_assert(sizeof(fkey) == 0x18, "FKey must be 0x18 bytes");

    
    template <typename T>
    struct tarray {
        std::uintptr_t data_ptr;
        std::int32_t count;
        std::int32_t capacity_val;

        bool valid() const {
            return data_ptr >= 0x10000 && count >= 0 &&
                   count <= capacity_val && capacity_val <= 1000000;
        }
        std::uint32_t size() const { return static_cast<std::uint32_t>(count); }
        std::uint32_t capacity() const { return static_cast<std::uint32_t>(capacity_val); }
        std::uintptr_t data() const { return data_ptr; }

        T at(std::uint32_t index) const {
            return mem::Read1<T>(data_ptr + index * sizeof(T));
        }
    };

    
    struct fkeystate {
        Vector3 raw_value;                           
        Vector3 value;                               
        float last_up_down_transition_time;          
        std::uint8_t flags;                          
        std::uint8_t sample_count_accumulator;       
        std::uint8_t pad_0[2];                       
        tarray<std::uint32_t> event_counts[5];       
        tarray<std::uint32_t> event_accumulator[5];  
        Vector3 raw_value_accumulator;               
    };
    static_assert(sizeof(fkeystate) == 0xF0, "FKeyState must be 0xF0 bytes");
    static_assert(offsetof(fkeystate, raw_value_accumulator) == 0xD8, "raw_value_accumulator offset changed");
    static_assert(offsetof(fkeystate, event_accumulator) == 0x88, "event_accumulator offset changed");
    static_assert(offsetof(fkeystate, sample_count_accumulator) == 0x35, "sample_count_accumulator offset changed");

    
    struct fname {
        std::int32_t id;
    };

    enum class epaired_axis : std::uint8_t { unpaired, x, y, z };
    enum class einput_axis_type : std::uint8_t { none, button, axis_1d, axis_2d, axis_3d };

    struct fkey_details {
        fkey key;                              
        epaired_axis paired_axis;              
        fkey paired_axis_key;                  
        fkey virtual_key_value;                
        fname menu_category;                   

        std::uint8_t is_modifier_key : 1;
        std::uint8_t is_gamepad_key : 1;
        std::uint8_t is_touch : 1;
        std::uint8_t is_mouse_button : 1;
        std::uint8_t is_bindable_in_blueprints : 1;
        std::uint8_t should_update_axis_without_samples : 1;
        std::uint8_t is_bindable_to_actions : 1;
        std::uint8_t is_deprecated : 1;
        std::uint8_t is_virtual : 1;
        std::uint8_t is_gesture : 1;

        einput_axis_type axis_type;            
        std::uint8_t pad_0[1];                 
        std::uintptr_t long_display_name;      
        std::uint8_t pad_1[0x10];              
        std::uintptr_t short_display_name;     
        std::uint8_t pad_2[0x10];              
    };

    
    inline void write_accumulator(const std::uintptr_t address, const float delta)
    {
        const auto state = mem::Read1<fkeystate>(address);

        std::uint32_t max_event{ 0 };
        for (std::uint32_t index{ 0 }; index < 5; index++)
        {
            const auto& counts = state.event_counts[index];
            if (counts.valid() && counts.size() > 0) {
                max_event = (std::max)(max_event, counts.at(counts.size() - 1));
            }

            const auto& accumulator = state.event_accumulator[index];
            if (accumulator.valid() && accumulator.size() > 0) {
                max_event = (std::max)(max_event, accumulator.at(accumulator.size() - 1));
            }
        }

        const double edge_value = state.value.x;
        const std::uint32_t event_slot = edge_value == 0.0 ? 0u : (delta == 0.f ? 1u : 2u);

        auto accumulator = state.raw_value_accumulator;
        accumulator.x += static_cast<double>(delta);

        mem::Write1<Vector3>(address + offsetof(fkeystate, raw_value_accumulator), accumulator);
        mem::Write1<std::uint8_t>(address + offsetof(fkeystate, sample_count_accumulator),
                                  static_cast<std::uint8_t>(state.sample_count_accumulator + 1));

        const auto& target = state.event_accumulator[event_slot];
        if (target.size() < target.capacity() && IsValidAddr(target.data()))
        {
            mem::Write1<std::uint32_t>(target.data() + target.size() * sizeof(std::uint32_t),
                                       max_event + 1);
            mem::Write1<std::uint32_t>(address + offsetof(fkeystate, event_accumulator) +
                                       event_slot * 0x10 + 0x8,
                                       target.size() + 1);
        }
    }

    inline bool fetch_display_name(const std::uintptr_t display_data_pointer,
                                   std::array<wchar_t, 32>& out)
    {
        if (!IsValidAddr(display_data_pointer)) {
            return false;
        }
        const auto string_pointer = mem::Read1<std::uintptr_t>(display_data_pointer + 0x20);
        if (!IsValidAddr(string_pointer)) {
            return false;
        }
        if (!mem::ReadBlock<wchar_t>(string_pointer, out.data(), out.size() - 1)) {
            return false;
        }
        out.back() = 0;
        return true;
    }

    inline bool entry_display_name(const std::uintptr_t key_detail,
                                   std::array<wchar_t, 32>& out)
    {
        
        
        for (const std::size_t name_offset : {
                 offsetof(fkey_details, long_display_name), std::size_t{ 0x60 } })
        {
            const auto display_pointer = mem::Read1<std::uintptr_t>(key_detail + name_offset);
            if (fetch_display_name(display_pointer, out)) {
                return true;
            }
        }
        return false;
    }

    
    inline bool resolve_mouse_from_map(const tarray<std::uintptr_t>& map,
                                       std::uintptr_t& mouse_x,
                                       std::uintptr_t& mouse_y)
    {
        mouse_x = 0;
        mouse_y = 0;
        if (!map.valid()) {
            return false;
        }

        for (std::uint32_t i{ 0 }; i < map.size(); i++)
        {
            const std::uintptr_t pair_address = map.data() +
                i * (sizeof(fkey) + sizeof(fkeystate));
            if (!IsValidAddr(pair_address)) {
                continue;
            }

            const auto key = mem::Read1<fkey>(pair_address);
            if (!key.key_name || !IsValidAddr(key.detail)) {
                continue;
            }

            std::array<wchar_t, 32> display_name{};
            if (!entry_display_name(key.detail, display_name)) {
                continue;
            }

            if (std::wcsstr(display_name.data(), L"Mouse X")) {
                mouse_x = pair_address + sizeof(fkey);
            }
            else if (std::wcsstr(display_name.data(), L"Mouse Y")) {
                mouse_y = pair_address + sizeof(fkey);
            }

            if (mouse_x && mouse_y) {
                return true;
            }
        }

        
        
        
        
        
        struct paired_cand {
            std::uintptr_t addr;
            std::int32_t key_name;
            std::int32_t paired_key_name;
        };
        std::vector<paired_cand> cand_xs, cand_ys;

        for (std::uint32_t i{ 0 }; i < map.size(); i++)
        {
            const std::uintptr_t pair_address = map.data() +
                i * (sizeof(fkey) + sizeof(fkeystate));
            if (!IsValidAddr(pair_address)) {
                continue;
            }

            const auto key = mem::Read1<fkey>(pair_address);
            if (!key.key_name || !IsValidAddr(key.detail)) {
                continue;
            }

            const auto paired = mem::Read1<std::uint8_t>(
                key.detail + offsetof(fkey_details, paired_axis));
            if (paired != 1 && paired != 2) {
                continue;
            }
            if (mem::Read1<std::uint8_t>(key.detail + offsetof(fkey_details, axis_type)) != 2) {
                continue;
            }
            const std::size_t bitfield_off =
                offsetof(fkey_details, menu_category) + sizeof(fname);
            const auto flags_byte = mem::Read1<std::uint8_t>(key.detail + bitfield_off);
            if (flags_byte & 0x06) {
                continue;
            }

            const auto paired_key_name = mem::Read1<std::int32_t>(
                key.detail + offsetof(fkey_details, paired_axis_key));
            const paired_cand cand{ pair_address + sizeof(fkey), key.key_name, paired_key_name };
            if (paired == 1) {
                cand_xs.push_back(cand);
            }
            else {
                cand_ys.push_back(cand);
            }
        }

        bool paired_found{ false };
        for (const auto& cx : cand_xs)
        {
            for (const auto& cy : cand_ys)
            {
                if (cx.paired_key_name == cy.key_name &&
                    cy.paired_key_name == cx.key_name)
                {
                    mouse_x = cx.addr;
                    mouse_y = cy.addr;
                    paired_found = true;
                    break;
                }
            }
            if (paired_found) {
                break;
            }
        }
        if (!paired_found && cand_xs.size() == 1 && cand_ys.size() == 1) {
            mouse_x = cand_xs.front().addr;
            mouse_y = cand_ys.front().addr;
            paired_found = true;
        }

        if (paired_found) {
            return true;
        }

        if (!mouse_x && cand_xs.size() == 1) {
            mouse_x = cand_xs.front().addr;
        }
        if (!mouse_y && cand_ys.size() == 1) {
            mouse_y = cand_ys.front().addr;
        }
        return mouse_x && mouse_y;
    }

    
    
    
    
    inline bool add_mouse_deltas(const std::uintptr_t player_controller,
                                 const std::pair<float, float>& deltas)
    {
        if (deltas.first == 0.f && deltas.second == 0.f) {
            return false;
        }

        static std::uintptr_t cached_player_input{ 0 };
        static std::uintptr_t cached_map_data{ 0 };
        static std::uintptr_t cached_mouse_x{ 0 };
        static std::uintptr_t cached_mouse_y{ 0 };

        const auto player_input = mem::Read1<std::uintptr_t>(player_controller + offsets::PlayerInput);
        if (!IsValidAddr(player_input)) {
            return false;
        }

        if (player_input != cached_player_input) {
            cached_player_input = player_input;
            cached_map_data = 0;
            cached_mouse_x = 0;
            cached_mouse_y = 0;
        }

        const auto key_state_map = mem::Read1<tarray<std::uintptr_t>>(
            player_input + offsets::InvertedAxis + 0x40);
        if (key_state_map.data() != cached_map_data) {
            cached_map_data = key_state_map.data();
            cached_mouse_x = 0;
            cached_mouse_y = 0;
        }

        if (!cached_mouse_x || !cached_mouse_y) {
            std::uintptr_t mouse_x{ 0 }, mouse_y{ 0 };
            if (!resolve_mouse_from_map(key_state_map, mouse_x, mouse_y)) {
                return false;
            }
            cached_mouse_x = mouse_x;
            cached_mouse_y = mouse_y;
        }

        constexpr float multiplier{ 4.f };
        const auto scale = mem::Read1<vector2f>(player_controller + offsets::InputYawScale);

        // A stale InputYawScale offset reads garbage here and flings the mouse.
        if (!std::isfinite(scale.x) || !std::isfinite(scale.y) ||
            scale.x == 0.f || std::fabs(scale.x) > 100.f || std::fabs(scale.y) > 100.f) {
            return false;
        }

        const auto snapped_x = std::clamp(std::round(deltas.first * scale.x * multiplier), -500.f, 500.f);
        const auto snapped_y = std::clamp(std::round(deltas.second * -scale.y * multiplier), -500.f, 500.f);

        bool wrote{ false };
        if (snapped_x != 0.f) {
            write_accumulator(cached_mouse_x, snapped_x);
            wrote = true;
        }
        if (snapped_y != 0.f) {
            write_accumulator(cached_mouse_y, snapped_y);
            wrote = true;
        }
        return wrote;
    }

} 
