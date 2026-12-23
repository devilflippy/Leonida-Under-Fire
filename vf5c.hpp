#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace fps_assist::vf5c {
using U32 = std::uint32_t;
using U64 = std::uint64_t;
// Inventory references pack the generation directly after the 17-bit slot.
// Entity IDs insert five pool-type bits before that generation.
constexpr bool same_object(U32 ref, U32 entity) noexcept {
    return (ref & 0x1ffffu) != 0x1ffffu && (entity & 0x3e0000u) == 0x80000u
        && (entity & 0x1ffffu) == (ref & 0x1ffffu) && (entity >> 22) == (ref >> 17);
}
struct Instance {
    U64 first{}, second{};
    bool matches(U32 type, U64 a, U64 b) const noexcept {
        return type == 0xedda1bf8u && first && second && first == a && second == b;
    }
};

// Measured in weapon space, not screen pixels. The aperture is integral
// to the Duke carry handle. WAP_Sight_R is an unused socket on this build.
constexpr float aperture_z = 0.035501f;
constexpr float eye_z = 0.093276f;
constexpr float handle_z = 0.081218f;
constexpr float handle_y = -0.000303f;
constexpr float drop = handle_z + aperture_z - eye_z;
constexpr U32 handle_bone = 0x03703954u; // AAP_Handle
constexpr U32 handle_layout = 0xcb4c8675u;
constexpr U32 front_bone = 0x500a8512u; // AAP_Sight_F
constexpr U32 front_layout = 0x9ec517d2u;
constexpr U32 stock_rear_bone = 0x4addfab9u;
constexpr U32 stock_rear_layout = 0x68190c19u;
constexpr U32 full_vf5c = 0x9b877501u;
constexpr U32 compact_vf5c = 0xedda1bf8u;
// In the reference screenshot the tip sits about 35 px below the impact.
// Fine adjustment from the field comparison at 4.2 mm and 4.7 mm.
constexpr float front_rise = 0.0045f;
constexpr U32 max_bones = 160;
constexpr U32 invalid = 0xffffffffu;
constexpr float transition_ms = 160.0f;
inline float blend(U64 elapsed) noexcept {
    if (elapsed >= 160) return 1.0f;
    const auto t = static_cast<float>(elapsed) / transition_ms;
    return t * t * (3.f - 2.f * t);
}

struct Matrix {
    float row[3][4];
};
static_assert(sizeof(Matrix) == 48);

inline bool within_tolerance(float a, float b) noexcept { return std::abs(a - b) < 0.00005f; }

inline bool rigid_axis_aligned(const Matrix& m) noexcept {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            if (!within_tolerance(m.row[r][c], r == c ? 1.f : 0.f)) return false;
    return true;
}

inline bool raise_front_sight(void* buffer, float amount, bool stock_sights = false) noexcept {
    if (!buffer || !(amount > 0 && amount <= 1)) return false;
    Matrix m;
    std::memcpy(&m, buffer, sizeof(m));
    const bool compact = within_tolerance(m.row[0][3], 0.179118f);
    const bool full = stock_sights && within_tolerance(m.row[0][3], 0.265579f);
    if (!rigid_axis_aligned(m) || (!compact && !full) ||
        !within_tolerance(m.row[1][3], -0.000002f) ||
        !within_tolerance(m.row[2][3], 0.065487f)) return false;
    const float rise = stock_sights ? (full ? 0.0038f : 0.0043f) : front_rise;
    const float z = 0.065487f + rise * amount;
    std::memcpy(static_cast<std::byte*>(buffer) + offsetof(Matrix, row[2][3]), &z, sizeof(z));
    return true;
}

// Only accept the measured rigid attachment, with its original transform.
// Assign from the baseline so an already modified palette can never drift.
inline bool adjust(void* buffer, U32 count, U32 index, float amount) noexcept {
    if (!buffer || count > max_bones || index >= count || !(amount > 0 && amount <= 1)) return false;
    auto* entry = static_cast<std::byte*>(buffer) + sizeof(Matrix) * index;
    Matrix m;
    std::memcpy(&m, entry, sizeof(m));
    if (!within_tolerance(m.row[0][3], 0.018465f) || !within_tolerance(m.row[1][3], handle_y) ||
        !within_tolerance(m.row[2][3], handle_z)) return false;
    if (!rigid_axis_aligned(m)) return false;
    const float y = handle_y * (1.f - amount);
    const float z = handle_z - drop * amount;
    std::memcpy(entry + 28, &y, sizeof(y));
    std::memcpy(entry + 44, &z, sizeof(z));
    return true;
}
}
