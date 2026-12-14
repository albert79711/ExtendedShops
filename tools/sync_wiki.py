#!/usr/bin/env python3
"""Writes the guide from docs/ into a checkout of the GitHub wiki.

    python3 tools/sync_wiki.py <wiki checkout>

docs/guide.md becomes the wiki page "Guide", docs/guide.de.md the page "Handbuch". Links to other files of the
repository become links to github.com, pictures load from raw.githubusercontent.com (the wiki can't see repo files).
Home.md and _Sidebar.md are written too. Run by .github/workflows/wiki.yml on every push to main.
"""
import os
import posixpath
import re
import sys

REPO = os.environ.get("GITHUB_REPOSITORY", "iMex6K/ExtendedShops")
BRANCH = os.environ.get("WIKI_SOURCE_BRANCH", "main")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAGES = {"docs/guide.md": "Guide", "docs/guide.de.md": "Handbuch"}
PICTURE = (".jpg", ".jpeg", ".png", ".gif", ".svg", ".webp")
NOTE = "<!-- Written by tools/sync_wiki.py from {src}. Edit that file in the repository, not this page. -->\n"


def target(path, base_dir):
    if path.startswith(("http://", "https://", "mailto:", "#")):
        return path
    raw, _, anchor = path.partition("#")
    raw, _, query = raw.partition("?")
    full = posixpath.normpath(posixpath.join(base_dir, raw)) if raw else ""
    if full in PAGES:
        url = PAGES[full]
    elif full.lower().endswith(PICTURE):
        url = f"https://raw.githubusercontent.com/{REPO}/{BRANCH}/{full}" + (f"?{query}" if query else "")
    elif full in ("README.md", "."):
        url = f"https://github.com/{REPO}"
    elif full == "README.de.md":
        url = f"https://github.com/{REPO}/blob/{BRANCH}/README.de.md"
    else:
        url = f"https://github.com/{REPO}/blob/{BRANCH}/{full}"
    return url + (f"#{anchor}" if anchor else "")


def convert(src):
    text = open(os.path.join(ROOT, src), encoding="utf-8").read()
    base = posixpath.dirname(src)
    text = re.sub(r'((?:src|href)=")([^"]+)', lambda m: m.group(1) + target(m.group(2), base), text)
    text = re.sub(r"(\]\()([^)\s]+)", lambda m: m.group(1) + target(m.group(2), base), text)
    return NOTE.format(src=src) + text


HOME = """<p align="center"><img src="https://raw.githubusercontent.com/{repo}/{branch}/docs/images/readme/banner.jpg" alt="ExtendedShops" width="100%"></p>

# ExtendedShops wiki

- **[Guide (English)](Guide)**: installing, every feature, every setting, other mods, known issues, how it works
- **[Handbuch (Deutsch)](Handbuch)**: Installieren, jede Funktion, jede Einstellung, andere Mods, bekannte Probleme

Download and the short overview: [README](https://github.com/{repo}) · [Releases](https://github.com/{repo}/releases)
"""

SIDEBAR = """**ExtendedShops**

- [Home](Home)
- [Guide (English)](Guide)
- [Handbuch (Deutsch)](Handbuch)
- [Download](https://github.com/{repo}/releases)
- [Report a bug](https://github.com/{repo}/issues/new)
"""


def main():
    wiki = sys.argv[1]
    for src, page in PAGES.items():
        open(os.path.join(wiki, page + ".md"), "w", encoding="utf-8").write(convert(src))
    open(os.path.join(wiki, "Home.md"), "w", encoding="utf-8").write(HOME.format(repo=REPO, branch=BRANCH))
    open(os.path.join(wiki, "_Sidebar.md"), "w", encoding="utf-8").write(SIDEBAR.format(repo=REPO))
    print("wiki pages written:", ", ".join(list(PAGES.values()) + ["Home", "_Sidebar"]))


if __name__ == "__main__":
    main()
