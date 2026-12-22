# Agent instructions

These instructions are for coding agents and for the people who use them. You are responsible for the code you submit, whichever tool wrote it.

## The project

CnCNet-YR-Extension is a C++20 engine extension for Command & Conquer: Yuri's Revenge. It builds `CnCNet-YR-Extension.dll`, a 32-bit DLL that [SyringeEx](https://github.com/Phobos-developers/SyringeEx) loads into `gamemd.exe`, together with `Ares.dll`, `Phobos.dll` and `CnCNet-Spawner.dll`. [YRpp](https://github.com/Phobos-developers/YRpp) (submodule in `YRpp/`) describes the game's classes and functions.

## Ground rules

1. **Work next to the other DLLs.** Every change must run with Ares, Phobos and the CnCNet Spawner loaded. Run the hook check below for every hook or patch you add, move or remove.
2. **Do not port code in, with two exceptions.** The repository started clean on purpose. Do not copy features from Ares, the Spawner or CnCNet-DLL-for-Ares.
   - A feature of upstream Phobos may be imported as long as the [CnCNet YR client package](https://github.com/CnCNet/cncnet-yr-client-package) ships a Phobos without it. See [Imports from Phobos](#imports-from-phobos).
   - Code that only CnCNet's own build of the Spawner has may move here if it does not build on the Spawner. See [Code from the spawner](#code-from-the-spawner).
3. **Credit the authors.** Name the people behind everything that comes from another project in [CREDITS.md](CREDITS.md), and keep the copyright notices and author comments of their code. See [Credits](#credits).
4. **Do not guess about the game.** Addresses, instruction boundaries, registers and stack offsets come from a disassembly of `gamemd.exe` 1.001 or from code that is known to work. If you have no disassembly, say which facts you could not verify.
5. **Never commit game files**, such as `gamemd.exe`, MIX archives or disassembly databases.
6. **Keep changes small.** One feature or fix per pull request, with no unrelated cleanup.

## Building

Visual Studio 2022 or its Build Tools on Windows, with the components listed in `.vsconfig`. Clone with `--recurse-submodules`, or run `git submodule update --init` afterwards.

```
scripts\build_debug.bat
```

`build_nightly.bat` and `build_release.bat` build the other configurations. The DLL is written to `Debug\`, `Nightly\` or `Release\`.

The project does not build on Linux or macOS. There, push your branch and open a draft pull request: GitHub builds the Nightly configuration for every pull request.

There are no automated tests. A passing build does not show that a hook works, so state in the pull request what you tested in the game, and with which DLLs, or that you did not test it.

## Layout

| Path | Contents |
| --- | --- |
| `src/CnCNetYRExtension.cpp`, `.h` | DLL entry point and startup hooks |
| `src/CnCNetYRExtension.version.h` | Version numbers |
| `src/Utilities/` | Logging, memory patches and hook macros. Include `<Utilities/Macro.h>` in every hook file |
| `src/Ext/<Name>/` | Extensions of a game class, such as `src/Ext/Techno/` for `TechnoClass`: `Body.h`, `Body.cpp`, `Hooks.cpp` |
| `src/New/` | New types and entities |
| `src/Misc/` | Hooks that belong to no single class |
| `src/PhobosImports/` | Features borrowed from a newer Phobos, one file or folder each |
| `src/Perf/` | Speed-ups with the results of the code they replace, one file each |
| `YRpp/` | Submodule, do not edit it here |

Create the `Ext`, `New`, `Misc`, `PhobosImports` and `Perf` folders when they are first needed.

- Add every new file to `CnCNet-YR-Extension.vcxproj`: `.cpp` under `<ClCompile>`, `.h` under `<ClInclude>`, with backslashes. A `.cpp` that is not listed is not compiled, and nothing warns you.
- A YRpp update is its own pull request. Use the commit that Phobos uses, so that both see the same class layouts.

## Hooks

```cpp
DEFINE_HOOK(0x6FD0B0, TechnoClass_Update_Purpose, 0x6)
{
	enum { SkipGameCode = 0x6FD120 };

	GET(TechnoClass*, pThis, ESI);

	return pThis->IsAlive ? 0 : SkipGameCode;
}
```

*The addresses and registers in this example are made up.*

- **Address**: the first byte of an instruction.
- **Name**: `ClassName_Function_Purpose`, unique in the DLL.
- **Size**: the bytes of all instructions the hook covers. SyringeEx writes a 5-byte jump, so cover at least 5 bytes and end on an instruction boundary. A smaller size is only right when the bytes up to the fifth are padding (`0x90`). Write the correct size even when the hook never returns `0`.
- **Return value**: `0` runs the covered instructions and continues after them. An address jumps there and skips the covered instructions. Name return addresses in an `enum` inside the hook, the only place where the hook check sees them. The stack depth must be the same at the hook and at the return address.
- **Several addresses for one function**: put `DEFINE_HOOK_AGAIN(address, Name, size)` above the `DEFINE_HOOK`.
- **Registers and stack**: read with `GET`, `GET_STACK`, `LEA_STACK`, `REF_STACK` and `GET_BASE`, write with `R->EAX(value)` and so on. Write stack offsets as `STACK_OFFSET(depth, offset)`.
- **Direct patches**: `DEFINE_PATCH`, `DEFINE_JUMP` and `DEFINE_FUNCTION_JUMP` in `src/Utilities/Macro.h` overwrite game code. They remove whatever another DLL placed there. Prefer a hook.

### Check every hook against the other DLLs

```
python .agents/skills/check-hooks/check_hooks.py
python .agents/skills/check-hooks/check_hooks.py --client-package
```

The first command compares all hooks and patches in `src/` with lists made from the source code of Phobos and the Spawner and from Ares 3.0p1. The second downloads the DLLs of the CnCNet YR client package, which are the ones players get, and compares with those. Run both, because each sees changes that the other does not. The script needs Python 3.8 or newer and runs on any system. Read [the check-hooks skill](.agents/skills/check-hooks/SKILL.md) before you add a hook: it explains each result and what the script cannot see.

- `CONFLICT` must be fixed before the pull request is merged. `OVERLAP` is a conflict that the file explains in an `// Overlap:` line with the address and the other DLL. It needs the agreement of the maintainer.
- `COPY` is code that moved here and that the spawner still has as well. Nothing to do, see [Code from the spawner](#code-from-the-spawner).
- `SHARED` is allowed when every hook at that address still gets its turn. SyringeEx calls them one after the other and stops at the first that does not return `0`. Do not rely on their order. If ours has to replace the other hook, say so in the file and in the pull request, and get the agreement of the maintainer.
- `NEARBY` and the other hooks in the same function have to be read. Another DLL may jump over your address.

### Imports from Phobos

Read [the import-from-phobos skill](.agents/skills/import-from-phobos/SKILL.md) before you copy anything from Phobos. In short:

- Each imported feature gets its own file or folder in `src/PhobosImports/`, and starts with a `TODO(phobos-import)` comment that names the feature, its source, its authors and the Phobos build it is missing in. `check_imports.py --new` prints that comment, and `find_credits.py` lists the authors.
- Keep the hook names, INI tags and behavior of Phobos. An import can only add to the shipped Phobos. Changing what it does needs the agreement of the maintainer and an `// Overlap:` line.
- GitHub compares the imports with the client package every day. When its Phobos has a feature itself, it opens an issue with the imports to remove. Treat that issue as work to do: tell the maintainer when you see it, and remove the imports in a pull request of their own.

### Code from the spawner

Players get a spawner built from the branch [`yr-build`](https://github.com/11EJDE11/yrpp-spawner/tree/yr-build) of 11EJDE11/yrpp-spawner. It has much that the public [CnCNet Spawner](https://github.com/CnCNet/yrpp-spawner) lacks. What does not depend on the spawner moves here, so that the two get closer again.

- Move only code that the public spawner lacks and that works without the spawner's own code. Anything built on a feature of the spawner, such as replays, spectator views, beacons or netcode, stays in the spawner entirely. Do not split such a feature between the two DLLs.
- When upstream Phobos has the same feature, it is an import: take it from Phobos and not from the spawner. If that would need too much of Phobos, take the spawner's version, and credit its author as well.
- The spawner keeps its copy until an update of the client package drops it. Until then both DLLs run the code, in either order. Check that this is safe: the first hook ends the chain, or doing the same thing twice changes nothing. If it is not, keep the code here switched off while the spawner has it, as `src/Perf/Perf.Detach.cpp` does.
- Write `// TODO(spawner-copy): Delete <file> in the spawner, see SPAWNER-TODO.md.` at the top of the file and add an entry to [SPAWNER-TODO.md](SPAWNER-TODO.md).
- Keep the copyright header of the file, and name its authors in [CREDITS.md](CREDITS.md) by hand.
- Private code of the hardened spawner never comes here, and is not described here either.

### Credits

- An import names its authors in the `Credits` line of its comment. `check_imports.py --credits` copies them to `CREDITS.md`. The pull request check fails when the line names nobody, when it leaves out a name from an `Author:`, `Credits:` or copyright comment in the imported code, or when `CREDITS.md` is out of date. It cannot see any other missing name, so reviewers compare the line with the output of `find_credits.py`.
- Look for authors in every place that has them: the changelog and the credits page of the other project, the commits, the pull request, and the comments in the code. If the code was ported from a third project, credit that one too.
- For anything else you take over, such as a macro, a script or a list, add the author, the project and its license to `CREDITS.md` by hand. Check first that the license allows it in a GPL v3 project.

### Multiplayer and saved games

- All players must compute the same game state, or the game reports a desync. Use `ScenarioClass::Instance->Random` for everything that affects the game. Never let the local player, the screen, the clock or local files influence it.
- Data that you attach to game objects must survive saving and loading. The project has no code for that yet, so raise it with the maintainer before you add such data.

## Code format

`.editorconfig` holds the machine-readable rules, and `Ctrl+K, Ctrl+D` in Visual Studio applies them. The style is that of Phobos.

- Tabs for indentation in C++, two spaces in `.yml`, `.props` and `.vcxproj`. UTF-8, a newline at the end of the file, no trailing spaces.
- Line endings are CRLF. Git converts them only on checkout, so convert files that you create on Linux or macOS yourself, for example with GNU sed: `sed -i 's/\r*$/\r/' FILE`.
- Opening braces go on their own line, except for empty `{ }` blocks.
- Leave out braces only when the condition and the body are one line each. Either all branches of an `if`/`else` have braces, or none do.
- `PascalCase` for classes, namespaces, functions and members. `camelCase` for local variables and parameters, with one `p` for each pointer level: `pTechno`, `ppTechno`.
- The `*` belongs to the type: `TechnoClass* pTechno`.
- `auto` when it does not make the code harder to read, but not for primitive types. `const` for what does not change.
- Fields that are read from an INI file are named like the INI tag, with dots replaced by underscores.
- An empty line before and after code blocks, and between a hook's register reads and its code.
- In constructors, one initializer per line with the comma in front.
- Write an address once, with a name. Do not repeat bare numbers in the code. Exception: the hook and patch macros take plain numbers, or the hook check cannot read them.
- No C++ exceptions, no RTTI and no `dynamic_cast`. Use YRpp's `abstract_cast` for game objects.
- Comments explain why the game needs the change, or what the replaced code did. Do not describe what the next line does.
- Plain English in comments and documents, without em dashes.

Check the mechanical rules with:

```
npx editorconfig-checker
```

If npx cannot download the program, use `go run github.com/editorconfig-checker/editorconfig-checker/v3/cmd/editorconfig-checker@latest`.

## Commits and pull requests

- Branch from `main` and name the branch after the change, such as `fix/save-button-position`. Do not name it after an AI tool.
- Commit under the contributor's own name. Do not add AI co-author lines, "generated with" lines or links to an AI session. Before the first commit, check `git config user.name`, `user.email` and `commit.gpgsign`, because cloud sessions preset them for the tool.
- Start the subject with a verb, such as "Fix the save button position". Explain the reason in the body when it is not obvious.
- Update `README.md` and this file when your change makes them wrong.

Put this list in the pull request:

```
- [ ] Builds without new warnings
- [ ] Both hook checks: no conflicts, shared and nearby hooks explained
- [ ] Imports from Phobos are marked, and missing in the client package
- [ ] Code from the spawner is marked and in SPAWNER-TODO.md
- [ ] Authors of code from other projects are in CREDITS.md
- [ ] New files are in CnCNet-YR-Extension.vcxproj
- [ ] Code format checked
- [ ] Tested in the game with Ares, Phobos and the Spawner, or marked as untested
```
