// Standalone test, compiled instead of the plugin. No game or VISE host needed.
#ifdef TEST_BENCH_AB
#include "bench/generated.cpp"
#else
#include "fps_assist.cpp"
#endif
#include <cassert>
#include <chrono>
#include <cstdio>

namespace {
using Id = std::uint32_t;
std::byte equipment[0x180]{}, right_item[64]{}, left_item[64]{}, component[80]{};
std::byte pool[64]{}, objects[0x200]{}, hand[16]{}, other[16]{};
Id entries[2]{1,1};
std::byte spare[64]{};
alignas(16) std::byte ped[0xa0]{};
bool matches_carried_weapon(Id entity, Id selected) {
    return sling_aim::inspect_grip(entity, selected) == sling_aim::Result::allowed;
}
template<class T> void put(std::byte* p, size_t i, T value) {
    std::memcpy(p + i, &value, sizeof(value));
}
void* fake_equipment(Id) { return equipment; }
void* fake_component(Id) { return component; }
const void* fake_lookup(const void*, const void*, Id socket) {
    return socket == fps_assist::sling::left_socket ? hand : other;
}
}

int main() {
    using namespace sling_aim;
    std::byte* pool_ptr = pool;
    scrapper::base = reinterpret_cast<std::uintptr_t>(&pool_ptr) - 0xabbe2e8;
    scrapper::attachment = fake_equipment;
    sockets = fake_component;
    lookup = fake_lookup;
    put(pool, 0, objects);
    put(pool, 8, 0x100u);
    put(pool, 12, 2u);
    put(pool, 0x28, entries);
    put(pool, 0x30, 1u);
    for (Id i = 0; i < 2; ++i) {
        put(objects, i * 0x100, scrapper::base + 0x633e180);
        put(objects, i * 0x100 + 0x9c, 0x80000u + i);
    }
    put(component, 0x30, hand);
    put(component, 0x40, other);
    put(equipment, 0x88, right_item);
    put(equipment, 0x98, right_hand_socket);
    put(equipment, 0x150, left_item);
    put(equipment, 0x160, left_socket);
    put(equipment, 0x170, 10u);
    put(left_item, 0x18, 1u);
    put(right_item, 0x28, 42u);
    put(hand, 8, 0x80001u);
    put(other, 8, 0x1ffffu);
    assert(matches_carried_weapon(1, 42)); // empty sling
    put(equipment, 0x128, spare);
    assert(matches_carried_weapon(1, 42));
    assert(!matches_carried_weapon(1, 43));
    put(equipment, 0xb0, other);
    assert(!matches_carried_weapon(1, 42));
    put(equipment, 0xb0, std::uintptr_t{});
    put(hand, 8, 0x480001u);
    assert(!matches_carried_weapon(1, 42));
    put(hand, 8, 0x80001u);
    entries[1] = 0;
    assert(!matches_carried_weapon(1, 42));
    entries[1] = 1;
    // Same live object carried from the other wheel slot.
    put(equipment, 0x128, left_item);
    put(equipment, 0x138, left_socket);
    assert(!matches_carried_weapon(1, 42)); // ambiguous attachment
    put(equipment, 0x150, spare);
    assert(matches_carried_weapon(1, 42)); // both records still say left, only one live object
    put(equipment, 0x160, 0x6378d9b9u);
    assert(matches_carried_weapon(1, 42));
    put(equipment, 0x150, std::uintptr_t{});
    assert(matches_carried_weapon(1, 42));
    put(equipment, 0x150, spare);
    put(right_item, 0x28, 0x241c85a2u);
    assert(!matches_carried_weapon(1, 0x241c85a2u));
    put(right_item, 0x28, 0x817f229bu);
    assert(!matches_carried_weapon(1, 0x817f229bu));
    put(equipment, 0x98, 0xdda3de12u);
    assert(!matches_carried_weapon(1, 0x817f229bu));
    put(right_item, 0x28, 42u);
    assert(!matches_carried_weapon(1, 42));
    put(equipment, 0x98, right_hand_socket);
    void* local = ped;
    local_ped_address = &local;
    put(ped, 0x9c, 1u);
    for (Id type : {0x241c85a2u, 0x817f229bu, 0x362c337eu, 0x3b209582u, 3027193598u}) {
        const bool pm = type==0x241c85a2u || type==0x817f229bu;
        selected_weapon = 42;
        update(GetTickCount64(), true);
        assert(aim_context.load());
        put(right_item, 0x28, type);
        assert(blocked_for_sights(1, 0x36c9dfd, true));
        selected_weapon = type;
        // Empty long-gun slots must leave the game's answer untouched, even
        // when the hand socket still references a previously carried object.
        put(equipment, 0x128, std::uintptr_t{});
        put(equipment, 0x150, std::uintptr_t{});
        for (Id handRef : {0x1ffffu, 0x80001u}) {
            put(hand, 8, handRef);
            update(GetTickCount64(), true);
            assert(!aim_context.load() == pm);
            assert(inspect_grip(1,type)==(pm ? Result::otherHand : Result::noLongGun));
            for (auto call : {0x36c9dfd, 0x2c7c08a, 0xfbabb5}) {
                for (bool occupied : {false,true}) {
                    assert(blocked_for_sights(1,call,occupied)==occupied);
#ifdef TEST_BENCH_AB
                    bypass.store(true);
                    assert(blocked_for_sights(1,call,occupied)==occupied);
                    bypass.store(false);
#endif
                }
            }
        }
        for (bool reverse : {true,false}) {
            put(equipment, 0x128, reverse ? spare : left_item);
            put(equipment, 0x150, reverse ? left_item : spare);
            update(GetTickCount64(), true);
            for (auto call : {0x36c9dfd, 0x2c7c08a, 0xfbabb5}) {
                assert(blocked_for_sights(1, call, true) == pm);
#ifdef TEST_BENCH_AB
                bypass.store(true);
                assert(blocked_for_sights(1, call, true));
                assert(!blocked_for_sights(1, call, false));
                bypass.store(false);
#endif
                assert(!blocked_for_sights(1, call, false));
                assert(blocked_for_sights(2, call, true));
                put(other, 8, 0x80002u);
                assert(blocked_for_sights(1, call, true));
                put(other, 8, 0x1ffffu);
            }
            assert(blocked_for_sights(1, 0x1234, true));
            update(0, false);
            assert(blocked_for_sights(1, 0x36c9dfd, true));
        }
    }
    put(right_item, 0x28, 42u);
    selected_weapon = 42;
    update(100, true);
    assert(current(aim_context.load(), 100) == 42);
    update(101, false);
    assert(!aim_context.load());
    constexpr unsigned n = 1000000;
    unsigned count = 0;
    const auto start = std::chrono::steady_clock::now();
    for (unsigned i = 0; i < n; ++i) {
        update(i, true);
        count += matches_carried_weapon(1, current(aim_context.load(), i));
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    assert(count == n);
    std::printf("%u simulated checks, %.1f ns/check (mock lookups)\n", count,
        std::chrono::duration<double, std::nano>(elapsed).count() / n);
}
