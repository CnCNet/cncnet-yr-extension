#!/usr/bin/env python3
"""Check this project's hooks and patches against the other DLLs that modify gamemd.exe.

  python check_hooks.py                          compare src/ with the lists in known/
  python check_hooks.py --client-package         compare with the DLLs in the CnCNet YR client package instead
  python check_hooks.py --against PATH [PATH ..] compare with these DLLs, game folders or source trees instead
  python check_hooks.py --update NAME PATH [..]  rebuild known/NAME.txt from DLLs, source trees or both

Needs Python 3.8 or newer and nothing else. Exits with 0 when there are no conflicts, 1 when there are
and 2 when something could not be read.
"""

import argparse
import re
import struct
import subprocess
import sys
import tempfile
import urllib.request
from pathlib import Path
from typing import NamedTuple, Tuple

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
KNOWN = HERE / "known"
OWN_DLL = "CnCNet-YR-Extension.dll"

# The DLLs that players get. The develop branch of the package becomes its next release.
CLIENT_PACKAGE = "https://raw.githubusercontent.com/CnCNet/cncnet-yr-client-package/develop/package/"
CLIENT_PACKAGE_DLLS = ("Ares.dll", "Phobos.dll", "CnCNet-Spawner.dll")

# Features that are borrowed from a newer Phobos, see the import-from-phobos skill.
IMPORTS = "src/PhobosImports/"
UPSTREAM_PHOBOS = "phobos-develop"

# Code that moved here from the spawner, which still has its own copy of it. SPAWNER-TODO.md lists it.
SPAWNER = "CnCNet-Spawner.dll"
PUBLIC_SPAWNER = "spawner"
SPAWNER_COPY = "TODO(spawner-copy)"

# Syringe writes a 5-byte jump at every hook, whatever size the hook declares.
JUMP_SIZE = 5

# These files define the patch helpers. The addresses in them are parameters.
FRAMEWORK_FILES = {"Macro.h", "Patch.h", "Patch.cpp"}

SOURCE_FILES = (".cpp", ".h", ".hpp")
JUMP_SIZES = {"LJMP": 5, "CALL": 5, "CALL6": 6, "VTABLE": 4, "OFFSET": 4}
TYPE_SIZES = {
    "byte": 1, "BYTE": 1, "char": 1, "bool": 1, "WORD": 2, "short": 2, "wchar_t": 2, "DWORD": 4, "int": 4,
    "unsigned int": 4, "long": 4, "float": 4, "double": 8,
}

# Which argument holds the address, and how to get the size from the arguments.
# "size": a literal, "jump": the jump type, "data": the patched values, a number: always that many bytes.
MACROS = {
    #                               address, name, size rule, argument with the size, element type
    "DEFINE_HOOK":                  (0, 1, "size", 2, None),
    "DEFINE_HOOK_AGAIN":            (0, 1, "size", 2, None),
    "DEFINE_NAKED_HOOK":            (0, 1, 5, None, None),
    "DEFINE_JUMP":                  (1, None, "jump", 0, None),
    "DEFINE_FUNCTION_JUMP":         (1, 2, "jump", 0, None),
    "DEFINE_PATCH":                 (0, None, "data", 1, "byte"),
    "DEFINE_PATCH_TYPED":           (1, None, "data", 2, 0),
    "DEFINE_DYNAMIC_PATCH":         (1, 0, "data", 2, "byte"),
    "DEFINE_DYNAMIC_PATCH_TYPED":   (2, 1, "data", 3, 0),
    "DEFINE_DYNAMIC_JUMP":          (2, 1, "jump", 0, None),
    "Patch::Apply_RAW":             (0, None, "data", 1, "byte"),
    "Patch::Apply_TYPED":           (0, None, "data", 1, "template"),
    "Patch::Apply_LJMP":            (0, None, 5, None, None),
    "Patch::Apply_CALL":            (0, None, 5, None, None),
    "Patch::Apply_CALL6":           (0, None, 6, None, None),
    "Patch::Apply_VTABLE":          (0, None, 4, None, None),
    "Patch::Apply_OFFSET":          (0, None, 4, None, None),
}

