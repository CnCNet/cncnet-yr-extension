#!/usr/bin/env python3
"""Check the features imported from Phobos against the DLLs that players get.

  python check_imports.py                    list the imports and say which ones have to go
  python check_imports.py --new              print the comment that a new import starts with
  python check_imports.py --credits          copy the credits of the imports to CREDITS.md
  python check_imports.py --package FOLDER   use the DLLs in this folder, not the CnCNet YR client package
  python check_imports.py --todo FILE        also write the open tasks to FILE as Markdown, empty if there are none

Needs Python 3.8 or newer and nothing else. Exits with 0 when every import is marked correctly, 1 when one is
not and 2 when something could not be read. An import that has to go is a task, not an error.
"""

import argparse
import hashlib
import os
import re
import sys
import tempfile
from pathlib import Path
from typing import NamedTuple

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "check-hooks"))

import check_hooks  # noqa: E402
import find_credits  # noqa: E402
from check_hooks import (IMPORTS, KNOWN, ROOT, SOURCE_FILES, SPAWNER_COPY, UPSTREAM_PHOBOS,  # noqa: E402
                         Unreadable, identity)

MARKER = "TODO(phobos-import)"
REPOSITORY = f"https://github.com/{os.environ.get('GITHUB_REPOSITORY', 'CnCRAZER/CnCNet-YR-Extension')}/blob/main/"
FIELD = re.compile(r"\s*//\s*(Feature|Source|Credits|Missing in|Overlap):\s*(.*?)\s*\Z")
SOURCE = re.compile(r"https://github\.com/Phobos-developers/Phobos/(pull/\d+|commit/[0-9a-f]{7,40})\Z")
MISSING_IN = re.compile(r"Phobos (.+) \(([0-9a-f]{8})\)\Z")

# The parts of the new comment that have to be filled in.
TO_FILL_IN = re.compile(r"<(what it does|names)\b")
# Credits have to name people. A line with nothing but these words does not.
NOBODY = set("""a all and anonymous author authors by community contributor contributors credits developer developers
                from its md n na nobody none of others phobos see tbd team the todo unknown upstream various""".split())
AUTHOR = re.compile(r"(?:(?:^[\s/*]*|//.*?\b)(?:Authors?|Credits?)\s*:|[@\\]authors?\b\s*:?)\s*(.+?)\s*(?:\*/)?\s*\Z",
                    re.IGNORECASE)
COPYRIGHT = re.compile(r"\bCopyright\b\s*(?:\([cC]\)|\u00a9)?[\d\s+,\u2013-]*(?:present)?[\s,]*(?:All )?(.+?)[\s.]*\Z")
CREDITS = ROOT / "CREDITS.md"
CREDITS_LIST = re.compile(r"(?<=<!-- imports -->\n).*?(?=<!-- end of imports -->)", re.DOTALL)

# Every one of the DLLs has its own startup hook with this name and address.
STARTUP_HOOK = (0x7CD810, "ExeRun")


class Package(NamedTuple):
    version: str
    build: str  # start of the file's SHA-256, because different builds can have the same version
    phobos: frozenset
    spawner: frozenset

    def __str__(self):
        return f"Phobos {self.version} ({self.build})"


class Import(NamedTuple):
    path: str
    feature: str
    source: str
    credits: str
    version: str
    build: str
    overlap: str  # why an older form of the same hook may run next to the import, usually empty
    code: tuple
    copied: bool  # whether the import replaces code of the spawner, which still has its own copy


def names_of(entries):
    return ", ".join(dict.fromkeys(
        entry.name if entry.kind == "hook" else f"the patch at 0x{entry.address:06X}" for entry in entries))


def read_package(folder):
    def identities(name):
        found = frozenset(map(identity, check_hooks.scan_dll(folder / name)))
        if not found:
            raise Unreadable(f"found no hooks in {name}")
        return found

    data = (folder / "Phobos.dll").read_bytes()
    key = "FileVersion\0".encode("utf-16-le")
    start = data.find(key)
    text = data[start + len(key):start + len(key) + 200].decode("utf-16-le", "replace") if start >= 0 else ""
    version = text.lstrip("\0").split("\0")[0] or "unknown"
    version = re.sub(r"\b([0-9a-f]{8})[0-9a-f]{32}\b", r"\1", version)
    build = hashlib.sha256(data).hexdigest()[:8]
    return Package(version, build, identities("Phobos.dll"), identities("CnCNet-Spawner.dll"))


def shipped_package(folder):
    if folder:
        return read_package(Path(folder))
    with tempfile.TemporaryDirectory() as download:
        check_hooks.fetch_client_package(download, ["Phobos.dll", "CnCNet-Spawner.dll"])
        return read_package(Path(download))


