#pragma once
// Style converter (0.32.13x): NPC hair, piercings and grillz made for the other body are converted from the
// user's own game files by esconvert.exe (tools/esconvert) into plugins\ExtendedShops\converted\, in the
// background at low priority; body_fit streams them under the original model names (see body_fit.cpp, Repl).
#include <cstdint>
#include <string>

namespace extshops {

enum ConvertKind : int { kConvHair = 0, kConvPiercings = 1, kConvGrillz = 2, kConvMakeup = 3, kConvKinds = 4 };

void convert_configure(const std::wstring& dir, const std::wstring& ini, uintptr_t image_base,
                       void (*log)(const std::string&));
// Plugin thread, every frame: progress of a running conversion, request files, the first-start notice.
void convert_tick(double dt);
// Models listed for a kind (both bodies) and the disk size measured for them (0 = not measured yet).
int convert_count(int kind);
uint64_t convert_bytes(int kind);
bool convert_kind_wanted(int kind);
void convert_set_kind(int kind, bool on);
bool convert_running();
void convert_start();          // converts the chosen kinds (again)
void convert_delete();         // removes the converted files, the game's own models are used again
void convert_shutdown();       // stops a running conversion

} // namespace extshops