COMMENT_OR_STRING = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)(?:\(([^)]*)\))?((?:[^\n]*\\\r?\n)*[^\n]*)", re.M)
CALL = re.compile(r"\b(DEFINE_\w+|Patch::Apply_\w+)\s*(?:<([^<>]*)>)?\s*\(")
STRING = re.compile(r'"((?:\\.|[^"\\])*)"')
NUMBER = re.compile(r"(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\Z")
GAME_ADDRESS = re.compile(r"\b0[xX]0*([4-9A-Fa-f][0-9A-Fa-f]{5})\b")
# A comment that says why a file changes the same bytes as another DLL: "Overlap: 0x517FF5 with Phobos, because ..."
OVERLAP = re.compile(r"//\s*Overlap:\s*0[xX]0*([0-9A-Fa-f]+) with (?:the )?(?:CnCNet[ -])?(Ares|Phobos|spawner)\b",
                     re.IGNORECASE)
# The names of the hooks that CnCNet hides. No code that moved here has one.
SCRAMBLED = re.compile(r"[0-9A-F]{32}\Z")


class Entry(NamedTuple):
    kind: str  # "hook" or "patch"
    address: int
    size: int
    name: str
    where: str = ""
    returns: Tuple[str, ...] = ()  # what the hook function returns, as written
    targets: Tuple[int, ...] = ()  # game addresses the hook function may jump to

    @property
    def end(self):
        return self.address + (max(self.size, JUMP_SIZE) if self.kind == "hook" else self.size)


class Notes(NamedTuple):
    """What the comments of this project say about the code of the other DLLs."""
    copied: frozenset  # files with code that the spawner still has as well
    overlaps: frozenset  # (file, address, name of the other DLL) of the changes that overlap on purpose
    public: frozenset  # hooks and patches of the public spawner, which are never a copy


class Unreadable(Exception):
    pass


def identity(entry):
    """What makes a hook or patch the same one in another DLL. Patches have no name there."""
    return entry.address, entry.name if entry.kind == "hook" else entry.size


# ---------------------------------------------------------------- reading source code

def strip_comments(text):
    def blank(match):
        token = match.group()
        return token if token[0] in "\"'" else re.sub(r"[^\n]", " ", token)
    return COMMENT_OR_STRING.sub(blank, text)


def closing(text, start):
    """Index of the bracket that closes the one at start."""
    depth = 0
    position = start
    while position < len(text):
        character = text[position]
        if character in "\"'":
            token = COMMENT_OR_STRING.match(text, position)
            position = token.end() if token else position + 1
            continue
        if character in "([{":
            depth += 1
        elif character in ")]}":
            depth -= 1
            if depth == 0:
                return position
        position += 1
    raise Unreadable("unbalanced brackets")


def split_arguments(text):
    arguments, start, position = [], 0, 0
    while position < len(text):
        character = text[position]
        if character in "\"'":
            token = COMMENT_OR_STRING.match(text, position)
            position = token.end() if token else position + 1
            continue
        if character in "([{":
            position = closing(text, position)
        elif character == ",":
            arguments.append(text[start:position].strip())
            start = position + 1
        position += 1
    arguments.append(text[start:].strip())
    return arguments


def number(text):
    parts = [part.strip() for part in text.split("+")]
    if not all(NUMBER.match(part) for part in parts):
        raise Unreadable(f"'{text}' is not a plain number")
    return sum(int(part.rstrip("uUlL"), 0) for part in parts)


