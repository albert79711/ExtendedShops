#include "ui_font.hpp"

#include "../generated/ui_font_data.hpp"

#include <mutex>

namespace extshops {
namespace {

// Loaded once, on first use. The fonts stay until the process ends (a handle is not kept: a hot reload of the mod
// loads them again, which Windows allows).
bool fonts_loaded()
{
    static std::once_flag once;
    static bool ok = false;
    std::call_once(once, [] {
        int loaded = 0;
        for (int i = 0; i < kUiFontCount; ++i) {
            DWORD count = 0;
            if (AddFontMemResourceEx(const_cast<uint8_t*>(kUiFonts[i]), static_cast<DWORD>(kUiFontSizes[i]), nullptr,
                                     &count))
                ++loaded;
        }
        ok = loaded == kUiFontCount;
    });
    return ok;
}

} // namespace

HFONT ui_font(int px, int weight)
{
    // The built-in files carry family names of their own (tools/gen_ui_font.py), each a plain regular font: a Roboto
    // installed on the PC can never be taken instead. Half-bold weights take the Medium file, bold and up the Bold one.
    const wchar_t* face = L"Segoe UI";
    int w = weight;
    if (fonts_loaded()) {
        face = weight >= FW_BOLD ? L"ES Roboto Bold" : weight >= FW_MEDIUM ? L"ES Roboto Medium" : L"ES Roboto";
        w = FW_NORMAL;
    }
    return CreateFontW(-px, 0, 0, 0, w, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, face);
}

HFONT ui_display_font(UiFace face, int px, int tilt)
{
    const bool ours = fonts_loaded();
    const wchar_t* name = face == UiFace::Title ? (ours ? L"ES Marker" : L"Segoe Print")
                                                : (ours ? L"ES Anton" : L"Bahnschrift Condensed");
    return CreateFontW(-px, 0, tilt, tilt, ours ? FW_NORMAL : FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                       ANTIALIASED_QUALITY, 0, name);
}

} // namespace extshops
