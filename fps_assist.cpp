// SPDX-FileCopyrightText: 2026 DevilFlippy
// SPDX-License-Identifier: GPL-3.0-only
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <intrin.h>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>
#include "vise.hpp"
#include "vise_natives.hpp"
#include "aim_state.hpp"
#include "vf5c.hpp"
#include "sling_aim.hpp"

namespace {
using namespace vise::natives;
struct TrueKeysLink {
    std::atomic_uint32_t ready, manual, request, sample;
    std::atomic_uint64_t stock, target;
};
static_assert(sizeof(TrueKeysLink) == 32);

const vise_host_api_v1* api{};
vise_handle_t tick_handle{}, hud_handle{};
std::atomic_bool show_reticle{false};
bool enabled = true, auto_ads = true, draw_reticle = true, zoom_enabled = false, log_transitions = false;
bool native_reticle_enabled{};
bool iron_sight_precision{};
vise_target_image_info_v1 retry_image{};
bool retry_reticle{}, retry_precision{};
unsigned hook_retries{};
std::uint64_t next_hook_retry{};
vise_handle_t select_reticle_hook{};
vise_handle_t precision_hook{};
using SelectReticleType = void(void*, void*, std::uint32_t*);
using GetGameplayFov = float();
SelectReticleType* select_reticle_original{};
GetGameplayFov* get_gameplay_fov{};
void* const* gameplay_director{};
std::atomic_uint64_t reticle_context_until{};
std::atomic_uint32_t restored_reticle_type{};
std::uint32_t reported_reticle_type{};
std::atomic_uint32_t reticle_applied_samples{}, reticle_zoom_samples{};
std::atomic<float> last_reticle_applied_fov{}, last_reticle_zoom_fov{};
double reticle_input_until{};
using ReadSpread = float(void*);
using FindPlayerControl = void*(std::uint32_t);
ReadSpread* normal_spread_original{};
ReadSpread* scope_spread{};
FindPlayerControl* find_player_control{};
void* const* local_ped_address{};
std::atomic_uint64_t precision_context_until{};
std::atomic_uint64_t precision_started_at{};
std::atomic_uint64_t precision_values{};
std::uint64_t reported_precision_values{};
std::uint32_t precision_weapon{};
HANDLE mapping{};
TrueKeysLink* link{};
fps_assist::AimState aim;
fps_assist::AimSettling aim_settling;
vise::NativeHandle cached_ped{};
std::uint32_t selected_weapon{}, last_serial{};
double next_weapon_check{}, next_discovery{}, next_zoom_check{};
bool bridge_announced{}, sampling_zoom{}, zoom_applied{}, verify_ads{};
double ads_deadline{};
float last_fov{};
struct Reference { std::uint32_t weapon{}; float fov{}, x{}, y{}; };
Reference references[24]{};
std::size_t next_reference{};
float stable_fov{};
double stable_since{};
bool had_aim_view{};
const char* aim_diagnostic{};

void log(std::string_view text, vise_log_level_t level = VISE_LOG_INFO) {
    api->log(api->ctx, level, {text.data(), text.size()});
}

void select_native_reticle(void* player, void* weapon, std::uint32_t* type) {
    const auto until = reticle_context_until.load(std::memory_order_acquire);
    if (!until || !weapon || !type || GetTickCount64() >= until) {
        select_reticle_original(player, weapon, type);
        return;
    }

    // Let the game resolve its normal, weapon-specific type first.
    const auto weapon_type = *type;
    select_reticle_original(player, weapon, type);
    const auto native_type = *type;
    const auto candidate = fps_assist::native_shoulder_type(weapon_type, native_type);
    if (candidate == native_type || !*gameplay_director) return;
    // The title can process the scope input between two VISE ticks. Read the
    // live gameplay FOV before changing that frame's reticle type.
    const float fov = get_gameplay_fov();
    if (!fps_assist::shoulder_fov(fov)) {
        if (log_transitions) {
            last_reticle_zoom_fov.store(fov, std::memory_order_relaxed);
            reticle_zoom_samples.fetch_add(1, std::memory_order_relaxed);
        }
        return;
    }
    *type = candidate;
    if (log_transitions) {
        restored_reticle_type.store(candidate, std::memory_order_relaxed);
        last_reticle_applied_fov.store(fov, std::memory_order_relaxed);
        reticle_applied_samples.fetch_add(1, std::memory_order_relaxed);
    }
}

bool matches_game_code(std::uintptr_t address, std::span<const std::uint8_t> expected) {
    std::uint8_t actual[32]{};
    SIZE_T read{};
    return expected.size() <= sizeof(actual)
        && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address),
            actual, expected.size(), &read)
        && read == expected.size() && std::memcmp(actual, expected.data(), read) == 0;
}

template <typename T>
T game_field(const void* object, std::size_t offset) {
    T value;
    std::memcpy(&value, static_cast<const std::byte*>(object) + offset, sizeof(value));
    return value;
}

bool native_precision_aim(const void* ped) {
    if (!ped) return false;
    const auto control = find_player_control(game_field<std::uint32_t>(ped, 0x9c));
    if (!control) return false;
    const auto aim_mode = game_field<void*>(control, 0x10a8);
    return aim_mode && game_field<std::uint32_t>(aim_mode, 0xc58) == 3;
}

