#!/usr/bin/env python3
"""Builds the mod's page for GitHub Pages into a folder (default _site/): docs/site/index.html with its {{...}} places
filled, every picture the page or its style sheet names copied from docs/ (cut-out figures made smaller), and the
fonts from assets/fonts. The "pages" workflow then runs the Tailwind CLI on docs/site/site.css into the same folder.

Filled from the repository, so the page never needs its own copy:
  {{VERSION}}       the newest released version in docs/CHANGELOG.md
  {{HIGHLIGHTS}}    that version's Highlights list
  {{KNOWN_ISSUES}}  the README's Known issues list
Usage: build_site.py [out_folder]"""
import html
import os
import re
import shutil
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SITE = os.path.join(ROOT, "docs", "site")
FIGURE_HEIGHT = 640  # the cut-outs are 1240 px high; the preset cards show them at about 256 px


def inline_markdown(text):
    """The little Markdown the README and changelog use in a list line: bold, italic, code, links."""
    out = html.escape(text, quote=False)
    out = re.sub(r"`([^`]+)`", r"<code>\1</code>", out)
    out = re.sub(r"\*\*(.+?)\*\*", r'<b class="text-zinc-100">\1</b>', out)
    out = re.sub(r"(?<!\*)\*([^*]+)\*(?!\*)", r"<i>\1</i>", out)
    out = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", r'<a href="\2">\1</a>', out)
    return out


def list_items(lines):
    """Turns "- item" lines (with indented continuation lines) into <li> lines."""
    items = []
    for line in lines:
        if line.startswith("- "):
            items.append(line[2:].strip())
        elif line.startswith("  ") and items:
            items[-1] += " " + line.strip()
    if not items:
        sys.exit("build_site: found no list items")
    return "\n".join(f"      <li>{inline_markdown(i)}</li>" for i in items)


def newest_release(changelog):
    """Version and Highlights list of the first released section (not [Unreleased])."""
    match = re.search(r"^## \[(\d+\.\d+\.\d+)\][^\n]*\n(.*?)(?=^## \[)", changelog, re.M | re.S)
    if not match:
        sys.exit("build_site: no released version in docs/CHANGELOG.md")
    body = match.group(2)
    high = re.search(r"^### Highlights\n(.*?)(?=^Restart needed|^### )", body, re.M | re.S)
    if not high:
        sys.exit(f"build_site: {match.group(1)} has no Highlights")
    return match.group(1), list_items(high.group(1).splitlines())


def known_issues(readme):
    match = re.search(r'<a name="known-issues"></a>\n(.*?)(?=<a name=)', readme, re.S)
    if not match:
        sys.exit("build_site: no Known issues in README.md")
    return list_items(match.group(1).splitlines())


def copy_pictures(page, out):
    """Copies every images/..., screenshots/... the page or site.css names, from docs/."""
    with open(os.path.join(SITE, "site.css"), encoding="utf-8") as f:
        style = f.read()
    names = set(re.findall(r"(?:images|screenshots)/[\w./-]+\.(?:jpg|png|gif)", page + style))
    for name in sorted(names):
        source = os.path.join(ROOT, "docs", name)
        if not os.path.isfile(source):
            sys.exit(f"build_site: the page names {name}, which is not in docs/")
        target = os.path.join(out, name)
        os.makedirs(os.path.dirname(target), exist_ok=True)
        if name.startswith("images/cutouts/"):
            figure = Image.open(source)
            width = round(figure.size[0] * FIGURE_HEIGHT / figure.size[1])
            figure.resize((width, FIGURE_HEIGHT), Image.LANCZOS).save(target, optimize=True)
        else:
            shutil.copyfile(source, target)
    return len(names)


def main():
    out = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "_site"))
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    with open(os.path.join(ROOT, "docs", "CHANGELOG.md"), encoding="utf-8") as f:
        version, highlights = newest_release(f.read())
    with open(os.path.join(ROOT, "README.md"), encoding="utf-8") as f:
        issues = known_issues(f.read())
    with open(os.path.join(SITE, "index.html"), encoding="utf-8") as f:
        page = f.read()
    page = page.replace("{{VERSION}}", version).replace("{{HIGHLIGHTS}}", highlights)
    page = page.replace("{{KNOWN_ISSUES}}", issues)
    left = re.findall(r"\{\{\w+\}\}", page)
    if left:
        sys.exit(f"build_site: nothing fills {', '.join(left)}")
    with open(os.path.join(out, "index.html"), "w", encoding="utf-8") as f:
        f.write(page)
    pictures = copy_pictures(page, out)
    os.makedirs(os.path.join(out, "fonts"))
    for weight in ("Regular", "Medium", "Bold"):
        shutil.copyfile(os.path.join(ROOT, "assets", "fonts", f"Roboto-{weight}.ttf"),
                        os.path.join(out, "fonts", f"Roboto-{weight}.ttf"))
    shutil.copyfile(os.path.join(ROOT, "assets", "fonts", "Roboto-LICENSE.txt"),
                    os.path.join(out, "fonts", "Roboto-LICENSE.txt"))
    open(os.path.join(out, ".nojekyll"), "w").close()
    print(f"build_site: {version}, {pictures} pictures -> {out}")


if __name__ == "__main__":
    main()