def new_marker(package):
    return "\n".join([
        f"// {MARKER}: Remove when the CnCNet YR client package ships a Phobos with this feature.",
        "// Feature: <what it does, in a few words>",
        "// Source: https://github.com/Phobos-developers/Phobos/pull/<number>",
        "// Credits: <names, as find_credits.py prints them>",
        f"// Missing in: {package}",
    ])


def unit_of(path):
    """An import is a folder, or a file and its header: Name/Body.cpp, Name.cpp, Name.h."""
    folder, _, rest = path[len(IMPORTS):].partition("/")
    return f"{IMPORTS}{folder}/" if rest else IMPORTS + folder.rpartition(".")[0]


def read_marker(lines, at):
    fields = {}
    for line in lines[at + 1:]:
        match = FIELD.match(line)
        if not match:
            break
        name, text = match.groups()
        fields[name] = f"{fields[name]}; {text}" if name == "Credits" and name in fields else text
    if not fields.get("Feature") or TO_FILL_IN.match(fields["Feature"]):
        raise Unreadable("the 'Feature' line is missing or not filled in")
    if not SOURCE.match(fields.get("Source", "")):
        raise Unreadable("the 'Source' line must link to a pull request or commit of Phobos-developers/Phobos")
    credits = fields.get("Credits", "")
    words = re.findall(r"[^\W_]+", re.sub(r"https?://[^\s)]*", "", credits).casefold())
    if TO_FILL_IN.search(credits) or NOBODY.issuperset(words):
        raise Unreadable("the 'Credits' line must name the authors, find_credits.py lists them")
    if "\ufffd" in fields["Feature"] + credits:
        raise Unreadable("the file has to be saved as UTF-8")
    missing_in = MISSING_IN.match(fields.get("Missing in", ""))
    if not missing_in:
        raise Unreadable("the 'Missing in' line must be as --new prints it")
    return fields["Feature"], fields["Source"], credits, *missing_in.groups(), fields.get("Overlap", "")


def uncredited(credits, comments):
    """The authors named in the comments of an import that its 'Credits' line leaves out."""
    for where, line in comments:
        match = AUTHOR.search(line) or COPYRIGHT.search(line)
        for name in find_credits.split_names(match.group(1)) if match else ():
            if find_credits.key(name) not in find_credits.key(credits):
                yield f"{where}: names {name}, who is missing in the 'Credits' line of the import"


def read_imports(package):
    unread = []
    entries = check_hooks.scan_source(ROOT / "src", unread)
    # Patches with a computed address are normal in Phobos, which also patches Ares.dll. Hooks have to be readable.
    problems = [problem for problem in unread if problem.startswith(IMPORTS) and ": DEFINE_HOOK" in problem]
    markers, comments, code = {}, {}, {}

    for file in sorted((ROOT / "src").rglob("*")):
        if file.suffix.lower() not in SOURCE_FILES:
            continue
        path = file.relative_to(ROOT).as_posix()
        lines = file.read_text(encoding="utf-8", errors="replace").splitlines()
        found = [(path, lines, index) for index, line in enumerate(lines) if MARKER in line]
        if path.startswith(IMPORTS):
            markers.setdefault(unit_of(path), []).extend(found)
            comments.setdefault(unit_of(path), []).extend(
                (f"{path}:{number}", line) for number, line in enumerate(lines, 1))
        elif found:
            problems.append(f"{path}: imports belong in {IMPORTS}, each in its own file or folder")

    # Code that came from Phobos without a marker would never be removed.
    upstream = set(map(identity, check_hooks.read_list(KNOWN / f"{UPSTREAM_PHOBOS}.txt"))) | package.phobos
    for entry in entries:
        path = entry.where.split(":")[0]
        if path.startswith(IMPORTS):
            code.setdefault(unit_of(path), []).append(entry)
        elif identity(entry) in upstream and identity(entry) != STARTUP_HOOK:
            problems.append(f"{entry.where}: Phobos has the same {entry.kind} at 0x{entry.address:06X}. "
                            f"If this code comes from Phobos, it has to be an import in {IMPORTS}")

    imports = []
    for unit, found in markers.items():
        if len(found) != 1:
            problems.append(f"{unit}: needs one {MARKER} comment, found {len(found)}")
            continue
        path, lines, at = found[0]
        try:
            fields = read_marker(lines, at)
        except Unreadable as problem:
            problems.append(f"{path}: {problem}")
            continue
        copied = any(SPAWNER_COPY in line for _, line in comments[unit])
        item = Import(unit if unit.endswith("/") else path, *fields, tuple(code.get(unit, ())), copied)
        problems += uncredited(item.credits, comments[unit])
        imports.append(item)
    return imports, problems