namespace scrapper {
using namespace fps_assist::vf5c;
using GetPose = void*(void*);
using BoneIndex = bool(void*, U32, U32*);
using BuildAccessoryPalettes = void(void*, void*, U32, U32, unsigned char);
using GetAccessoryLayout = void*(U32);
BuildAccessoryPalettes* original{};
GetAccessoryLayout* get_accessory_layout{};
GetPose* get_pose{};
BoneIndex* find_bone{};
FindPlayerControl* attachment{};
Instance instance{};
std::uintptr_t base{};
vise_handle_t hook{};
bool active{}, requested{};
bool second_sling{};
std::atomic<U64> sling_objects{}, sling_until{};
std::atomic_bool sling_drawn{};
bool sling_reported{};
U64 next_sling_check{};
std::atomic<void*> target_object{};
std::atomic<U32> index{invalid};
std::atomic<U32> front_group{invalid};
std::atomic_bool stock_sights{};
std::atomic_uint front_adjusted{}, front_rejected{};
std::atomic<U64> refreshed{}, started{};
std::atomic_uint seen{}, applied{};
std::atomic_uint skipped_layout{}, skipped_buffer{}, skipped_handle{}, skipped_matrix{};
std::atomic_uint sample_state{};
Matrix sample_matrix{};
void* previous{};
U64 first_tick{};
const char* last_reason{};

void report(const char* reason) {
    if (log_transitions && reason != last_reason)
        log(std::string("FPS Assist: VF5C ") + reason);
    last_reason = reason;
}

void clear() {
    if (!active) return;
    if (previous) {
        target_object.store(nullptr, std::memory_order_release);
        previous = nullptr;
        if (log_transitions) log("FPS Assist: VF5C render calls=" + std::to_string(seen.exchange(0))
            + " adjusted=" + std::to_string(applied.exchange(0))
            + " layout=" + std::to_string(skipped_layout.exchange(0))
            + " buffer=" + std::to_string(skipped_buffer.exchange(0))
            + " handle absent=" + std::to_string(skipped_handle.exchange(0))
            + " matrix=" + std::to_string(skipped_matrix.exchange(0))
            + " front adjusted=" + std::to_string(front_adjusted.exchange(0))
            + " front rejected=" + std::to_string(front_rejected.exchange(0)));
        if (log_transitions && sample_state.load(std::memory_order_acquire) == 2) {
            std::string message = "FPS Assist: VF5C rejected transform";
            for (const auto& row : sample_matrix.row)
                for (float value : row) message += " " + std::to_string(value);
            sample_state.store(0, std::memory_order_release);
            log(message);
        }
    }
    last_reason = nullptr;
    first_tick = 0;
}

void move_sling_model(void* out, void* object, U32 frame);

// The object renderer prepares a separate palette for each attachment.
// The main palette leaves this accessory at identity.
void build_accessories(void* out, void* object, U32 mode, U32 frame, unsigned char reset) {
    original(out, object, mode, frame, reset);
    if (second_sling && out && object) move_sling_model(out, object, frame);
    if (!object || object != target_object.load(std::memory_order_acquire) || !out) return;
    const auto now = GetTickCount64();
    const auto begin = started.load(std::memory_order_relaxed);
    if (now - refreshed.load(std::memory_order_relaxed) >= 100 || !begin || now <= begin) return;
    if (log_transitions) seen.fetch_add(1, std::memory_order_relaxed);

    const auto layout = get_accessory_layout(game_field<U32>(object, 0x9c));
    const auto slot = index.load(std::memory_order_relaxed);
    const auto front = front_group.load(std::memory_order_relaxed);
    if (!layout || (slot == invalid && front == invalid)) {
        if (log_transitions) skipped_layout.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    const auto entries = game_field<void*>(layout, 0x18);
    const auto count = (std::min)(game_field<U32>(layout, 0x14), U32{29});
    if (!entries || count < 2) {
        if (log_transitions) skipped_layout.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    bool rear_found = false;
    bool front_found = false;
    for (U32 part = 1; part < count; ++part) {
        const auto group = game_field<unsigned char>(entries, part * 0x70 + 0x16);
        const bool rear = group == slot && !rear_found;
        const bool front_sight = group == front && !front_found;
        if (!rear && !front_sight) continue;
        rear_found |= rear;
        front_found |= front_sight;
        auto* dst = game_field<void*>(out, 0x40 + part * 16);
        const auto bones = game_field<U32>(out, 0x48 + part * 16);
        const auto ptr = reinterpret_cast<std::uintptr_t>(dst);
        bool in_frame = false;
        for (unsigned j = 0; j < 3; ++j) {
            const auto buffer = *reinterpret_cast<const std::uintptr_t*>(base + 0x77ae218 + j * 8);
            if (buffer && ptr >= buffer && ptr - buffer <= 0xa00080 - sizeof(Matrix)) in_frame = true;
        }
        if (bones != 1 || !in_frame || object != target_object.load(std::memory_order_acquire)) {
            if (log_transitions) (rear ? skipped_buffer : front_rejected).fetch_add(1, std::memory_order_relaxed);
            continue;
        }
        if (front_sight) {
            const bool raised = raise_front_sight(dst, blend(now - begin), stock_sights.load(std::memory_order_relaxed));
            if (log_transitions) (raised ? front_adjusted : front_rejected).fetch_add(1, std::memory_order_relaxed);
            if (rear_found || slot == invalid) break;
            continue;
        }
        if (adjust(dst, 1, 0, blend(now - begin))) {
            if (log_transitions) applied.fetch_add(1, std::memory_order_relaxed);
        } else if (log_transitions && now - begin >= 160) {
            skipped_matrix.fetch_add(1, std::memory_order_relaxed);
            unsigned available = 0;
            if (sample_state.compare_exchange_strong(available, 1, std::memory_order_acq_rel)) {
                sample_matrix = game_field<Matrix>(dst, 0);
                sample_state.store(2, std::memory_order_release);
            }
        }
        if (front_found || front == invalid) break;
    }
    if (log_transitions && slot != invalid && !rear_found) skipped_handle.fetch_add(1, std::memory_order_relaxed);
}

void* weapon_object(U32 ref) {
    const auto pool = *reinterpret_cast<void* const*>(base + 0xabbe2e8);
    const auto id = ref & 0x1ffffu;
    if (!pool || id == 0x1ffffu || id >= game_field<U32>(pool, 12)) return nullptr;
    auto* entries = game_field<void*>(pool, 0x28);
    auto* storage = game_field<std::byte*>(pool, 0);
    const auto stride = game_field<U32>(pool, 8);
    if (!entries || !storage || stride < 0xf8 || stride > 0x2000) return nullptr;
    const auto flags = game_field<U32>(entries, id * 4);
    const auto mask = game_field<U32>(pool, 0x30);
    if ((flags & mask) != mask || (flags & 0x7fe0000u) != (ref & 0xfffe0000u)) return nullptr;
    auto* obj = storage + std::size_t(id) * stride;
    if (game_field<std::uintptr_t>(obj, 0) != base + 0x633e180 || !same_object(ref, game_field<U32>(obj, 0x9c)))
        return nullptr;
    return obj;
}

struct WorldTransform {
    float axes[3][4];
    float position[3];
    std::int16_t cell[2];
};
static_assert(sizeof(WorldTransform) == 64);

void move_sling_model(void* out, void* object, U32 frame) {
    const auto objects = sling_objects.load(std::memory_order_acquire);
    if (!objects || !same_object(static_cast<U32>(objects), game_field<U32>(object, 0x9c))
        || GetTickCount64() >= sling_until.load(std::memory_order_relaxed)
        || game_field<U32>(out, 0x440) != frame) return;

    const auto* back = weapon_object(static_cast<U32>(objects >> 32));
    auto* ped = *local_ped_address;
    if (!back || !ped || weapon_object(static_cast<U32>(objects)) != object) return;
    const auto stock = game_field<WorldTransform>(object, 0x40);
    if (std::memcmp(out, &stock, sizeof(stock)) != 0) return;

    auto draw = game_field<WorldTransform>(back, 0x40);
    const auto body = game_field<WorldTransform>(ped, 0x40);
    float separation = 0.f;
    float right_length = 0.f;
    for (int axis = 0; axis < 3; ++axis) {
        float delta = draw.position[axis] - stock.position[axis];
        if (axis < 2) delta += 32.f * (draw.cell[axis] - stock.cell[axis]);
        separation += delta * delta;
        const float right = body.axes[0][axis];
        right_length += right * right;
        draw.position[axis] -= 0.26f * right;
    }
    if (!(separation < 2.25f && right_length > 0.9f && right_length < 1.1f)) return;
    for (const auto& axis : draw.axes) {
        const float length = axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2];
        if (!(length > 0.9f && length < 1.1f)) return;
    }

    // Both matrices belong to the renderer. The gameplay pose stays in the carry slot.
    std::memcpy(out, &draw, sizeof(draw));
    std::memcpy(static_cast<std::byte*>(out) + 0x220, &draw, sizeof(draw));
    sling_drawn.store(true, std::memory_order_relaxed);
}

void update_sling(U64 now, bool on_foot) {
    const auto* ped = on_foot ? *local_ped_address : nullptr;
    const auto* equip = ped ? attachment(game_field<U32>(ped, 0x9c)) : nullptr;
    const auto* right = equip ? game_field<void*>(equip, 0x88) : nullptr;
    const auto* back = equip ? game_field<void*>(equip, 0x128) : nullptr;
    const auto* carried = equip ? game_field<void*>(equip, 0x150) : nullptr;
    U64 objects = 0;
    if (right && back && carried) {
        const auto right_ref = game_field<U32>(right, 0x18);
        const auto back_ref = game_field<U32>(back, 0x18);
        const auto carried_ref = game_field<U32>(carried, 0x18);
        if (right_ref != back_ref && right_ref != carried_ref && back_ref != carried_ref
            && weapon_object(right_ref) && weapon_object(back_ref) && weapon_object(carried_ref)) {
            objects = (U64{back_ref} << 32) | carried_ref;
            sling_until.store(now + 175, std::memory_order_relaxed);
        }
    }
    sling_objects.store(objects, std::memory_order_release);
    if (!sling_reported && sling_drawn.load(std::memory_order_relaxed)) {
        sling_reported = true;
        log("FPS Assist: second sling transform applied to draw data");
    }
}

U32 find_rigid_group(void* pose, U32 bone_name, U32 layout) {
    const auto groups = game_field<U32>(pose, 0x14);
    const auto count = game_field<U32>(pose, 0x1d4);
    U32 bone = invalid;
    if (!groups || groups > 48 || !count || count > max_bones ||
        !find_bone(pose, bone_name, &bone) || bone >= count) return invalid;
    U32 offset = 0;
    for (U32 j = 0; j < groups; ++j) {
        const auto group = game_field<void*>(pose, 0x18 + 8 * j);
        if (!group) return invalid;
        const auto size = game_field<std::uint16_t>(group, 0x6c);
        if (offset == bone && size == 1 && game_field<U32>(group, 0x60) == layout)
            return j;
        offset += size;
    }
    return invalid;
}

void update(U64 now, bool aiming) {
    auto* ped = *local_ped_address;
    if (!aiming || (selected_weapon != compact_vf5c && selected_weapon != full_vf5c)
        || !native_precision_aim(ped)) return clear();
    if (!first_tick) first_tick = now;
    const auto equip = attachment(game_field<U32>(ped, 0x9c));
    const auto rec = equip ? game_field<void*>(equip, 0x88) : nullptr;
    const auto type = rec ? game_field<U32>(rec, 0x28) : 0;
    if (type != compact_vf5c && type != full_vf5c) {
        if (previous) clear();
        return report("different instance");
    }
    auto* obj = weapon_object(game_field<U32>(rec, 0x18));
    auto* pose = obj ? get_pose(obj) : nullptr;
    if (!pose || game_field<void*>(pose, 8) != static_cast<std::byte*>(obj) + 0x40) {
        if (previous) clear();
        return report("object or pose unavailable");
    }
    if (previous != pose) {
        if (previous) clear();
        const bool scrapper = instance.matches(type, game_field<U64>(rec, 0), game_field<U64>(rec, 8));
        const auto slot = scrapper ? find_rigid_group(pose, handle_bone, handle_layout) : invalid;
        const auto front = find_rigid_group(pose, front_bone, front_layout);
        const bool stock = !scrapper && front != invalid
            && find_rigid_group(pose, stock_rear_bone, stock_rear_layout) != invalid;
        if (slot == invalid && !stock) return report("unsupported sight combination");
        previous = pose;
        index.store(slot, std::memory_order_relaxed);
        front_group.store(front, std::memory_order_relaxed);
        stock_sights.store(stock, std::memory_order_relaxed);
        started.store(first_tick ? first_tick : now, std::memory_order_relaxed);
        report(stock ? "stock front sight selected" : "Scrapper handle selected");
    }
    refreshed.store(now, std::memory_order_relaxed);
    target_object.store(obj, std::memory_order_release);
}

bool install(const vise_target_image_info_v1& image) {
    const vise::Host host(api);
    if (image.coff_timestamp != 0x6AF783D4 || image.image_size != 0xB06D000 || !host.has_hooks()
        || (!second_sling && (!instance.first || !instance.second))) return false;
    base = static_cast<std::uintptr_t>(image.base_address);
    constexpr std::uint8_t control_sig[]{0x89,0xc8,0x25,0,0,0x3e,0,0x3d,0,0,0x06,0};
    constexpr std::uint8_t equip_sig[]{0x89,0xc8,0x25,0,0,0x3e,0,0x3d,0,0,0x06,0,0x75,0x3a,0x81,0xe1,0xff,0xff,1,0};
    constexpr std::uint8_t pose_sig[]{0x56,0x48,0x83,0xec,0x20,0x48,0x89,0xce,0xe8,0x43,0,0,0,0x48,0x85,0xc0};
    constexpr std::uint8_t bone_sig[]{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x38,0x4c,0x63,0x69,0x14};
    constexpr std::uint8_t build_sig[]{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xa8,2,0,0};
    constexpr std::uint8_t layout_sig[]{0x48,0x83,0xec,0x28,0xe8,0x77,0xab,0xdc,0xff,0x48,0x85,0xc0,0x74,0x0c};
    if (!matches_game_code(base + 0x4da6540, control_sig) || !matches_game_code(base + 0x50e1520, equip_sig)
        || !matches_game_code(base + 0x4e258a0, pose_sig) || !matches_game_code(base + 0x746e0, bone_sig)
        || !matches_game_code(base + 0x50dfa40, layout_sig)) return false;
    local_ped_address = reinterpret_cast<void* const*>(base + 0xab56e38);
    find_player_control = reinterpret_cast<FindPlayerControl*>(base + 0x4da6540);
    attachment = reinterpret_cast<FindPlayerControl*>(base + 0x50e1520);
    get_pose = reinterpret_cast<GetPose*>(base + 0x4e258a0);
    find_bone = reinterpret_cast<BoneIndex*>(base + 0x746e0);
    get_accessory_layout = reinterpret_cast<GetAccessoryLayout*>(base + 0x50dfa40);
    return host.register_hook(0x355b170, build_accessories, &original, &hook, build_sig) == VISE_OK;
}
} // namespace scrapper

namespace sling_aim {
using namespace fps_assist::sling;
using HandQuery = bool(Id);
using Lookup = const void*(const void*, const void*, Id);
HandQuery* original{};
FindPlayerControl* sockets{};
Lookup* lookup{};
vise_handle_t hook{};
bool requested{}, active{};

std::atomic_uint64_t aim_context{};
Id published{};
enum class Result : Id { unobserved, free, otherHand, switching, noLongGun, noSocket, mismatch, allowed };
std::atomic<Result> last_result{};
bool saw_sights{};

Result inspect_grip(Id entity, Id selected) {
    if (native_hand_check(selected)) return Result::otherHand;
    const auto* eq = scrapper::attachment(entity);
    if (!eq || game_field<void*>(eq, 0xb0)) return Result::otherHand;
    const auto* right = game_field<void*>(eq, 0x88);
    if (!right || game_field<Id>(right, 0x28) != selected) return Result::switching;
    if (game_field<Id>(eq, 0x98) != right_hand_socket) return Result::otherHand;
    const auto* ninth = game_field<void*>(eq, 0x128);
    const auto* tenth = game_field<void*>(eq, 0x150);
    if (!ninth && !tenth) return Result::noLongGun;
    const auto* component = sockets(entity);
    if (!component) return Result::noSocket;
    const auto* layout = game_field<void*>(component, 0x30);
    const auto* list = game_field<void*>(component, 0x40);
    if (!layout || !list) return Result::noSocket;
    const auto* actual = lookup(layout, list, left_socket);
    const auto* other = lookup(layout, list, alternate_socket);
    if (!actual || !other) return Result::noSocket;
    const Id in_hand = game_field<Id>(actual, 8);
    if ((game_field<Id>(other, 8) & 0x1ffffu) != 0x1ffffu) return Result::otherHand;
    // Resolve the live socket against both wheel entries, including generation.
    const auto matches = [in_hand](const void* item) {
        return item && fps_assist::vf5c::same_object(game_field<Id>(item, 0x18), in_hand);
    };
    const bool from_ninth = matches(ninth);
    if (from_ninth == matches(tenth) || matches(right)) return Result::mismatch;
    const auto* carried = from_ninth ? ninth : tenth;
    if (!scrapper::weapon_object(game_field<Id>(carried, 0x18))
        || !scrapper::weapon_object(game_field<Id>(right, 0x18))) return Result::mismatch;
    return Result::allowed;
}

// The sight predicate can return early from its animation checks, before
// reaching the general-purpose attachment query. Only handle its three ADS callers.
bool blocked_for_sights(Id entity, std::uintptr_t caller, bool occupied) {
    if (caller != 0x36c9dfd && caller != 0x2c7c08a && caller != 0xfbabb5) return occupied;
    const auto snapshot = aim_context.load(std::memory_order_relaxed);
    if (!snapshot) return occupied;
    const Id selected = current(snapshot, GetTickCount64());
    const auto* ped = *local_ped_address;
    if (!selected || !ped || game_field<Id>(ped, 0x9c) != entity) return occupied;
    const auto result = occupied ? inspect_grip(entity, selected) : Result::free;
    if (log_transitions && last_result.load(std::memory_order_relaxed) != result)
        last_result.store(result, std::memory_order_relaxed);
    return occupied && result != Result::allowed;
}

bool check_hand(Id entity) {
    const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress()) - scrapper::base;
    return blocked_for_sights(entity, caller, original(entity));
}

void update(std::uint64_t now, bool aiming) {
    const Id weapon = aiming && !native_hand_check(selected_weapon) ? selected_weapon : 0;
    if (!weapon && !published) return;
    if (weapon != published && log_transitions) {
        const auto result = last_result.exchange(Result::unobserved, std::memory_order_relaxed);
        if (published) {
            constexpr const char* labels[]{"no query","free","other grip","switching","no long gun",
                "socket missing","object mismatch","allowed"};
            log("FPS Assist: sight check weapon=" + std::to_string(published)
                + " last=" + labels[static_cast<Id>(result)] + " iron=" + (saw_sights ? "yes" : "no"));
        }
        saw_sights = false;
    }
    published = weapon;
    aim_context.store(context(weapon, now), std::memory_order_relaxed);
}

bool install(const vise_target_image_info_v1& image) {
    const vise::Host host(api);
    if (image.coff_timestamp != 0x6AF783D4 || image.image_size != 0xB06D000 || !host.has_hooks()) return false;
    const auto base = static_cast<std::uintptr_t>(image.base_address);
    constexpr std::uint8_t action[]{0xe8,3,0x9f,0xe6,0xfe,0x89,0xc1,0xb8};
    constexpr std::uint8_t optic[]{0xe8,0x76,0x7c,0x8b,0xff,0x84,0xc0,0x74};
    constexpr std::uint8_t camera[]{0xe8,0x4b,0x91,0x57,1,0x84,0xc0,0x0f};
    constexpr std::uint8_t socket_sig[]{0xb8,0x11,5,0,0,0x48,0x8d,0x15,0x84,3,0xc8,5};
    constexpr std::uint8_t lookup_sig[]{0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x8d,0x1d,0xc2,0x23,0xf6,8};
    constexpr std::uint8_t sig[]{0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x30,0x89,0xce,0xe8,0xef,0xe7,0x9d,2};
    constexpr std::uint8_t equip_sig[]{0x89,0xc8,0x25,0,0,0x3e,0,0x3d,0,0,0x06,0,0x75,0x3a,0x81,0xe1,0xff,0xff,1,0};
    if (!matches_game_code(base + 0x50e1520, equip_sig)
        || !matches_game_code(base + 0x36c9df8, action) || !matches_game_code(base + 0x2c7c085, optic)
        || !matches_game_code(base + 0xfbabb0, camera) || !matches_game_code(base + 0x4f3f020, socket_sig)
        || !matches_game_code(base + 0x81ac0, lookup_sig)) return false;
    if (!scrapper::attachment) {
        scrapper::base = base;
        scrapper::attachment = reinterpret_cast<FindPlayerControl*>(base + 0x50e1520);
    }
    if (!local_ped_address) local_ped_address = reinterpret_cast<void* const*>(base + 0xab56e38);
    sockets = reinterpret_cast<FindPlayerControl*>(base + 0x4f3f020);
    lookup = reinterpret_cast<Lookup*>(base + 0x81ac0);
    return host.register_hook(0x2533d00, check_hand, &original, &hook, sig) == VISE_OK;
}
} // namespace sling_aim