def data_size(values, element):
    if len(values) == 1 and values[0].startswith("{"):
        values = split_arguments(values[0][1:closing(values[0], 0)])
    values = [value for value in values if value]
    if not values:
        raise Unreadable("no patch data")
    if values[0].startswith('"'):
        # A string literal also writes its terminating zero.
        return sum(len(re.sub(r"\\x[0-9A-Fa-f]+|\\[0-7]{1,3}|\\.", "?", part)) for part in STRING.findall(values[0])) + 1
    # Without a type, as in Apply_TYPED(address, { 1 }), a plain number is an int.
    element = re.sub(r"\bconst\b", "", element or "int").strip()
    if element.endswith("*"):
        return 4 * len(values)
    if element not in TYPE_SIZES:
        raise Unreadable(f"unknown data type '{element}'")
    return TYPE_SIZES[element] * len(values)


def function_body(text, position):
    opening = re.compile(r"\s*\{").match(text, position)
    return text[opening.end() - 1:closing(text, opening.end() - 1) + 1] if opening else ""


def scan_text(text, where, helpers, problems):
    """Find every hook and patch in text, which must have no comments and no #define lines left."""
    entries, bodies = [], {}

    for match in CALL.finditer(text):
        macro = match.group(1)
        if macro not in MACROS:
            continue
        address_at, name_at, rule, size_at, element = MACROS[macro]
        place = where(match.start())
        try:
            end = closing(text, match.end() - 1)
            arguments = split_arguments(text[match.end():end])
            if len(arguments) <= max(address_at, name_at or 0, size_at or 0):
                raise Unreadable("too few arguments")
            address = number(arguments[address_at])
            if rule == "size":
                size = number(arguments[size_at])
            elif rule == "jump":
                size = JUMP_SIZES[arguments[size_at]]
            elif rule == "data":
                kind = match.group(2) if element == "template" else arguments[element] if element == 0 else element
                size = data_size(arguments[size_at:], kind)
            else:
                size = rule
        except (Unreadable, KeyError) as problem:
            problems.append(f"{place}: {macro}: {problem}")
            continue

        is_hook = macro in ("DEFINE_HOOK", "DEFINE_HOOK_AGAIN")
        name = arguments[name_at] if name_at is not None else macro.split("::")[-1]
        entries.append(Entry("hook" if is_hook else "patch", address, size, name, place))
        if macro == "DEFINE_HOOK":
            bodies[name] = function_body(text, end + 1)

    # Macros of the scanned project that contain a hook or patch themselves.
    for name, (parameters, body) in helpers.items():
        for match in re.finditer(rf"\b{name}\s*\(", text):
            end = closing(text, match.end() - 1)
            values = dict(zip(parameters, split_arguments(text[match.end():end])))
            expanded = re.sub(r"\b\w+\b", lambda word: values.get(word.group(), word.group()), body)
            expanded = re.sub(r"\s*##\s*", "", expanded)
            place = where(match.start())
            entries += scan_text(expanded, lambda _: place, {}, problems)

    return [with_returns(entry, bodies.get(entry.name)) for entry in entries]


def with_returns(entry, body):
    if entry.kind != "hook" or body is None:
        return entry
    returns = tuple(dict.fromkeys(" ".join(value.split()) for value in re.findall(r"\breturn\b([^;]*);", body)))
    targets = {int(value, 16) for value in GAME_ADDRESS.findall(body)}
    for value in returns:
        offset = re.match(r"R->Origin\(\)\s*\+\s*(\w+)\Z", value)
        if offset and NUMBER.match(offset.group(1)):
            targets.add(entry.address + number(offset.group(1)))
    return entry._replace(returns=returns, targets=tuple(sorted(targets)))