def credits_page(imports):
    """CREDITS.md as it should be."""
    page = CREDITS.read_text(encoding="utf-8")
    if not CREDITS_LIST.search(page):
        raise Unreadable("CREDITS.md has lost the two comments around the list of imports")
    rows = [f"- **{item.feature}** ([source]({item.source})) - {item.credits}\n"
            for item in sorted(imports, key=lambda item: item.feature.casefold())]
    text = "\n" + ("".join(rows) or "Nothing is imported at the moment.\n") + "\n"
    return CREDITS_LIST.sub(lambda _: text, page)


def judge(item, package):
    """What to do with an import, and why."""
    in_phobos = names_of(entry for entry in item.code if identity(entry) in package.phobos)
    in_spawner = names_of(entry for entry in item.code if identity(entry) in package.spawner)

    if item.build != package.build:
        if in_phobos and not item.overlap:
            return "REMOVE", f"Phobos now has {in_phobos}. Confirm that this is the feature and delete the import."
        return "CHECK", (f"The client package went from Phobos {item.version} ({item.build}) to {package}. Its hooks "
                         "do not show whether the feature came with it, so look it up in the source of that version.")
    if item.overlap:
        return "WAITING", f"Missing in {package}. Overlap: {item.overlap}"
    if in_phobos:
        return "PROBLEM", (f"{package} already has {in_phobos}, so an import would run next to it. Drop the import, or "
                           "add an 'Overlap' line that says what Phobos lacks and why both can run.")
    if in_spawner and item.copied:
        return "WAITING", f"Missing in {package}. The spawner still has its own copy, see SPAWNER-TODO.md."
    if in_spawner:
        return "REMOVE", (f"The CnCNet Spawner in the client package has {in_spawner}. Confirm that this is the "
                          "feature and delete the import.")
    return "WAITING", f"Missing in {package}."


def todo_list(results, problems, package):
    sections = [
        ("Remove", [(item, reason) for item, status, reason in results if status == "REMOVE"]),
        ("Check, then remove or keep", [(item, reason) for item, status, reason in results if status == "CHECK"]),
    ]
    lines = []
    for title, rows in sections:
        if rows:
            lines += ["", f"## {title}", ""]
            lines += [f"- **{item.feature}** in [`{item.path}`]({REPOSITORY}{item.path}) ([source]({item.source})). "
                      f"{reason}" for item, reason in rows]
    if problems:
        lines += ["", "## Fix, because the check cannot judge these", "", *(f"- {problem}" for problem in problems)]
    if not lines:
        return ""
    return "\n".join([
        f"The CnCNet YR client package ships **{package}**. We import features from Phobos only while the package does "
        "not have them, because two copies of a feature must not run at the same time.",
        *lines,
        "",
        f"How to do it: [import-from-phobos]({REPOSITORY}.agents/skills/import-from-phobos/SKILL.md), step 4. "
        "This issue is updated every day and closes itself when nothing is left.",
    ]) + "\n"


def main():
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--new", action="store_true", help="print the comment for a new import")
    parser.add_argument("--credits", action="store_true", help="copy the credits of the imports to CREDITS.md")
    parser.add_argument("--package", metavar="FOLDER", help="folder with the Phobos.dll and CnCNet-Spawner.dll to use")
    parser.add_argument("--todo", metavar="FILE", help="write the open tasks to FILE")
    options = parser.parse_args()

    try:
        package = shipped_package(options.package)
        if options.new:
            print(new_marker(package))
            return 0
        imports, problems = read_imports(package)
        # With an unreadable import the list would come out too short.
        if not problems and credits_page(imports) != CREDITS.read_text(encoding="utf-8"):
            if options.credits:
                CREDITS.write_bytes(credits_page(imports).replace("\n", "\r\n").encode("utf-8"))
                print("Updated CREDITS.md")
            else:
                problems.append("CREDITS.md: differs from the credits of the imports, run check_imports.py --credits")
    except (Unreadable, OSError) as problem:
        print(f"error: {problem}", file=sys.stderr)
        return 2

    results = [(item, *judge(item, package)) for item in imports]
    problems += [f"{item.path}: {reason}" for item, status, reason in results if status == "PROBLEM"]
    print(f"Players get {package}\n")
    for item, status, reason in results:
        if status != "PROBLEM":
            print(f"{status}  {item.feature} ({item.path})\n    {reason}")
        if status in ("REMOVE", "CHECK") and "GITHUB_ACTIONS" in os.environ:
            print(f"::warning title={status} import::{item.feature} ({item.path}): {reason}")
    for problem in problems:
        print(f"PROBLEM  {problem}")
    print(f"{len(imports)} imports, {len(problems)} problems")

    if options.todo:
        Path(options.todo).write_text(todo_list(results, problems, package), encoding="utf-8")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
