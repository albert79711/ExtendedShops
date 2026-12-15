#include "game/process_end.hpp"

#include "game/game_call_mark.hpp"

#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cstring>

namespace extshops {
namespace {

using NtTerminateProcessFn = LONG(NTAPI*)(HANDLE, LONG);

// mov r10, rcx; mov eax, <syscall number>: the start of every system call stub in ntdll of Windows 10 and 11
constexpr uint8_t kNtTerminateProcessCode[] = {0x4C, 0x8B, 0xD1, 0xB8};

NtTerminateProcessFn g_orig_terminate_process = nullptr;
std::atomic<ProcessEndHandler> g_handler{nullptr};
std::atomic<bool> g_told{false};

// The process itself: the pseudo handle, or a real handle that names this process. A null handle only ends the
// other threads (ExitProcess does that first, then the DLL detach runs).
bool names_this_process(HANDLE process)
{
    if (process == GetCurrentProcess())
        return true;
    return process && GetProcessId(process) == GetCurrentProcessId();
}

LONG NTAPI detour_terminate_process(HANDLE process, LONG exit_status)
{
    const GameCallMark mark("process end", "detour_terminate_process");
    if (names_this_process(process) && !g_told.exchange(true))
        if (const ProcessEndHandler handler = g_handler.load())
            handler(static_cast<uint32_t>(exit_status));
    return g_orig_terminate_process(process, exit_status);
}

} // namespace

void process_end_set_handler(ProcessEndHandler handler) { g_handler.store(handler); }

bool hook_process_end(std::string& details)
{
    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    void* target = ntdll ? reinterpret_cast<void*>(GetProcAddress(ntdll, "NtTerminateProcess")) : nullptr;
    if (!target) {
        details += "process end: NtTerminateProcess not found, left alone\n";
        return false;
    }
    if (std::memcmp(target, kNtTerminateProcessCode, sizeof kNtTerminateProcessCode) != 0) {
        details += "process end: NtTerminateProcess starts differently (another hook?), left alone\n";
        return false;
    }
    void* trampoline = nullptr;
    MH_STATUS st = MH_CreateHook(target, reinterpret_cast<void*>(&detour_terminate_process), &trampoline);
    if (st == MH_OK) {
        g_orig_terminate_process = reinterpret_cast<NtTerminateProcessFn>(trampoline);
        st = MH_QueueEnableHook(target);
    }
    details += std::string("process end: ") + (st == MH_OK ? "hooked" : MH_StatusToString(st)) + "\n";
    return st == MH_OK;
}

} // namespace extshops
