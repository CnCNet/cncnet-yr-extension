#!/usr/bin/env python3
"""List everyone whom Phobos credits for a change, for the 'Credits' line of an import.

  python find_credits.py ../Phobos 2531         the pull request that added the feature
  python find_credits.py ../Phobos 2531 2540    the same with a later change that you import as well
  python find_credits.py ../Phobos 3d9a202a     a commit

The first argument is an up-to-date clone of https://github.com/Phobos-developers/Phobos. Reads the changelog, the
credits page, the commits and the source comments, but not the text and the discussion of the pull request on GitHub.
Needs Python 3.8 or newer and Git. Exits with 0 when it found the change and 2 when it did not.
"""

import argparse
import re
import subprocess
import sys

CHANGELOG = "docs/Whats-New.md"
CREDITS = "CREDITS.md"
README = "README.md"
SOURCE = "src/"

HEADING = re.compile(r"- \*\*(.+?)\*\*")
CHANGELOG_AUTHORS = re.compile(r"\(by ([^()]+(?:\([^()]*\)[^()]*)*)\)\s*\Z")
PERSON = re.compile(r"\s*(.+?)\s*<(.*?)>")
CO_AUTHOR = re.compile(r"\s*co-authored-by:" + PERSON.pattern, re.IGNORECASE)
LOGIN = re.compile(r"(?:\d+\+)?([^@]+)@users\.noreply\.github\.com\Z")
TOOL = re.compile(r"\[bot\]|copilot|claude|codex|cursor agent|gemini|noreply@(anthropic|openai)", re.IGNORECASE)
# Comments and texts that name an author or another project.
NOTE = re.compile(r"\b(Authors?|Credits?)\s*:|[@\\]authors?\b|\b(ported|taken|borrowed|adapted|copied|derived) from\b"
                  r"|\bthanks to\b|\bcourtesy of\b|\bCopyright\b|\boriginal(ly)? by\b", re.IGNORECASE)


class NotFound(Exception):
    pass


def key(name):
    """The same for 'Netsu_Negi' and 'NetsuNegi'."""
    return re.sub(r"[\W_]", "", name).casefold()


def split_names(text):
    """The names in 'Otamaa, revisions by Starkku' and 'ZivDero, ported from Vinifera'."""
    parts = (part.strip() for part in re.split(r",|&|;|\band\b", text))
    parts = (re.sub(r"^(?:[a-z]+ )+(?:by|of|from|on) |'s work$", "", part) for part in parts)
    return [part for part in parts if part and not part.startswith("for ")]


def shorten(text):
    """Without the middle, because the names stand at the end of a changelog entry."""
    text = " ".join(text.split())
    return text if len(text) <= 160 else f"{text[:80]} ... {text[-75:]}"


class Clone:
    def __init__(self, folder):
        self.folder = folder
        self.names = {}  # every name of an author or co-author, by email address
        people = "%an <%ae>%x09%(trailers:key=Co-authored-by,valueonly,separator=%x09)"
        for person in re.split(r"[\t\n]", self.git("log", "--all", f"--format={people}")):
            match = PERSON.match(person)
            if match:
                self.names.setdefault(match.group(2).casefold(), set()).add(match.group(1))

    def git(self, *arguments):
        result = subprocess.run(["git", "-C", self.folder, *arguments], capture_output=True)
        if result.returncode:
            raise NotFound(result.stderr.decode("utf-8", "replace").strip())
        return result.stdout.decode("utf-8", "replace")

    def read(self, commit, path):
        try:
            return self.git("show", f"{commit}:{path}").splitlines()
        except NotFound:
            return []

    def commits(self, reference):
        """A pull request has several commits when it was also applied to a release branch."""
        if not re.fullmatch(r"\d{1,6}", reference):
            return [self.git("rev-parse", "--verify", f"{reference}^{{commit}}").strip()]
        title = re.compile(rf"\(#{reference}\)\Z|Merge pull request #{reference} ")
        found = self.git("log", "--all", "--reverse", "--format=%H%x09%s", f"--grep=#{reference}").splitlines()
        found = [line.partition("\t")[0] for line in found if title.search(line)]
        if not found:
            raise NotFound(f"no commit of pull request #{reference}. Update the clone with 'git fetch', or pass the "
                           "commits. Only merged changes may be imported.")
        return found

    def added(self, commit):
        """The line numbers that a commit added, by file."""
        files, path = {}, ""
        for line in self.git("diff", "--unified=0", "--no-renames", "--no-color", "--no-ext-diff", "--src-prefix=a/",
                             "--dst-prefix=b/", f"{commit}^1", commit).splitlines():
            if line.startswith("+++ b/"):
                path = line[6:]
            match = re.match(r"@@ -\S+ \+(\d+)(?:,(\d+))? @@", line)
            if match:
                start, count = int(match.group(1)), int(match.group(2) or 1)
                files.setdefault(path, []).append(range(start, start + count))
        return files


