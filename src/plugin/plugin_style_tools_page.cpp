// The mod window's "Sort & check" page (1.1.0-dev.150, Nico 2026-12-15: "Fix categories" and "Check copies" in the
// main menu for every player, plus an export, so the sorting players send in can become the mod's default). The tools
// themselves are the copy check (styles/kept_styles_copy_check.cpp) in random mode; this page starts them, says how
// far the player got and writes the export.
#include "plugin/plugin_internal.hpp"

#include "shop/category_fixes.hpp"
#include "shop/style_copies.hpp"

#include <cstdio>

namespace es_plugin {

namespace {

// The whole file as text ("" when there is none).
std::string read_whole_file(const std::wstring& path)
{
    std::string text;
    if (FILE* f = _wfopen(path.c_str(), L"rb")) {
        char buffer[4096];
        for (size_t n; (n = fread(buffer, 1, sizeof buffer, f)) > 0;)
            text.append(buffer, n);
        fclose(f);
    }
    return text;
}

// "12 of 485 groups checked, 9 the same" from the second line of copy_check.txt; "" before the first check.
std::string copy_check_progress()
{
    const std::string text = read_whole_file(g_dir + L"copy_check.txt");
    const size_t at = text.find("# checked ");
    unsigned checked = 0, groups = 0, same = 0, different = 0;
    if (at == std::string::npos || std::sscanf(text.c_str() + at, "# checked %u of %u groups: same %u, different %u",
                                               &checked, &groups, &same, &different) != 4)
        return {};
    return std::to_string(checked) + " of " + std::to_string(groups) + " groups checked, " + std::to_string(same) +
           " the same";
}

// Close the window (and the pause menu it was opened from), then start the tool: random mode and its panel come
// first, the tool once the window is gone.
void start_tool(void (*start)())
{
    g_info_random_on = true;
    close_window_into_game(start);
}
void start_sort_styles() { extshops::kept_styles_start_check(true); }
void start_find_copies() { extshops::kept_styles_start_check(false); }
void start_removed_copies_check() { extshops::kept_styles_start_removed_copies_check(); }

// Both files in one, with a header, into plugins\ExtendedShops\exports; the folder opens with it marked.
// tools/gen_default_category_fixes.py reads it to make the sorting the mod's default.
void export_sorting()
{
    const std::string fixes = read_whole_file(g_dir + L"category_fixes.txt");
    const std::string copies = read_whole_file(g_dir + L"copy_check.txt");
    if (extshops::category_fix_count() == 0 && copies.empty()) {
        menu_message("Nothing to export yet: sort styles or find copies first", "sort_export");
        return;
    }
    SYSTEMTIME now{};
    GetLocalTime(&now);
    char stamp[32];
    std::snprintf(stamp, sizeof stamp, "%04u-%02u-%02u %02u:%02u", now.wYear, now.wMonth, now.wDay, now.wHour,
                  now.wMinute);
    std::string text = "# ExtendedShops sorting export, " + std::string(stamp) + ", version " + kVersion + "\n";
    text += "# Made with the mod window's Sort & check page. Nothing in it says who made it.\n";
    text += "# For the mod's author: tools/gen_default_category_fixes.py <repo> <this file>\n\n";
    text += "== category_fixes.txt (" + std::to_string(extshops::category_fix_count()) + " styles moved) ==\n" + fixes;
    if (!fixes.empty() && fixes.back() != '\n')
        text += "\n";
    text += "\n== copy_check.txt ==\n" + copies;
    const std::wstring folder = g_dir + L"exports\\";
    CreateDirectoryW(folder.c_str(), nullptr);
    wchar_t name[64];
    swprintf(name, 64, L"ExtendedShops_sorting_%04u-%02u-%02u_%02u%02u%02u.txt", now.wYear, now.wMonth, now.wDay,
             now.wHour, now.wMinute, now.wSecond);
    const std::wstring path = folder + name;
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) {
        menu_message("The export file could not be written", "sort_export");
        return;
    }
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
    log_line("menu window: sorting exported (" + std::to_string(extshops::category_fix_count()) + " styles moved, " +
             std::to_string(copies.size() / 1024) + " KB copy check)");
    menu_message("Saved in plugins\\ExtendedShops\\exports: send it to the mod's author to make it the default",
                 "sort_export");
    ShellExecuteW(nullptr, L"open", L"explorer.exe", (L"/select,\"" + path + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
}

} // namespace

extshops::GuiPage style_tools_page()
{
    extshops::GuiPage page{
        "Sort & check", "Put NPC styles into the right tabs and find styles that look the same.", {}};
    extshops::GuiRow t;
    t.kind = extshops::GuiKind::Text;
    t.label =
        "The mod sorts thousands of NPC styles from the game's data, and some land in the wrong tab. Your character "
        "wears each style in turn; you say where it belongs. Your look comes back when you are done.";
    page.rows.push_back(t);

    page.rows.push_back(section_row("Sort styles"));
    page.rows.push_back(
        action_row("sort_styles", "Sort styles into the right tabs",
                   "Hairstyles, hair colours, beards, piercings, moustache and beard colours, one tab at a time. "
                   "Pick the right tab with up / down and press select; the next style goes on by itself. Saved at "
                   "once; the shops show it after a game restart."));
    {
        extshops::GuiRow r = info_row("Styles you moved", std::to_string(extshops::category_fix_count()) + " (" +
                                                              std::to_string(extshops::default_category_fix_count()) +
                                                              " sorted by the mod already)");
        r.focus = true;
        r.help =
            "Kept in plugins\\ExtendedShops\\category_fixes.txt. The mod already ships the sorting players sent in; "
            "a style you move yourself follows your choice.";
        page.rows.push_back(std::move(r));
    }

    // dev.152: copies and the export in the right column
    page.right_from = static_cast<int>(page.rows.size());
    page.rows.push_back(section_row("Find copies"));
    page.rows.push_back(action_row(
        "find_copies", "Find styles that look the same",
        "Styles whose game data is the same, one group at a time. Switch through them with left / right, then answer: "
        "the same, or different. Picks up where you stopped last time."));
    {
        const std::string progress = copy_check_progress();
        extshops::GuiRow r = info_row("Groups checked", progress.empty() ? "Not started yet" : progress);
        r.focus = true;
        r.help = "Kept in plugins\\ExtendedShops\\copy_check.txt. Of styles you mark as the same, the shops show "
                 "only one, in every tab, after a game restart.";
        page.rows.push_back(std::move(r));
    }

    // dev.160 (Nico 2026-12-15: "nur die Sachen kontrollieren, die du entfernen willst"): developer=1 only, the
    // styles the mod leaves out as proven copies, each beside the style it copies.
    if (g_rules.settings().developer)
        page.rows.push_back(action_row(
            "check_removed", "Check the copies the mod removes",
            "Developer: only the " + std::to_string(extshops::proven_copy_count()) +
                " styles the mod leaves out because their data is the same as another style's. Each group starts "
                "with the style that stays, then its removed copies. Answer the same or different; saved in "
                "plugins\\ExtendedShops\\removed_copies_check.txt."));

    page.rows.push_back(section_row("Share"));
    page.rows.push_back(action_row("sort_export", "Export my sorting",
                                   "Writes both lists into one file in plugins\\ExtendedShops\\exports and opens that "
                                   "folder. Send it to the mod's author: your sorting can become the default for "
                                   "every player. Nothing is sent by the mod."));
    return page;
}

bool style_tools_page_do(const extshops::GuiInput& in)
{
    if (in.id == "sort_styles")
        start_tool(&start_sort_styles);
    else if (in.id == "find_copies")
        start_tool(&start_find_copies);
    else if (in.id == "check_removed")
        start_tool(&start_removed_copies_check);
    else if (in.id == "sort_export")
        export_sorting();
    else
        return false;
    return true;
}

} // namespace es_plugin
