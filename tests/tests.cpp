// Tests of the units that need no game: text, state files, the ini, the hot reload hand-over. Built by tests/run.sh with the same compiler as
// the mod and run on Windows or under Wine. A failed check prints its line; the exit code is the number of failures.
#include "check.hpp"

#include "plugin/config.hpp"
#include "plugin/hot_reload.hpp"
#include "game/state_file.hpp"
#include "game/text.hpp"

#include <windows.h>

#include <string>

using namespace extshops;

namespace {

std::wstring temp_folder()
{
    wchar_t dir[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, dir);
    std::wstring folder = std::wstring(dir) + L"ExtendedShopsTests";
    CreateDirectoryW(folder.c_str(), nullptr);
    return folder + L"\\";
}

bool exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

std::string read_all(const std::wstring& path)
{
    std::string text;
    if (std::FILE* f = _wfopen(path.c_str(), L"r")) { // text mode, as the state files are written
        char buf[256];
        for (size_t n; (n = std::fread(buf, 1, sizeof buf, f)) > 0;)
            text.append(buf, n);
        std::fclose(f);
    }
    return text;
}

void text_goes_both_ways()
{
    CHECK(narrow(L"") == "");
    CHECK(wide("") == L"");
    CHECK(narrow(L"Hairstyle") == "Hairstyle");
    const std::wstring umlauts = L"Bärte für Lucia";
    CHECK(narrow(umlauts) == "B\xC3\xA4rte f\xC3\xBCr Lucia");
    CHECK(wide(narrow(umlauts)) == umlauts);
    const std::wstring beyond_bmp = L"\U0001F488"; // two UTF-16 units, four UTF-8 bytes
    CHECK(narrow(beyond_bmp).size() == 4);
    CHECK(wide(narrow(beyond_bmp)) == beyond_bmp);
}

void state_file_replaces_the_old_one_whole()
{
    const std::wstring path = temp_folder() + L"state.txt";
    DeleteFileW(path.c_str());
    std::FILE* f = open_new_version(path);
    CHECK(f != nullptr);
    if (!f)
        return;
    std::fputs("first\n", f);
    CHECK(!exists(path)); // nothing under the real name until the new version is complete
    put_new_version(f, path);
    CHECK(read_all(path) == "first\n");

    f = open_new_version(path);
    CHECK(f != nullptr);
    if (!f)
        return;
    std::fputs("second\n", f);
    CHECK(read_all(path) == "first\n"); // the old version stays readable while the new one is written
    put_new_version(f, path);
    CHECK(read_all(path) == "second\n");
    CHECK(!exists(path + L".tmp"));

    // the same through an 8-bit path
    const std::string narrow_path = narrow(path);
    f = open_new_version(narrow_path);
    CHECK(f != nullptr);
    if (!f)
        return;
    std::fputs("third\n", f);
    put_new_version(f, narrow_path);
    CHECK(read_all(path) == "third\n");
    DeleteFileW(path.c_str());
}

void ini_is_written_with_defaults_and_keeps_changes()
{
    const std::wstring ini = temp_folder() + L"ExtendedShops.ini", none = temp_folder() + L"no_such_AllStyles.ini";
    DeleteFileW(ini.c_str());
    const RuleSettings defaults;
    RuleSettings s = load_settings(ini, none);
    CHECK(exists(ini)); // the first start writes the file
    CHECK(s.enabled == defaults.enabled);
    CHECK(s.prices == defaults.prices);
    CHECK(s.cross_character == defaults.cross_character);
    CHECK(s.developer == false); // a player's ini never starts in developer mode

    s.prices = !defaults.prices;
    s.cross_character = !defaults.cross_character;
    save_switches(ini, s);
    const RuleSettings again = load_settings(ini, none);
    CHECK(again.prices == s.prices);
    CHECK(again.cross_character == s.cross_character);
    CHECK(again.enabled == defaults.enabled); // a switch nobody changed keeps its value

    CHECK(load_text(ini, L"no_such_text_key", L"fallback") == "fallback");
    save_hair_template(ini, 0x1234ABCDu);
    CHECK(load_hair_template(ini) == 0x1234ABCDu);
    CHECK(describe_switches(again).find("prices") != std::string::npos);
    DeleteFileW(ini.c_str());
}

void handover_reaches_the_next_copy()
{
    Handover h;
    h.values["visit"] = {0x1234, 0, ~0ull, 0xE57D5A31u};
    h.values["marks"] = {(uint64_t(0xAABBCCDDu) << 32) | 0x11223344u};
    h.values["empty"] = {};
    const Handover back = handover_from_text(handover_to_text(h));
    CHECK(back.values == h.values);
    CHECK(back.find("missing") == nullptr);

    bool found = true;
    handover_take(&found); // nothing left by a copy before
    CHECK(!found);
    handover_leave(h);
    const Handover taken = handover_take(&found);
    CHECK(found);
    CHECK(taken.values == h.values);
    handover_take(&found); // taken once only
    CHECK(!found);
}

} // namespace

int main()
{
    text_goes_both_ways();
    state_file_replaces_the_old_one_whole();
    ini_is_written_with_defaults_and_keeps_changes();
    handover_reaches_the_next_copy();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
