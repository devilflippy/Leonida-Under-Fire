#pragma once
#include <cstdint>

namespace fps_assist::sling {
using Id = std::uint32_t;
constexpr Id left_socket = 0x0dc2c816, alternate_socket = 0x926b7841;
constexpr Id right_hand_socket = 0x150504d5;
// Keep native ADS restrictions for the W-10 and Type 9 in either wheel slot.
constexpr bool native_hand_check(Id weapon) {
    return weapon == 0x241c85a2u || weapon == 0x817f229bu;
}
// Publish the selected weapon and its short expiry together across threads.
constexpr std::uint64_t context(Id weapon, std::uint64_t now) {
    return weapon ? (std::uint64_t{weapon} << 32) | Id(now + 90) : 0;
}
constexpr Id current(std::uint64_t packed, std::uint64_t now) {
    const Id remaining = Id(packed) - Id(now);
    return remaining && remaining <= 90 ? Id(packed >> 32) : 0;
}
constexpr bool only_carried(Id carried, Id left, Id alternate) {
    return (carried & 0x1ffff) != 0x1ffff && carried == left && (alternate & 0x1ffff) == 0x1ffff;
}
} // namespace fps_assist::sling