def scan_source(folder, problems):
    """Read a repository, a folder with sources or a single source file."""
    folder = folder / "src" if (folder / "src").is_dir() else folder
    files = [folder] if folder.is_file() else \
        sorted(path for path in folder.rglob("*") if path.suffix.lower() in SOURCE_FILES)
    if not files:
        raise Unreadable(f"no C++ files in {folder}")

    texts, helpers = {}, {}
    for path in files:
        if path.name in FRAMEWORK_FILES:
            continue
        text = strip_comments(path.read_text(encoding="utf-8", errors="replace"))
        for match in DEFINE.finditer(text):
            if match.group(2) is not None and CALL.search(match.group(3)):
                parameters = [parameter.strip() for parameter in match.group(2).split(",")]
                helpers[match.group(1)] = parameters, re.sub(r"\\\r?\n", "\n", match.group(3))
        texts[path] = DEFINE.sub(lambda match: re.sub(r"[^\n]", " ", match.group()), text)

    entries = []
    for path, text in texts.items():
        shown = path.relative_to(folder.parent).as_posix()

        def where(position):
            return f"{shown}:{text.count(chr(10), 0, position) + 1}"

        entries += scan_text(text, where, helpers, problems)
    return entries


def read_notes(folder):
    copied, overlaps = set(), set()
    for path in folder.rglob("*"):
        if path.suffix.lower() in SOURCE_FILES:
            text = path.read_text(encoding="utf-8", errors="replace")
            shown = path.relative_to(folder.parent).as_posix()
            if SPAWNER_COPY in text:
                copied.add(shown)
            overlaps.update((shown, int(address, 16), dll.lower()) for address, dll in OVERLAP.findall(text))
    public = map(identity, read_list(KNOWN / f"{PUBLIC_SPAWNER}.txt"))
    return Notes(frozenset(copied), frozenset(overlaps), frozenset(public))


# ---------------------------------------------------------------- reading DLLs and lists

def scan_dll(path):
    data = path.read_bytes()
    try:
        header = struct.unpack_from("<I", data, 0x3C)[0]
        if data[:2] != b"MZ" or data[header:header + 4] != b"PE\0\0":
            raise Unreadable(f"{path} is not a DLL")
        section_count, optional_size = struct.unpack_from("<H12xH", data, header + 6)
        image_base = struct.unpack_from("<I", data, header + 24 + 28)[0]
        sections = []
        for index in range(section_count):
            name, virtual_size, virtual_address, raw_size, raw_offset = struct.unpack_from(
                "<8s4I", data, header + 24 + optional_size + 40 * index)
            sections.append((name.rstrip(b"\0"), virtual_size, virtual_address, raw_size, raw_offset))

        def text_at(pointer):
            for _, _, virtual_address, raw_size, raw_offset in sections:
                offset = pointer - image_base - virtual_address
                if 0 <= offset < raw_size:
                    start = raw_offset + offset
                    return data[start:data.index(b"\0", start)].decode("ascii", "replace")
            return "?"

        entries = []
        for name, virtual_size, _, raw_size, raw_offset in sections:
            size = min(virtual_size, raw_size)
            if name == b".syhks00":
                for offset in range(raw_offset, raw_offset + size - 11, 16):
                    address, hook_size, pointer = struct.unpack_from("<3I", data, offset)
                    if address:
                        entries.append(Entry("hook", address, hook_size, text_at(pointer)))
            elif name == b".patch":
                for offset in range(raw_offset, raw_offset + size - 11, 12):
                    address, patch_size = struct.unpack_from("<2I", data, offset)
                    if address:
                        entries.append(Entry("patch", address, patch_size, "static_patch"))
        return entries
    except (struct.error, ValueError) as problem:
        raise Unreadable(f"{path}: {problem}")


def scan(path, problems):
    return scan_source(path, problems) if path.is_dir() or path.suffix.lower() in SOURCE_FILES else scan_dll(path)


def fetch_client_package(folder, names=CLIENT_PACKAGE_DLLS):
    for name in names:
        with urllib.request.urlopen(CLIENT_PACKAGE + name, timeout=60) as response:
            (Path(folder) / name).write_bytes(response.read())


def read_list(path):
    entries = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.strip() and not line.startswith("#"):
            kind, address, size, name, *where = line.split()
            entries.append(Entry(kind, int(address, 16), int(size), name, " ".join(where)))
    return entries


