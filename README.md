# CnCNet-YR

A Yuri's Revenge engine extension, built as `CnCNet-YR.dll`. It is loaded by Syringe next to [Ares](https://github.com/Ares-Developers/Ares), [Phobos](https://github.com/Phobos-developers/Phobos) and the [CnCNet Spawner](https://github.com/CnCNet/yrpp-spawner), and replaces none of them.

This is a clean starting point. The DLL loads and logs its version. It does not change the game yet.

## Installation

1. Set up the game folder with Ares, Phobos, the CnCNet Spawner and [SyringeEx](https://github.com/Phobos-developers/SyringeEx), which Phobos requires.
2. Copy `CnCNet-YR.dll` into the same folder as `gamemd.exe`. Copy `CnCNet-YR.pdb` too if you want readable crash dumps.
3. Launch the game through Syringe as usual. Syringe loads every compatible DLL in the folder.

To check that it loaded, look for `Recognized DLL: "CnCNet-YR.dll"` in `syringe.log`. If you start the game with `-LOG`, the DLL's version also appears in the log Ares writes to the `debug` folder.

If your launcher passes `-i=` options to Syringe, only the DLLs it names are loaded. Add `-i=CnCNet-YR.dll` after the others.

## Building

You need Visual Studio 2022 or its Build Tools, with the components listed in `.vsconfig`.

```
git clone --recurse-submodules https://github.com/CnCRAZER/CnCNet-YR.git
```

Then open `CnCNet-YR.sln`, or run one of the scripts:

| Configuration | Script | Use |
| --- | --- | --- |
| Debug | `scripts\build_debug.bat` | Local development, not optimized |
| Nightly | `scripts\build_nightly.bat` | Test builds, marked with the commit they were built from |
| Release | `scripts\build_release.bat` | Published versions |

The DLL is written to a folder named after the configuration.

GitHub builds a Nightly for every pull request and every push to `main`, and attaches the DLL to the run. Publishing a GitHub release builds the Release configuration and attaches it as a zip. Set the version in `src/CnCNetYR.version.h` before you publish.

## Project structure

```
CnCNet-YR.sln, .vcxproj, .props    Visual Studio solution, file list and compiler settings
YRpp/                              Game class definitions (submodule)
scripts/                           Build scripts
src/
  CnCNetYR.cpp, .h                 DLL entry point and startup hooks
  CnCNetYR.version.h, version.rc   Version numbers and file properties
  Utilities/                       Logging, memory patches and hook macros
```

New code follows the Phobos layout. Create these folders when they are first needed:

| Folder | Contents |
| --- | --- |
| `src/Ext/<ClassName>/` | Extensions of game classes, with `Body.h`, `Body.cpp` and `Hooks.cpp` |
| `src/New/` | New types and entities |
| `src/Misc/` | Hooks that belong to no single class |

Add every new source file to `CnCNet-YR.vcxproj`.

## Working alongside the other DLLs

Ares, Phobos and the Spawner patch the same game, so check what they already use before you pick an address. Phobos and the Spawner are open source, and Phobos lists the Ares 3.0p1 hooks in `.agents/skills/check-hooks/ares_3.0p1_hooks.cpp`.

- Several DLLs can hook one address. Syringe calls their hooks in turn until one returns something other than `0`, and the hooks after that one are skipped.
- `DEFINE_PATCH` and `DEFINE_JUMP` overwrite game code directly. Do not use them on bytes that another DLL hooks or patches.

## License and credits

Licensed under the [GNU General Public License v3](LICENSE.md).

The project layout, build files and source code are adapted from Phobos by the Phobos contributors and from the CnCNet Spawner, Copyright (C) 2022-present CnCNet, both under the same license. [YRpp](https://github.com/Phobos-developers/YRpp) and Syringe come from the Ares and Phobos projects.

This is an unofficial community project. It is not affiliated with or endorsed by Electronic Arts.