class Credits:
    def __init__(self, clone):
        self.clone = clone
        self.people = {}  # who is meant by a name, from the credits page and the list of maintainers in the README
        self.found = {}   # evidence by name, in the order it was found
        self.notes = []
        self.messages = {}

    def learn(self, commit):
        for line in self.clone.read(commit, CREDITS):
            match = HEADING.match(line)
            if match:
                name, _, aliases = match.group(1).partition(" (")
                for person in split_names(name):
                    self.people[key(person)] = person
                if "," not in name and not re.search(r"\b(Team|Group)\b", name):
                    for alias in split_names(aliases.rstrip(")")):
                        self.people.setdefault(key(alias), name)
        for line in self.clone.read(commit, README):
            match = HEADING.match(line)
            if match and "[@" in line:
                # "Ollerus ([@Coronia](https://github.com/Coronia))" and "[@TaranDahl](...) (航味麻酱)"
                names = re.sub(r"\(http[^)]*\)|[\[\]@]", "", match.group(1)).rstrip(")").replace(" (", ",")
                names = split_names(names)
                person = next((self.people[key(name)] for name in names if key(name) in self.people), names[0])
                for name in names:
                    self.people.setdefault(key(name), person)

    def add(self, name, evidence, email=None):
        if TOOL.search(f"{name} {email}"):
            return
        others = sorted(self.clone.names.get((email or "").casefold(), ()))
        others += LOGIN.findall(email or "")
        person = next((self.people[key(each)] for each in (name, *others) if key(each) in self.people), name)
        if email and person != name:
            evidence += f" (as {name})"
        self.found.setdefault(key(person), (person, []))[1].append(evidence)

    def note(self, where, text):
        if NOTE.search(text) and (where, text) not in self.notes:
            self.notes.append((where, text))

    def read(self, commit):
        clone = self.clone
        added = clone.added(commit)
        page = clone.read(commit, CREDITS)
        self.learn(commit)
        self.learn("HEAD")

        changelog = clone.read(commit, CHANGELOG)
        for number in (number for lines in added.get(CHANGELOG, ()) for number in lines):
            entry = changelog[number - 1]
            authors = CHANGELOG_AUTHORS.search(entry)
            for name in split_names(authors.group(1)) if authors else ():
                self.add(name, f"changelog: {shorten(entry)}")
            self.note("changelog", entry)

        numbers = {number for lines in added.get(CREDITS, ()) for number in lines}
        heading = ""
        for number, line in enumerate(page, 1):
            match = HEADING.match(line)
            heading = match.group(1).partition(" (")[0] if match else heading
            # A new heading with its list below says nothing yet.
            if number in numbers and heading and not line.rstrip().endswith("**:"):
                for name in split_names(heading):
                    self.add(name, f"credits page: {shorten(line)}")
                self.note("credits page", line)

        for each in clone.git("log", "--format=%H", f"{commit}^1..{commit}").split():
            show = clone.git("show", "--no-patch", "--format=%an%x00%ae%x00%P%x00%B", each)
            author, email, parents, message = show.split("\0", 3)
            if " " not in parents:  # whoever merged a branch did not write it
                self.add(author, f"commit {each[:8]}: author", email)
            self.messages[each[:8]] = []
            for line in message.splitlines():
                match = CO_AUTHOR.match(line)
                if match:
                    self.add(match.group(1), f"commit {each[:8]}: co-author", match.group(2))
                elif line.strip(" -*"):
                    self.messages[each[:8]].append(line.rstrip())

        for path in (path for path in added if path.startswith(SOURCE)):
            code = clone.read(commit, path)
            near = set()
            for lines in added[path]:
                # From the end of the function before the change, which takes in the comment above the changed one.
                start = lines.start
                while start > 1 and code[start - 2].rstrip() not in ("}", "};"):
                    start -= 1
                near.update(range(start, lines.stop))
            for number, line in enumerate(code, 1):
                if number in near or "Copyright" in line:
                    self.note(f"{path}:{number}", line)


def main():
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("phobos", metavar="CLONE", help="folder with a clone of upstream Phobos")
    parser.add_argument("changes", metavar="CHANGE", nargs="+", help="number of a pull request, or a commit")
    options = parser.parse_args()

    try:
        credits = Credits(Clone(options.phobos))
        for change in options.changes:
            for commit in credits.clone.commits(change):
                credits.read(commit)
    except (NotFound, OSError) as problem:
        print(f"error: {problem}", file=sys.stderr)
        return 2

    print(f"// Credits: {', '.join(person for person, _ in credits.found.values())}")
    print("\nWhere the names come from:")
    for name, (person, evidence) in credits.found.items():
        print(f"  {person}" if name in credits.people else
              f"  {person} (not on the credits page of Phobos, maybe another name of somebody in this list)")
        for line in dict.fromkeys(evidence):
            print(f"    {line}")
    if credits.notes:
        print("\nOther places that name an author or another project. Credit them too if you import that code:")
        for where, text in credits.notes:
            print(f"  {where}: {shorten(text)}")
    print("\nThe commit messages in full. Read them, they may name more people or projects:")
    for commit, lines in credits.messages.items():
        print(f"  {commit}")
        for line in lines:
            print(f"    {line}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