def describe_origin(path):
    """The repository and commit that path belongs to, or its file name."""
    def git(*arguments):
        command = ["git", "-C", str(path if path.is_dir() else path.parent), *arguments]
        return subprocess.run(command, capture_output=True, text=True).stdout.strip()

    if path.suffix.lower() == ".dll":
        return path.name
    commit = git("log", "-1", "--format=commit %H of %cs")
    repository = re.search(r"([^/:]+/[^/]+?)(?:\.git)?$", git("remote", "get-url", "origin"))
    return f"{repository.group(1)} {commit}" if commit and repository else path.name


def write_list(name, paths, problems):
    rows = {}
    for path in paths:
        for entry in scan(path, problems):
            # Patches have no name in a DLL, so the source of the same patch replaces them.
            key = entry[:4] if entry.kind == "hook" else entry[:3]
            where = entry.where.split(":")[0] if path.is_dir() else ""
            if where or key not in rows:
                rows[key] = f"{entry.kind:<5} 0x{entry.address:06X} {entry.size:<3} {entry.name} {where}".rstrip()
    lines = [
        f"# Hooks and patches of {name}, read from {', '.join(map(describe_origin, paths))}",
        "# Written by check_hooks.py --update. Columns: kind, address, size in bytes, name, source file.",
        *(rows[key] for key in sorted(rows, key=lambda key: (key[1], key[0], *key[2:]))),
    ]
    with open(KNOWN / f"{name}.txt", "w", encoding="utf-8", newline="\r\n") as file:
        file.write("\n".join(lines) + "\n")
    return len(rows)


def load_others(paths, problems):
    if not paths:
        return {path.stem: read_list(path) for path in sorted(KNOWN.glob("*.txt"))}
    others = {}
    for path in map(Path, paths):
        dlls = sorted(path.glob("*.dll")) if path.is_dir() else [path]
        if not dlls or path.suffix.lower() in SOURCE_FILES:
            others[path.resolve().name] = scan_source(path, problems)
            continue
        for dll in dlls:
            entries = scan_dll(dll) if dll.name.lower() != OWN_DLL.lower() else []
            if entries:
                others[dll.name] = entries
    return others


# ---------------------------------------------------------------- comparing

def describe(entry):
    text = f"{entry.kind} 0x{entry.address:06X} size {entry.size} {entry.name}"
    return f"{text} ({entry.where})" if entry.where else text


def is_copy(mine, other, notes):
    """Whether this code of the spawner is what moved to our file. An import has the hook names of Phobos."""
    file = mine.where.split(":")[0]
    return (file in notes.copied and identity(other) not in notes.public and not SCRAMBLED.match(other.name)
            and (mine.kind, mine.address, mine.size) == (other.kind, other.address, other.size)
            and (mine.kind == "patch" or mine.name == other.name or file.startswith(IMPORTS)))


def is_intended(mine, source, notes):
    """Whether our file says why it overlaps this DLL."""
    file = mine.where.split(":")[0]
    return any((where, address) == (file, mine.address) and dll in source.lower()
               for where, address, dll in notes.overlaps)


def compare(own, others, near, notes):
    conflicts, shared, nearby, copies, intended = [], [], [], [], []

    for index, mine in enumerate(own):
        rivals = [("this project", other) for other in own[index + 1:]]
        # An import is deleted before the newer Phobos that it came from is loaded.
        rivals += [(source, other) for source, entries in others.items() for other in entries
                   if not (source == UPSTREAM_PHOBOS and mine.where.startswith(IMPORTS))]
        partners = []

        for source, other in rivals:
            label = f"{source}: {describe(other)}"
            if mine.address < other.end and other.address < mine.end:
                if source == SPAWNER and is_copy(mine, other, notes):
                    copies.append((describe(mine), label))
                    continue
                if mine.kind == other.kind == "hook" and mine.address == other.address:
                    note = "" if mine.size == other.size else "  <- different size"
                    partners.append(label + note)
                elif is_intended(mine, source, notes):
                    intended.append((describe(mine), label))
                else:
                    conflicts.append((describe(mine), "overlaps", label))
            elif source != "this project" and mine.address - near < other.end and other.address < mine.end + near:
                nearby.append((mine.address, describe(mine), label))

            for target in mine.targets:
                if other.address < target < other.end:
                    conflicts.append((describe(mine), f"may jump to 0x{target:06X}, which is inside", label))

        if partners:
            shared.append((mine, partners))

    return conflicts, shared, nearby, copies, intended