float precision_spread_for_player(void* weapon) {
    const float normal = normal_spread_original(weapon);
    const auto until = precision_context_until.load(std::memory_order_acquire);
    if (!until) return normal;
    const auto now = GetTickCount64();
    if (now >= until || !*local_ped_address) return normal;

    // The stock spread reader uses this owner virtual call before consulting
    // the same aim-mode component. Other actors keep the original result.
    const auto owner_context = game_field<void*>(weapon, 0x348);
    if (!owner_context) return normal;
    const auto owner_methods = game_field<const void*>(owner_context, 0);
    if (!owner_methods) return normal;
    using GetPed = void*(void*);
    const auto get_ped = game_field<GetPed*>(owner_methods, 0x58);
    if (!get_ped) return normal;
    const auto ped = get_ped(owner_context);
    if (ped != *local_ped_address || !native_precision_aim(ped)) return normal;

    const float scope = scope_spread(weapon);
    const auto started = precision_started_at.load(std::memory_order_relaxed);
    if (!started || now < started) return normal;
    const float result = fps_assist::precision_aim_spread(normal, scope, now - started);
    if (log_transitions && result != normal) {
        const auto target = fps_assist::precision_aim_spread(normal, scope, fps_assist::precision_transition_ms);
        precision_values.store(std::uint64_t(std::bit_cast<std::uint32_t>(normal)) << 32
            | std::bit_cast<std::uint32_t>(target), std::memory_order_relaxed);
    }
    return result;
}

