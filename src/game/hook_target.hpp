// Tells what stands at the start of a game function before a hook goes there: the game's own code, another mod's jump
// with the game's code still behind it, or something the mod does not know (another game build).
#pragma once

#include <MinHook.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace extshops {

enum class HookTarget {
    kGameCode,    // the bytes the mod expects
    kForeignJump, // another mod's jump; MinHook chains onto it: our detour first, then theirs
    kUnknown,     // neither: left alone
};

// How many of the game's bytes must follow another mod's short jump before the place counts as the known function.
constexpr size_t kMinCodeBehindJump = 4;

// `found` and `code` both hold `size` bytes: what is in memory and what the game's build has there.
inline HookTarget hook_target_kind(const uint8_t* found, const uint8_t* code, size_t size)
{
    if (std::memcmp(found, code, size) == 0)
        return HookTarget::kGameCode;
    // jmp [rip+0] with the address behind it: 14 bytes, usually all the mod knows of the function.
    static constexpr uint8_t kJumpThroughPointer[] = {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};
    if (size >= sizeof kJumpThroughPointer && std::memcmp(found, kJumpThroughPointer, sizeof kJumpThroughPointer) == 0)
        return HookTarget::kForeignJump;
    // jmp rel32 (what MinHook and most hook libraries write): 5 bytes, perhaps filled up to the end of the instruction
    // it cut. Any code can start with E9, so the game's own bytes behind it prove the place (1.1.1: such a jump on the
    // transaction unlock check counted as "another game build" and purchases of locked styles stayed refused).
    constexpr size_t kJumpSize = 5;
    if (size < kJumpSize + kMinCodeBehindJump || found[0] != 0xE9)
        return HookTarget::kUnknown;
    size_t at = kJumpSize;
    while (at < size && found[at] != code[at] && (found[at] == 0x90 || found[at] == 0xCC))
        ++at;
    if (size - at < kMinCodeBehindJump || std::memcmp(found + at, code + at, size - at) != 0)
        return HookTarget::kUnknown;
    return HookTarget::kForeignJump;
}

// Places a MinHook hook on a game function once its first bytes are the game's own (or another mod's jump in front of
// them), queued: MH_ApplyQueued in install_hooks enables every hook at once. A line for `details` either way.
// A short jump counts as another mod's for the next hook (shop/native_hooks_ui.cpp, layout research): nothing of
// that function is known behind its first bytes.
inline bool g_allow_rel_jump = false;
template <typename Fn>
bool hook_code(uintptr_t base, uint32_t rva, const uint8_t* code, size_t code_size, Fn detour, Fn* original,
               const char* name, std::string& details)
{
    void* target = reinterpret_cast<void*>(base + rva);
    // Another mod may have hooked the same function first (game/hook_target.hpp). MinHook chains onto its jump: our
    // detour first, then theirs.
    const auto* found = static_cast<const uint8_t*>(target);
    const HookTarget kind = hook_target_kind(found, code, code_size);
    const bool foreign = kind == HookTarget::kForeignJump || (g_allow_rel_jump && found[0] == 0xE9);
    if (!foreign && kind != HookTarget::kGameCode) {
        char bytes[80] = {};
        int at = 0;
        for (size_t i = 0; i < code_size && i < 16; ++i)
            at += std::snprintf(bytes + at, sizeof bytes - at, " %02X", found[i]);
        details += std::string(name) + ": code does not match this game build, left alone (found" + bytes + ")\n";
        return false;
    }
    void* trampoline = nullptr;
    MH_STATUS st = MH_CreateHook(target, reinterpret_cast<void*>(detour), &trampoline);
    if (st == MH_OK) {
        *original = reinterpret_cast<Fn>(trampoline);
        st = MH_QueueEnableHook(target);
    }
    details += std::string(name) + ": " +
               (st == MH_OK ? (foreign ? "hooked (after another mod's hook)" : "hooked") : MH_StatusToString(st)) +
               "\n";
    return st == MH_OK;
}

} // namespace extshops