def report(own, others, near, unread, notes):
    def counts(entries):
        hooks = sum(entry.kind == "hook" for entry in entries)
        return f"{hooks} hooks, {len(entries) - hooks} patches"

    print(f"This project: {counts(own)}")
    for source, entries in others.items():
        print(f"  against {source}: {counts(entries)}")

    conflicts, shared, nearby, copies, intended = compare(own, others, near, notes)

    for mine, relation, other in conflicts:
        print(f"\nCONFLICT  {mine}\n    {relation}\n    {other}")

    for mine, other in intended:
        print(f"\nOVERLAP   {mine}\n    on purpose, the Overlap line in its file says why\n    {other}")

    for mine, partners in shared:
        print(f"\nSHARED    {describe(mine)}")
        for partner in partners:
            print(f"    {partner}")
        if mine.returns == ("0",):
            print("    Our hook always returns 0, so it does not stop the others.")
        else:
            print(f"    Our hook returns: {', '.join(mine.returns) or 'unknown'}. "
                  "Anything but 0 skips the hooks that run after it.")

    if copies:
        print("\nCOPY      the spawner still has this code as well, see SPAWNER-TODO.md")
        for mine, other in copies:
            print(f"    {mine}\n        {other}")

    if nearby:
        print(f"\nNEARBY    within {near} bytes, read these to see if they jump over our code")
        previous = None
        for _, mine, other in sorted(nearby):
            if mine != previous:
                print(f"    {mine}")
                previous = mine
            print(f"        {other}")

    if unread:
        print("\nNOT CHECKED")
        for problem in unread:
            print(f"    {problem}")

    summary = [f"{len(conflicts)} conflicts", f"{len(shared)} shared addresses", f"{len(nearby)} nearby"]
    if copies:
        summary.append(f"{len(copies)} copies in the spawner")
    if intended:
        summary.append(f"{len(intended)} intended overlaps")
    print("\n" + ", ".join([*summary, f"{len(unread)} not checked"]))
    return 1 if conflicts else 2 if unread else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--client-package", action="store_true", help="download and use the DLLs that players get")
    mode.add_argument("--against", nargs="+", metavar="PATH", help="DLLs, game folders or source trees")
    mode.add_argument("--update", nargs="+", metavar=("NAME", "PATH"), help="rebuild known/NAME.txt")
    parser.add_argument("--near", type=int, default=32, metavar="BYTES", help="distance for NEARBY (default 32)")
    options = parser.parse_args()

    problems, unread = [], []
    try:
        if options.update:
            name, *paths = options.update
            if not paths:
                parser.error("--update needs a name and at least one path")
            print(f"known/{name}.txt: {write_list(name, [Path(path).resolve() for path in paths], problems)} entries")
            for problem in problems:
                print(f"left out {problem}")
            return 0

        own = scan_source(ROOT / "src", unread)
        notes = read_notes(ROOT / "src")
        if options.client_package:
            with tempfile.TemporaryDirectory() as folder:
                fetch_client_package(folder)
                others = load_others([folder], problems)
        else:
            others = load_others(options.against, problems)
        if not others:
            raise Unreadable("found nothing to compare with")
    except (Unreadable, OSError) as problem:
        print(f"error: {problem}", file=sys.stderr)
        return 2

    if problems:
        print(f"{len(problems)} entries of the other projects have computed addresses and are not compared")
    return report(own, others, options.near, unread, notes)


if __name__ == "__main__":
    sys.exit(main())