vise_status_t install_iron_sight_precision(const vise_target_image_info_v1& target) {
    const vise::Host host(api);
    if (target.coff_timestamp != 0x6AF783D4 || target.image_size != 0xB06D000 || !host.has_hooks()) {
        log("FPS Assist: iron-sight precision unavailable for this image or VISE host", VISE_LOG_WARN);
        return VISE_ERR_NOT_SUPPORTED;
    }
    constexpr std::uint8_t spread_bytes[] = {
        0x56, 0x57, 0x48, 0x83, 0xec, 0x78, 0xc5, 0xf8, 0x29, 0x74, 0x24, 0x60,
        0x48, 0x89, 0xce, 0x48, 0x8b, 0x89, 0x48, 0x03, 0x00, 0x00
    };
    constexpr std::uint8_t control_bytes[] = {
        0x89, 0xc8, 0x25, 0x00, 0x00, 0x3e, 0x00, 0x3d, 0x00, 0x00, 0x06, 0x00
    };
    constexpr std::uint8_t scope_bytes[] = {
        0x56, 0x57, 0x48, 0x83, 0xec, 0x78, 0xc5, 0xf8, 0x29, 0x74, 0x24, 0x60,
        0x48, 0x8b, 0x41, 0x28, 0x48, 0x8d, 0x7c, 0x24, 0x48, 0x48, 0x89, 0xce,
        0xba, 0xb8, 0x14, 0xf2, 0xbd
    };
    const auto base = static_cast<std::uintptr_t>(target.base_address);
    if (!matches_game_code(base + 0x4DA6540, control_bytes)
        || !matches_game_code(base + 0x2515810, scope_bytes)) {
        log("FPS Assist: iron-sight precision signatures do not match", VISE_LOG_WARN);
        return VISE_ERR_NOT_FOUND;
    }
    if (!find_player_control) find_player_control = reinterpret_cast<FindPlayerControl*>(base + 0x4DA6540);
    scope_spread = reinterpret_cast<ReadSpread*>(base + 0x2515810);
    // The native HUD uses this same current player when resolving reticle and spread.
    if (!local_ped_address) local_ped_address = reinterpret_cast<void* const*>(base + 0xAB56E38);
    const auto status = host.register_hook(0xC919F0, precision_spread_for_player,
        &normal_spread_original, &precision_hook, spread_bytes);
    if (status != VISE_OK) {
        log("FPS Assist: iron-sight precision hook rejected (" + std::to_string(status) + ")", VISE_LOG_WARN);
        return status;
    }
    log("FPS Assist: iron-sight precision hook active");
    return VISE_OK;
}

