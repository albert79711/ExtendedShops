// ExtendedShops - keeps a converted file the game cannot open from crashing it (1.0.25, outside report 2026-12-14:
// Vodka 0.7.2 ended in the game's own int3 with OBJECT_PATH_NOT_FOUND as soon as a converted slot was read).
// Two guards: every converted file is opened once through the game's own CreateFileW (the runner's path handling)
// before a slot points at it; and a marker file says a session with switched slots ended in a crash, so the next
// start leaves the converted files off instead of crashing again. A plain close (Vodka ends the process without the
// DLL detach) takes the marker away (game/process_end.hpp, dev.53). Details go to body_fit_files.log.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

enum class LastBodyFitSession { Fine, EndedInCrash, StillPaused };

// Game start (not a hot reload). `dir` holds converted.txt. A crash of the last session while converted slots were
// switched pauses body fit until the next version of the mod, or until the player switches it on again.
LastBodyFitSession body_fit_guard_start(const std::wstring& dir, const char* version, uintptr_t image_base,
                                        void (*log)(const std::string&));
// Hot reload: the same folder and log, the last session's state is not looked at.
void body_fit_guard_configure(const std::wstring& dir, uintptr_t image_base, void (*log)(const std::string&));
void body_fit_guard_note_switch(); // a converted slot went on: the marker is written (once)
void body_fit_guard_clean_end();   // the mod shuts down normally: the marker goes
// The game closes without a crash (game/process_end.hpp, DllMain): the marker goes, without waiting for the lock.
// A crash keeps it: the next start leaves the converted files off.
void body_fit_guard_game_closed();
void body_fit_guard_clear_pause(); // the player switched body fit on in the mod's window
// False when the game cannot open the file (logged once per file); true too when it cannot be tested.
bool body_fit_guard_game_opens(const std::string& utf8_path);

} // namespace extshops
