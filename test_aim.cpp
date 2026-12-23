#include "aim_state.hpp"
#include "vf5c.hpp"
#include "sling_aim.hpp"
#include <cassert>

int main() {
    {
        using namespace fps_assist::sling;
        static_assert(current(context(0, 100), 110) == 0);
        static_assert(current(context(42, 100), 189) == 42);
        static_assert(current(context(42, 100), 190) == 0);
        static_assert(current(context(0xff001122, 0xfffffff0), 0x100000001) == 0xff001122);
        static_assert(only_carried(0x1481376, 0x1481376, 0x1ffff));
        static_assert(!only_carried(0x1481376, 0x1081376, 0x1ffff));
        static_assert(!only_carried(0x1481376, 0x1481376, 0x108135f));
        static_assert(!only_carried(0x1ffff, 0x1ffff, 0x1ffff));
    }
    {
        using namespace fps_assist::vf5c;
        static_assert(same_object(0x817d4, 0x10817d4));
        static_assert(same_object(0xa03ef, 0x14803ef));
        static_assert(!same_object(0xa03ef, 0x10803ef));
        static_assert(!same_object(0xa03ef, 0x14803ee));
        static_assert(!same_object(0xa03ef, 0x14603ef));
        const Instance copy{100, 200};
        assert(copy.matches(0xedda1bf8u, 100, 200));
        assert(!copy.matches(0xedda1bf8u, 100, 201));
        assert(!copy.matches(1, 100, 200));
        assert(!Instance{}.matches(0xedda1bf8u, 0, 0));
        Matrix frames[73]{};
        const Matrix original{{{1,0,0,0.018465f},{0,1,0,handle_y},{0,0,1,handle_z}}};
        frames[60] = original;
        frames[59] = original;
        frames[61] = original;
        assert(!adjust(frames, 73, 60, blend(0)));
        assert(!adjust(frames, 73, invalid, 1));
        assert(!adjust(frames, 60, 60, 1));
        assert(!adjust(frames, 73, 12, 1));
        assert(!adjust(nullptr, 73, 60, 1));
        assert(adjust(frames, 73, 60, blend(80)));
        assert(within_tolerance(frames[60].row[2][3], handle_z - drop / 2));
        frames[60] = original;
        assert(adjust(frames, 73, 60, blend(220)));
        assert(!adjust(frames, 73, 60, 1));
        assert(within_tolerance(frames[60].row[2][3] + aperture_z, eye_z));
        assert(frames[60].row[1][3] == 0.f);
        assert(frames[60].row[0][3] == original.row[0][3]);
        assert(!std::memcmp(&frames[59], &original, sizeof(Matrix)));
        assert(!std::memcmp(&frames[61], &original, sizeof(Matrix)));
        Matrix front{{{1,0,0,0.179118f},{0,1,0,-0.000002f},{0,0,1,0.065487f}}};
        assert(!raise_front_sight(&frames[59], 1));
        assert(raise_front_sight(&front, 1));
        assert(within_tolerance(front.row[2][3], 0.065487f + front_rise));
        assert(!raise_front_sight(&front, 1));
        Matrix full{{{1,0,0,0.265579f},{0,1,0,-0.000002f},{0,0,1,0.065487f}}};
        assert(!raise_front_sight(&full, 1));
        assert(raise_front_sight(&full, 1, true));
        assert(within_tolerance(full.row[2][3], 0.069287f));
        Matrix compact{{{1,0,0,0.179118f},{0,1,0,-0.000002f},{0,0,1,0.065487f}}};
        assert(raise_front_sight(&compact, 1, true));
        assert(within_tolerance(compact.row[2][3], 0.069787f));
        const auto scale = 720.0 / std::tan(18.25 * 3.141592653589793 / 360.0);
        const auto depth = 0.26377 + 0.018465 - 0.080574;
        assert(std::abs(720 - scale * drop / depth - 199) < 2);
        assert(std::abs(720 - scale * (frames[60].row[2][3] + aperture_z - eye_z) / depth - 720) < 0.1);
    }
    static_assert(fps_assist::shoulder_reticle(true, true, false));
    static_assert(!fps_assist::shoulder_reticle(true, false, false));
    static_assert(!fps_assist::shoulder_reticle(true, true, true));
    static_assert(!fps_assist::shoulder_reticle(false, true, false));
    using fps_assist::native_shoulder_type;
    using fps_assist::optic_reticle_type;
    static_assert(native_shoulder_type(0x797EF586, optic_reticle_type) == 0x797EF586);
    static_assert(native_shoulder_type(0xB56E9E7A, optic_reticle_type) == 0xB56E9E7A);
    static_assert(native_shoulder_type(0x797EF586, 0xB56E9E7A) == 0xB56E9E7A);
    static_assert(native_shoulder_type(0, optic_reticle_type) == optic_reticle_type);
    static_assert(native_shoulder_type(fps_assist::resting_reticle_type, optic_reticle_type) == optic_reticle_type);
    assert(fps_assist::shoulder_fov(39.966f));
    assert(!fps_assist::shoulder_fov(36.491f));
    assert(!fps_assist::shoulder_fov(21.126f));
    assert(fps_assist::shoulder_fov(53.862f));
    assert(fps_assist::shoulder_fov(50.386f));
    assert(fps_assist::shoulder_fov(47.0f));
    assert(!fps_assist::shoulder_fov(0));
    using fps_assist::precision_aim_spread;
    assert(precision_aim_spread(1.8f, -1.0f, 0) == 1.8f);
    assert(std::abs(precision_aim_spread(1.8f, -1.0f, 110) - 0.905f) < 0.0001f);
    assert(precision_aim_spread(1.8f, -1.0f, 220) == fps_assist::stock_scope_spread);
    assert(precision_aim_spread(1.8f, 0.05f, 221) == 0.05f);
    assert(precision_aim_spread(0.01f, 0.05f, 220) == 0.01f);
    assert(precision_aim_spread(1.8f, -2.0f, 220) == 1.8f);
    fps_assist::AimState state;
    assert(!state.tick(0, 1, false, false, false));
    assert(!state.tick(1.0, 1, true, false, false));
    assert(state.tick(1.1, 1, true, false, false)); // First aim requests sights once.
    assert(!state.tick(1.2, 1, true, true, false));
    assert(!state.tick(1.3, 1, true, true, true));   // User requests shoulder mode.
    assert(!state.tick(1.4, 1, true, false, false));
    assert(!state.prefer_sights);
    state.leave_aim();
    assert(!state.tick(2.0, 2, true, false, false)); // Different weapon, same preference.
    assert(!state.tick(2.1, 2, true, false, false));
    assert(!state.tick(2.2, 2, true, false, true));
    assert(!state.tick(2.8, 2, true, true, false));  // Ignore unsolicited late changes.
    assert(!state.prefer_sights);
    state.leave_aim();
    assert(!state.tick(3.0, 2, true, true, false));  // Game entered ADS on its own.
    assert(state.tick(3.1, 2, true, true, false));   // One automatic return to shoulder.
    assert(!state.tick(3.2, 2, true, false, false));
    assert(!state.tick(3.3, 2, true, true, true));   // Fast input and camera transition.
    assert(state.prefer_sights);
    assert(!state.tick(3.4, 2, true, true, false));
    state.leave_aim();
    assert(state.prefer_sights);
    const auto x = fps_assist::zoom_ratio(35, 70);
    const auto y = fps_assist::zoom_ratio(14, 70);
    assert(std::abs(x - 0.4503f) < 0.002f);
    assert(y > 0 && y < x);
    assert(fps_assist::zoom_ratio(0, 70) == 1.0f);
    assert(fps_assist::zoom_ratio(70, 70) == 1.0f);
    fps_assist::AimSettling settling;
    fps_assist::AimState held;
    settling.begin(10.0);
    assert(!settling.update(10.0, 53.8f, 67.5f));
    assert(!held.tick(10.0, 1, true, false, false, settling.stable));
    assert(!settling.update(10.20, 42.0f, 53.0f));
    assert(!settling.update(10.30, 40.0f, 51.1f));
    assert(!held.tick(10.40, 1, true, false, false, settling.stable));
    assert(settling.update(10.43, 40.0f, 51.1f));
    assert(held.tick(10.43, 1, true, false, false, settling.stable));
    assert(!held.tick(10.5, 1, true, false, false, settling.stable));
    held.leave_aim();
    assert(!held.tick(11.0, 1, true, false, true, false)); // Manual choice cancels the queued automatic toggle.
    assert(!held.tick(11.3, 1, true, true, false, true));
}