vise_status_t install_native_reticle(const vise_target_image_info_v1& target) {
    const vise::Host host(api);
    if (target.coff_timestamp != 0x6AF783D4 || target.image_size != 0xB06D000 || !host.has_hooks()) {
        log("FPS Assist: native reticle hook unavailable for this image or VISE host", VISE_LOG_WARN);
        return VISE_ERR_NOT_SUPPORTED;
    }
    // 1.0.2.1: (player, weapon, in/out type). Match through the call to the
    // special-type selector so the detour stays disabled on a different body.
    constexpr std::uint8_t selector_bytes[] = {
        0x56, 0x57, 0x48, 0x83, 0xec, 0x28, 0x4c, 0x89, 0xc6, 0x49, 0x89, 0xd0,
        0x48, 0x85, 0xd2, 0x74, 0x16, 0x48, 0x8d, 0x7c, 0x24, 0x24, 0x48, 0x89,
        0xca, 0x48, 0x89, 0xf9, 0xe8, 0x1f, 0x00, 0x00
    };
    constexpr std::uint8_t fov_bytes[] = {
        0x48, 0x83, 0xec, 0x28, 0xe8, 0x87, 0x1b, 0x39, 0x01, 0xc5, 0xfa, 0x10,
        0x80, 0xd0, 0x01, 0x00, 0x00, 0x48, 0x83, 0xc4, 0x28, 0xc3
    };
    constexpr std::uint8_t director_bytes[] = {0x48, 0x8b, 0x05, 0xd1, 0xb0, 0x98, 0x04, 0xc3};
    const auto base = static_cast<std::uintptr_t>(target.base_address);
    if (!matches_game_code(base + 0x3CE2080, fov_bytes)
        || !matches_game_code(base + 0x5073C10, director_bytes)) {
        log("FPS Assist: native reticle camera signatures do not match", VISE_LOG_WARN);
        return VISE_ERR_NOT_FOUND;
    }
    get_gameplay_fov = reinterpret_cast<GetGameplayFov*>(base + 0x3CE2080);
    gameplay_director = reinterpret_cast<void* const*>(base + 0x99FECE8);
    const auto status = host.register_hook(0x5CBB80, select_native_reticle,
        &select_reticle_original, &select_reticle_hook, selector_bytes);
    if (status != VISE_OK) {
        log("FPS Assist: native reticle hook rejected (" + std::to_string(status) + ")", VISE_LOG_WARN);
        return status;
    }
    log("FPS Assist: native shoulder reticle hook active with live camera gate");
    return VISE_OK;
}

void retry_startup_hooks(std::uint64_t now) {
    if ((!retry_precision && !retry_reticle) || now < next_hook_retry ||
        (GetAsyncKeyState(VK_RBUTTON) & 0x8000)) return;
    next_hook_retry = now + 1500;
    --hook_retries;
    if (retry_precision) {
        const auto status = install_iron_sight_precision(retry_image);
        iron_sight_precision = status == VISE_OK;
        retry_precision = hook_retries && status == VISE_ERR_UNAVAILABLE;
    }
    if (retry_reticle) {
        const auto status = install_native_reticle(retry_image);
        native_reticle_enabled = status == VISE_OK;
        retry_reticle = hook_retries && status == VISE_ERR_UNAVAILABLE;
    }
}

void read_native(vise::NativeCall& call, std::int32_t value) { call.push_i32(value); }
void read_native(vise::NativeCall& call, std::uint32_t value) { call.push_u32(value); }
void read_native(vise::NativeCall& call, bool value) { call.push_bool(value); }
void read_native(vise::NativeCall& call, vise::NativeHandle value) { call.push_handle(value); }

template<typename... Args>
bool invoke(vise::NativeCall& call, std::uint64_t hash, Args... args) {
    (read_native(call, args), ...);
    return api->invoke_native(api->ctx, hash, &call.ctx) == VISE_OK && call.ctx.return_count > 0;
}

