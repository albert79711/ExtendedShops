#include "game/title_imports.hpp"

#include "game/game_image.hpp"

#include <windows.h>

#include <cstring>

namespace extshops {

void* title_import(uintptr_t image_base, const char* name)
{
    if (!image_base)
        return nullptr;
    const auto* base = reinterpret_cast<const uint8_t*>(image_base);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (!readable(dos, sizeof *dos) || dos->e_magic != IMAGE_DOS_SIGNATURE)
        return nullptr;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (!readable(nt, sizeof *nt) || nt->Signature != IMAGE_NT_SIGNATURE)
        return nullptr;
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress)
        return nullptr;
    for (auto* imp = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress);
         readable(imp, sizeof *imp) && imp->Name; ++imp) {
        if (!imp->OriginalFirstThunk || !imp->FirstThunk)
            continue;
        auto* names = reinterpret_cast<const IMAGE_THUNK_DATA64*>(base + imp->OriginalFirstThunk);
        auto* slots = reinterpret_cast<const IMAGE_THUNK_DATA64*>(base + imp->FirstThunk);
        for (; readable(names, sizeof *names) && names->u1.AddressOfData; ++names, ++slots) {
            if (IMAGE_SNAP_BY_ORDINAL64(names->u1.Ordinal))
                continue;
            const auto* by_name = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
            if (!readable(by_name, sizeof *by_name + 64) || std::strcmp(by_name->Name, name) != 0)
                continue;
            if (!readable(slots, sizeof *slots))
                return nullptr;
            return reinterpret_cast<void*>(slots->u1.Function);
        }
    }
    return nullptr;
}

} // namespace extshops
