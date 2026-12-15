// The mod window's Install page (1.0.49): whether the mod is installed so that it runs, the mods known to clash with
// it and the other mods in the game. The check itself is install_check.cpp.
#include "plugin/plugin_internal.hpp"

namespace es_plugin {

namespace {

extshops::GuiRow finding_row(const extshops::InstallFinding& f)
{
    extshops::GuiRow r = info_row(f.label, f.ok ? f.value : "Problem: " + f.value);
    r.focus = true; // the cursor stops on it, its help shows
    r.help = f.help;
    return r;
}

} // namespace

extshops::GuiPage install_page()
{
    extshops::GuiPage page{"Install", "Whether ExtendedShops is installed so that it runs, and the other mods.", {}};
    const extshops::InstallReport r = extshops::install_check_report();
    extshops::GuiRow result = info_row("Result", !r.done ? "checking ..." : r.runs ? "Runs" : "Problem: " + r.reason);
    result.focus = true;
    result.help = "Everything below in one word. The same is written to logs\\install_check.txt, for bug reports.";
    page.rows.push_back(result);
    if (!r.done)
        return page;
    page.rows.push_back(section_row("Checks"));
    for (const extshops::InstallFinding& f : r.checks)
        page.rows.push_back(finding_row(f));
    page.rows.push_back(section_row("Mods known to clash"));
    if (r.conflicts.empty())
        page.rows.push_back(info_row("None found", ""));
    for (const extshops::InstallFinding& f : r.conflicts)
        page.rows.push_back(finding_row(f));
    page.rows.push_back(section_row("Other mods"));
    if (r.mods.empty())
        page.rows.push_back(info_row("None found", ""));
    for (const extshops::InstallFinding& f : r.mods)
        page.rows.push_back(finding_row(f));
    page.rows.push_back(section_row("Tools"));
    page.rows.push_back(action_row("install_check_again", "Check again",
                                   "Looks at the folder again, for example after you removed a mod."));
    page.rows.push_back(action_row("install_check_open", "Open install_check.txt",
                                   "Opens the result as a text file, to attach it to a bug report."));
    return page;
}

bool install_page_do(const extshops::GuiInput& in)
{
    if (in.id == "install_check_again")
        extshops::install_check_start();
    else if (in.id == "install_check_open")
        ShellExecuteW(nullptr, L"open", extshops::install_check_file().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    else
        return false;
    return true;
}

} // namespace es_plugin