template<typename... Args>
bool flag(std::uint64_t hash, bool expected, Args... args) {
    vise::NativeCall call;
    return invoke(call, hash, args...) && call.return_bool() == expected;
}

const char* gameplay_blocker() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    std::int32_t menu = 1;
    if (pid != GetCurrentProcessId()) return "game window not in foreground";
    if (api->is_menu_open(api->ctx, &menu) != VISE_OK || menu) return "VISE menu open or unavailable";
    if (!flag(CAMERA::_IS_IN_FULL_FIRST_PERSON_MODE, true)) return "full first person flag off";
    if (!flag(CAMERA::IS_GAMEPLAY_CAM_RENDERING, true)) return "gameplay camera not rendering";
    if (!flag(ANIMSCENE::_IS_CUTSCENE_PLAYING, false)) return "cutscene flag on or unavailable";
    if (!flag(CAMERA::IS_CINEMATIC_CAM_RENDERING, false)) return "cinematic camera flag on or unavailable";
    return nullptr;
}

void trace_aim(const char* reason) {
    if (!log_transitions) return;
    if (!(GetAsyncKeyState(VK_RBUTTON) & 0x8000)) {
        aim_diagnostic = nullptr;
        return;
    }
    if (reason != aim_diagnostic) {
        aim_diagnostic = reason;
        log(std::string("FPS Assist: RMB - ") + reason);
    }
}

void trace_camera(std::string_view event, bool sights) {
    if (!log_transitions) return;
    vise::NativeCall final_fov, gameplay_fov;
    const bool final_ok = invoke(final_fov, CAMERA::GET_FINAL_RENDERED_CAM_FOV);
    const bool gameplay_ok = invoke(gameplay_fov, CAMERA::GET_GAMEPLAY_CAM_FOV);
    log("FPS Assist: " + std::string(event)
        + " | sight=" + (sights ? "1" : "0")
        + " rendered_fov=" + (final_ok ? std::to_string(final_fov.return_f32()) : "unavailable")
        + " gameplay_fov=" + (gameplay_ok ? std::to_string(gameplay_fov.return_f32()) : "unavailable"));
}

bool get_weapon(double time) {
    // Refresh the ped and the weapon periodically, and still guard entering vehicles every tick.
    if (time >= next_weapon_check) {
        next_weapon_check = time + 0.045;
        cached_ped = {};
        selected_weapon = 0;
        vise::NativeCall ped_call;
        if (!invoke(ped_call, PLAYER::PLAYER_PED_ID) || ped_call.ctx.return_count < 2) return false;
        auto ped = ped_call.return_handle();
        if (!ped.valid()
            || !flag(PED::IS_PED_DEAD_OR_DYING, false, ped, true)
            || !flag(PED::IS_PED_SWIMMING, false, ped)
            || !flag(PED::IS_PED_DIVING, false, ped)
            || !flag(WEAPON::IS_PED_ARMED, true, ped, std::int32_t{7}))
            return false;
        vise::NativeCall weapon_call;
        if (!invoke(weapon_call, WEAPON::GET_SELECTED_PED_WEAPON, ped)) return false;
        const auto weapon = weapon_call.return_u32();
        if (!weapon || !flag(WEAPON::IS_WEAPON_A_GUN, true, weapon)) return false;
        cached_ped = ped;
        selected_weapon = weapon;

    }
    return selected_weapon && flag(PED::IS_PED_GETTING_INTO_A_VEHICLE, false, cached_ped)
        && flag(PED::IS_PED_IN_ANY_VEHICLE, false, cached_ped, false, false, false);
}

bool connect_truekeys(double time) {
    if (!link && time >= next_discovery) {
        next_discovery = time + 2.0;
        const auto name = L"Local\\FPSAssist-02-" + std::to_wstring(GetCurrentProcessId());
        mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(TrueKeysLink), name.c_str());
        if (mapping) {
            link = static_cast<TrueKeysLink*>(MapViewOfFile(mapping, FILE_MAP_WRITE | FILE_MAP_READ, 0, 0, sizeof(TrueKeysLink)));
            if (!link) { CloseHandle(mapping); mapping = nullptr; }
        }
    }
    if (!link || link->ready.load(std::memory_order_relaxed) != 0x46505332) return false;
    if (!bridge_announced) {
        bridge_announced = true;
        last_serial = link->manual.load(std::memory_order_relaxed);
        log("FPS Assist: TrueKeys bridge ready");
    }
    return true;
}

void stop_zoom() {
    if (sampling_zoom && link) {
        link->target.store(0, std::memory_order_relaxed);
        link->sample.store(0, std::memory_order_relaxed);
        link->stock.store(0, std::memory_order_relaxed);
    }
    sampling_zoom = false;
    zoom_applied = false;
    stable_fov = last_fov = 0;
    next_zoom_check = 0;
}

void trace_reticle_session() {
    if (!native_reticle_enabled || !log_transitions) return;
    const auto applied = reticle_applied_samples.exchange(0, std::memory_order_relaxed);
    const auto zoomed = reticle_zoom_samples.exchange(0, std::memory_order_relaxed);
    if (applied || zoomed)
        log("FPS Assist: reticle aim summary | restored=" + std::to_string(applied)
            + " at fov=" + std::to_string(last_reticle_applied_fov.load(std::memory_order_relaxed))
            + " | optic preserved=" + std::to_string(zoomed)
            + " at fov=" + std::to_string(last_reticle_zoom_fov.load(std::memory_order_relaxed)));
}

void leave_context() {
    if (sling_aim::active) sling_aim::update(0, false);
    scrapper::clear();
    show_reticle.store(false, std::memory_order_relaxed);
    reticle_context_until.store(0, std::memory_order_relaxed);
    precision_context_until.store(0, std::memory_order_relaxed);
    precision_started_at.store(0, std::memory_order_relaxed);
    reticle_input_until = 0;
    if (had_aim_view) trace_reticle_session();
    if (aim.previously_aiming && link) link->request.store(2, std::memory_order_relaxed);
    aim.leave_aim();
    had_aim_view = false;
    verify_ads = false;
    stop_zoom();
}

void update_iron_sight_precision(std::uint64_t now, bool aiming) {
    if (log_transitions) {
        const auto values = precision_values.load(std::memory_order_relaxed);
        if (values && values != reported_precision_values) {
            reported_precision_values = values;
            log("FPS Assist: iron-sight spread "
                + std::to_string(std::bit_cast<float>(std::uint32_t(values >> 32))) + " -> "
                + std::to_string(std::bit_cast<float>(std::uint32_t(values))));
        }
    }
    if (!aiming || !native_precision_aim(*local_ped_address)) {
        precision_context_until.store(0, std::memory_order_relaxed);
        precision_started_at.store(0, std::memory_order_relaxed);
        return;
    }
    if (sling_aim::active && log_transitions) sling_aim::saw_sights = true;
    if (!precision_started_at.load(std::memory_order_relaxed) || precision_weapon != selected_weapon) {
        precision_weapon = selected_weapon;
        precision_started_at.store(now, std::memory_order_relaxed);
    }
    precision_context_until.store(now + 120, std::memory_order_release);
}

