---
name: import-from-phobos
description: Imports a feature from a newer upstream Phobos that the CnCNet YR client package does not ship yet, credits its authors, and removes it again when the package does. Use it before copying any code from Phobos, when the issue "Remove Phobos imports that the client package now ships" is open, and when reviewing a change in src/PhobosImports.
---

# Import from Phobos

Players get Phobos from the [CnCNet YR client package](https://github.com/CnCNet/cncnet-yr-client-package), which is often older than upstream Phobos. A feature that is missing there may be borrowed until the package catches up. After that the import has to go: the same feature would run twice, once in `Phobos.dll` and once in `CnCNet-YR-Extension.dll`.

## 1. Check that the import is allowed

All of these must be true:

- The code is merged in [Phobos-developers/Phobos](https://github.com/Phobos-developers/Phobos). Open pull requests, forks and other projects do not count.
- The Phobos in the client package does not have the feature. `python .agents/skills/import-from-phobos/check_imports.py` prints that version. Look at the Phobos source and changelog of that version, not only at the newest documentation. Get it with `git -C ../Phobos fetch --no-tags https://github.com/Phobos-developers/Phobos tag v0.4.0.2` and read files with `git -C ../Phobos show v0.4.0.2:<path>`, both with the number that the script prints.
- The CnCNet Spawner in the client package does not have it either. It contains some fixes from newer Phobos versions. With the agreement of the maintainer, an import may take the place of such a fix: then add the `TODO(spawner-copy)` line and the entry in [SPAWNER-TODO.md](../../../SPAWNER-TODO.md), see [Code from the spawner](../../../AGENTS.md#code-from-the-spawner).
- The feature only adds code. The Phobos in the client package keeps running next to the import, so a change that edits or removes one of its hooks or patches usually has no effect, or both versions run. Ask the maintainer about those.
- The feature does not need so much of Phobos around it that half of Phobos comes along. If it does, ask the maintainer first.

## 2. Add the import

1. Put each feature in its own file or folder: `src/PhobosImports/<Feature>.cpp` or `src/PhobosImports/<Feature>/`. Do not mix it with our own code, so that it can be deleted in one go.
2. Print the comment for the top of the file, and fill in the feature, the link to the pull request or commit, and the authors, which the next item finds:

   ```
   python .agents/skills/import-from-phobos/check_imports.py --new
   ```

   ```cpp
   // TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
   // Feature: Spawns stop attacking when their spawner is stopped
   // Source: https://github.com/Phobos-developers/Phobos/pull/2531
   // Credits: NetsuNegi
   // Missing in: Phobos 0.4.0.2 (7b8c37e1)
   ```

   The code in brackets identifies the exact `Phobos.dll`. Different builds can have the same version number.

   If the shipped Phobos already has one of the hooks in an older form, and the maintainer agreed to the import, add a line that says why both can run: `// Overlap: The old hook only draws, this one only counts`. When they change the same bytes, start the line with the address of our hook or patch and the other DLL, as in `// Overlap: 0x517FF5 with Phobos, because ...`. Then `check_hooks.py` lists it as `OVERLAP` instead of `CONFLICT`. A line about another DLL than Phobos goes right above the hook and not into this comment, because `check_imports.py` reads the line in this comment as a reason for Phobos.
3. Find out who made it. Give the script an up-to-date clone of Phobos, the number of the pull request, and the numbers of later changes that you import with it:

   ```
   python .agents/skills/import-from-phobos/find_credits.py ../Phobos 2531
   ```

   It prints a `Credits` line, and where in the Phobos changelog, credits page, commits and source comments each name comes from. The line is a start, not the answer. Before you use it:

   - Read the commit messages that the script prints. They sometimes name more people or other projects in their own words.
   - Read the text and the discussion of the pull request on GitHub, which the script does not see. If you cannot open it, say so in the pull request.
   - Leave out people whose work you do not import, and merge two names of the same person. The script marks names that are not on the credits page of Phobos.
   - Add the authors of older code that you take along. The script lists the comments that name them, and `git blame` on the imported lines shows the rest.
   - If Phobos ported the code from somewhere else, such as Ares or Vinifera, credit that project and its authors as well: `// Credits: ZivDero, ported from Vinifera`.

   A long list can go on several `Credits` lines. "Phobos contributors" is not enough, name the people.
4. Keep the hook names, hook addresses, INI tags and behavior of Phobos. The reminder finds the feature by its hooks, and maps and mods must not notice when Phobos takes over.
5. Change only what is needed to build it here, and say in the pull request what you changed. Keep the copyright notices and the comments that name an author.
6. Add the files to `CnCNet-YR-Extension.vcxproj`.
7. Copy the credits to [CREDITS.md](../../../CREDITS.md), which is part of every download:

   ```
   python .agents/skills/import-from-phobos/check_imports.py --credits
   ```

## 3. Check it

```
python .agents/skills/import-from-phobos/check_imports.py
python .agents/skills/check-hooks/check_hooks.py
python .agents/skills/check-hooks/check_hooks.py --client-package
```

| Result | Meaning | What to do |
| --- | --- | --- |
| `WAITING` | The Phobos in the client package does not have the feature yet | Nothing |
| `REMOVE` | The Phobos in the client package now has the same hooks or patches, or the Spawner has them and the import has no `TODO(spawner-copy)` line | Go to step 4 |
| `CHECK` | The package has a newer Phobos, but its hooks do not show whether the feature came with it | Go to step 4 |
| `PROBLEM` | An import has no correct comment, a name in its code is missing in its `Credits` line, `CREDITS.md` is out of date, the shipped Phobos already has the code, or code from Phobos sits outside `src/PhobosImports/` | Fix it. The pull request check fails until then |

The script recognizes Phobos code outside `src/PhobosImports/` with the list `known/phobos-develop.txt` of the hook check. If the feature is newer than that list, update the list first, see step 6 of the [check-hooks skill](../check-hooks/SKILL.md). The hook check does not compare imports with that list, because an import never runs next to the Phobos it came from.

A `CONFLICT` or `SHARED` result with a DLL of the client package at an address of the import often means that this DLL already has the feature. Look at that first. If only Ares shares the address and upstream Phobos has the same hook there, keep it and note it in the pull request.

## 4. Remove an import

GitHub runs the check every day and after every push to `main`. When the Phobos in the client package has a feature itself, or is a newer one, GitHub opens an issue that lists the imports to remove or check. It closes the issue when nothing is left.

1. Look up the feature in the source of the shipped version. Does it have the feature, with the same behavior?
2. If it does, delete the files of the import and their lines in `CnCNet-YR-Extension.vcxproj`. Then run `check_imports.py --credits`, which takes it off `CREDITS.md`. If [SPAWNER-TODO.md](../../../SPAWNER-TODO.md) has an entry for it, keep the entry, because the spawner still has its copy, and write "Phobos has it now" instead of the path. Do not change anything else in that pull request. Released versions keep the credits in their own zip and tag.
3. If it does not, keep the import and replace its `Missing in` line with the one that `check_imports.py --new` prints.
4. Run the three commands from step 3.
5. Release the DLL without the import together with the client package that has the feature. Until both are out, players have the feature twice or not at all.

In a public repository, GitHub switches daily workflows off after 60 days without activity. Then run the check by hand, or turn the workflow on again on the Actions page.
