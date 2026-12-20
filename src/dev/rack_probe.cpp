#include "dev/rack_probe.hpp"
#include "dev/dev_triggers.hpp"
#include "game/log.hpp"
#include "game/mod_files.hpp"

#include <windows.h>

#include <string>

namespace extshops {

void rack_probe_tick(double dt)
{
    static double since = 0.0;
    since += dt;
    if (!dev_triggers() || since < 1.0)
        return;
    since = 0.0;
    const std::wstring path = mod_folder() + L"rack_probe.request";
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        return;
    DeleteFileW(path.c_str());
    const int mode = (g_rack_probe_mode.load() + 1) % 3;
    g_rack_probe_mode.store(mode);
    log_text_line(LogArea::Shop, mode == 0   ? "dev: rack probe: racks answered as always"
                                 : mode == 1 ? "dev: rack probe: every second NPC garment left out of the racks"
                                             : "dev: rack probe: first and second NPC garment of each rack swapped");
}

} // namespace extshops