void update_native_reticle(std::uint64_t now, double time, bool aiming, bool sights, bool manual) {
    if (!aiming) {
        reticle_context_until.store(0, std::memory_order_relaxed);
        reticle_input_until = 0;
        if (had_aim_view) trace_reticle_session();
        return;
    }
    // Leave the native selection alone while the camera begins the transition.
    if (manual) reticle_input_until = time + 0.14;
    const bool eligible = !sights && time >= reticle_input_until;
    reticle_context_until.store(eligible ? now + 120 : 0, std::memory_order_release);
}

void update_zoom(double time) {
    if (!sampling_zoom) {
        link->sample.store(1, std::memory_order_relaxed);
        sampling_zoom = true;
    }
    if (time < next_zoom_check) return;
    next_zoom_check = time + 0.035;
    vise::NativeCall call;
    if (!invoke(call, CAMERA::GET_FINAL_RENDERED_CAM_FOV) || !fps_assist::valid_fov(call.return_f32())) {
        stop_zoom();
        return;
    }
    const float fov = call.return_f32();
    const auto sample = link->stock.load(std::memory_order_relaxed);
    if (!sample) return;
    const float x = std::bit_cast<float>(std::uint32_t(sample));
    const float y = std::bit_cast<float>(std::uint32_t(sample >> 32));
    if (!std::isfinite(x) || !std::isfinite(y) || x <= 0 || y <= 0) return;
    if (std::abs(fov - stable_fov) > 0.12f) {
        stable_fov = fov;
        stable_since = time;
    }
    Reference* reference = nullptr;
    for (auto& entry : references) {
        if (entry.weapon == selected_weapon) {
            reference = &entry;
            break;
        }
    }
    bool updated = false;
    if (time - stable_since >= 0.16 && (!reference || fov > reference->fov + 0.15f)) {
        if (!reference) reference = &references[next_reference++ % std::size(references)];
        *reference = {selected_weapon, fov, x, y};
        updated = true;
        if (log_transitions) log("FPS Assist: zoom reference " + std::to_string(fov) + " degrees");
    }
    if (reference && (updated || !zoom_applied || std::abs(fov - last_fov) > 0.06f)) {
        const float ratio = fps_assist::zoom_ratio(fov, reference->fov);
        const auto scale_x = std::bit_cast<std::uint32_t>(reference->x * ratio);
        const auto scale_y = std::bit_cast<std::uint32_t>(reference->y * ratio);
        link->target.store(std::uint64_t(scale_x) | (std::uint64_t(scale_y) << 32), std::memory_order_relaxed);
        zoom_applied = true;
        last_fov = fov;
    }
}

void VISE_CALL on_tick(void*, double) {
    const auto now = GetTickCount64();
    const double time = double(now) * 0.001;
    if (!enabled) return;
    retry_startup_hooks(now);
    if (scrapper::second_sling && scrapper::active && now >= scrapper::next_sling_check) {
        scrapper::next_sling_check = now + 40;
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        std::int32_t menu = 1;
        vise::NativeCall player;
        const bool available = pid == GetCurrentProcessId()
            && api->is_menu_open(api->ctx, &menu) == VISE_OK && !menu
            && flag(CAMERA::IS_GAMEPLAY_CAM_RENDERING, true)
            && flag(ANIMSCENE::_IS_CUTSCENE_PLAYING, false)
            && invoke(player, PLAYER::PLAYER_PED_ID) && player.ctx.return_count >= 2;
        const auto ped = available ? player.return_handle() : vise::NativeHandle{};
        scrapper::update_sling(now, ped.valid()
            && flag(PED::IS_PED_ON_FOOT, true, ped)
            && flag(PED::IS_PED_GETTING_INTO_A_VEHICLE, false, ped));
    }
    if (native_reticle_enabled && log_transitions) {
        const auto restored = restored_reticle_type.load(std::memory_order_relaxed);
        if (restored && restored != reported_reticle_type) {
            reported_reticle_type = restored;
            log("FPS Assist: restored native reticle type " + std::to_string(restored));
        }
    }
    bool bridge_ready = connect_truekeys(time);
    const auto serial = bridge_ready ? link->manual.load(std::memory_order_relaxed) : 0;
    const bool manual = bridge_ready && serial != last_serial;
    last_serial = serial;
    const char* blocker = gameplay_blocker();
    if (blocker || !get_weapon(time)) {
        trace_aim(blocker ? blocker : "no eligible gun or player is entering/in a vehicle");
        leave_context();
        return;
    }
    vise::NativeCall sight_state;
    if (!invoke(sight_state, CAMERA::IS_FIRST_PERSON_AIM_CAM_ACTIVE)) {
        trace_aim("sight state native unavailable");
        leave_context();
        return;
    }
    const bool sights = sight_state.return_bool();
    const bool free_aim = flag(PLAYER::IS_PLAYER_FREE_AIMING, true, std::int32_t{0});
    const bool aim_view = free_aim && flag(CAMERA::IS_AIM_CAM_ACTIVE, true);
    if (sling_aim::active) sling_aim::update(now, aim_view);
    if (native_reticle_enabled) update_native_reticle(now, time, aim_view, sights, manual);
    if (iron_sight_precision) update_iron_sight_precision(now, aim_view);
    if (scrapper::active && scrapper::requested) scrapper::update(now, aim_view);
    trace_aim(!free_aim ? "free aim flag off" : !aim_view ? "aim camera flag off"
        : sights ? "first person aim flag on" : "first person aim flag off");
    // The pistol can be aimed while the off hand keeps the weapon-ready flag down.
    // For the reticle, require real free aim and the gun checked above instead.
    show_reticle.store(fps_assist::shoulder_reticle(draw_reticle, free_aim, sights), std::memory_order_relaxed);
    const bool eligible = aim_view && bridge_ready;
    if (aim_view && !had_aim_view) trace_camera("aim started", sights);
    if (log_transitions && !aim_view && had_aim_view) log("FPS Assist: aim released");
    had_aim_view = aim_view;
    if (manual) trace_camera("manual sight input", sights);
    const bool old_preference = aim.prefer_sights;
    if (eligible && (!aim.previously_aiming || aim.weapon != selected_weapon)) aim_settling.begin(time);
    if (eligible && auto_ads && !manual && !aim.switched_this_aim && aim_settling.wants_sample(time)) {
        vise::NativeCall gameplay, rendered;
        const auto gameplay_fov = invoke(gameplay, CAMERA::GET_GAMEPLAY_CAM_FOV) ? gameplay.return_f32() : 0.0f;
        const auto rendered_fov = invoke(rendered, CAMERA::GET_FINAL_RENDERED_CAM_FOV) ? rendered.return_f32() : 0.0f;
        aim_settling.update(time, gameplay_fov, rendered_fov);
    }
    const bool request = aim.tick(time, selected_weapon, eligible, sights, manual, aim_settling.stable);
    if (old_preference != aim.prefer_sights) log(aim.prefer_sights ? "FPS Assist: manual ADS" : "FPS Assist: manual shoulder");
    if (request && auto_ads && bridge_ready) {
        link->request.store(1, std::memory_order_relaxed);
        verify_ads = true;
        ads_deadline = time + 0.5;
        trace_camera("automatic sight toggle requested", sights);
    }
    const bool preferred_view_observed = sights == aim.prefer_sights;
    if (verify_ads && (preferred_view_observed || time >= ads_deadline || !eligible || manual)) {
        if (eligible && !manual) {
            const auto response = link->request.load(std::memory_order_relaxed);
            trace_camera(preferred_view_observed ? "automatic sight toggle observed"
                : response == 3 ? "F19 accepted by TrueKeys, camera unchanged"
                : response == 4 ? "F19 dropped by TrueKeys, input context incompatible"
                : "no acknowledgement from TrueKeys", sights);
        }
        verify_ads = false;
    }
    if (zoom_enabled && eligible && bridge_ready) update_zoom(time);
    else stop_zoom();
}

