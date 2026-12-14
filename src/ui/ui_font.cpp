#include "ui_font.hpp"

#include "../generated/ui_font_data.hpp"

#include <mutex>

namespace extshops {
namespace {

// Loaded once, on first use. The fonts stay until the process ends (a handle is not kept: a hot reload of the mod
// loads them again, which Windows allows).
bool roboto_loaded()
{
    static std::once_flag once;
    static bool ok = false;
    std::call_once(once, [] {
        int loaded = 0;
        for (int i = 0; i < 3; ++i) {
            DWORD count = 0;
            if (AddFontMemResourceEx(const_cast<uint8_t*>(kUiFonts[i]), static_cast<DWORD>(kUiFontSizes[i]), nullptr,
                                     &count))
                ++loaded;
        }
        ok = loaded == 3;
    });
    return ok;
}

} // namespace

HFONT ui_font(int px, int weight)
{
    // Roboto's files name themselves "Roboto" (Regular, Bold) and "Roboto Medium": the half-bold weights take the
    // Medium file, everything from bold up the Bold one.
    const wchar_t* face = L"Segoe UI";
    int w = weight;
    if (roboto_loaded()) {
        if (weight >= FW_BOLD) {
            face = L"Roboto";
            w = FW_BOLD;
        } else if (weight >= FW_MEDIUM) {
            face = L"Roboto Medium";
            w = FW_NORMAL;
        } else {
            face = L"Roboto";
            w = FW_NORMAL;
        }
    }
    return CreateFontW(-px, 0, 0, 0, w, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, face);
}

} // namespace extshops
