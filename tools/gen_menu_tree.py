#!/usr/bin/env python3
"""Writes the list of the entries of the plugin menu from the source code.

Sango Studio (the page Menu) shows this list: the maker of a ROM chooses the entries that the player does not see. The list is made from
the page functions of the plugin (`void LoadXxxPage(MainApplication& app, void* args)`, and the helpers that take `MainApplication& app`), starting at `LoadTopPage`: an entry is a call
`.Add("Name", ...)` or `.AddType("Name", ...)` with a fixed text, and a page is an entry whose second argument is another page function.
The names that the code builds at run time (with `snprintf`) are not in the list: they are inside a page that is.

Each line of the file: way, a tab, `page` or `entry`, a tab, the description. The ways use " > " between the names.

Usage: python tools/gen_menu_tree.py [output file]
The default output is ../../Documents/sango-studio/module/menu/data/menu_tree.txt when that folder exists, else menu_tree.txt here.
"""

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCES = ["lib/src/ui", "overlay/src"]
TOP = "LoadTopPage"
SEPARATOR = " > "

STRING = r'"((?:[^"\\]|\\.)*)"'
FUNCTION = re.compile(r"void\s+(\w+)\s*\(\s*MainApplication&\s*app\b[^)]*\)\s*\{")
ENTRY = re.compile(r"\.(Add|AddType)\(\s*" + STRING + r"(?:\s*,\s*(\w+))?")
CALL = re.compile(r"\.(Add|AddType|AddSection)\(")
DESCRIPTION = re.compile(r"\.WithDescription\(((?:\s*" + STRING + r")+)\s*\)")


def unescape(text):
    return re.sub(r"\\(.)", lambda m: {"n": " ", "t": " "}.get(m.group(1), m.group(1)), text)


def read_sources():
    text = ""
    for folder in SOURCES:
        for base, _, files in os.walk(os.path.join(ROOT, folder)):
            for name in sorted(files):
                if name.endswith(".cc"):
                    with open(os.path.join(base, name), encoding="utf-8", errors="ignore") as handle:
                        text += handle.read() + "\n"
    return text


def body_of(text, start):
    """The text of the block that opens just before `start`."""
    depth = 1
    place = start
    while place < len(text) and depth:
        char = text[place]
        if char == '"':
            place += 1
            while place < len(text) and text[place] != '"':
                place += 2 if text[place] == "\\" else 1
        elif char == "'":
            place += 1
            while place < len(text) and text[place] != "'":
                place += 2 if text[place] == "\\" else 1
        elif char == "/" and text[place : place + 2] == "//":
            place = text.find("\n", place)
            if place < 0:
                break
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
        place += 1
    return text[start : place - 1]


def page_functions(text):
    pages = {}
    for match in FUNCTION.finditer(text):
        pages.setdefault(match.group(1), body_of(text, match.end()))
    return pages


# An entry that a loop adds from a table: `app.Add(move.first, ...)` over `static const ... = {{"Cut", id}, ...};`.
TABLE = re.compile(r"static\s+const\s+[^;=(]*=\s*\{")
LOOP_ADD = re.compile(r"\.Add\(\s*[A-Za-z_]\w*\s*(?:\.|\[)")
TABLE_NAME = re.compile(r"\{\s*" + STRING)
INLINE = re.compile(r"\b(\w+)\(\s*app\s*[,)]")


def entries_of(body, pages, seen=None):
    """The entries with a fixed name, in order: (name, page function or None, description).

    A page that calls another page function in its own body (`LoadGameTimePage(app, args);`) has the entries of that function too."""
    seen = seen or set()
    found = []
    calls = list(CALL.finditer(body))
    for place, match in enumerate(ENTRY.finditer(body)):
        after = body[match.end() :]
        next_call = CALL.search(after)
        chain = after[: next_call.start()] if next_call else after
        description = DESCRIPTION.search(chain)
        words = ""
        if description:
            words = "".join(unescape(part) for part in re.findall(STRING, description.group(1)))
        target = match.group(3) if match.group(3) and match.group(3) in pages else None
        found.append((unescape(match.group(2)), target, " ".join(words.split())))
    del calls
    if LOOP_ADD.search(body):
        for table in TABLE.finditer(body):
            block = body_of(body, table.end())
            for name in TABLE_NAME.findall(block):
                found.append((unescape(name), None, ""))
    for match in INLINE.finditer(body):
        name = match.group(1)
        if name in pages and name not in seen:
            seen.add(name)
            found += entries_of(pages[name], pages, seen)
    return found


def walk(pages, name, way, stack, out):
    for entry, target, description in entries_of(pages[name], pages):
        path = way + SEPARATOR + entry if way else entry
        out.append((path, target is not None, description))
        if target is not None and target not in stack:
            walk(pages, target, path, stack + [target], out)


def reachable(pages):
    names = set()

    def collect(name, stack):
        names.add(name)
        for _, target, _ in entries_of(pages[name], pages):
            if target is not None and target not in stack:
                collect(target, stack + [target])

    collect(TOP, [TOP])
    return names


def main():
    text = read_sources()
    pages = page_functions(text)
    if TOP not in pages:
        sys.exit("no " + TOP)
    out = []
    walk(pages, TOP, "", [TOP], out)
    seen = set()
    lines = ["# Sango menu tree: way, kind (page or entry), description. Written by tools/gen_menu_tree.py from the source code."]
    for path, is_page, description in out:
        if path in seen:
            continue
        seen.add(path)
        lines.append("%s\t%s\t%s" % (path, "page" if is_page else "entry", description))
    # The pages that no entry opens by name (their lists are built at run time): their entries are not in the list, and a test of the
    # studio wants to know them.
    unlisted = set()
    inside = reachable(pages)
    for name, body in pages.items():
        if name not in inside:
            unlisted.update(entry for entry, _, _ in entries_of(body, pages))
    lines.append("# unlisted: " + "|".join(sorted(unlisted)))
    if len(sys.argv) > 1:
        target = sys.argv[1]
    else:
        studio = os.path.join(os.path.dirname(ROOT), "..", "Documents", "sango-studio", "module", "menu", "data")
        studio = os.path.normpath(os.path.join(ROOT, "..", "..", "..", "Documents", "sango-studio", "module", "menu", "data"))
        target = os.path.join(studio, "menu_tree.txt") if os.path.isdir(studio) else "menu_tree.txt"
    with open(target, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines) + "\n")
    print("%d lines in %s" % (len(lines) - 1, target))


main()