void VISE_CALL on_hud(void*, const vise_draw_api_v1* draw) {
    if (!show_reticle.load(std::memory_order_relaxed) || !draw || !draw->draw_line
        || draw->viewport_width <= 0 || draw->viewport_height <= 0)
        return;
    const float x = draw->viewport_width * 0.5f, y = draw->viewport_height * 0.5f;
    const float s = draw->viewport_height / 1080.0f;
    const auto stroke = [&](float dx1, float dy1, float dx2, float dy2) {
        draw->draw_line(draw->ctx, x + dx1*s, y + dy1*s, x + dx2*s, y + dy2*s, 0, 0, 0, 0.75f, 3*s);
        draw->draw_line(draw->ctx, x + dx1*s, y + dy1*s, x + dx2*s, y + dy2*s, 1, 1, 1, 0.9f, s);
    };
    stroke(-8,0,-3,0);
    stroke(3,0,8,0);
    stroke(0,-8,0,-3);
    stroke(0,3,0,8);
}

void load_settings() {
    HMODULE self{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&load_settings), &self)) return;
    wchar_t file[32768]{};
    const DWORD n = GetModuleFileNameW(self, file, DWORD(std::size(file)));
    if (!n || n >= std::size(file)) return;
    const auto path = std::wstring(file, n);
    const auto ini = path.substr(0, path.find_last_of(L"\\/") + 1) + L"FPSAssist.ini";
    const auto setting = [&](LPCWSTR key, UINT default_value) {
        return GetPrivateProfileIntW(L"FPSAssist", key, default_value, ini.c_str()) != 0;
    };
    enabled = setting(L"Enabled", 1);
    auto_ads = setting(L"DefaultADS", 1);
    native_reticle_enabled = setting(L"NativeReticle", 0);
    iron_sight_precision = setting(L"IronSightPrecision", 0);
    scrapper::requested = setting(L"VF5CAlignment", 0);
    scrapper::second_sling = setting(L"SecondSlingPreview", 0);
    sling_aim::requested = setting(L"SlingAimFix", 1);
    if (scrapper::requested) {
        const auto read_id = [&](LPCWSTR name) {
            wchar_t buf[32]{};
            if (GetPrivateProfileStringW(L"FPSAssist", name, L"", buf, 32, ini.c_str()) != 16)
                return std::uint64_t{};
            wchar_t* end{};
            auto value = std::wcstoull(buf, &end, 16);
            return end == buf + 16 ? value : std::uint64_t{};
        };
        scrapper::instance = {read_id(L"VF5CInstanceA"), read_id(L"VF5CInstanceB")};
    }
    draw_reticle = setting(L"Reticle", 0) && !native_reticle_enabled;
    zoom_enabled = setting(L"ZoomCompensation", 0);
    log_transitions = setting(L"TraceTransitions", 0);
}
}

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    if (!host || !info || host->abi_major != 1 || host->abi_minor < 4
        || host->size < offsetof(vise_host_api_v1, unregister_hud) + sizeof(host->unregister_hud)
        || !host->target_image || !host->log || !host->invoke_native || !host->is_menu_open
        || !host->register_tick || !host->unregister_tick || !host->register_hud || !host->unregister_hud)
        return VISE_ERR_ABI_MISMATCH;
    vise_target_image_info_v1 target{};
    target.size = sizeof(target);
    if (host->target_image(host->ctx, &target) != VISE_OK || !target.build.data
        || std::string_view(target.build.data, target.build.len) != "1.0.2.1")
        return VISE_ERR_NOT_SUPPORTED;
    api = host;
    load_settings();
    *info = {sizeof(*info), 1, 4, {"FPS Assist", 10}, {"0.1.26", 6}, {"FPS Assist", 10}};
    if (!enabled) return VISE_OK;
    if (api->register_tick(api->ctx, on_tick, nullptr, &tick_handle) != VISE_OK) return VISE_ERR_UNAVAILABLE;
    if (draw_reticle && api->register_hud(api->ctx, on_hud, nullptr, &hud_handle) != VISE_OK) {
        api->unregister_tick(api->ctx, tick_handle);
        tick_handle = {};
        return VISE_ERR_UNAVAILABLE;
    }
    if (iron_sight_precision) {
        const auto status = install_iron_sight_precision(target);
        iron_sight_precision = status == VISE_OK;
        retry_precision = status == VISE_ERR_UNAVAILABLE;
    }
    if (native_reticle_enabled) {
        const auto status = install_native_reticle(target);
        native_reticle_enabled = status == VISE_OK;
        retry_reticle = status == VISE_ERR_UNAVAILABLE;
    }
    if (scrapper::requested || scrapper::second_sling) {
        scrapper::active = scrapper::install(target);
        log(scrapper::active ? "FPS Assist: weapon render hook ready" : "FPS Assist: weapon render hook unavailable",
            scrapper::active ? VISE_LOG_INFO : VISE_LOG_WARN);
    }
    if (sling_aim::requested) {
        sling_aim::active = sling_aim::install(target);
        log(sling_aim::active ? "FPS Assist: sling aim fix ready" : "FPS Assist: sling aim fix unavailable",
            sling_aim::active ? VISE_LOG_INFO : VISE_LOG_WARN);
    }
    if (retry_precision || retry_reticle) {
        retry_image = target;
        hook_retries = 2;
        next_hook_retry = GetTickCount64() + 1500;
    }
    log("FPS Assist 0.1.26 loaded");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    if (tick_handle.id) host->unregister_tick(host->ctx, tick_handle);
    if (hud_handle.id) host->unregister_hud(host->ctx, hud_handle);
    leave_context();
    // VISE retires owned game hooks before calling the shutdown entry point.
    if (link) UnmapViewOfFile(link);
    if (mapping) CloseHandle(mapping);
    link = nullptr;
    mapping = nullptr;
}
