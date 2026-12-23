#pragma once
#include <cmath>
#include <cstdint>

namespace fps_assist {
constexpr bool shoulder_reticle(bool enabled, bool free_aim, bool sights) {
    return enabled && free_aim && !sights;
}

inline constexpr std::uint32_t optic_reticle_type = 0x94638209;
inline constexpr std::uint32_t resting_reticle_type = 0x113FFFBE;

constexpr std::uint32_t native_shoulder_type(std::uint32_t weapon_type, std::uint32_t selected_type) {
    // The chooser starts with the weapon's normal type and may replace it with
    // the shared optic type. A zero or resting type is not an aiming reticle.
    if (selected_type == optic_reticle_type && weapon_type != 0 && weapon_type != resting_reticle_type)
        return weapon_type;
    return selected_type;
}

struct AimState {
    bool prefer_sights = true;
    bool switched_this_aim = false;
    bool previously_aiming = false;
    bool previous_sights = false;
    bool manual_pending = false;
    bool manual_before = false;
    double manual_until = 0;
    double aim_started = 0;
    std::uint32_t weapon = 0;

    void leave_aim() {
        previously_aiming = false;
        switched_this_aim = false;
        manual_pending = false;
    }

    // Returns at most one toggle on aim entry, after the camera settles.
    bool tick(double time, std::uint32_t current_weapon, bool aiming, bool sights, bool manual, bool camera_settled = true) {
        if (!aiming) {
            leave_aim();
            return false;
        }
        const bool same_aim = previously_aiming && current_weapon == weapon;
        if (!same_aim) {
            leave_aim();
            aim_started = time;
        }
        if (manual) {
            manual_before = same_aim && previous_sights;
            manual_pending = true;
            manual_until = time + 0.45;
            switched_this_aim = true;
        }
        if (manual_pending) {
            if (time > manual_until) {
                manual_pending = false;
            } else if (sights != manual_before) {
                prefer_sights = sights;
                manual_pending = false;
            }
        }
        previously_aiming = true;
        previous_sights = sights;
        weapon = current_weapon;
        if (switched_this_aim || !camera_settled || time - aim_started < 0.045) return false;
        switched_this_aim = true;
        return sights != prefer_sights;
    }
};

inline bool valid_fov(float degrees) {
    return std::isfinite(degrees) && degrees >= 2.0f && degrees <= 140.0f;
}

inline bool shoulder_fov(float gameplay) {
    // The fitted optics tested here settle at about 40 degrees in shoulder
    // aim. Their confirmed optical modes settle at 21–36.5 degrees.
    return valid_fov(gameplay) && gameplay >= 38.5f;
}

// The game's scope field uses -1 when no weapon-specific profile exists.
inline constexpr float stock_scope_spread = 0.01f;
inline constexpr std::uint64_t precision_transition_ms = 220;

inline float precision_aim_spread(float normal, float scope, std::uint64_t elapsed) {
    if (!std::isfinite(normal) || normal <= 0 || !std::isfinite(scope)) return normal;
    const float target = scope == -1.0f ? stock_scope_spread : scope;
    if (target < 0 || target >= normal) return normal;
    if (elapsed >= precision_transition_ms) return target;
    const float t = float(elapsed) / float(precision_transition_ms);
    const float blend = t * t * (3.0f - 2.0f * t);
    return normal + (target - normal) * blend;
}

struct AimSettling {
    double started{}, stable_since{}, next_sample{};
    float gameplay{}, rendered{};
    bool sampled{}, stable{};
    void begin(double now) {
        *this = {};
        started = now;
        next_sample = now;
    }
    bool wants_sample(double now) const { return !stable && now >= next_sample; }
    bool update(double now, float gameplay_fov, float rendered_fov) {
        next_sample = now + 0.035;
        if (!valid_fov(gameplay_fov) || !valid_fov(rendered_fov)) {
            sampled = false;
            return false;
        }
        if (!sampled || std::abs(gameplay_fov - gameplay) > 0.18f || std::abs(rendered_fov - rendered) > 0.18f) {
            stable_since = now;
            gameplay = gameplay_fov;
            rendered = rendered_fov;
            sampled = true;
        }
        stable = now - started >= 0.25 && now - stable_since >= 0.12;
        return stable;
    }
};

inline float zoom_ratio(float current, float reference) {
    if (!valid_fov(current) || !valid_fov(reference)) return 1.0f;
    constexpr float half_degrees_to_radians = 0.00872664626f;
    return std::tan(current * half_degrees_to_radians) / std::tan(reference * half_degrees_to_radians);
}
}
